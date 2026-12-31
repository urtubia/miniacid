#ifdef __EMSCRIPTEN__
#include "wasm_ui_state.h"
#include "pattern_history.h"
#include "../src/ui/miniacid_display.h"
#include "../src/ui/components/automation_lane_editor.h"
#include "../src/ui/components/bank_selection_bar.h"
#include "../src/ui/components/pattern_selection_bar.h"
#include "../src/ui/pages/project_page.h"
#include "../src/ui/pages/song_page.h"

#include <emscripten/emscripten.h>
#include <optional>

namespace {
const char* pageName(UIPageId page) {
  switch (page) {
    case UIPageId::SynthParams: return "synth-params";
    case UIPageId::SynthPattern: return "synth-pattern";
    case UIPageId::DrumSequencer: return "drum-sequencer";
    case UIPageId::Song: return "song";
    case UIPageId::Project: return "project";
    case UIPageId::Waveform: return "waveform";
    case UIPageId::Help: return "help";
  }
  return "unknown";
}

const char* subPageName(UISubPageId page) {
  switch (page) {
    case UISubPageId::None: return "none";
    case UISubPageId::Notes: return "notes";
    case UISubPageId::Automation: return "automation";
    case UISubPageId::DrumPattern: return "drum-pattern";
    case UISubPageId::DrumSettings: return "drum-settings";
    case UISubPageId::DrumAutomation: return "drum-automation";
  }
  return "unknown";
}
}  // namespace

// Copy strings synchronously so snapshots never refer to WASM memory.
EM_JS(void, publish_ui_page, (const char* page, const char* subPage, int voice,
                              int help, int splash), {
  const snapshot = Object.freeze({
    page: UTF8ToString(page),
    subPage: UTF8ToString(subPage),
    voiceIndex: voice,
    helpVisible: !!help,
    splashVisible: !!splash
  });
  if (!Module['publishPageState']) {
    let current = snapshot;
    const api = new EventTarget();
    api.getPageState = () => current;
    Module['publishPageState'] = (next) => {
      current = next;
      api.dispatchEvent(new CustomEvent('pagechange', { detail: current }));
    };
    globalThis.MiniAcid = api;
    globalThis.dispatchEvent(new CustomEvent('miniacidready', { detail: api }));
    return;
  }
  Module['publishPageState'](snapshot);
});

void WasmUIState::onPageStateChanged(const UIPageState& state) {
  publish_ui_page(pageName(state.page), subPageName(state.subPage),
                  state.voiceIndex, state.helpVisible, state.splashVisible);
}

static MiniAcidDisplay* display = nullptr;

namespace {
pattern_edit::History<SynthPattern> synthHistory;
pattern_edit::History<DrumPatternSet> drumHistory;

void syncScene(unsigned revision) {
  static unsigned lastRevision = 0;
  if (lastRevision == revision) return;
  lastRevision = revision;
  synthHistory.clear();
  drumHistory.clear();
}

// The shared node pool may be full. Leave the destination and history intact.
EM_JS(void, report_pattern_capacity, (), {
  globalThis.MiniAcid.dispatchEvent(new Event('patterncapacity'));
});

std::optional<SynthStep> stepClipboard;

template<class Pattern>
void trackEdit(MiniAcidDisplay& ui, UIEvent event, bool repeat,
               Pattern& target, pattern_edit::History<Pattern>& history) {
  auto before = pattern_edit::read(target);
  ui.handleEvent(event);
  history.record(target, before, event.key ? event.key : -event.scancode, repeat);
}
} // namespace

// Resolve the cursor once for each operation. Never change the playing slot
// merely to access a highlighted pattern.
struct WasmUIState::PatternTarget {
  SynthPattern* synth = nullptr;
  DrumPatternSet* drums = nullptr;
  IPage::PatternCursor cursor;

  bool canCopy() const { return cursor.slot >= 0 || cursor.step >= 0; }

  bool canPaste() const {
    if (cursor.step >= 0) return stepClipboard.has_value();
    if (cursor.slot < 0) return false;
    return synth ? synthHistory.canPaste() : drumHistory.canPaste();
  }

