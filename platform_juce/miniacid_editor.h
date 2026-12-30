#pragma once

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

#include "../src/ui/miniacid_display.h"
#include "../src/ui/ui_core.h"
#include "juce_display.h"

class MiniAcidAudioProcessor;

class MiniAcidAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer {
public:
  explicit MiniAcidAudioProcessorEditor(MiniAcidAudioProcessor&);
  ~MiniAcidAudioProcessorEditor() override;

  void paint(juce::Graphics&) override;
  void resized() override;

  bool keyPressed(const juce::KeyPress& key) override;
  bool keyStateChanged(bool isKeyDown) override;
  void mouseMove(const juce::MouseEvent& event) override;
  void mouseDown(const juce::MouseEvent& event) override;
  void mouseUp(const juce::MouseEvent& event) override;
  void mouseDrag(const juce::MouseEvent& event) override;
  void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
  uint16_t heldDigits_ = 0;
  void timerCallback() override;

  bool handlePresetFileShortcuts(const juce::KeyPress& key);
  void exportScenePresetToFile();
  void importScenePresetFromFile();
  UIEvent makeKeyEvent(const juce::KeyPress& key) const;
  UIEvent makeMouseEvent(EventType type, const juce::MouseEvent& event);

  bool isTeardownActive() const;

  MiniAcidAudioProcessor& processor_;
  JuceDisplay display_;
  std::unique_ptr<MiniAcidDisplay> ui_;
  std::unique_ptr<juce::FileChooser> presetFileChooser_;
  MouseButtonType lastButton_ = MOUSE_BUTTON_NONE;
  juce::Point<int> lastMousePos_;
  std::atomic<bool> isTearingDown_{false};

  static constexpr int kDisplayWidth = 240;
  static constexpr int kDisplayHeight = 135;
  static constexpr int kDisplayScale = 2;
};
