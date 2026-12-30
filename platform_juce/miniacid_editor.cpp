#include "miniacid_editor.h"

#include <cctype>

#include "miniacid_processor.h"

#if JUCE_DEBUG
namespace {

juce::String keyCharForLog(char c) {
  if (c == 0) return "<none>";
  if (c == '\n') return "<enter>";
  if (c == '\t') return "<tab>";
  if (c == '\b') return "<backspace>";
  if (c >= 32 && c < 127) return juce::String::charToString(c);
  return "<non-printable>";
}

juce::String keyScanCodeForLog(KeyScanCode scancode) {
  switch (scancode) {
    case MINIACID_UP:
      return "UP";
    case MINIACID_DOWN:
      return "DOWN";
    case MINIACID_LEFT:
      return "LEFT";
    case MINIACID_RIGHT:
      return "RIGHT";
    case MINIACID_ESCAPE:
      return "ESC";
    case MINIACID_NO_SCANCODE:
    default:
      return "NONE";
  }
}

}  // namespace
#endif

namespace {

bool isEnterLikeKey(const juce::KeyPress& key) {
  const auto keyCode = key.getKeyCode();
  const auto textChar = key.getTextCharacter();
  return key.isKeyCode(juce::KeyPress::returnKey)
      || keyCode == '\r'
      || keyCode == '\n'
      || textChar == '\r'
      || textChar == '\n';
}

bool isPresetShortcutModifierDown(const juce::ModifierKeys& mods) {
  return mods.isCommandDown() || mods.isCtrlDown();
}

}  // namespace

MiniAcidAudioProcessorEditor::MiniAcidAudioProcessorEditor(MiniAcidAudioProcessor& processor)
    : AudioProcessorEditor(&processor), processor_(processor), display_(kDisplayWidth, kDisplayHeight) {
  setOpaque(true);
  setSize(kDisplayWidth * kDisplayScale, kDisplayHeight * kDisplayScale);
  setWantsKeyboardFocus(true);

  display_.begin();
  ui_ = std::make_unique<MiniAcidDisplay>(display_, processor_.synth());
  ui_->setAudioGuard([this](const std::function<void()>& fn) { processor_.runWithAudioGuard(fn); });
  ui_->setAudioRecorder(&processor_.recorder());
  ui_->setSplashDismissedCallback([this]() { processor_.markSplashDismissed(); });
  if (!juce::JUCEApplicationBase::isStandaloneApp()) {
    ui_->setSplashDurationMs(1200UL);
  }
  if (processor_.isSplashDismissed()) {
    ui_->dismissSplash();
  }
  ui_->update();

  startTimerHz(30);
}

MiniAcidAudioProcessorEditor::~MiniAcidAudioProcessorEditor() {
  isTearingDown_.store(true, std::memory_order_relaxed);
  stopTimer();
  processor_.synth().setPerformanceKeys(0, false, false);
  ui_.reset();
}

void MiniAcidAudioProcessorEditor::paint(juce::Graphics& g) {
  display_.paintTo(g, getLocalBounds());
}

void MiniAcidAudioProcessorEditor::resized() {}

bool MiniAcidAudioProcessorEditor::keyPressed(const juce::KeyPress& key) {
  if (isTeardownActive() || !ui_) return false;
  if (handlePresetFileShortcuts(key)) return true;

  UIEvent event = makeKeyEvent(key);
  const int code = key.getKeyCode();
  if (code >= '0' && code <= '9') {
    const auto bit = 1u << (code == '0' ? 9 : code - '1');
    if (heldDigits_ & bit) return true;
    heldDigits_ |= bit;
    if (event.alt || event.shift) return true;
  }
#if JUCE_DEBUG
  DBG("[MiniAcidKeys] keyPressed raw keyCode="
      + juce::String(key.getKeyCode())
      + " textChar=" + juce::String::charToString(static_cast<juce::juce_wchar>(key.getTextCharacter()))
      + " mods(ctrl=" + juce::String(static_cast<int>(key.getModifiers().isCtrlDown()))
      + ",cmd=" + juce::String(static_cast<int>(key.getModifiers().isCommandDown()))
      + ",shift=" + juce::String(static_cast<int>(key.getModifiers().isShiftDown()))
      + ",alt=" + juce::String(static_cast<int>(key.getModifiers().isAltDown()))
      + ") translated(scancode=" + keyScanCodeForLog(event.scancode)
      + ",key=" + keyCharForLog(event.key)
      + ",ctrl=" + juce::String(static_cast<int>(event.ctrl))
      + ",meta=" + juce::String(static_cast<int>(event.meta))
      + ",shift=" + juce::String(static_cast<int>(event.shift))
      + ",alt=" + juce::String(static_cast<int>(event.alt))
      + ")");
#endif
  if (event.event_type == MINIACID_NO_TYPE) return true;

  // FL Studio's Cocoa wrapper can recurse window-close handling when key events
  // bubble back to the host while the plugin view is focused. Consume keys in
  // the editor to keep ownership of focused input.
  bool handled = ui_->handleEvent(event);
#if JUCE_DEBUG
  DBG("[MiniAcidKeys] keyPressed dispatched handled=" + juce::String(static_cast<int>(handled)));
#endif
  (void)handled;
  return true;
}

