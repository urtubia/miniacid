#ifdef __EMSCRIPTEN__
#include "wasm_ui_state.h"

#include <emscripten/emscripten.h>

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
#endif
