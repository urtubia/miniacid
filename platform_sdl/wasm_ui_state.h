#pragma once

#include "../src/ui/ui_page_state.h"

class WasmUIState final : public IUIStateListener {
 public:
  void onPageStateChanged(const UIPageState& state) override;
};
