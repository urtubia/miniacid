#include <cmath>
#include <functional>
#include <stdio.h>
#include <string>

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include "wasm_ui_state.h"
#endif

#include "sdl_display.h"
#include "../cardputer_display.h"
#include "../src/ui/miniacid_display.h"
#include "../src/dsp/miniacid_engine.h"
#include "scene_storage_sdl.h"
#ifndef __EMSCRIPTEN__
#include "../src/audio/desktop_audio_recorder.h"
#else
#include "../src/audio/wasm_audio_recorder.h"
#endif

struct AudioContext {
  explicit AudioContext(float sampleRate) : storage(), synth(sampleRate, &storage), device(0) {}
  SceneStorageSdl storage;
  MiniAcid synth;
  SDL_AudioDeviceID device;
#ifndef __EMSCRIPTEN__
  DesktopAudioRecorder recorder;
#else
  WasmAudioRecorder recorder;
#endif
};

struct AppState {
#ifdef __EMSCRIPTEN__
  WasmUIState uiState;
#endif
  AppState() : audio(SAMPLE_RATE) {}
  AudioContext audio;
  IGfx* gfx = nullptr;
  SDLDisplay* sdl = nullptr;
  CardputerDisplay* card = nullptr;
  MiniAcidDisplay* ui = nullptr;
  bool running = true;
  bool cleaned_up = false;
  unsigned long lastUIUpdate = 0;
};

static void audioCallback(void *userdata, Uint8 *stream, int len) {
  AudioContext *ctx = static_cast<AudioContext *>(userdata);
  int16_t *out = reinterpret_cast<int16_t *>(stream);
  size_t frames = static_cast<size_t>(len) / sizeof(int16_t);

  // Fill the output buffer using the synth
  ctx->synth.generateAudioBuffer(out, frames);
  ctx->recorder.writeSamples(out, frames);
}

