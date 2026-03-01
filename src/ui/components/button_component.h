#pragma once

#include <functional>
#include "../ui_core.h"
#include "../ui_colors.h"
#include "../ui_utils.h"

class ButtonComponent : public FocusableComponent {
 public:
  ButtonComponent(const char* label, std::function<void()> on_press)
      : label_(label), on_press_(on_press) {}

  void draw(IGfx& gfx) override {
    gfx.fillRect(dx(), dy(), width(), height(), COLOR_PANEL);
    gfx.drawRect(dx(), dy(), width(), height(), isFocused() ? COLOR_ACCENT : COLOR_LABEL);
    gfx.setTextColor(COLOR_WHITE);
    int tw = textWidth(gfx, label_);
    int th = gfx.fontHeight();
    gfx.drawText(dx() + (width() - tw) / 2, dy() + (height() - th) / 2, label_);
  }

  bool handleEvent(UIEvent& ui_event) override {
    if (ui_event.event_type == MINIACID_MOUSE_DOWN &&
        ui_event.button == MOUSE_BUTTON_LEFT &&
        contains(ui_event.x, ui_event.y)) {
      on_press_();
      return true;
    }
    if (ui_event.event_type == MINIACID_KEY_DOWN && isFocused()) {
      char key = ui_event.key;
      if (key == '\n' || key == '\r') {
        on_press_();
        return true;
      }
    }
    return false;
  }

 private:
  const char* label_;
  std::function<void()> on_press_;
};
