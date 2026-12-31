#include "drum_sequencer_page.h"

#include <algorithm>
#include <cctype>
#include <utility>

#include "../help_dialog_frames.h"
#include "drum_pattern_automation_page.h"
#include "../components/bank_selection_bar.h"
#include "../components/label_component.h"
#include "../components/knob_component.h"
#include "../components/pattern_selection_bar.h"
#include "../ui_colors.h"

namespace {
inline constexpr IGfxColor kFocusColor = IGfxColor(0xB36A00);

int automationIndicatorSize(int font_height) {
  int size = 5;
  if (size > font_height - 2) size = font_height - 2;
  if (size < 2) return 0;
  return size;
}

void drawAutomationIndicator(IGfx& gfx, int x, int y, int size, bool enabled) {
  IGfxColor square_color = IGfxColor::Yellow();
  if (enabled) {
    gfx.fillRect(x, y, size, size, square_color);
  } else {
    gfx.drawRect(x, y, size, size, square_color);
  }
}

struct DrumPatternClipboard {
  bool has_pattern = false;
  DrumPatternSet pattern{};
};

DrumPatternClipboard g_drum_pattern_clipboard;

class DrumSequencerGridComponent : public FocusableComponent {
 public:
  struct Callbacks {
    std::function<void(int step, int voice)> onToggle;
    std::function<void(int step)> onToggleAccent;
    std::function<int()> cursorStep;
    std::function<int()> cursorVoice;
    std::function<bool()> gridFocused;
    std::function<int()> currentStep;
  };

  DrumSequencerGridComponent(MiniAcid& mini_acid, Callbacks callbacks)
      : mini_acid_(mini_acid), callbacks_(std::move(callbacks)) {}

  bool handleEvent(UIEvent& ui_event) override {
    if (ui_event.event_type != MINIACID_MOUSE_DOWN) return false;
    if (ui_event.button != MOUSE_BUTTON_LEFT) return false;
    if (!contains(ui_event.x, ui_event.y)) return false;

    GridLayout layout{};
    if (!computeLayout(layout)) return false;
    int step = (ui_event.x - layout.grid_x) / layout.cell_w;
    if (step < 0 || step >= SEQ_STEPS) {
      return false;
    }

    if (ui_event.y >= layout.accent_y && ui_event.y < layout.accent_bottom) {
      if (callbacks_.onToggleAccent) {
        callbacks_.onToggleAccent(step);
      }
      return true;
    }

    if (ui_event.y < layout.grid_y || ui_event.y >= layout.grid_bottom) return false;
    int voice = (ui_event.y - layout.grid_y) / layout.stripe_h;
    if (voice < 0 || voice >= NUM_DRUM_VOICES) return false;
    if (callbacks_.onToggle) callbacks_.onToggle(step, voice);
    return true;
  }

  void draw(IGfx& gfx) override {
    GridLayout layout{};
    if (!computeLayout(layout)) return;

    const char* voiceLabels[NUM_DRUM_VOICES] = {"BD", "SD", "CH", "OH", "MT", "HT", "RS", "CP"};
    for (int v = 0; v < NUM_DRUM_VOICES; ++v) {
      int labelStripeH = layout.stripe_h;
      if (labelStripeH < 3) labelStripeH = 3;
      int ly = layout.grid_y + v * labelStripeH + (labelStripeH - gfx.fontHeight()) / 2;
      gfx.setTextColor(COLOR_LABEL);
      gfx.drawText(layout.bounds_x, ly, voiceLabels[v]);
    }
    gfx.setTextColor(COLOR_WHITE);

    int cursorStep = callbacks_.cursorStep ? callbacks_.cursorStep() : 0;
    int cursorVoice = callbacks_.cursorVoice ? callbacks_.cursorVoice() : 0;
    bool gridFocus = callbacks_.gridFocused ? callbacks_.gridFocused() : false;

    const bool* kick = mini_acid_.patternKickSteps();
    const bool* snare = mini_acid_.patternSnareSteps();
    const bool* hat = mini_acid_.patternHatSteps();
    const bool* openHat = mini_acid_.patternOpenHatSteps();
    const bool* midTom = mini_acid_.patternMidTomSteps();
    const bool* highTom = mini_acid_.patternHighTomSteps();
    const bool* rim = mini_acid_.patternRimSteps();
    const bool* clap = mini_acid_.patternClapSteps();
    const bool* accentSteps = mini_acid_.patternDrumAccentSteps();
    int highlight = callbacks_.currentStep ? callbacks_.currentStep() : 0;

    const bool* hits[NUM_DRUM_VOICES] = {kick, snare, hat, openHat, midTom, highTom, rim, clap};
    const IGfxColor colors[NUM_DRUM_VOICES] = {COLOR_DRUM_KICK, COLOR_DRUM_SNARE, COLOR_DRUM_HAT,
                                               COLOR_DRUM_OPEN_HAT, COLOR_DRUM_MID_TOM,
                                               COLOR_DRUM_HIGH_TOM, COLOR_DRUM_RIM, COLOR_DRUM_CLAP};

    for (int i = 0; i < SEQ_STEPS; ++i) {
      int cw = layout.cell_w;
      int cx = layout.grid_x + i * cw;
      IGfxColor fill = accentSteps[i] ? COLOR_ACCENT : COLOR_GRAY_DARKER;
      gfx.fillRect(cx, layout.accent_y, cw - 1, layout.accent_h, fill);
      gfx.drawRect(cx, layout.accent_y, cw - 1, layout.accent_h, COLOR_WHITE);
      if (highlight == i) {
        gfx.drawRect(cx - 1, layout.accent_y - 1, cw + 1, layout.accent_h + 1, COLOR_STEP_HILIGHT);
      }
    }

    // grid cells
    for (int i = 0; i < SEQ_STEPS; ++i) {
      int cw = layout.cell_w;
      int ch = layout.stripe_h;
      if (ch < 3) ch = 3;
      int cx = layout.grid_x + i * cw;
      for (int v = 0; v < NUM_DRUM_VOICES; ++v) {
        int cy = layout.grid_y + v * layout.stripe_h;
        bool hit = hits[v][i];
        IGfxColor fill = hit ? colors[v] : COLOR_GRAY;
        if (!hit && (i % 4 == 0)) {
          fill = COLOR_LIGHT_GRAY;
        }
        gfx.fillRect(cx, cy, cw - 1, ch - 1, fill);
        if (highlight == i) {
          gfx.drawRect(cx - 1, cy - 1, cw + 1, ch + 1, COLOR_STEP_HILIGHT);
        }
        if (gridFocus && i == cursorStep && v == cursorVoice) {
          gfx.drawRect(cx, cy, cw - 1, ch - 1, COLOR_STEP_SELECTED);
        }
      }
    }
  }