  void copy() const {
    if (!canCopy()) return;
    if (cursor.step >= 0) stepClipboard = synth->steps[cursor.step];
    else if (synth) synthHistory.copy(*synth);
    else drumHistory.copy(*drums);
  }

  bool paste() const {
    if (!canPaste()) return true;
    if (cursor.step < 0)
      return synth ? synthHistory.paste(*synth) : drumHistory.paste(*drums);
    const auto before = pattern_edit::read(*synth);
    synth->steps[cursor.step] = *stepClipboard;
    synthHistory.record(*synth, before, 0, false);
    return true;
  }

  bool canUndo() const {
    if (synth) return synthHistory.canUndo(*synth);
    return drums && drumHistory.canUndo(*drums);
  }

  bool undo() const {
    if (!canUndo()) return true;
    return synth ? synthHistory.undo(*synth) : drumHistory.undo(*drums);
  }
};

WasmUIState::PatternTarget WasmUIState::patternTarget(MiniAcidDisplay& ui) {
  PatternTarget target;
  const auto state = ui.currentPageState();
  if (state.subPage != UISubPageId::Notes && state.subPage != UISubPageId::DrumPattern)
    return target;
  auto* multi = ui.pages_[ui.page_index_].page->asMultiPage();
  target.cursor = multi->activePage()->patternCursor();
  auto& scene = ui.mini_acid_.sceneManager_;
  const int slot = target.cursor.slot;
  if (state.subPage == UISubPageId::Notes) {
    target.synth = slot < 0 ? &scene.editCurrentSynthPattern(state.voiceIndex)
                            : &scene.editSynthPattern(state.voiceIndex, slot);
  } else {
    target.drums = slot < 0 ? &scene.editCurrentDrumPattern() : &scene.editDrumPatternSet(slot);
  }
  return target;
}

void WasmUIState::handleEvent(MiniAcidDisplay& ui, UIEvent event, bool repeat) {
  auto& m = ui.mini_acid_;
  syncScene(m.sceneRevision_);
  const auto state = ui.currentPageState();
  if (state.helpVisible || event.event_type == MINIACID_MOUSE_MOVE) {
    ui.handleEvent(event);
    return;
  }
  int voice = state.subPage == UISubPageId::Notes ? state.voiceIndex : -1;
  bool drums = state.subPage == UISubPageId::DrumPattern;
  // Randomization shortcuts also work outside the pattern editors.
  if (event.alt && (event.key == 'j' || event.key == 'k' || event.key == 'l')) {
    drums = event.key == 'l';
    voice = drums ? -1 : event.key == 'k' ? 1 : 0;
  }
  if (!drums && voice < 0) {
    ui.handleEvent(event);
    return;
  }
  ui.translateToApplicationEvent(event);
  if (event.event_type == MINIACID_APPLICATION_EVENT) {
    if (event.app_event_type == MINIACID_APP_EVENT_COPY) {
      patternTarget(ui).copy();
      return;
    }
    if (event.app_event_type == MINIACID_APP_EVENT_PASTE) {
      bool pasted = false;
      ui.audio_guard_([&]() { pasted = patternTarget(ui).paste(); });
      if (!pasted) report_pattern_capacity();
      return;
    }
  }
  if (drums) {
    trackEdit(ui, event, repeat, m.editActiveDrumPatternSet(), drumHistory);
  } else {
    trackEdit(ui, event, repeat, m.editSynthPattern(voice), synthHistory);
  }
}

void WasmUIState::undoPattern() {
  if (!display) return;
  auto& m = display->mini_acid_;
  syncScene(m.sceneRevision_);
  const auto state = display->currentPageState();
  if (state.helpVisible) return;
  bool restored = true;
  display->audio_guard_([&]() { restored = patternTarget(*display).undo(); });
  if (!restored) report_pattern_capacity();
}