static void handleEvents(AppState& s) {
  SDL_Event e;
  auto scaleMouse = [&](int value) {
    if (!s.sdl) return value;
    int scale = s.sdl->windowScale();
    if (scale <= 0) return value;
    return value / scale;
  };
  auto dispatch = [&](UIEvent event, bool repeat = false) {
    if (!s.ui) return;
#ifdef __EMSCRIPTEN__
    WasmUIState::handleEvent(*s.ui, event, repeat);
#else
    s.ui->handleEvent(event);
#endif
  };
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT) {
      s.running = false;
    } else if (e.type == SDL_MOUSEMOTION) {
      UIEvent miniacidEvent{};
      miniacidEvent.event_type = e.motion.state != 0 ? MINIACID_MOUSE_DRAG : MINIACID_MOUSE_MOVE;
      miniacidEvent.alt = (SDL_GetModState() & KMOD_ALT) != 0;
      miniacidEvent.ctrl = (SDL_GetModState() & KMOD_CTRL) != 0;
      miniacidEvent.shift = (SDL_GetModState() & KMOD_SHIFT) != 0;
      miniacidEvent.meta = (SDL_GetModState() & KMOD_GUI) != 0;
      miniacidEvent.x = scaleMouse(e.motion.x);
      miniacidEvent.y = scaleMouse(e.motion.y);
      miniacidEvent.dx = scaleMouse(e.motion.xrel);
      miniacidEvent.dy = scaleMouse(e.motion.yrel);
      if ((e.motion.state & SDL_BUTTON_LMASK) != 0) {
        miniacidEvent.button = MOUSE_BUTTON_LEFT;
      } else if ((e.motion.state & SDL_BUTTON_RMASK) != 0) {
        miniacidEvent.button = MOUSE_BUTTON_RIGHT;
      } else if ((e.motion.state & SDL_BUTTON_MMASK) != 0) {
        miniacidEvent.button = MOUSE_BUTTON_MIDDLE;
      }
      dispatch(miniacidEvent);
    } else if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) {
      UIEvent miniacidEvent{};
      miniacidEvent.event_type = e.type == SDL_MOUSEBUTTONDOWN ? MINIACID_MOUSE_DOWN : MINIACID_MOUSE_UP;
      miniacidEvent.alt = (SDL_GetModState() & KMOD_ALT) != 0;
      miniacidEvent.ctrl = (SDL_GetModState() & KMOD_CTRL) != 0;
      miniacidEvent.shift = (SDL_GetModState() & KMOD_SHIFT) != 0;
      miniacidEvent.meta = (SDL_GetModState() & KMOD_GUI) != 0;
      miniacidEvent.x = scaleMouse(e.button.x);
      miniacidEvent.y = scaleMouse(e.button.y);
      switch (e.button.button) {
        case SDL_BUTTON_LEFT:
          miniacidEvent.button = MOUSE_BUTTON_LEFT;
          break;
        case SDL_BUTTON_MIDDLE:
          miniacidEvent.button = MOUSE_BUTTON_MIDDLE;
          break;
        case SDL_BUTTON_RIGHT:
          miniacidEvent.button = MOUSE_BUTTON_RIGHT;
          break;
        default:
          miniacidEvent.button = MOUSE_BUTTON_NONE;
          break;
      }
      dispatch(miniacidEvent);
    } else if (e.type == SDL_MOUSEWHEEL) {
      UIEvent miniacidEvent{};
      miniacidEvent.event_type = MINIACID_MOUSE_SCROLL;
      miniacidEvent.alt = (SDL_GetModState() & KMOD_ALT) != 0;
      miniacidEvent.ctrl = (SDL_GetModState() & KMOD_CTRL) != 0;
      miniacidEvent.shift = (SDL_GetModState() & KMOD_SHIFT) != 0;
      miniacidEvent.meta = (SDL_GetModState() & KMOD_GUI) != 0;
      SDL_GetMouseState(&miniacidEvent.x, &miniacidEvent.y);
      miniacidEvent.x = scaleMouse(miniacidEvent.x);
      miniacidEvent.y = scaleMouse(miniacidEvent.y);
      miniacidEvent.wheel_dx = e.wheel.x;
      miniacidEvent.wheel_dy = e.wheel.y;
      if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
        miniacidEvent.wheel_dx = -miniacidEvent.wheel_dx;
        miniacidEvent.wheel_dy = -miniacidEvent.wheel_dy;
      }
      dispatch(miniacidEvent);
    } else if (e.type == SDL_KEYDOWN) {
      if (s.ui) s.ui->dismissSplash();
      SDL_Scancode sc = e.key.keysym.scancode;
      UIEvent miniacidEvent{};
      miniacidEvent.event_type = MINIACID_KEY_DOWN;
      miniacidEvent.alt = (e.key.keysym.mod & KMOD_ALT) != 0;
      miniacidEvent.ctrl = (e.key.keysym.mod & KMOD_CTRL) != 0;
      miniacidEvent.shift = (e.key.keysym.mod & KMOD_SHIFT) != 0;
      miniacidEvent.meta = (e.key.keysym.mod & KMOD_GUI) != 0;
      if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_0 &&
          (miniacidEvent.shift || miniacidEvent.alt || e.key.repeat)) continue;
      switch(sc) {
        case SDL_SCANCODE_DOWN:
          miniacidEvent.scancode = MINIACID_DOWN;
          break;
        case SDL_SCANCODE_UP:
          miniacidEvent.scancode = MINIACID_UP;
          break;
        case SDL_SCANCODE_LEFT:
          miniacidEvent.scancode = MINIACID_LEFT;
          break;
        case SDL_SCANCODE_RIGHT:
          miniacidEvent.scancode = MINIACID_RIGHT;
          break;
        case SDL_SCANCODE_ESCAPE:
          miniacidEvent.scancode = MINIACID_ESCAPE;
          break;
        default:
          break;
      }
      SDL_Keycode keycode = e.key.keysym.sym;
      if (keycode == SDLK_RETURN || keycode == SDLK_KP_ENTER) {
        miniacidEvent.key = '\n';
      } else if (keycode == SDLK_TAB) {
        miniacidEvent.key = '\t';
      } else if (keycode == SDLK_BACKSPACE) {
        miniacidEvent.key = '\b';
      } else if (keycode >= 32 && keycode < 127) {
        miniacidEvent.key = static_cast<char>(keycode);
      }

      dispatch(miniacidEvent, e.key.repeat);
    }
  }

  const auto* keys = SDL_GetKeyboardState(nullptr);
  uint16_t digits = 0;
  for (int i = 0; i < 10; ++i) {
    if (keys[SDL_SCANCODE_1 + i]) digits |= 1u << i;
  }
  const auto mods = SDL_GetModState();
  s.audio.synth.setPerformanceKeys(digits, mods & KMOD_SHIFT, mods & KMOD_ALT);
}