 private:
  struct GridLayout {
    int bounds_x = 0;
    int bounds_y = 0;
    int bounds_w = 0;
    int bounds_h = 0;
    int grid_x = 0;
    int grid_y = 0;
    int grid_w = 0;
    int grid_h = 0;
    int grid_right = 0;
    int grid_bottom = 0;
    int cell_w = 0;
    int stripe_h = 0;
    int accent_y = 0;
    int accent_h = 0;
    int accent_bottom = 0;
    int accent_gap = 0;
  };

  bool computeLayout(GridLayout& layout) const {
    const Rect& bounds = getBoundaries();
    layout.bounds_x = bounds.x;
    layout.bounds_y = bounds.y;
    layout.bounds_w = bounds.w;
    layout.bounds_h = bounds.h;
    if (layout.bounds_w <= 0 || layout.bounds_h <= 0) return false;

    int label_w = 18;
    layout.grid_x = layout.bounds_x + label_w;
    layout.grid_y = layout.bounds_y;
    layout.grid_w = layout.bounds_w - label_w;
    layout.grid_h = layout.bounds_h;
    if (layout.grid_w < 8) layout.grid_w = 8;

    layout.cell_w = layout.grid_w / SEQ_STEPS;
    if (layout.cell_w < 2) return false;
    layout.accent_h = 4;
    layout.accent_gap = 2;
    if (layout.bounds_h < (NUM_DRUM_VOICES * 3 + layout.accent_h + layout.accent_gap)) {
      layout.accent_h = 3;
      layout.accent_gap = 1;
    }
    layout.accent_y = layout.bounds_y;
    layout.accent_bottom = layout.accent_y + layout.accent_h;

    layout.grid_y = layout.bounds_y + layout.accent_h + layout.accent_gap;
    layout.grid_h = layout.bounds_h - (layout.accent_h + layout.accent_gap);
    if (layout.grid_h < NUM_DRUM_VOICES * 3) return false;

    layout.stripe_h = layout.grid_h / NUM_DRUM_VOICES;
    if (layout.stripe_h < 3) layout.stripe_h = 3;

    layout.grid_right = layout.grid_x + layout.cell_w * SEQ_STEPS;
    layout.grid_bottom = layout.grid_y + layout.stripe_h * NUM_DRUM_VOICES;
    return true;
  }

  MiniAcid& mini_acid_;
  Callbacks callbacks_;
};

class LabelValueComponent : public FocusableComponent {
 public:
  LabelValueComponent(const char* label, IGfxColor label_color,
                      IGfxColor value_color)
      : label_(label ? label : ""),
        label_color_(label_color),
        value_color_(value_color) {}

  void setValue(const std::string& value) { value_ = value; }
  void setValue(const char* value) { value_ = value ? value : ""; }
  void setAdjustCallback(std::function<void(int)> callback) {
    adjust_callback_ = std::move(callback);
  }
  void setAutomationLane(MiniAcid& mini_acid, DrumAutomationParamId param_id) {
    mini_acid_ = &mini_acid;
    param_id_ = param_id;
  }

  bool handleEvent(UIEvent& ui_event) override {
    if (!isFocused()) return false;
    if (ui_event.event_type == MINIACID_KEY_DOWN) {
      int delta = 0;
      switch (ui_event.scancode) {
        case MINIACID_DOWN:
          delta = -1;
          break;
        case MINIACID_UP:
          delta = 1;
          break;
        default:
          return false;
      }
      if (adjust_callback_) {
        adjust_callback_(delta);
        return true;
      }
      return false;
    }
    if (ui_event.event_type == MINIACID_MOUSE_SCROLL && contains(ui_event.x, ui_event.y)) {
      if (ui_event.wheel_dy > 0 && adjust_callback_) {
        adjust_callback_(1);
        return true;
      }
      if (ui_event.wheel_dy < 0 && adjust_callback_) {
        adjust_callback_(-1);
        return true;
      }
    }
    return false;
  }

  void draw(IGfx& gfx) override {
    const Rect& bounds = getBoundaries();
    gfx.setTextColor(label_color_);
    gfx.drawText(bounds.x, bounds.y, label_.c_str());
    int label_w = textWidth(gfx, label_.c_str());
    gfx.setTextColor(value_color_);
    int label_value_gap = 3;
    int value_x = bounds.x + label_w + label_value_gap;
    if (mini_acid_) {
      const AutomationLane* lane = mini_acid_->automationLaneDrum(param_id_);
      if (lane && lane->hasNodes()) {
        int size = automationIndicatorSize(gfx.fontHeight());
        if (size > 0) {
          int square_x = bounds.x + label_w + label_value_gap;
          int square_y = bounds.y + (gfx.fontHeight() - size) / 2;
          drawAutomationIndicator(gfx, square_x, square_y, size, lane->enabled);
          value_x = square_x + size + label_value_gap;
        }
      }
    }
    gfx.drawText(value_x, bounds.y, value_.c_str());

    if (isFocused()) {
      int pad = 2;
      gfx.drawRect(bounds.x - pad, bounds.y - pad,
                   bounds.w + pad * 2, bounds.h + pad * 2, kFocusColor);
    }
  }

