#include "mini_midi.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {
constexpr uint8_t kChannelSynthA = 1;
constexpr uint8_t kChannelSynthB = 2;
constexpr uint8_t kChannelDrums = 10;
constexpr uint8_t kChannelPerformance = 16;

constexpr uint8_t kAccentThreshold = 100;

constexpr uint8_t kPatternSynthAStart = 24;
constexpr uint8_t kPatternSynthAEnd = 55;
constexpr uint8_t kPatternSynthBStart = 56;
constexpr uint8_t kPatternSynthBEnd = 87;
constexpr uint8_t kPatternDrumsStart = 88;
constexpr uint8_t kPatternDrumsEnd = 119;

constexpr float kDefaultSmoothingMs = 12.0f;
constexpr float kMinSmoothingMs = 5.0f;
constexpr float kMaxSmoothingMs = 30.0f;

int clampMidiNote(int note) {
  if (note < 0) return 0;
  if (note > 127) return 127;
  return note;
}

void clearHeldState(MiniMidiSynthHeldState& heldState) {
  heldState.held.fill(0);
  heldState.heldCount = 0;
  heldState.activeNote = -1;
  heldState.lastNoteOn = -1;
}

int findLatestHeld(const MiniMidiSynthHeldState& heldState) {
  if (heldState.lastNoteOn >= 0 && heldState.lastNoteOn <= 127 &&
      heldState.held[static_cast<size_t>(heldState.lastNoteOn)] != 0) {
    return heldState.lastNoteOn;
  }
  for (int note = 127; note >= 0; --note) {
    if (heldState.held[static_cast<size_t>(note)] != 0) return note;
  }
  return -1;
}
} // namespace

void MiniMidiSmoother::setSampleRate(float sampleRate) {
  sampleRate_ = sampleRate > 1.0f ? sampleRate : 44100.0f;
}

void MiniMidiSmoother::setTimeMs(float timeMs) {
  timeMs_ = std::clamp(timeMs, kMinSmoothingMs, kMaxSmoothingMs);
}

void MiniMidiSmoother::setCurrentImmediate(float value) {
  current_ = value;
  target_ = value;
  initialized_ = true;
}

void MiniMidiSmoother::setTarget(float value) {
  if (!initialized_) {
    setCurrentImmediate(value);
    return;
  }
  target_ = value;
}

float MiniMidiSmoother::advanceBlock(int samplesInBlock) {
  if (!initialized_) return current_;
  if (samplesInBlock <= 0) return current_;
  if (std::fabs(current_ - target_) < 1.0e-6f) {
    current_ = target_;
    return current_;
  }

  const float timeSeconds = std::max(0.001f, timeMs_ * 0.001f);
  const float sampleCount = static_cast<float>(samplesInBlock);
  const float alpha = std::exp(-sampleCount / (timeSeconds * sampleRate_));
  current_ = target_ + (current_ - target_) * alpha;
  return current_;
}

bool MiniMidiSmoother::isInitialized() const {
  return initialized_;
}

