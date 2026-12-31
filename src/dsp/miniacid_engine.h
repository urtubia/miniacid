#pragma once

#include <atomic>
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <type_traits>
#include <vector>

#include "scene_storage.h"
#include "scenes.h"
#include "mini_tb303.h"
#include "mini_drumvoices.h"
#include "tube_distortion.h"
#include "one_knob_compressor.h"
#include "transient_shaper.h"
#include "drum_reverb.h"

// ===================== Audio config =====================

static const int SAMPLE_RATE = 22050;        // Hz
// static const int SAMPLE_RATE = 41000;        // Hz
static const int AUDIO_BUFFER_SAMPLES = 256; // per buffer, mono
static const int SEQ_STEPS = 16;             // 16-step sequencer
static const int NUM_303_VOICES = 2;
static const int NUM_DRUM_VOICES = DrumPatternSet::kVoices;

// ===================== Parameters =====================

class TempoDelay {
public:
  explicit TempoDelay(float sampleRate);

  void reset();
  void setSampleRate(float sr);
  void setBpm(float bpm);
  void setBeats(float beats);
  void setMix(float mix);
  void setFeedback(float fb);
  void setEnabled(bool on);
  bool isEnabled() const;

  float process(float input);

private:
  // for 2 voices at 22050 Hz, this is the max that the cardputer can handle.
  static const int kMaxDelaySeconds = 1;

  std::vector<float> buffer;
  int writeIndex;
  int delaySamples;
  float sampleRate;
  int maxDelaySamples;
  float beats;    // delay length in beats
  float mix;      // wet mix 0..1
  float feedback; // feedback 0..1
  bool enabled;
};

enum class MiniAcidParamId : uint8_t {
  MainVolume = 0,
  DrumEngine = 1,
  DrumVolume = 2,
  DrumDistortion = 3,
  DrumCompression = 4,
  DrumTransientAttack = 5,
  DrumTransientSustain = 6,
  DrumReverbMix = 7,
  DrumReverbDecay = 8,
  Count
};
// Bits follow the mute strip from left to right (keys 1 through 0).
struct LivePerformance {
  uint16_t fills;
  uint16_t solos;

  bool audible(int slot, bool muted) const {
    return solos ? (solos & (1u << slot)) != 0 : !muted;
  }
};

class MiniAcid {
public:
  static constexpr int kMin303Note = 24; // C1
  static constexpr int kMax303Note = 71; // B4

  MiniAcid(float sampleRate, SceneStorage* sceneStorage);

  void init();
  void reset();
  void start();
  void stop();
  void setBpm(float bpm);
  void setSampleRate(float sampleRate);
  float bpm() const;
  float sampleRate() const;
  bool isPlaying() const;
  int currentStep() const;
  float currentStepProgress() const;
  int currentDrumPatternIndex() const;
  int current303PatternIndex(int voiceIndex = 0) const;
  int currentDrumBankIndex() const;
  int current303BankIndex(int voiceIndex = 0) const;
  void setPerformanceKeys(uint16_t digits, bool shift, bool alt) {
    LivePerformance live{};
    if (alt) live.solos = digits;
    else if (shift) live.fills = digits & 0x3fc;
    performance_.store(live, std::memory_order_relaxed);
  }
  LivePerformance performance() const {
    return performance_.load(std::memory_order_relaxed);
  }