 private:
  std::string label_;
  std::string value_;
  IGfxColor label_color_;
  IGfxColor value_color_;
  std::function<void(int)> adjust_callback_;
  MiniAcid* mini_acid_ = nullptr;
  DrumAutomationParamId param_id_ = DrumAutomationParamId::Count;
};

class DrumSequencerMainPage : public IPage {
 public:
  DrumSequencerMainPage(MiniAcid& mini_acid, AudioGuard& audio_guard);
#ifdef __EMSCRIPTEN__
  PatternCursor patternCursor() const override {
    if (patternRowFocused()) return {activeDrumPatternCursor(), -1};
    return {};
  }
#endif
  void draw(IGfx& gfx) override;
  bool handleEvent(UIEvent& ui_event) override;
  const std::string & getTitle() const override {
    static std::string title = "DRUM SEQUENCER";
    return title;
  }

 private:
  int activeDrumPatternCursor() const;
  int activeDrumStep() const;
  int activeDrumVoice() const;
  int activeBankCursor() const;
  void setDrumPatternCursor(int cursorIndex);
  void moveDrumCursor(int delta);
  void moveDrumCursorVertical(int delta);
  void focusChild(Component* target);
  bool patternRowFocused() const;
  int patternIndexFromKey(char key) const;
  int bankIndexFromKey(char key) const;
  void setBankIndex(int bankIndex);
  bool bankRowFocused() const;
  void withAudioGuard(const std::function<void()>& fn);

  MiniAcid& mini_acid_;
  AudioGuard& audio_guard_;
  int drum_step_cursor_;
  int drum_voice_cursor_;
  int drum_pattern_cursor_;
  int bank_index_;
  int bank_cursor_;
  std::shared_ptr<LabelComponent> pattern_label_;
  std::shared_ptr<DrumSequencerGridComponent> grid_component_;
  std::shared_ptr<PatternSelectionBarComponent> pattern_bar_;
  std::shared_ptr<BankSelectionBarComponent> bank_bar_;
};

class DrumSettingsPage : public IPage {
 public:
  DrumSettingsPage(MiniAcid& mini_acid, AudioGuard& audio_guard);
  bool handleEvent(UIEvent& ui_event) override;
  void draw(IGfx& gfx) override;
  const std::string & getTitle() const override {
    static std::string title = "DRUM SETTINGS";
    return title;
  }

 private:
  void applyDrumEngineSelection();
  void syncDrumEngineSelection();
  void setDrumEngineIndex(int index);
  void withAudioGuard(const std::function<void()>& fn);