// Keep frequent control changes independent of the public pagechange event.
EM_JS(void, publish_controls, (int bpm, int playing, int muted, int fills, int solos,
    int delay, int distortion, int song, int loop, int selection, int copy, int paste, int undo,
    int cell, int playhead, const char* focus, const char* dialog, const char* name), {
  const api = globalThis.MiniAcid;
  if (!api) return;
  const state = {bpm, playing, muted, fills, solos, delay, distortion, song, loop,
    selection, copy, paste, undo, cell, playhead, focus: UTF8ToString(focus),
    dialog: UTF8ToString(dialog), name: UTF8ToString(name)};
  if (api.controls && Object.keys(state).every(k => api.controls[k] === state[k])) return;
  api.controls = Object.freeze(state);
  api.dispatchEvent(new CustomEvent('controlschange', {detail: state}));
});

void WasmUIState::publishControls(MiniAcidDisplay& ui) {
  display = &ui;
  auto& m = ui.mini_acid_;
  const auto& entry = ui.pages_[ui.page_index_];
  auto* page = entry.page.get();
  if (auto* multi = page->asMultiPage()) page = multi->activePage();
  auto* focused = page->focusedChild();
  const char* focus = "grid";
  if (dynamic_cast<PatternSelectionBarComponent*>(focused)) focus = "pattern";
  if (dynamic_cast<BankSelectionBarComponent*>(focused)) focus = "bank";
  if (dynamic_cast<AutomationLaneEditor*>(focused)) focus = "graph";

  auto* song = dynamic_cast<SongPage*>(page);
  auto* project = dynamic_cast<ProjectPage*>(page);
  const char* dialog = "";
  const char* name = "";
  if (project && project->dialog_type_ == ProjectPage::DialogType::Load) dialog = "load";
  if (project && project->dialog_type_ == ProjectPage::DialogType::SaveAs) {
    dialog = "save";
    name = project->save_name_.c_str();
    if (project->save_dialog_focus_ == ProjectPage::SaveDialogFocus::Input) focus = "input";
  }

  const bool muted[] = {m.is303Muted(0), m.is303Muted(1), m.isKickMuted(), m.isSnareMuted(),
    m.isHatMuted(), m.isOpenHatMuted(), m.isMidTomMuted(), m.isHighTomMuted(),
    m.isRimMuted(), m.isClapMuted()};
  int mask = 0;
  for (int i = 0; i < 10; ++i) if (muted[i]) mask |= 1 << i;
  auto live = m.performance();
  int voice = entry.voiceIndex == 1 ? 1 : 0;
  syncScene(m.sceneRevision_);
  const auto target = patternTarget(ui);
  const bool paste = song ? song->canPaste() : target.canPaste();
  const bool undo = song ? song->canUndo() : target.canUndo();
  publish_controls(m.bpm(), m.isPlaying(), mask, live.fills, live.solos,
    m.is303DelayEnabled(voice), m.is303DistortionEnabled(voice), m.songModeEnabled(),
    m.loopModeEnabled(), song && song->has_selection_, target.canCopy(), paste, undo,
    song && song->cursorTrack() < 3,
    song && song->cursorOnPlayheadLabel(), focus, dialog, name);
}

void WasmUIState::setTempo(int bpm) {
  if (!display) return;
  display->dismissSplash();
  display->audio_guard_([bpm]() { display->mini_acid_.setBpm(bpm); });
}

void WasmUIState::editName(const char* name) {
  if (!display) return;
  auto* project = dynamic_cast<ProjectPage*>(display->pages_[display->page_index_].page.get());
  if (!project || project->dialog_type_ != ProjectPage::DialogType::SaveAs) return;
  if (!name) {
    project->randomizeSaveName();
  } else {
    project->save_name_.clear();
    while (*name) project->handleSaveDialogInput(*name++);
  }
  project->save_dialog_focus_ = ProjectPage::SaveDialogFocus::Input;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void webUndoPattern() { WasmUIState::undoPattern(); }
EMSCRIPTEN_KEEPALIVE void webTempo(int bpm) { WasmUIState::setTempo(bpm); }
EMSCRIPTEN_KEEPALIVE char* webNameBuffer() {
  static char buffer[33];
  return buffer;
}
EMSCRIPTEN_KEEPALIVE void webSceneName(const char* name) { WasmUIState::editName(name); }
}
#endif