bool MiniAcidAudioProcessorEditor::handlePresetFileShortcuts(const juce::KeyPress& key) {
  const auto mods = key.getModifiers().withFlags(juce::ComponentPeer::getCurrentModifiersRealtime().getRawFlags());
  if (!isPresetShortcutModifierDown(mods)) return false;

  juce::juce_wchar c = key.getTextCharacter();
  if (c >= 'A' && c <= 'Z') {
    c = static_cast<juce::juce_wchar>(c - 'A' + 'a');
  }
  if (c == 0) {
    int keyCode = key.getKeyCode();
    if (keyCode >= 'A' && keyCode <= 'Z') {
      c = static_cast<juce::juce_wchar>(keyCode - 'A' + 'a');
    } else if (keyCode >= 'a' && keyCode <= 'z') {
      c = static_cast<juce::juce_wchar>(keyCode);
    }
  }

  if (c == 's') {
    exportScenePresetToFile();
    return true;
  }
  if (c == 'o') {
    importScenePresetFromFile();
    return true;
  }
  return false;
}

void MiniAcidAudioProcessorEditor::exportScenePresetToFile() {
  juce::File defaultDir = processor_.sceneWorkingDirectory();
  defaultDir.createDirectory();
  juce::File defaultFile = defaultDir.getChildFile("miniacid_scene.json");
  presetFileChooser_ = std::make_unique<juce::FileChooser>("Export MiniAcid Scene Preset", defaultFile, "*.json");
  constexpr int kFlags = juce::FileBrowserComponent::saveMode
                       | juce::FileBrowserComponent::canSelectFiles
                       | juce::FileBrowserComponent::warnAboutOverwriting;
  presetFileChooser_->launchAsync(kFlags, [this](const juce::FileChooser& chooser) {
    juce::File chosen = chooser.getResult();
    presetFileChooser_.reset();
    if (chosen == juce::File()) return;
    if (!chosen.hasFileExtension("json")) {
      chosen = chosen.withFileExtension(".json");
    }

    if (!processor_.exportSceneToFile(chosen)) {
      juce::NativeMessageBox::showMessageBoxAsync(
          juce::MessageBoxIconType::WarningIcon,
          "Export Failed",
          "Could not export the current scene preset.");
    }
  });
}

void MiniAcidAudioProcessorEditor::importScenePresetFromFile() {
  juce::File defaultDir = processor_.sceneWorkingDirectory();
  defaultDir.createDirectory();
  presetFileChooser_ = std::make_unique<juce::FileChooser>("Import MiniAcid Scene Preset", defaultDir, "*.json");
  constexpr int kFlags = juce::FileBrowserComponent::openMode
                       | juce::FileBrowserComponent::canSelectFiles;
  presetFileChooser_->launchAsync(kFlags, [this](const juce::FileChooser& chooser) {
    juce::File chosen = chooser.getResult();
    presetFileChooser_.reset();
    if (chosen == juce::File()) return;
    if (!processor_.importSceneFromFile(chosen)) {
      juce::NativeMessageBox::showMessageBoxAsync(
          juce::MessageBoxIconType::WarningIcon,
          "Import Failed",
          "Could not import the selected scene preset.");
    }
  });
}

bool MiniAcidAudioProcessorEditor::keyStateChanged(bool isKeyDown) {
  if (isTeardownActive() || !ui_) return false;

  const bool upDownNow = juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::upKey);
  const bool downDownNow = juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::downKey);
  auto mods = juce::ComponentPeer::getCurrentModifiersRealtime();
#if JUCE_DEBUG
  DBG("[MiniAcidKeys] keyStateChanged down="
      + juce::String(static_cast<int>(isKeyDown))
      + " realtime(ctrl=" + juce::String(static_cast<int>(mods.isCtrlDown()))
      + ",cmd=" + juce::String(static_cast<int>(mods.isCommandDown()))
      + ",shift=" + juce::String(static_cast<int>(mods.isShiftDown()))
      + ",alt=" + juce::String(static_cast<int>(mods.isAltDown()))
      + ") keys(up=" + juce::String(static_cast<int>(upDownNow))
      + ",down=" + juce::String(static_cast<int>(downDownNow))
      + ")");
#endif
  (void)isKeyDown;
  (void)upDownNow;
  (void)downDownNow;
  (void)mods;
  return false;
}

void MiniAcidAudioProcessorEditor::mouseMove(const juce::MouseEvent& event) {
  if (isTeardownActive() || !ui_) return;
  ui_->handleEvent(makeMouseEvent(MINIACID_MOUSE_MOVE, event));
}

void MiniAcidAudioProcessorEditor::mouseDown(const juce::MouseEvent& event) {
  if (isTeardownActive() || !ui_) return;
  if (!hasKeyboardFocus(true)) {
    grabKeyboardFocus();
  }
  auto e = makeMouseEvent(MINIACID_MOUSE_DOWN, event);
  lastButton_ = e.button;
  ui_->handleEvent(e);
}