  MiniAcid& mini_acid_;
  AudioGuard& audio_guard_;
  std::vector<std::string> drum_engine_options_;
  std::shared_ptr<LabelValueComponent> character_control_;
  std::shared_ptr<KnobComponent> distortion_knob_;
  std::shared_ptr<KnobComponent> compression_knob_;
  std::shared_ptr<KnobComponent> transient_attack_knob_;
  std::shared_ptr<KnobComponent> transient_sustain_knob_;
  std::shared_ptr<KnobComponent> reverb_mix_knob_;
  std::shared_ptr<KnobComponent> reverb_decay_knob_;
  int drum_engine_index_ = 0;
};

DrumSequencerMainPage::DrumSequencerMainPage(MiniAcid& mini_acid, AudioGuard& audio_guard)
  : mini_acid_(mini_acid),
    audio_guard_(audio_guard),
    drum_step_cursor_(0),
    drum_voice_cursor_(0),
    drum_pattern_cursor_(0),
    bank_index_(0),
    bank_cursor_(0) {
  int drumIdx = mini_acid_.currentDrumPatternIndex();
  if (drumIdx < 0 || drumIdx >= Bank<DrumPatternSet>::kPatterns) drumIdx = 0;
  drum_pattern_cursor_ = drumIdx;
  bank_index_ = mini_acid_.currentDrumBankIndex();
  bank_cursor_ = bank_index_;
  pattern_label_ = std::make_shared<LabelComponent>("PATTERN");
  pattern_label_->setTextColor(COLOR_LABEL);
  pattern_bar_ = std::make_shared<PatternSelectionBarComponent>("PATTERN");
  bank_bar_ = std::make_shared<BankSelectionBarComponent>("BANK", "ABCD");
  PatternSelectionBarComponent::Callbacks pattern_callbacks;
  pattern_callbacks.onSelect = [this](int index) {
    if (mini_acid_.songModeEnabled()) return;
    setDrumPatternCursor(index);
    withAudioGuard([&]() { mini_acid_.setDrumPatternIndex(index); });
  };
  pattern_callbacks.onCursorMove = [this](int index) {
    if (mini_acid_.songModeEnabled()) return;
    setDrumPatternCursor(index);
  };
  pattern_bar_->setCallbacks(std::move(pattern_callbacks));
  BankSelectionBarComponent::Callbacks bank_callbacks;
  bank_callbacks.onSelect = [this](int index) {
    if (mini_acid_.songModeEnabled()) return;
    bank_cursor_ = index;
    setBankIndex(index);
  };
  bank_callbacks.onCursorMove = [this](int index) {
    if (mini_acid_.songModeEnabled()) return;
    bank_cursor_ = index;
  };
  bank_bar_->setCallbacks(std::move(bank_callbacks));
  DrumSequencerGridComponent::Callbacks callbacks;
  callbacks.onToggle = [this](int step, int voice) {
    drum_step_cursor_ = step;
    drum_voice_cursor_ = voice;
    withAudioGuard([&]() { mini_acid_.toggleDrumStep(voice, step); });
  };
  callbacks.onToggleAccent = [this](int step) {
    drum_step_cursor_ = step;
    withAudioGuard([&]() { mini_acid_.toggleDrumAccentStep(step); });
  };
  callbacks.cursorStep = [this]() { return activeDrumStep(); };
  callbacks.cursorVoice = [this]() { return activeDrumVoice(); };
  callbacks.gridFocused = [this]() { return grid_component_ && grid_component_->isFocused(); };
  callbacks.currentStep = [this]() { return mini_acid_.currentStep(); };
  grid_component_ = std::make_shared<DrumSequencerGridComponent>(mini_acid_, std::move(callbacks));
  bank_bar_->setFocusable(true);
  addChild(bank_bar_);
  pattern_bar_->setFocusable(true);
  addChild(pattern_bar_);
  grid_component_->setFocusable(true);
  addChild(grid_component_);
  focusChild(grid_component_.get());
}

int DrumSequencerMainPage::activeDrumPatternCursor() const {
  int idx = drum_pattern_cursor_;
  if (idx < 0) idx = 0;
  if (idx >= Bank<DrumPatternSet>::kPatterns)
    idx = Bank<DrumPatternSet>::kPatterns - 1;
  return idx;
}

int DrumSequencerMainPage::activeDrumStep() const {
  int idx = drum_step_cursor_;
  if (idx < 0) idx = 0;
  if (idx >= SEQ_STEPS) idx = SEQ_STEPS - 1;
  return idx;
}

int DrumSequencerMainPage::activeDrumVoice() const {
  int idx = drum_voice_cursor_;
  if (idx < 0) idx = 0;
  if (idx >= NUM_DRUM_VOICES) idx = NUM_DRUM_VOICES - 1;
  return idx;
}

int DrumSequencerMainPage::activeBankCursor() const {
  int cursor = bank_cursor_;
  if (cursor < 0) cursor = 0;
  if (cursor >= kBankCount) cursor = kBankCount - 1;
  return cursor;
}

void DrumSequencerMainPage::setDrumPatternCursor(int cursorIndex) {
  int cursor = cursorIndex;
  if (cursor < 0) cursor = 0;
  if (cursor >= Bank<DrumPatternSet>::kPatterns)
    cursor = Bank<DrumPatternSet>::kPatterns - 1;
  drum_pattern_cursor_ = cursor;
}

void DrumSequencerMainPage::focusChild(Component* target) {
  if (!target) return;
  const auto& children = getChildren();
  bool hasTarget = false;
  for (const auto& child : children) {
    if (child.get() == target) {
      hasTarget = true;
      break;
    }
  }
  if (!hasTarget) return;
  int count = static_cast<int>(children.size());
  for (int i = 0; i < count && focusedChild() != target; ++i) {
    focusNext();
  }
}

void DrumSequencerMainPage::moveDrumCursor(int delta) {
  int step = activeDrumStep();
  step = (step + delta) % SEQ_STEPS;
  if (step < 0) step += SEQ_STEPS;
  drum_step_cursor_ = step;
}

void DrumSequencerMainPage::moveDrumCursorVertical(int delta) {
  if (delta == 0) return;
  int voice = activeDrumVoice();
  int newVoice = voice + delta;
  if (newVoice < 0 || newVoice >= NUM_DRUM_VOICES) {
    if (mini_acid_.songModeEnabled()) {
      if (newVoice < 0) newVoice = 0;
      if (newVoice >= NUM_DRUM_VOICES) newVoice = NUM_DRUM_VOICES - 1;
      drum_voice_cursor_ = newVoice;
      return;
    }
    drum_pattern_cursor_ = activeDrumStep() % Bank<DrumPatternSet>::kPatterns;
    focusChild(pattern_bar_.get());
    return;
  }
  drum_voice_cursor_ = newVoice;
}

bool DrumSequencerMainPage::patternRowFocused() const {
  if (mini_acid_.songModeEnabled()) return false;
  return pattern_bar_ && pattern_bar_->isFocused();
}

bool DrumSequencerMainPage::bankRowFocused() const {
  if (mini_acid_.songModeEnabled()) return false;
  return bank_bar_ && bank_bar_->isFocused();
}

int DrumSequencerMainPage::patternIndexFromKey(char key) const {
  switch (std::tolower(static_cast<unsigned char>(key))) {
    case 'q': return 0;
    case 'w': return 1;
    case 'e': return 2;
    case 'r': return 3;
    case 't': return 4;
    case 'y': return 5;
    case 'u': return 6;
    case 'i': return 7;
    default: return -1;
  }
}

int DrumSequencerMainPage::bankIndexFromKey(char key) const {
  switch (key) {
    case '1': return 0;
    case '2': return 1;
    case '3': return 2;
    case '4': return 3;
    default: return -1;
  }
}

void DrumSequencerMainPage::setBankIndex(int bankIndex) {
  if (bankIndex < 0) bankIndex = 0;
  if (bankIndex >= kBankCount) bankIndex = kBankCount - 1;
  if (bank_index_ == bankIndex) return;
  bank_index_ = bankIndex;
  withAudioGuard([&]() { mini_acid_.setDrumBankIndex(bank_index_); });
}

void DrumSequencerMainPage::withAudioGuard(const std::function<void()>& fn) {
  if (audio_guard_) {
    audio_guard_(fn);
    return;
  }
  fn();
}

bool DrumSequencerMainPage::handleEvent(UIEvent& ui_event) {
  if (ui_event.event_type == MINIACID_APPLICATION_EVENT) {
    switch (ui_event.app_event_type) {
      case MINIACID_APP_EVENT_COPY: {
        const bool* hits[NUM_DRUM_VOICES] = {
          mini_acid_.patternKickSteps(),
          mini_acid_.patternSnareSteps(),
          mini_acid_.patternHatSteps(),
          mini_acid_.patternOpenHatSteps(),
          mini_acid_.patternMidTomSteps(),
          mini_acid_.patternHighTomSteps(),
          mini_acid_.patternRimSteps(),
          mini_acid_.patternClapSteps()
        };
        for (int v = 0; v < NUM_DRUM_VOICES; ++v) {
          for (int i = 0; i < SEQ_STEPS; ++i) {
            g_drum_pattern_clipboard.pattern.voices[v].steps[i].hit = hits[v][i];
          }
        }
        const bool* accents = mini_acid_.patternDrumAccentSteps();
        for (int i = 0; i < SEQ_STEPS; ++i) {
          g_drum_pattern_clipboard.pattern.accents[i] = accents[i];
        }
        g_drum_pattern_clipboard.has_pattern = true;
        return true;
      }
      case MINIACID_APP_EVENT_PASTE: {
        if (!g_drum_pattern_clipboard.has_pattern) return false;
        bool current_hits[NUM_DRUM_VOICES][SEQ_STEPS];
        const bool* hits[NUM_DRUM_VOICES] = {
          mini_acid_.patternKickSteps(),
          mini_acid_.patternSnareSteps(),
          mini_acid_.patternHatSteps(),
          mini_acid_.patternOpenHatSteps(),
          mini_acid_.patternMidTomSteps(),
          mini_acid_.patternHighTomSteps(),
          mini_acid_.patternRimSteps(),
          mini_acid_.patternClapSteps()
        };
        for (int v = 0; v < NUM_DRUM_VOICES; ++v) {
          for (int i = 0; i < SEQ_STEPS; ++i) {
            current_hits[v][i] = hits[v][i];
          }
        }
        const DrumPatternSet& src = g_drum_pattern_clipboard.pattern;
        const bool* current_accents = mini_acid_.patternDrumAccentSteps();
        withAudioGuard([&]() {
          for (int v = 0; v < NUM_DRUM_VOICES; ++v) {
            for (int i = 0; i < SEQ_STEPS; ++i) {
              bool desiredHit = src.voices[v].steps[i].hit;
              if (current_hits[v][i] != desiredHit) {
                mini_acid_.toggleDrumStep(v, i);
              }
            }
          }
          for (int i = 0; i < SEQ_STEPS; ++i) {
            if (current_accents[i] != src.accents[i]) {
              mini_acid_.setDrumAccentStep(i, src.accents[i]);
            }
          }
        });
        return true;
      }
      default:
        return false;
    }
  }
  if (ui_event.event_type == MINIACID_KEY_DOWN) {
    if (ui_event.scancode == MINIACID_DOWN || ui_event.scancode == MINIACID_UP) {
      Component* focused = focusedChild();
      bool onPatternBar = focused == pattern_bar_.get();
      bool onBankBar = focused == bank_bar_.get();
      if (onPatternBar || onBankBar) {
        bool handledByChild = focused->handleEvent(ui_event);
        if (handledByChild) return true;
        if (ui_event.scancode == MINIACID_DOWN) {
          focusNext();
          return true;
        }
        if (ui_event.scancode == MINIACID_UP) {
          focusPrev();
          return true;
        }
      }
    }
    if (focusedChild() == grid_component_.get()) {
      switch (ui_event.scancode) {
        case MINIACID_LEFT:
          moveDrumCursor(-1);
          return true;
        case MINIACID_RIGHT:
          moveDrumCursor(1);
          return true;
        case MINIACID_UP:
          moveDrumCursorVertical(-1);
          return true;
        case MINIACID_DOWN:
          moveDrumCursorVertical(1);
          return true;
        default:
          break;
      }
    }
  }

  if (Container::handleEvent(ui_event)) return true;

  if (ui_event.event_type != MINIACID_KEY_DOWN) return false;

  char key = ui_event.key;
  if (!key) return false;

  /*
  int bankIdx = bankIndexFromKey(key);
  if (bankIdx >= 0) {
    setBankIndex(bankIdx);
    if (!mini_acid_.songModeEnabled()) {
      focusChild(bank_bar_.get());
    }
    return true;
  }
    */

  if (key == '\n' || key == '\r') {
    if (focusedChild() == grid_component_.get()) {
      int step = activeDrumStep();
      int voice = activeDrumVoice();
      withAudioGuard([&]() { mini_acid_.toggleDrumStep(voice, step); });
    }
    return true;
  }

  int patternIdx = patternIndexFromKey(key);
  bool patternKeyReserved = false;
  if (patternIdx >= 0) {
    char lowerKey = static_cast<char>(std::tolower(static_cast<unsigned char>(key)));
    patternKeyReserved = (lowerKey == 'w');
    if (!patternKeyReserved || patternRowFocused()) {
      if (mini_acid_.songModeEnabled()) return true;
      focusChild(pattern_bar_.get());
      setDrumPatternCursor(patternIdx);
      withAudioGuard([&]() { mini_acid_.setDrumPatternIndex(patternIdx); });
      return true;
    }
  }

  char lowerKey = static_cast<char>(std::tolower(static_cast<unsigned char>(key)));
  switch (lowerKey) {
    case 'w': {
      focusChild(grid_component_.get());
      int step = activeDrumStep();
      withAudioGuard([&]() { mini_acid_.toggleDrumAccentStep(step); });
      return true;
    }
    default:
      break;
  }

  return false;
}

void DrumSequencerMainPage::draw(IGfx& gfx) {
  bank_index_ = mini_acid_.currentDrumBankIndex();
  const Rect& bounds = getBoundaries();
  int x = bounds.x;
  int y = bounds.y;
  int w = bounds.w;
  int h = bounds.h;

  int body_y = y + 2;
  int body_h = h - 2;
  if (body_h <= 0) return;

  bool songMode = mini_acid_.songModeEnabled();
  if (bank_bar_) bank_bar_->setFocusable(!songMode);
  if (pattern_bar_) pattern_bar_->setFocusable(!songMode);
  if (songMode && (patternRowFocused() || bankRowFocused())) {
    focusChild(grid_component_.get());
  }
  bool bankFocus = !songMode && bankRowFocused();
  int bankCursor = activeBankCursor();

  int selectedPattern = mini_acid_.displayDrumPatternIndex();
  int patternCursor = activeDrumPatternCursor();
  bool patternFocus = !songMode && patternRowFocused();
  if (songMode && selectedPattern >= 0) patternCursor = selectedPattern;
  int label_h = gfx.fontHeight();
  if (pattern_label_) {
    pattern_label_->setBoundaries(Rect{x, body_y, w, label_h});
    pattern_label_->draw(gfx);
  }
  int pattern_bar_y = body_y + label_h + 1;
  PatternSelectionBarComponent::State pattern_state;
  pattern_state.pattern_count = Bank<DrumPatternSet>::kPatterns;
  pattern_state.selected_index = selectedPattern;
  pattern_state.cursor_index = patternCursor;
  pattern_state.show_cursor = patternFocus;
  pattern_state.song_mode = songMode;
  pattern_bar_->setState(pattern_state);
  pattern_bar_->setBoundaries(Rect{x, pattern_bar_y, w, 0});
  int pattern_bar_h = pattern_bar_->barHeight(gfx);
  pattern_bar_->setBoundaries(Rect{x, pattern_bar_y, w, pattern_bar_h});

  BankSelectionBarComponent::State bank_state;
  bank_state.bank_count = kBankCount;
  bank_state.selected_index = bank_index_;
  bank_state.cursor_index = bankCursor;
  bank_state.show_cursor = bankFocus;
  bank_state.song_mode = songMode;
  bank_bar_->setState(bank_state);
  bank_bar_->setBoundaries(Rect{x, body_y - 1, w, 0});
  int bank_bar_h = bank_bar_->barHeight(gfx);
  bank_bar_->setBoundaries(Rect{x, body_y - 1, w, bank_bar_h});
  pattern_bar_->draw(gfx);
  bank_bar_->draw(gfx);

  // labels for voices
  int grid_top = pattern_bar_y + pattern_bar_h + 5;
  int grid_h = body_h - (grid_top - body_y);
  if (grid_h <= 0) {
    if (grid_component_) {
      grid_component_->setBoundaries(Rect{0, 0, 0, 0});
    }
    return;
  }

  if (grid_component_) {
    grid_component_->setBoundaries(Rect{x, grid_top, w, grid_h});
    grid_component_->draw(gfx);
  }
}
} // namespace