MiniMidiRouter::MiniMidiRouter() {
  ccBindings_[0] = {1, 20, TargetKind::SynthA, TB303ParamId::Cutoff, MiniAcidParamId::DrumDistortion, {}, false};
  ccBindings_[1] = {1, 21, TargetKind::SynthA, TB303ParamId::Resonance, MiniAcidParamId::DrumDistortion, {}, false};
  ccBindings_[2] = {1, 22, TargetKind::SynthA, TB303ParamId::EnvAmount, MiniAcidParamId::DrumDistortion, {}, false};
  ccBindings_[3] = {1, 23, TargetKind::SynthA, TB303ParamId::EnvDecay, MiniAcidParamId::DrumDistortion, {}, false};

  ccBindings_[4] = {2, 28, TargetKind::SynthB, TB303ParamId::Cutoff, MiniAcidParamId::DrumDistortion, {}, false};
  ccBindings_[5] = {2, 29, TargetKind::SynthB, TB303ParamId::Resonance, MiniAcidParamId::DrumDistortion, {}, false};
  ccBindings_[6] = {2, 30, TargetKind::SynthB, TB303ParamId::EnvAmount, MiniAcidParamId::DrumDistortion, {}, false};
  ccBindings_[7] = {2, 31, TargetKind::SynthB, TB303ParamId::EnvDecay, MiniAcidParamId::DrumDistortion, {}, false};

  ccBindings_[8] = {10, 36, TargetKind::Drum, TB303ParamId::Cutoff, MiniAcidParamId::DrumDistortion, {}, false};
  ccBindings_[9] = {10, 37, TargetKind::Drum, TB303ParamId::Cutoff, MiniAcidParamId::DrumCompression, {}, false};
  ccBindings_[10] = {10, 38, TargetKind::Drum, TB303ParamId::Cutoff, MiniAcidParamId::DrumTransientSustain, {}, false};
  ccBindings_[11] = {10, 39, TargetKind::Drum, TB303ParamId::Cutoff, MiniAcidParamId::DrumReverbMix, {}, false};
  ccBindings_[12] = {10, 40, TargetKind::Drum, TB303ParamId::Cutoff, MiniAcidParamId::DrumReverbDecay, {}, false};

  for (auto& binding : ccBindings_) {
    binding.smoother.setTimeMs(kDefaultSmoothingMs);
  }
}

void MiniMidiRouter::setEngine(MiniAcid* engine) {
  engine_ = engine;
  clearHeldState(state_.synthA);
  clearHeldState(state_.synthB);
  for (auto& binding : ccBindings_) {
    binding.active = false;
  }
}

void MiniMidiRouter::setSampleRate(float sampleRate) {
  for (auto& binding : ccBindings_) {
    binding.smoother.setSampleRate(sampleRate);
  }
}

void MiniMidiRouter::handleEvent(const MiniMidiEvent& event) {
  if (!engine_) return;
  if (event.channel < 1 || event.channel > 16) return;

  switch (event.type) {
    case MiniMidiEventType::NoteOn:
      if (event.velocity == 0) {
        handleNoteOff(event);
      } else {
        handleNoteOn(event);
      }
      break;
    case MiniMidiEventType::NoteOff:
      handleNoteOff(event);
      break;
    case MiniMidiEventType::ControlChange:
      handleControlChange(event);
      break;
  }
}

void MiniMidiRouter::applySmoothedParameters(int samplesInBlock) {
  if (!engine_) return;
  for (auto& binding : ccBindings_) {
    if (!binding.active) continue;
    applySmoothedBinding(binding, samplesInBlock);
  }
}

void MiniMidiRouter::handleNoteOn(const MiniMidiEvent& event) {
  if (event.channel == kChannelSynthA) {
    handleSynthNoteOn(0, event);
    return;
  }
  if (event.channel == kChannelSynthB) {
    handleSynthNoteOn(1, event);
    return;
  }
  if (event.channel == kChannelDrums) {
    handleDrumNoteOn(event);
    return;
  }
  if (event.channel == kChannelPerformance) {
    handlePerformanceNoteOn(event);
    return;
  }
}

void MiniMidiRouter::handleNoteOff(const MiniMidiEvent& event) {
  if (event.channel == kChannelSynthA) {
    handleSynthNoteOff(0, event);
    return;
  }
  if (event.channel == kChannelSynthB) {
    handleSynthNoteOff(1, event);
    return;
  }
}

void MiniMidiRouter::handleControlChange(const MiniMidiEvent& event) {
  for (auto& binding : ccBindings_) {
    if (binding.channel == event.channel && binding.cc == event.ccNumber) {
      applyCcBinding(binding, event.ccValue);
      return;
    }
  }
}

