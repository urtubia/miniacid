#include <cassert>
#include "platform_sdl/scene_storage_sdl.h"
#include "src/dsp/miniacid_engine.h"

int main() {
  SceneStorageSdl storage;
  MiniAcid engine(SAMPLE_RATE, &storage);
  engine.init();
  constexpr uint16_t kick = 1u << 2;
  constexpr uint16_t clap = 1u << 9;

  engine.setPerformanceKeys(0x3ff, true, false);
  assert(engine.performance().fills == 0x3fc);
  engine.setPerformanceKeys(1 | clap, true, true);
  const auto solo = engine.performance();
  assert(!solo.fills && solo.solos == (1 | clap));
  assert(solo.audible(0, true) && solo.audible(9, true));
  assert(!solo.audible(2, false));

  // Isolate the kick and leave step one empty.
  engine.toggleMute303(0);
  engine.toggleMute303(1);
  engine.toggleMuteSnare();
  engine.toggleMuteHat();
  engine.toggleMuteOpenHat();
  engine.toggleMuteMidTom();
  engine.toggleMuteHighTom();
  engine.toggleMuteRim();
  engine.toggleMuteClap();
  if (engine.patternKickSteps()[0]) engine.toggleDrumStep(0, 0);
  auto firstStepSounds = [&]() {
    int16_t samples[AUDIO_BUFFER_SAMPLES]{};
    engine.start();
    engine.generateAudioBuffer(samples, AUDIO_BUFFER_SAMPLES);
    engine.stop();
    for (auto sample : samples) {
      if (sample != 0) return true;
    }
    return false;
  };

  engine.setPerformanceKeys(kick, false, false);
  assert(!firstStepSounds());
  engine.toggleMuteKick();
  engine.setPerformanceKeys(kick, true, false);
  assert(!firstStepSounds());
  engine.toggleMuteKick();
  assert(firstStepSounds());
  assert(!engine.patternKickSteps()[0]);
  engine.setPerformanceKeys(0, true, false);
  assert(!engine.performance().fills);

  engine.toggleDrumStep(0, 0);
  engine.toggleMuteKick();
  engine.setPerformanceKeys(kick, false, true);
  assert(firstStepSounds());
  assert(engine.isKickMuted());
  engine.setPerformanceKeys(kick, false, false);
  assert(!engine.performance().audible(2, engine.isKickMuted()));
  assert(engine.patternKickSteps()[0]);
}