DrumSettingsPage::DrumSettingsPage(MiniAcid& mini_acid, AudioGuard& audio_guard)
  : mini_acid_(mini_acid),
    audio_guard_(audio_guard) {
  character_control_ = std::make_shared<LabelValueComponent>(
      "KIT:", COLOR_WHITE, IGfxColor::Cyan());
  drum_engine_options_ = mini_acid_.getAvailableDrumEngines();
  if (drum_engine_options_.empty()) {
    drum_engine_options_ = {"808", "909", "606"};
  }
  character_control_->setAutomationLane(mini_acid_, DrumAutomationParamId::DrumEngine);
  character_control_->setAdjustCallback([this](int delta) {
    if (drum_engine_options_.empty()) return;
    int count = static_cast<int>(drum_engine_options_.size());
    int next = drum_engine_index_;
    if (next < 0) next = 0;
    next = (next + delta) % count;
    if (next < 0) next += count;
    setDrumEngineIndex(next);
    applyDrumEngineSelection();
  });
  setDrumEngineIndex(0);

  const Parameter& pDist = mini_acid_.drumParameter(DrumAutomationParamId::Distortion);
  const Parameter& pComp = mini_acid_.drumParameter(DrumAutomationParamId::Compression);
  const Parameter& pAtk = mini_acid_.drumParameter(DrumAutomationParamId::TransientAttack);
  const Parameter& pSus = mini_acid_.drumParameter(DrumAutomationParamId::TransientSustain);
  const Parameter& pRvb = mini_acid_.drumParameter(DrumAutomationParamId::ReverbMix);
  const Parameter& pRdec = mini_acid_.drumParameter(DrumAutomationParamId::ReverbDecay);
  KnobAutomationAccess automation_access;
  automation_access.lane = [this](int param_id) -> const AutomationLane* {
    return mini_acid_.automationLaneDrum(static_cast<DrumAutomationParamId>(param_id));
  };
  distortion_knob_ = std::make_shared<KnobComponent>(
      pDist, COLOR_KNOB_1, COLOR_KNOB_1,
      [this](int direction) {
        int steps = 5;
        mini_acid_.adjustParameter(MiniAcidParamId::DrumDistortion, steps * direction);
      },
      automation_access, static_cast<int>(DrumAutomationParamId::Distortion));
  compression_knob_ = std::make_shared<KnobComponent>(
      pComp, COLOR_KNOB_2, COLOR_KNOB_2,
      [this](int direction) {
        int steps = 5;
        mini_acid_.adjustParameter(MiniAcidParamId::DrumCompression, steps * direction);
      },
      automation_access, static_cast<int>(DrumAutomationParamId::Compression));
  transient_attack_knob_ = std::make_shared<KnobComponent>(
      pAtk, COLOR_KNOB_3, COLOR_KNOB_3,
      [this](int direction) {
        int steps = 5;
        mini_acid_.adjustParameter(MiniAcidParamId::DrumTransientAttack, steps * direction);
      },
      automation_access, static_cast<int>(DrumAutomationParamId::TransientAttack));
  transient_sustain_knob_ = std::make_shared<KnobComponent>(
      pSus, COLOR_KNOB_4, COLOR_KNOB_4,
      [this](int direction) {
        int steps = 5;
        mini_acid_.adjustParameter(MiniAcidParamId::DrumTransientSustain, steps * direction);
      },
      automation_access, static_cast<int>(DrumAutomationParamId::TransientSustain));
  reverb_mix_knob_ = std::make_shared<KnobComponent>(
      pRvb, COLOR_KNOB_5, COLOR_KNOB_5,
      [this](int direction) {
        int steps = 5;
        mini_acid_.adjustParameter(MiniAcidParamId::DrumReverbMix, steps * direction);
      },
      automation_access, static_cast<int>(DrumAutomationParamId::ReverbMix));
  reverb_decay_knob_ = std::make_shared<KnobComponent>(
      pRdec, COLOR_KNOB_6, COLOR_KNOB_6,
      [this](int direction) {
        int steps = 5;
        mini_acid_.adjustParameter(MiniAcidParamId::DrumReverbDecay, steps * direction);
      },
      automation_access, static_cast<int>(DrumAutomationParamId::ReverbDecay));
  addChild(distortion_knob_);
  addChild(compression_knob_);
  // addChild(transient_attack_knob_);
  addChild(transient_sustain_knob_);
  addChild(reverb_mix_knob_);
  addChild(reverb_decay_knob_);


  addChild(character_control_);
}