  bool is303Muted(int voiceIndex = 0) const;
  bool isKickMuted() const;
  bool isSnareMuted() const;
  bool isHatMuted() const;
  bool isOpenHatMuted() const;
  bool isMidTomMuted() const;
  bool isHighTomMuted() const;
  bool isRimMuted() const;
  bool isClapMuted() const;
  bool is303DelayEnabled(int voiceIndex = 0) const;
  bool is303DistortionEnabled(int voiceIndex = 0) const;
  void set303DelayEnabled(int voiceIndex, bool enabled);
  void set303DistortionEnabled(int voiceIndex, bool enabled);
  const Parameter& parameter303(TB303ParamId id, int voiceIndex = 0) const;
  const Parameter& drumParameter(DrumAutomationParamId id) const;
  const AutomationLane* automationLane303(TB303ParamId id, int voiceIndex = 0) const;
  AutomationLane* editAutomationLane303(TB303ParamId id, int voiceIndex = 0);
  void clearAutomationLane303(TB303ParamId id, int voiceIndex = 0);
  void setAutomationLaneEnabled303(TB303ParamId id, bool enabled, int voiceIndex = 0);
  bool toggleAutomationLaneEnabled303(TB303ParamId id, int voiceIndex = 0);
  void copy303AutomationToPattern(SynthPattern& dst, int voiceIndex = 0) const;
  void paste303AutomationFromPattern(const SynthPattern& src, int voiceIndex = 0);
  const AutomationLane* automationLaneDrum(DrumAutomationParamId id) const;
  AutomationLane* editAutomationLaneDrum(DrumAutomationParamId id);
  void clearAutomationLaneDrum(DrumAutomationParamId id);
  void setAutomationLaneEnabledDrum(DrumAutomationParamId id, bool enabled);
  bool toggleAutomationLaneEnabledDrum(DrumAutomationParamId id);
  size_t copyLastAudio(int16_t *dst, size_t maxSamples) const;
  const int8_t* pattern303Steps(int voiceIndex = 0) const;
  const bool* pattern303AccentSteps(int voiceIndex = 0) const;
  const bool* pattern303SlideSteps(int voiceIndex = 0) const;
  const bool* patternKickSteps() const;
  const bool* patternSnareSteps() const;
  const bool* patternHatSteps() const;
  const bool* patternOpenHatSteps() const;
  const bool* patternMidTomSteps() const;
  const bool* patternHighTomSteps() const;
  const bool* patternRimSteps() const;
  const bool* patternClapSteps() const;
  const bool* patternDrumAccentSteps() const;
  const bool* patternKickAccentSteps() const;
  const bool* patternSnareAccentSteps() const;
  const bool* patternHatAccentSteps() const;
  const bool* patternOpenHatAccentSteps() const;
  const bool* patternMidTomAccentSteps() const;
  const bool* patternHighTomAccentSteps() const;
  const bool* patternRimAccentSteps() const;
  const bool* patternClapAccentSteps() const;
  bool songModeEnabled() const;
  void setSongMode(bool enabled);
  void toggleSongMode();
  bool loopModeEnabled() const;
  void setLoopMode(bool enabled);
  void setLoopRange(int startRow, int endRow);
  int loopStartRow() const;
  int loopEndRow() const;
  int songLength() const;
  int currentSongPosition() const;
  int songPlayheadPosition() const;
  void setSongPosition(int position);
  void setSongPattern(int position, SongTrack track, int patternIndex);
  void clearSongPattern(int position, SongTrack track);
  int songPatternAt(int position, SongTrack track) const;
  const Song& song() const;
  int display303PatternIndex(int voiceIndex) const;
  int displayDrumPatternIndex() const;
  std::vector<std::string> getAvailableDrumEngines() const;
  void setDrumEngine(const std::string& engineName);
  std::string currentDrumEngineName() const;
  std::string currentSceneName() const;
  std::vector<std::string> availableSceneNames() const;
  bool loadSceneByName(const std::string& name);
  bool saveSceneAs(const std::string& name);
  bool createNewSceneWithName(const std::string& name);
  std::string exportSceneJson();
  bool importSceneJson(const std::string& json);

  void toggleMute303(int voiceIndex = 0);
  void toggleMuteKick();
  void toggleMuteSnare();
  void toggleMuteHat();
  void toggleMuteOpenHat();
  void toggleMuteMidTom();
  void toggleMuteHighTom();
  void toggleMuteRim();
  void toggleMuteClap();
  void toggleDelay303(int voiceIndex = 0);
  void toggleDistortion303(int voiceIndex = 0);
  void setDrumPatternIndex(int patternIndex);
  void shiftDrumPatternIndex(int delta);
  void setDrumBankIndex(int bankIndex);
  void midiNoteOn303(int voiceIndex, int midiNote, bool accent, bool slideFlag);
  void midiNoteOff303(int voiceIndex);
  void triggerDrumVoice(int voiceIndex, bool accent);
  void adjust303Parameter(TB303ParamId id, int steps, int voiceIndex = 0);
  void set303Parameter(TB303ParamId id, float value, int voiceIndex = 0);
  void set303PatternIndex(int voiceIndex, int patternIndex);
  void shift303PatternIndex(int voiceIndex, int delta);
  void set303BankIndex(int voiceIndex, int bankIndex);
  void adjust303StepNote(int voiceIndex, int stepIndex, int semitoneDelta);
  void adjust303StepOctave(int voiceIndex, int stepIndex, int octaveDelta);
  void clear303StepNote(int voiceIndex, int stepIndex);
  void toggle303AccentStep(int voiceIndex, int stepIndex);
  void toggle303SlideStep(int voiceIndex, int stepIndex);
  void toggleDrumStep(int voiceIndex, int stepIndex);
  void toggleDrumAccentStep(int stepIndex);
  void setDrumAccentStep(int stepIndex, bool accent);

  void randomize303Pattern(int voiceIndex = 0);
  void randomizeDrumPattern();

  Parameter& miniParameter(MiniAcidParamId id);
  void setParameter(MiniAcidParamId id, float value);
  void adjustParameter(MiniAcidParamId id, int steps);

  void generateAudioBuffer(int16_t *buffer, size_t numSamples);

private:
  enum class DrumEngineType : uint8_t {
    TR808,
    TR909,
    TR606
  };

