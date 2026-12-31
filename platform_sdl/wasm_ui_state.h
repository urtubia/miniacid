#pragma once

#include "../src/ui/ui_page_state.h"

class WasmUIState final : public IUIStateListener {
 public:
  static void handleEvent(class MiniAcidDisplay& display, struct UIEvent event, bool repeat);
  static void undoPattern();
  static void publishControls(class MiniAcidDisplay& display);
  static void setTempo(int bpm);
  static void editName(const char* name);
  void onPageStateChanged(const UIPageState& state) override;

 private:
  struct PatternTarget;
  static PatternTarget patternTarget(MiniAcidDisplay& ui);
};