bool DrumSettingsPage::handleEvent(UIEvent& ui_event) {
  if (ui_event.event_type != MINIACID_KEY_DOWN) {
    return Container::handleEvent(ui_event);
  }

  switch (ui_event.scancode) {
    case MINIACID_LEFT:
      focusPrev();
      return true;
    case MINIACID_RIGHT:
      focusNext();
      return true;
    default:
      break;
  }

  bool event_handled = false;
  switch (ui_event.key) {
    case 'a':
      if (distortion_knob_) {
        distortion_knob_->setValue(1);
      }
      event_handled = true;
      break;
    case 'z':
      if (distortion_knob_) {
        distortion_knob_->setValue(-1);
      }
      event_handled = true;
      break;
    case 's':
      if (compression_knob_) {
        compression_knob_->setValue(1);
      }
      event_handled = true;
      break;
    case 'x':
      if (compression_knob_) {
        compression_knob_->setValue(-1);
      }
      event_handled = true;
      break;
    case 'd':
      if (transient_sustain_knob_) {
        transient_sustain_knob_->setValue(1);
      }
      event_handled = true;
      break;
    case 'c':
      if (transient_sustain_knob_) {
        transient_sustain_knob_->setValue(-1);
      }
      event_handled = true;
      break;
    case 'f':
      if (reverb_mix_knob_) {
        reverb_mix_knob_->setValue(1);
      }
      event_handled = true;
      break;
    case 'v':
      if (reverb_mix_knob_) {
        reverb_mix_knob_->setValue(-1);
      }
      event_handled = true;
      break;
    case 'g':
      if (reverb_decay_knob_) {
        reverb_decay_knob_->setValue(1);
      }
      event_handled = true;
      break;
    case 'b':
      if (reverb_decay_knob_) {
        reverb_decay_knob_->setValue(-1);
      }
      event_handled = true;
      break;
    default:
      break;
  }

  if (event_handled) {
    return true;
  }
  return Container::handleEvent(ui_event);
}