void MiniAcidAudioProcessorEditor::mouseUp(const juce::MouseEvent& event) {
  if (isTeardownActive() || !ui_) return;
  auto e = makeMouseEvent(MINIACID_MOUSE_UP, event);
  if (e.button == MOUSE_BUTTON_NONE) {
    e.button = lastButton_;
  }
  lastButton_ = MOUSE_BUTTON_NONE;
  ui_->handleEvent(e);
}

void MiniAcidAudioProcessorEditor::mouseDrag(const juce::MouseEvent& event) {
  if (isTeardownActive() || !ui_) return;
  ui_->handleEvent(makeMouseEvent(MINIACID_MOUSE_DRAG, event));
}

void MiniAcidAudioProcessorEditor::mouseWheelMove(const juce::MouseEvent& event,
                                                  const juce::MouseWheelDetails& wheel) {
  if (isTeardownActive() || !ui_) return;

  auto e = makeMouseEvent(MINIACID_MOUSE_SCROLL, event);
  e.wheel_dx = static_cast<int>(wheel.deltaX * 120.0f);
  e.wheel_dy = static_cast<int>(wheel.deltaY * 120.0f);
  ui_->handleEvent(e);
}

void MiniAcidAudioProcessorEditor::timerCallback() {
  if (isTeardownActive() || !ui_) return;
  const auto mods = juce::ComponentPeer::getCurrentModifiersRealtime();
  uint16_t digits = 0;
  if (hasKeyboardFocus(true)) {
    for (int i = 0; i < 10; ++i) {
      if (juce::KeyPress::isKeyCurrentlyDown("1234567890"[i])) digits |= 1u << i;
    }
  }
  heldDigits_ &= digits;
  processor_.synth().setPerformanceKeys(digits, mods.isShiftDown(), mods.isAltDown());
  ui_->update();
  repaint();
}

bool MiniAcidAudioProcessorEditor::isTeardownActive() const {
  return isTearingDown_.load(std::memory_order_relaxed);
}

UIEvent MiniAcidAudioProcessorEditor::makeKeyEvent(const juce::KeyPress& key) const {
  UIEvent event;
  event.event_type = MINIACID_KEY_DOWN;

  auto mods = key.getModifiers().withFlags(juce::ComponentPeer::getCurrentModifiersRealtime().getRawFlags());
  event.alt = mods.isAltDown();
  event.ctrl = mods.isCtrlDown();
  event.shift = mods.isShiftDown();
  event.meta = mods.isCommandDown();

  if (key.isKeyCode(juce::KeyPress::upKey)) event.scancode = MINIACID_UP;
  if (key.isKeyCode(juce::KeyPress::downKey)) event.scancode = MINIACID_DOWN;
  if (key.isKeyCode(juce::KeyPress::leftKey)) event.scancode = MINIACID_LEFT;
  if (key.isKeyCode(juce::KeyPress::rightKey)) event.scancode = MINIACID_RIGHT;
  if (key.isKeyCode(juce::KeyPress::escapeKey)) event.scancode = MINIACID_ESCAPE;

  if (isEnterLikeKey(key)) {
    event.key = '\n';
  } else if (key.isKeyCode(juce::KeyPress::tabKey)) {
    event.key = '\t';
  } else if (key.isKeyCode(juce::KeyPress::backspaceKey)) {
    event.key = '\b';
  } else {
    juce::juce_wchar c = key.getTextCharacter();
    if (c < 32 || c >= 127) {
      int keyCode = key.getKeyCode();
      if (keyCode >= 32 && keyCode < 127) {
        c = static_cast<juce::juce_wchar>(keyCode);
      }
    }
    if (c >= 32 && c < 127) {
      event.key = static_cast<char>(c);
      if (event.ctrl || event.meta) {
        event.key = static_cast<char>(std::tolower(static_cast<unsigned char>(event.key)));
      }
    }
  }

  return event;
}

UIEvent MiniAcidAudioProcessorEditor::makeMouseEvent(EventType type, const juce::MouseEvent& event) {
  UIEvent out;
  out.event_type = type;

  auto mods = event.mods;
  out.alt = mods.isAltDown();
  out.ctrl = mods.isCtrlDown();
  out.shift = mods.isShiftDown();
  out.meta = mods.isCommandDown();

  out.x = juce::jlimit(0, kDisplayWidth - 1, static_cast<int>(event.position.x / static_cast<float>(kDisplayScale)));
  out.y = juce::jlimit(0, kDisplayHeight - 1, static_cast<int>(event.position.y / static_cast<float>(kDisplayScale)));

  auto delta = event.getPosition() - lastMousePos_;
  out.dx = delta.x / kDisplayScale;
  out.dy = delta.y / kDisplayScale;

  if (mods.isLeftButtonDown()) {
    out.button = MOUSE_BUTTON_LEFT;
  } else if (mods.isMiddleButtonDown()) {
    out.button = MOUSE_BUTTON_MIDDLE;
  } else if (mods.isRightButtonDown()) {
    out.button = MOUSE_BUTTON_RIGHT;
  }

  lastMousePos_ = event.getPosition();
  return out;
}
