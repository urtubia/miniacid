#include <cassert>
#include "cardputer_display.h"
#include "platform_sdl/scene_storage_sdl.h"
#include "src/ui/miniacid_display.h"

struct Listener : IUIStateListener {
  UIPageState last{};
  int calls = 0;
  void onPageStateChanged(const UIPageState& state) override {
    last = state;
    ++calls;
  }
};

int main() {
  CardputerDisplay gfx;
  gfx.begin();
  SceneStorageSdl storage;
  MiniAcid engine(SAMPLE_RATE, &storage);
  engine.init();
  Listener listener;
  MiniAcidDisplay display(gfx, engine);
  IUIStateProvider& provider = display;
  provider.setUIStateListener(&listener);
  assert(listener.calls == 1 && listener.last == provider.currentPageState());
  assert(listener.last.splashVisible && listener.last.page == UIPageId::SynthParams);
  assert(listener.last.voiceIndex == 0 && listener.last.subPage == UISubPageId::None);

  display.setSplashDurationMs(0);
  display.update();
  display.dismissSplash();
  display.update();
  assert(listener.calls == 2 && !listener.last.splashVisible);
  display.nextPage();
  assert(listener.last.page == UIPageId::SynthPattern);
  assert(listener.last.subPage == UISubPageId::Notes);
  UIEvent down{};
  down.event_type = MINIACID_KEY_DOWN;
  down.ctrl = true;
  down.scancode = MINIACID_DOWN;
  display.handleEvent(down);
  assert(listener.calls == 4 && listener.last.subPage == UISubPageId::Automation);
  display.nextPage();
  assert(listener.last.page == UIPageId::SynthParams && listener.last.voiceIndex == 1);
  display.previousPage();
  assert(listener.last.subPage == UISubPageId::Automation);

  provider.setUIStateListener(nullptr);
  display.previousPage();
  display.previousPage();
  assert(listener.calls == 6);
  assert(provider.currentPageState().page == UIPageId::Help);
  provider.setUIStateListener(&listener);
  assert(listener.calls == 7 && listener.last.voiceIndex == -1);
}