void DrumSettingsPage::draw(IGfx& gfx) {
  Rect bounds = getBoundaries().copy();
  syncDrumEngineSelection();

  int paddingTop = 4;

  bounds.removeFromTop(paddingTop);
  Rect header_row = bounds.removeFromTop(gfx.fontHeight());
  // if (character_control_) {
  //   character_control_->setBoundaries(header_row);
  // }

  int row_gap = 3;
  bounds.removeFromTop(row_gap);
  // DEBUG:
  // gfx.drawRect(knobs_row.x, knobs_row.y, knobs_row.w, knobs_row.h, IGfxColor::Magenta());
  int knob_row_count = 5;
  Rect first_knobs_row = bounds.removeFromTop(50);
  Rect knob_row_bounds = first_knobs_row;
  int knob_horizontal_gap = 6;
  int total_gap = knob_horizontal_gap * (knob_row_count - 1);
  int knob_col_w = (first_knobs_row.w - total_gap) / knob_row_count;
  distortion_knob_->setBoundaries(first_knobs_row.removeFromLeft(knob_col_w));
  first_knobs_row.removeFromLeft(knob_horizontal_gap);
  compression_knob_->setBoundaries(first_knobs_row.removeFromLeft(knob_col_w));
  first_knobs_row.removeFromLeft(knob_horizontal_gap);
  // transient_attack_knob_->setBoundaries(first_knobs_row.removeFromLeft(knob_col_w));
  first_knobs_row.removeFromLeft(knob_horizontal_gap);
  transient_sustain_knob_->setBoundaries(first_knobs_row.removeFromLeft(knob_col_w));
  first_knobs_row.removeFromLeft(knob_horizontal_gap);
  reverb_mix_knob_->setBoundaries(first_knobs_row.removeFromLeft(knob_col_w));
  first_knobs_row.removeFromLeft(knob_horizontal_gap);
  reverb_decay_knob_->setBoundaries(first_knobs_row.removeFromLeft(knob_col_w));

  gfx.setTextColor(COLOR_KNOB_CONTROL);
  int shortcut_y = knob_row_bounds.y + knob_row_bounds.h + 2;
  auto drawShortcut = [&](const Rect& knob_bounds, const char* text) {
    int text_w = textWidth(gfx, text);
    int text_x = knob_bounds.x + knob_bounds.w / 2 - text_w / 2;
    if (text_w <= knob_bounds.w) {
      if (text_x < knob_bounds.x) text_x = knob_bounds.x;
      if (text_x + text_w > knob_bounds.x + knob_bounds.w) {
        text_x = knob_bounds.x + knob_bounds.w - text_w;
      }
    } else {
      text_x = knob_bounds.x;
    }
    gfx.drawText(text_x, shortcut_y, text);
  };
  if (distortion_knob_) drawShortcut(distortion_knob_->getBoundaries(), "A/Z");
  if (compression_knob_) drawShortcut(compression_knob_->getBoundaries(), "S/X");
  if (transient_sustain_knob_) drawShortcut(transient_sustain_knob_->getBoundaries(), "D/C");
  if (reverb_mix_knob_) drawShortcut(reverb_mix_knob_->getBoundaries(), "F/V");
  if (reverb_decay_knob_) drawShortcut(reverb_decay_knob_->getBoundaries(), "G/B");

  // DEBUG: draw red rect around bounds
  // gfx.drawRect(bounds.x, bounds.y, bounds.w, bounds.h, IGfxColor::Red());
  
  int center_y = bounds.h / 2;
  int row_height = gfx.fontHeight();

  bounds.removeFromBottom((center_y + row_height / 2)/2);
  bounds.removeFromTop((center_y + row_height / 2)/2);
  // bounds.removeFromTop(row_height);

  // DEBUG:
  // gfx.drawRect(bounds.x, bounds.y, bounds.w, bounds.h, IGfxColor::Green());
  int side_margin = 90;
  bounds.removeFromLeft(side_margin);
  bounds.removeFromRight(side_margin);
  bounds.removeFromTop(bounds.h - gfx.fontHeight());
  character_control_->setBoundaries(bounds);

  Container::draw(gfx);
}