  void updateSamplesPerStep();
  std::atomic<LivePerformance> performance_{LivePerformance{}};
  void advanceStep(const LivePerformance& live, const bool* audible);
  float noteToFreq(int note);
  int clamp303Voice(int voiceIndex) const;
  int clamp303Step(int stepIndex) const;
  int clamp303Note(int note) const;
  void applySynthAutomation(int voiceIndex, float t);
  const SynthPattern& synthPattern(int synthIndex) const;
  SynthPattern& editSynthPattern(int synthIndex);
  const DrumPattern& drumPattern(int drumVoiceIndex) const;
  DrumPattern& editDrumPattern(int drumVoiceIndex);
  const DrumPatternSet& activeDrumPatternSet() const;
  DrumPatternSet& editActiveDrumPatternSet();
  int clampDrumVoice(int voiceIndex) const;
  void refreshSynthCaches(int synthIndex) const;
  void refreshDrumCache(int drumVoiceIndex) const;
  const SynthPattern& activeSynthPattern(int synthIndex) const;
  const DrumPattern& activeDrumPattern(int drumVoiceIndex) const;
  int songPatternIndexForTrack(SongTrack track) const;
  void applySongPositionSelection();
  void advanceSongPlayhead();
  int clampSongPosition(int position) const;
  void upgradeAutomationOptionLanes();
  void applyDrumAutomation(float t);
  void updateDrumDistortion(float value);
  void updateDrumCompression(float value);
  void updateDrumTransientAttack(float value);
  void updateDrumTransientSustain(float value);
  void updateDrumReverbMix(float value);
  void updateDrumReverbDecay(float value);
  void destroyDrumEngine();
  void createDrumEngine(DrumEngineType type);

  TB303Voice voice303;
  TB303Voice voice3032;
  static constexpr size_t kDrumStorageSize =
      sizeof(TR808DrumSynthVoice) > sizeof(TR909DrumSynthVoice)
          ? (sizeof(TR808DrumSynthVoice) > sizeof(TR606DrumSynthVoice)
                 ? sizeof(TR808DrumSynthVoice)
                 : sizeof(TR606DrumSynthVoice))
          : (sizeof(TR909DrumSynthVoice) > sizeof(TR606DrumSynthVoice)
                 ? sizeof(TR909DrumSynthVoice)
                 : sizeof(TR606DrumSynthVoice));
  static constexpr size_t kDrumStorageAlign =
      alignof(TR808DrumSynthVoice) > alignof(TR909DrumSynthVoice)
          ? (alignof(TR808DrumSynthVoice) > alignof(TR606DrumSynthVoice)
                 ? alignof(TR808DrumSynthVoice)
                 : alignof(TR606DrumSynthVoice))
          : (alignof(TR909DrumSynthVoice) > alignof(TR606DrumSynthVoice)
                 ? alignof(TR909DrumSynthVoice)
                 : alignof(TR606DrumSynthVoice));
  using DrumStorage = std::aligned_storage_t<kDrumStorageSize, kDrumStorageAlign>;

  DrumStorage drum_storage_;
  DrumSynthVoice* drums = nullptr;
  DrumEngineType drum_engine_type_ = DrumEngineType::TR808;
  float sampleRateValue;
  std::string drumEngineName_;

#ifdef __EMSCRIPTEN__
  friend class WasmUIState;
  unsigned sceneRevision_ = 0;
#endif
  SceneManager sceneManager_;
  SceneStorage* sceneStorage_;
  mutable int8_t synthNotesCache_[NUM_303_VOICES][SEQ_STEPS];
  mutable bool synthAccentCache_[NUM_303_VOICES][SEQ_STEPS];
  mutable bool synthSlideCache_[NUM_303_VOICES][SEQ_STEPS];
  mutable bool drumHitCache_[NUM_DRUM_VOICES][SEQ_STEPS];

  volatile bool playing;
  volatile bool mute303;
  volatile bool mute303_2;
  volatile bool muteKick;
  volatile bool muteSnare;
  volatile bool muteHat;
  volatile bool muteOpenHat;
  volatile bool muteMidTom;
  volatile bool muteHighTom;
  volatile bool muteRim;
  volatile bool muteClap;
  volatile bool delay303Enabled;
  volatile bool delay3032Enabled;
  volatile bool distortion303Enabled;
  volatile bool distortion3032Enabled;
  volatile float bpmValue;
  volatile int currentStepIndex;
  unsigned long samplesIntoStep;
  float samplesPerStep;
  bool songMode_;
  int drumCycleIndex_;
  int songPlayheadPosition_;
  int patternModeDrumPatternIndex_;
  int patternModeDrumBankIndex_;
  int patternModeSynthPatternIndex_[NUM_303_VOICES];
  int patternModeSynthBankIndex_[NUM_303_VOICES];

  TempoDelay delay303;
  TempoDelay delay3032;
  TubeDistortion distortion303;
  TubeDistortion distortion3032;
  TubeDistortion drumDistortion;
  OneKnobCompressor drumCompressor;
  TransientShaper drumTransientShaper;
  DrumReverb drumReverb;
  int16_t lastBuffer[AUDIO_BUFFER_SAMPLES];
  size_t lastBufferCount;
  uint8_t automationSampleCountdown_;

  void loadSceneFromStorage();
  bool saveSceneToStorage();
  void applySceneStateFromManager();
  void syncSceneStateToManager();

  Parameter params[static_cast<int>(MiniAcidParamId::Count)];
};

class PatternGenerator {
public:
  static void generateRandom303Pattern(SynthPattern& pattern);
  static void generateRandomDrumPattern(DrumPatternSet& patternSet);
};

inline Parameter& MiniAcid::miniParameter(MiniAcidParamId id) {
  return params[static_cast<int>(id)];
}