static void updateUI(AppState& s) {
  unsigned long now = SDL_GetTicks();
  if (now - s.lastUIUpdate > 80) {
    s.lastUIUpdate = now;
    if (s.ui) s.ui->update();
#ifdef __EMSCRIPTEN__
    if (s.ui) WasmUIState::publishControls(*s.ui);
#endif
  }
}

static void cleanup(AppState& s) {
  if (s.cleaned_up) return;
  if (s.audio.recorder.isRecording()) {
    SDL_LockAudioDevice(s.audio.device);
    s.audio.recorder.stop();
    SDL_UnlockAudioDevice(s.audio.device);
    printf("WAV Recording stopped: %s\n", s.audio.recorder.filename().c_str());
  }
  if (s.audio.device) SDL_CloseAudioDevice(s.audio.device);
  delete s.ui;
  s.ui = nullptr;
  delete s.sdl;
  s.sdl = nullptr;
  delete s.card;
  s.card = nullptr;
  s.gfx = nullptr;
  SDL_Quit();
  s.cleaned_up = true;
}

static void mainLoopTick(void* userdata) {
  AppState* s = static_cast<AppState*>(userdata);
  handleEvents(*s);
  updateUI(*s);
  if (s->sdl && !s->sdl->isReady()) s->running = false;
  if (!s->running) {
#ifdef __EMSCRIPTEN__
    emscripten_cancel_main_loop();
#endif
    cleanup(*s);
  }
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;

  if (SDL_Init(SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }

  AppState state;

  int winw = 240;
  int winh = 135;

  if (argc > 1 && std::string(argv[1]) == "card") {
    state.card = new CardputerDisplay();
    state.gfx = state.card;
  } else {
    state.sdl = new SDLDisplay(winw, winh, "MiniAcid");
    state.gfx = state.sdl;
  }

  if (!state.gfx) {
    fprintf(stderr, "Failed to create gfx backend\n");
    SDL_Quit();
    return 1;
  }

  state.gfx->begin();
  if (state.sdl && !state.sdl->isReady()) {
    cleanup(state);
    return 1;
  }
  state.audio.synth.init();

  SDL_AudioSpec desired{};
  desired.freq = SAMPLE_RATE;
  desired.format = AUDIO_S16SYS;
  desired.channels = 1;
  desired.samples = AUDIO_BUFFER_SAMPLES;
  desired.callback = audioCallback;
  desired.userdata = &state.audio;

  SDL_AudioSpec obtained{};
  state.audio.device = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
  if (state.audio.device == 0) {
    fprintf(stderr, "Failed to open audio: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }

  SDL_PauseAudioDevice(state.audio.device, 0); // start playback

  state.ui = new MiniAcidDisplay(*state.gfx, state.audio.synth);
  state.ui->setAudioGuard([&](const std::function<void()>& fn) {
    SDL_LockAudioDevice(state.audio.device);
    fn();
    SDL_UnlockAudioDevice(state.audio.device);
  });
  state.ui->setAudioRecorder(&state.audio.recorder);

#ifdef __EMSCRIPTEN__
  state.ui->setUIStateListener(&state.uiState);
  emscripten_set_main_loop_arg(mainLoopTick, &state, 0, 1);
#else
  while (state.running) {
    mainLoopTick(&state);
    if (!state.running) break;
    SDL_Delay(10);
  }
  cleanup(state);
#endif

  return 0;
}