void MiniMidiRouter::handleSynthNoteOn(int synthIndex, const MiniMidiEvent& event) {
  MiniMidiSynthHeldState& heldState = synthIndex == 0 ? state_.synthA : state_.synthB;
  const int note = clampMidiNote(static_cast<int>(event.note));
  const bool wasAnyHeld = heldState.heldCount > 0;
  const size_t idx = static_cast<size_t>(note);
  if (heldState.held[idx] == 0) {
    heldState.held[idx] = 1;
    ++heldState.heldCount;
  }

  heldState.lastNoteOn = note;
  heldState.activeNote = note;

  engine_->midiNoteOn303(synthIndex, note, isAccentVelocity(event.velocity), wasAnyHeld);
}

void MiniMidiRouter::handleSynthNoteOff(int synthIndex, const MiniMidiEvent& event) {
  MiniMidiSynthHeldState& heldState = synthIndex == 0 ? state_.synthA : state_.synthB;
  const int note = clampMidiNote(static_cast<int>(event.note));
  const size_t idx = static_cast<size_t>(note);
  if (heldState.held[idx] != 0) {
    heldState.held[idx] = 0;
    if (heldState.heldCount > 0) --heldState.heldCount;
  }

  if (heldState.heldCount <= 0) {
    heldState.heldCount = 0;
    heldState.activeNote = -1;
    heldState.lastNoteOn = -1;
    engine_->midiNoteOff303(synthIndex);
    return;
  }

  const int nextNote = findLatestHeld(heldState);
  if (nextNote >= 0) {
    heldState.activeNote = nextNote;
    heldState.lastNoteOn = nextNote;
    engine_->midiNoteOn303(synthIndex, nextNote, false, true);
  }
}

void MiniMidiRouter::handleDrumNoteOn(const MiniMidiEvent& event) {
  const bool accent = isAccentVelocity(event.velocity);
  switch (event.note) {
    case 36:
      engine_->triggerDrumVoice(0, accent);
      break;
    case 38:
      engine_->triggerDrumVoice(1, accent);
      break;
    case 42:
      engine_->triggerDrumVoice(2, accent);
      break;
    case 46:
      engine_->triggerDrumVoice(3, accent);
      break;
    case 47:
      engine_->triggerDrumVoice(4, accent);
      break;
    case 50:
      engine_->triggerDrumVoice(5, accent);
      break;
    case 37:
      engine_->triggerDrumVoice(6, accent);
      break;
    case 39:
      engine_->triggerDrumVoice(7, accent);
      break;
    case 49:
    case 51:
      // Reserved for crash/ride once dedicated engine routing is exposed.
      break;
    default:
      break;
  }
}

void MiniMidiRouter::handlePerformanceNoteOn(const MiniMidiEvent& event) {
  if (routePatternTrigger(event.note)) return;
  (void)routeTransportCommand(event.note);
}

bool MiniMidiRouter::routePatternTrigger(uint8_t note) {
  if (!engine_) return false;

  auto routeRange = [this, note](uint8_t start, int voiceIndex, bool drums) -> bool {
    if (note < start || note >= static_cast<uint8_t>(start + 32)) return false;
    const int relative = static_cast<int>(note - start);
    const int bankIndex = relative / 8;
    const int patternIndex = relative % 8;
    if (drums) {
      engine_->setDrumBankIndex(bankIndex);
      engine_->setDrumPatternIndex(patternIndex);
    } else {
      engine_->set303BankIndex(voiceIndex, bankIndex);
      engine_->set303PatternIndex(voiceIndex, patternIndex);
    }
    return true;
  };

  if (note >= kPatternSynthAStart && note <= kPatternSynthAEnd) {
    return routeRange(kPatternSynthAStart, 0, false);
  }
  if (note >= kPatternSynthBStart && note <= kPatternSynthBEnd) {
    return routeRange(kPatternSynthBStart, 1, false);
  }
  if (note >= kPatternDrumsStart && note <= kPatternDrumsEnd) {
    return routeRange(kPatternDrumsStart, 0, true);
  }
  return false;
}

