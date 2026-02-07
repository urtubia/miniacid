#pragma once

#include <array>
#include <cstdint>

#include "../dsp/miniacid_engine.h"

enum class MiniMidiEventType : uint8_t {
  NoteOn = 0,
  NoteOff,
  ControlChange
};

struct MiniMidiEvent {
  MiniMidiEventType type = MiniMidiEventType::NoteOn;
  uint8_t channel = 1;
  uint8_t note = 0;
  uint8_t velocity = 0;
  uint8_t ccNumber = 0;
  uint8_t ccValue = 0;
  int sampleOffsetInBlock = 0;
};

class MiniMidiSmoother {
public:
  void setSampleRate(float sampleRate);
  void setTimeMs(float timeMs);
  void setCurrentImmediate(float value);
  void setTarget(float value);
  float advanceBlock(int samplesInBlock);
  bool isInitialized() const;

private:
  float sampleRate_ = 44100.0f;
  float timeMs_ = 12.0f;
  float current_ = 0.0f;
  float target_ = 0.0f;
  bool initialized_ = false;
};

struct MiniMidiSynthHeldState {
  std::array<uint8_t, 128> held{};
  int heldCount = 0;
  int activeNote = -1;
  int lastNoteOn = -1;
};

struct MiniMidiState {
  MiniMidiSynthHeldState synthA;
  MiniMidiSynthHeldState synthB;
};

class MiniMidiRouter {
public:
  MiniMidiRouter();

  void setEngine(MiniAcid* engine);
  void setSampleRate(float sampleRate);
  void handleEvent(const MiniMidiEvent& event);
  void applySmoothedParameters(int samplesInBlock);

private:
  enum class TargetKind : uint8_t {
    SynthA = 0,
    SynthB,
    Drum
  };

  struct CcBinding {
    uint8_t channel = 0;
    uint8_t cc = 0;
    TargetKind kind = TargetKind::SynthA;
    TB303ParamId synthParam = TB303ParamId::Cutoff;
    MiniAcidParamId drumParam = MiniAcidParamId::DrumDistortion;
    MiniMidiSmoother smoother;
    bool active = false;
  };

  void handleNoteOn(const MiniMidiEvent& event);
  void handleNoteOff(const MiniMidiEvent& event);
  void handleControlChange(const MiniMidiEvent& event);

  void handleSynthNoteOn(int synthIndex, const MiniMidiEvent& event);
  void handleSynthNoteOff(int synthIndex, const MiniMidiEvent& event);
  void handleDrumNoteOn(const MiniMidiEvent& event);
  void handlePerformanceNoteOn(const MiniMidiEvent& event);

  bool routePatternTrigger(uint8_t note);
  bool routeTransportCommand(uint8_t note);
  void applyCcBinding(CcBinding& binding, uint8_t ccValue);
  void applySmoothedBinding(CcBinding& binding, int samplesInBlock);

  static bool isAccentVelocity(uint8_t velocity);
  static float normalizedCc(uint8_t value);
  static float valueFromNormalized(const Parameter& parameter, float normalized);

  MiniAcid* engine_ = nullptr;
  MiniMidiState state_;
  std::array<CcBinding, 13> ccBindings_{};
};