void DrumSettingsPage::applyDrumEngineSelection() {
  if (!character_control_) return;
  int index = drum_engine_index_;
  if (index < 0 || index >= static_cast<int>(drum_engine_options_.size())) return;
  withAudioGuard([&]() { mini_acid_.setDrumEngine(drum_engine_options_[index]); });
}

void DrumSettingsPage::syncDrumEngineSelection() {
  if (!character_control_) return;
  std::string current = mini_acid_.currentDrumEngineName();
  if (current.empty()) return;
  int target = -1;
  for (int i = 0; i < static_cast<int>(drum_engine_options_.size()); ++i) {
    if (drum_engine_options_[i] == current) {
      target = i;
      break;
    }
  }
  if (target < 0) return;
  if (drum_engine_index_ == target) return;
  setDrumEngineIndex(target);
}

void DrumSettingsPage::setDrumEngineIndex(int index) {
  if (drum_engine_options_.empty()) {
    drum_engine_index_ = 0;
    if (character_control_) character_control_->setValue("");
    return;
  }
  if (index < 0) index = 0;
  if (index >= static_cast<int>(drum_engine_options_.size())) {
    index = static_cast<int>(drum_engine_options_.size()) - 1;
  }
  drum_engine_index_ = index;
  if (character_control_) {
    character_control_->setValue(drum_engine_options_[drum_engine_index_]);
  }
}

void DrumSettingsPage::withAudioGuard(const std::function<void()>& fn) {
  if (audio_guard_) {
    audio_guard_(fn);
    return;
  }
  fn();
}

DrumSequencerPage::DrumSequencerPage(IGfx& gfx, MiniAcid& mini_acid, AudioGuard& audio_guard) {
  (void)gfx;
  addPage(UISubPageId::DrumPattern, std::make_shared<DrumSequencerMainPage>(mini_acid, audio_guard));
  addPage(UISubPageId::DrumSettings, std::make_shared<DrumSettingsPage>(mini_acid, audio_guard));
  addPage(UISubPageId::DrumAutomation, std::make_shared<DrumPatternAutomationPage>(gfx, mini_acid, audio_guard));
}

const std::string & DrumSequencerPage::getTitle() const {
  IPage* active = activePage();
  if (active) {
    const std::string & title = active->getTitle();
    if (!title.empty()) return title;
  }
  static std::string title = "DRUM SEQUENCER";
  return title;
}

std::unique_ptr<MultiPageHelpDialog> DrumSequencerPage::getHelpDialog() {
  IPage* active = activePage();
  if (active) {
    auto dialog = active->getHelpDialog();
    if (dialog) return dialog;
  }
  return std::make_unique<MultiPageHelpDialog>(*this);
}

int DrumSequencerPage::getHelpFrameCount() const {
  return 1;
}

void DrumSequencerPage::drawHelpFrame(IGfx& gfx, int frameIndex, Rect bounds) const {
  if (bounds.w <= 0 || bounds.h <= 0) return;
  switch (frameIndex) {
    case 0:
      drawHelpPageDrumPatternEdit(gfx, bounds.x, bounds.y, bounds.w, bounds.h);
      break;
    default:
      break;
  }
}