bool MiniMidiRouter::routeTransportCommand(uint8_t note) {
  if (!engine_) return false;
  switch (note) {
    case 0:
      engine_->start();
      return true;
    case 1:
      engine_->stop();
      return true;
    case 2:
      engine_->toggleMute303(0);
      return true;
    case 3:
      engine_->toggleMute303(1);
      return true;
    case 4:
      engine_->toggleMuteKick();
      return true;
    case 5:
      engine_->toggleMuteSnare();
      return true;
    case 6:
      engine_->toggleMuteHat();
      return true;
    case 7:
      engine_->toggleMuteOpenHat();
      return true;
    case 8:
      engine_->toggleMuteMidTom();
      return true;
    case 9:
      engine_->toggleMuteHighTom();
      return true;
    case 10:
      engine_->toggleMuteRim();
      return true;
    case 11:
      engine_->toggleMuteClap();
      return true;
    case 12:
    case 13: {
      std::vector<std::string> sceneNames = engine_->availableSceneNames();
      if (sceneNames.empty()) return true;
      const std::string currentScene = engine_->currentSceneName();
      auto it = std::find(sceneNames.begin(), sceneNames.end(), currentScene);
      int index = 0;
      if (it != sceneNames.end()) {
        index = static_cast<int>(it - sceneNames.begin());
      }
      if (note == 12) {
        index = (index - 1 + static_cast<int>(sceneNames.size())) % static_cast<int>(sceneNames.size());
      } else {
        index = (index + 1) % static_cast<int>(sceneNames.size());
      }
      engine_->loadSceneByName(sceneNames[static_cast<size_t>(index)]);
      return true;
    }
    default:
      return false;
  }
}

void MiniMidiRouter::applyCcBinding(CcBinding& binding, uint8_t ccValue) {
  if (!engine_) return;

  const float norm = normalizedCc(ccValue);
  if (binding.kind == TargetKind::SynthA || binding.kind == TargetKind::SynthB) {
    const int voiceIndex = binding.kind == TargetKind::SynthA ? 0 : 1;
    const Parameter& parameter = engine_->parameter303(binding.synthParam, voiceIndex);
    if (!binding.smoother.isInitialized()) {
      binding.smoother.setCurrentImmediate(parameter.value());
    }
    binding.smoother.setTarget(valueFromNormalized(parameter, norm));
    binding.active = true;
    return;
  }

  Parameter& parameter = engine_->miniParameter(binding.drumParam);
  if (!binding.smoother.isInitialized()) {
    binding.smoother.setCurrentImmediate(parameter.value());
  }
  binding.smoother.setTarget(valueFromNormalized(parameter, norm));
  binding.active = true;
}

void MiniMidiRouter::applySmoothedBinding(CcBinding& binding, int samplesInBlock) {
  if (!engine_) return;
  const float value = binding.smoother.advanceBlock(samplesInBlock);
  if (binding.kind == TargetKind::SynthA || binding.kind == TargetKind::SynthB) {
    const int voiceIndex = binding.kind == TargetKind::SynthA ? 0 : 1;
    engine_->set303Parameter(binding.synthParam, value, voiceIndex);
    return;
  }
  engine_->setParameter(binding.drumParam, value);
}

bool MiniMidiRouter::isAccentVelocity(uint8_t velocity) {
  return velocity >= kAccentThreshold;
}

float MiniMidiRouter::normalizedCc(uint8_t value) {
  return static_cast<float>(value) / 127.0f;
}

float MiniMidiRouter::valueFromNormalized(const Parameter& parameter, float normalized) {
  const float clamped = std::clamp(normalized, 0.0f, 1.0f);
  return parameter.min() + clamped * (parameter.max() - parameter.min());
}
