#include "miniacid_editor.h"

#include <cctype>

#include "miniacid_processor.h"

MiniAcidAudioProcessorEditor::MiniAcidAudioProcessorEditor(MiniAcidAudioProcessor& processor)
    : AudioProcessorEditor(&processor), processor_(processor), display_(kDisplayWidth, kDisplayHeight) {
  setOpaque(true);
  setSize(kDisplayWidth * kDisplayScale, kDisplayHeight * kDisplayScale);
  setWantsKeyboardFocus(true);

  display_.begin();
  ui_ = std::make_unique<MiniAcidDisplay>(display_, processor_.synth());
  ui_->setAudioGuard([this](const std::function<void()>& fn) { processor_.runWithAudioGuard(fn); });
  ui_->setAudioRecorder(&processor_.recorder());
  ui_->update();

  startTimerHz(30);
}

MiniAcidAudioProcessorEditor::~MiniAcidAudioProcessorEditor() {
  stopTimer();
}

void MiniAcidAudioProcessorEditor::paint(juce::Graphics& g) {
  display_.paintTo(g, getLocalBounds());
}

void MiniAcidAudioProcessorEditor::resized() {}

bool MiniAcidAudioProcessorEditor::keyPressed(const juce::KeyPress& key) {
  if (!ui_) return false;

  UIEvent event = makeKeyEvent(key);
  if (event.event_type == MINIACID_NO_TYPE) return false;
  return ui_->handleEvent(event);
}

void MiniAcidAudioProcessorEditor::mouseMove(const juce::MouseEvent& event) {
  if (!ui_) return;
  ui_->handleEvent(makeMouseEvent(MINIACID_MOUSE_MOVE, event));
}

void MiniAcidAudioProcessorEditor::mouseDown(const juce::MouseEvent& event) {
  if (!ui_) return;
  auto e = makeMouseEvent(MINIACID_MOUSE_DOWN, event);
  lastButton_ = e.button;
  ui_->handleEvent(e);
}

void MiniAcidAudioProcessorEditor::mouseUp(const juce::MouseEvent& event) {
  if (!ui_) return;
  auto e = makeMouseEvent(MINIACID_MOUSE_UP, event);
  if (e.button == MOUSE_BUTTON_NONE) {
    e.button = lastButton_;
  }
  lastButton_ = MOUSE_BUTTON_NONE;
  ui_->handleEvent(e);
}

void MiniAcidAudioProcessorEditor::mouseDrag(const juce::MouseEvent& event) {
  if (!ui_) return;
  ui_->handleEvent(makeMouseEvent(MINIACID_MOUSE_DRAG, event));
}

void MiniAcidAudioProcessorEditor::mouseWheelMove(const juce::MouseEvent& event,
                                                  const juce::MouseWheelDetails& wheel) {
  if (!ui_) return;

  auto e = makeMouseEvent(MINIACID_MOUSE_SCROLL, event);
  e.wheel_dx = static_cast<int>(wheel.deltaX * 120.0f);
  e.wheel_dy = static_cast<int>(wheel.deltaY * 120.0f);
  ui_->handleEvent(e);
}

void MiniAcidAudioProcessorEditor::timerCallback() {
  if (!ui_) return;
  ui_->update();
  repaint();
}

UIEvent MiniAcidAudioProcessorEditor::makeKeyEvent(const juce::KeyPress& key) const {
  UIEvent event;
  event.event_type = MINIACID_KEY_DOWN;

  auto mods = key.getModifiers();
  event.alt = mods.isAltDown();
  event.ctrl = mods.isCtrlDown();
  event.shift = mods.isShiftDown();
  event.meta = mods.isCommandDown();

  if (key == juce::KeyPress::upKey) event.scancode = MINIACID_UP;
  if (key == juce::KeyPress::downKey) event.scancode = MINIACID_DOWN;
  if (key == juce::KeyPress::leftKey) event.scancode = MINIACID_LEFT;
  if (key == juce::KeyPress::rightKey) event.scancode = MINIACID_RIGHT;
  if (key == juce::KeyPress::escapeKey) event.scancode = MINIACID_ESCAPE;

  if (key == juce::KeyPress::returnKey || key == juce::KeyPress::numberPadEnter) {
    event.key = '\n';
  } else if (key == juce::KeyPress::tabKey) {
    event.key = '\t';
  } else if (key == juce::KeyPress::backspaceKey) {
    event.key = '\b';
  } else {
    juce_wchar c = key.getTextCharacter();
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
