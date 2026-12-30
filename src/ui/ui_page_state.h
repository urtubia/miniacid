#pragma once

#include <cstdint>

enum class UIPageId : uint8_t {
  SynthParams, SynthPattern, DrumSequencer, Song, Project, Waveform, Help
};

enum class UISubPageId : uint8_t {
  None, Notes, Automation, DrumPattern, DrumSettings, DrumAutomation
};

struct UIPageState {
  UIPageId page;
  UISubPageId subPage;
  int voiceIndex;  // 0 = A, 1 = B, -1 = no synth voice
  bool helpVisible;
  bool splashVisible;

  bool operator==(const UIPageState& other) const {
    return page == other.page && subPage == other.subPage &&
           voiceIndex == other.voiceIndex && helpVisible == other.helpVisible &&
           splashVisible == other.splashVisible;
  }
};

class IUIStateListener {
 public:
  virtual ~IUIStateListener() = default;
  virtual void onPageStateChanged(const UIPageState& state) = 0;
};

class IUIStateProvider {
 public:
  virtual ~IUIStateProvider() = default;
  virtual UIPageState currentPageState() const = 0;
  // One non-owning listener per display. Sends the initial snapshot immediately.
  // Detach with nullptr before destroying the listener. Use on the UI thread.
  virtual void setUIStateListener(IUIStateListener* listener) = 0;
};
