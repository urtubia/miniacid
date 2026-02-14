#include "miniacid_processor.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "miniacid_editor.h"

namespace {
constexpr uint8_t kStateMagic[4] = {'M', 'A', 'C', 'D'};
constexpr int kStateVersion = 1;

constexpr const char* kParamCut1 = "cut1";
constexpr const char* kParamRes1 = "res1";
constexpr const char* kParamEnv1 = "env1";
constexpr const char* kParamDec1 = "dec1";
constexpr const char* kParamOsc1 = "osc1";
constexpr const char* kParamDist1 = "dist1";
constexpr const char* kParamDly1 = "dly1";
constexpr const char* kParamVol1 = "vol1";
constexpr const char* kParamCut2 = "cut2";
constexpr const char* kParamRes2 = "res2";
constexpr const char* kParamEnv2 = "env2";
constexpr const char* kParamDec2 = "dec2";
constexpr const char* kParamOsc2 = "osc2";
constexpr const char* kParamDist2 = "dist2";
constexpr const char* kParamDly2 = "dly2";
constexpr const char* kParamVol2 = "vol2";
constexpr const char* kParamDrmComp = "drmcomp";
constexpr const char* kParamDrmDist = "drmdist";
constexpr const char* kParamDrmSus = "drmsus";
constexpr const char* kParamDrmRevMix = "drevmix";
constexpr const char* kParamDrmRevDec = "drevdec";
constexpr const char* kParamDrmKit = "drmkit";
constexpr const char* kParamDrmVol = "drmvol";

enum HostParamSlot : size_t {
  kCut1 = 0,
  kRes1,
  kEnv1,
  kDec1,
  kOsc1,
  kDist1,
  kDly1,
  kVol1,
  kCut2,
  kRes2,
  kEnv2,
  kDec2,
  kOsc2,
  kDist2,
  kDly2,
  kVol2,
  kDrmComp,
  kDrmDist,
  kDrmSus,
  kDrmRevMix,
  kDrmRevDec,
  kDrmKit,
  kDrmVol
};

constexpr float kHostParamEpsilon = 1.0e-6f;

bool readStateJsonFromChunk(const void* data, int sizeInBytes, std::string& outJson) {
  if (!data || sizeInBytes <= 0) return false;

  juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
  uint8_t magic[4] = {};
  if (stream.read(magic, sizeof(magic)) != static_cast<int>(sizeof(magic))) {
    return false;
  }

  if (std::memcmp(magic, kStateMagic, sizeof(kStateMagic)) == 0) {
    if (stream.getNumBytesRemaining() < static_cast<int64_t>(sizeof(int) * 2)) return false;

    const int version = stream.readInt();
    const int payloadSize = stream.readInt();
    if (version != kStateVersion || payloadSize <= 0) return false;
    if (stream.getNumBytesRemaining() < payloadSize) return false;

    outJson.resize(static_cast<size_t>(payloadSize));
    if (stream.read(outJson.data(), payloadSize) != payloadSize) return false;
    return true;
  }

  // Backward compatibility with previously saved raw-JSON state payloads.
  outJson.assign(static_cast<const char*>(data), static_cast<size_t>(sizeInBytes));
  return true;
}
}  // namespace

MiniAcidAudioProcessor::MiniAcidAudioProcessor()
    : juce::AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, juce::Identifier("MiniAcidParameters"), createParameterLayout()),
      storage_(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("MiniAcid")
                   .getChildFile("Scenes"),
               true) {
#if JUCE_DEBUG
  DBG("MiniAcidAudioProcessor constructor");
  auto scenesDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                             .getChildFile("MiniAcid")
                             .getChildFile("Scenes");
  DBG("[MiniAcid] Processor constructor: " + scenesDirectory.getFullPathName());
  DBG("[MiniAcid] Scenes directory: " + scenesDirectory.getFullPathName());
#endif
  rebuildSynth(static_cast<float>(SAMPLE_RATE));
  syncEngineStateToHostParameters();
}

MiniAcidAudioProcessor::~MiniAcidAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout MiniAcidAudioProcessor::createParameterLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout layout;
  auto addFloat = [&layout](const char* id,
                            const char* name,
                            const juce::NormalisableRange<float>& range,
                            float defaultValue,
                            const char* unit = "") {
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(id, 1), name, range, defaultValue, unit));
  };
  auto addBool = [&layout](const char* id, const char* name, bool defaultValue) {
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, defaultValue));
  };
  auto addChoice = [&layout](const char* id,
                             const char* name,
                             const juce::StringArray& choices,
                             int defaultIndex) {
    layout.add(
        std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, choices, defaultIndex));
  };

  addFloat(kParamCut1, "Cutoff A", {60.0f, 2500.0f}, 800.0f, "Hz");
  addFloat(kParamRes1, "Resonance A", {0.05f, 0.85f}, 0.6f);
  addFloat(kParamEnv1, "Env Amt A", {0.0f, 2000.0f}, 400.0f, "Hz");
  addFloat(kParamDec1, "Env Decay A", {20.0f, 2200.0f}, 420.0f, "ms");
  addChoice(kParamOsc1, "Oscillator A", {"saw", "sqr", "supr"}, 0);
  addBool(kParamDist1, "Distortion A", false);
  addBool(kParamDly1, "Delay A", false);
  addFloat(kParamVol1, "Volume A", {0.0f, 1.0f}, 0.8f);

  addFloat(kParamCut2, "Cutoff B", {60.0f, 2500.0f}, 800.0f, "Hz");
  addFloat(kParamRes2, "Resonance B", {0.05f, 0.85f}, 0.6f);
  addFloat(kParamEnv2, "Env Amt B", {0.0f, 2000.0f}, 400.0f, "Hz");
  addFloat(kParamDec2, "Env Decay B", {20.0f, 2200.0f}, 420.0f, "ms");
  addChoice(kParamOsc2, "Oscillator B", {"saw", "sqr", "supr"}, 0);
  addBool(kParamDist2, "Distortion B", false);
  addBool(kParamDly2, "Delay B", false);
  addFloat(kParamVol2, "Volume B", {0.0f, 1.0f}, 0.8f);

  addFloat(kParamDrmComp, "Drum Comp", {0.0f, 1.0f}, 0.0f);
  addFloat(kParamDrmDist, "Drum Dist", {0.0f, 1.0f}, 0.0f);
  addFloat(kParamDrmSus, "Drum Sustain", {-1.0f, 1.0f}, 0.0f);
  addFloat(kParamDrmRevMix, "Drum Reverb Mix", {0.0f, 1.0f}, 0.0f);
  addFloat(kParamDrmRevDec, "Drum Reverb Decay", {0.0f, 1.0f}, 0.3f);
  addChoice(kParamDrmKit, "Drum Kit", {"808", "909", "606"}, 0);
  addFloat(kParamDrmVol, "Drum Volume", {0.0f, 1.0f}, 1.0f);

  return layout;
}

void MiniAcidAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  (void)samplesPerBlock;
  juce::SpinLock::ScopedLockType lock(audioLock_);
  midiRouter_.setSampleRate(sampleRate > 0.0 ? static_cast<float>(sampleRate) : static_cast<float>(SAMPLE_RATE));
  if (!synth_) {
    rebuildSynth(static_cast<float>(sampleRate));
    return;
  }
  synth_->setSampleRate(sampleRate > 0.0 ? static_cast<float>(sampleRate) : static_cast<float>(SAMPLE_RATE));
}

void MiniAcidAudioProcessor::releaseResources() {}

bool MiniAcidAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  auto outputSet = layouts.getMainOutputChannelSet();
  return outputSet == juce::AudioChannelSet::mono() || outputSet == juce::AudioChannelSet::stereo();
}

void MiniAcidAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
  juce::ScopedNoDenormals noDenormals;

  const int numSamples = buffer.getNumSamples();
  const int numChannels = buffer.getNumChannels();

  if (numSamples <= 0 || numChannels <= 0 || !synth_) {
    buffer.clear();
    return;
  }

  if (audioScratch_.size() < static_cast<size_t>(numSamples)) {
    audioScratch_.resize(static_cast<size_t>(numSamples));
  }

  const HostTransportState hostState = readHostTransportState();

  {
    juce::SpinLock::ScopedLockType lock(audioLock_);
    applyHostTransportSync(hostState);
    applyHostParametersToEngine();
    for (const auto metadata : midiMessages) {
      const juce::MidiMessage& msg = metadata.getMessage();
      MiniMidiEvent event;
      event.sampleOffsetInBlock = metadata.samplePosition;
      event.channel = static_cast<uint8_t>(juce::jlimit(1, 16, msg.getChannel()));

      if (msg.isNoteOn()) {
        event.type = MiniMidiEventType::NoteOn;
        event.note = static_cast<uint8_t>(juce::jlimit(0, 127, msg.getNoteNumber()));
        event.velocity = static_cast<uint8_t>(juce::jlimit(0, 127, juce::roundToInt(msg.getFloatVelocity() * 127.0f)));
        midiRouter_.handleEvent(event);
      } else if (msg.isNoteOff()) {
        event.type = MiniMidiEventType::NoteOff;
        event.note = static_cast<uint8_t>(juce::jlimit(0, 127, msg.getNoteNumber()));
        event.velocity = 0;
        midiRouter_.handleEvent(event);
      } else if (msg.isController()) {
        event.type = MiniMidiEventType::ControlChange;
        event.ccNumber = static_cast<uint8_t>(juce::jlimit(0, 127, msg.getControllerNumber()));
        event.ccValue = static_cast<uint8_t>(juce::jlimit(0, 127, msg.getControllerValue()));
        midiRouter_.handleEvent(event);
      }
    }
    midiRouter_.applySmoothedParameters(numSamples);
    synth_->generateAudioBuffer(audioScratch_.data(), static_cast<size_t>(numSamples));
    recorder_.writeSamples(audioScratch_.data(), static_cast<size_t>(numSamples));
  }

  for (int ch = 0; ch < numChannels; ++ch) {
    float* out = buffer.getWritePointer(ch);
    for (int i = 0; i < numSamples; ++i) {
      out[i] = static_cast<float>(audioScratch_[static_cast<size_t>(i)]) / 32768.0f;
    }
  }
}

juce::AudioProcessorEditor* MiniAcidAudioProcessor::createEditor() {
  return new MiniAcidAudioProcessorEditor(*this);
}

bool MiniAcidAudioProcessor::hasEditor() const {
  return true;
}

const juce::String MiniAcidAudioProcessor::getName() const {
  return JucePlugin_Name; // Defined by project settings
}

bool MiniAcidAudioProcessor::acceptsMidi() const {
  return true;
}

bool MiniAcidAudioProcessor::producesMidi() const {
  return false;
}

bool MiniAcidAudioProcessor::isMidiEffect() const {
  return false;
}

double MiniAcidAudioProcessor::getTailLengthSeconds() const {
  return 0.0;
}

int MiniAcidAudioProcessor::getNumPrograms() {
  return 1;
}

int MiniAcidAudioProcessor::getCurrentProgram() {
  return 0;
}

void MiniAcidAudioProcessor::setCurrentProgram(int index) {
  (void)index;
}

const juce::String MiniAcidAudioProcessor::getProgramName(int index) {
  (void)index;
  return {};
}

void MiniAcidAudioProcessor::changeProgramName(int index, const juce::String& newName) {
  (void)index;
  (void)newName;
}

void MiniAcidAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
  juce::SpinLock::ScopedLockType lock(audioLock_);
  if (!synth_) {
    destData.reset();
    return;
  }

  const auto json = synth_->exportSceneJson();
  if (json.empty()) {
    destData.reset();
    return;
  }

  juce::MemoryOutputStream stream(destData, false);
  stream.write(kStateMagic, sizeof(kStateMagic));
  stream.writeInt(kStateVersion);
  stream.writeInt(static_cast<int>(json.size()));
  stream.write(json.data(), static_cast<int>(json.size()));
}

void MiniAcidAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
  if (!data || sizeInBytes <= 0) return;

  std::string json;
  if (!readStateJsonFromChunk(data, sizeInBytes, json)) {
    juce::SpinLock::ScopedLockType lock(audioLock_);
    rebuildSynth(static_cast<float>(getSampleRate()));
  } else {
    juce::SpinLock::ScopedLockType lock(audioLock_);
    if (!(synth_ && synth_->importSceneJson(json))) {
      // Safe fallback for invalid/corrupt payloads.
      rebuildSynth(static_cast<float>(getSampleRate()));
    }
  }

  syncEngineStateToHostParameters();
}

MiniAcid& MiniAcidAudioProcessor::synth() {
  return *synth_;
}

IAudioRecorder& MiniAcidAudioProcessor::recorder() {
  return recorder_;
}

bool MiniAcidAudioProcessor::isSplashDismissed() const {
  return splashDismissed_;
}

void MiniAcidAudioProcessor::markSplashDismissed() {
  splashDismissed_ = true;
}

bool MiniAcidAudioProcessor::exportSceneToFile(const juce::File& file) {
  if (file == juce::File()) return false;

  std::string json;
  {
    juce::SpinLock::ScopedLockType lock(audioLock_);
    if (!synth_) return false;
    json = synth_->exportSceneJson();
  }

  if (json.empty()) return false;
  return file.replaceWithText(juce::String::fromUTF8(json.c_str()));
}

bool MiniAcidAudioProcessor::importSceneFromFile(const juce::File& file) {
  if (!file.existsAsFile()) return false;

  const auto json = file.loadFileAsString().toStdString();
  if (json.empty()) return false;

  bool imported = false;
  {
    juce::SpinLock::ScopedLockType lock(audioLock_);
    if (!synth_) return false;
    imported = synth_->importSceneJson(json);
  }
  if (!imported) return false;

  syncEngineStateToHostParameters();
  return true;
}

juce::File MiniAcidAudioProcessor::sceneWorkingDirectory() const {
  return storage_.workingDirectory();
}

void MiniAcidAudioProcessor::runWithAudioGuard(const std::function<void()>& fn) {
  juce::SpinLock::ScopedLockType lock(audioLock_);
  fn();
}

float MiniAcidAudioProcessor::hostParameterValue(const char* paramId) const {
  if (auto* raw = apvts_.getRawParameterValue(paramId)) {
    return raw->load();
  }
  return 0.0f;
}

void MiniAcidAudioProcessor::setHostParameterValue(const char* paramId, float value) {
  auto* parameter = apvts_.getParameter(paramId);
  if (!parameter) return;
  auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter);
  if (!ranged) return;
  ranged->setValueNotifyingHost(ranged->convertTo0to1(value));
}

void MiniAcidAudioProcessor::resetHostParameterCache() {
  lastAppliedHostParameterValues_.fill(0.0f);
  hostParameterCacheInitialized_ = false;
}

void MiniAcidAudioProcessor::applyHostParametersToEngine() {
  if (!synth_) return;

  auto shouldApplyContinuous = [this](size_t slot, float value) -> bool {
    if (!hostParameterCacheInitialized_) {
      lastAppliedHostParameterValues_[slot] = value;
      return true;
    }
    if (std::fabs(lastAppliedHostParameterValues_[slot] - value) > kHostParamEpsilon) {
      lastAppliedHostParameterValues_[slot] = value;
      return true;
    }
    return false;
  };

  auto shouldApplyDiscrete = [this](size_t slot, float value) -> bool {
    if (!hostParameterCacheInitialized_) {
      lastAppliedHostParameterValues_[slot] = value;
      return true;
    }
    const int previous = juce::roundToInt(lastAppliedHostParameterValues_[slot]);
    const int current = juce::roundToInt(value);
    if (previous != current) {
      lastAppliedHostParameterValues_[slot] = value;
      return true;
    }
    return false;
  };

  const float cut1 = hostParameterValue(kParamCut1);
  if (shouldApplyContinuous(kCut1, cut1)) synth_->set303Parameter(TB303ParamId::Cutoff, cut1, 0);
  const float res1 = hostParameterValue(kParamRes1);
  if (shouldApplyContinuous(kRes1, res1)) synth_->set303Parameter(TB303ParamId::Resonance, res1, 0);
  const float env1 = hostParameterValue(kParamEnv1);
  if (shouldApplyContinuous(kEnv1, env1)) synth_->set303Parameter(TB303ParamId::EnvAmount, env1, 0);
  const float dec1 = hostParameterValue(kParamDec1);
  if (shouldApplyContinuous(kDec1, dec1)) synth_->set303Parameter(TB303ParamId::EnvDecay, dec1, 0);
  const float osc1 = hostParameterValue(kParamOsc1);
  if (shouldApplyDiscrete(kOsc1, osc1)) synth_->set303Parameter(TB303ParamId::Oscillator, osc1, 0);
  const float dist1 = hostParameterValue(kParamDist1);
  if (shouldApplyDiscrete(kDist1, dist1)) synth_->set303DistortionEnabled(0, dist1 >= 0.5f);
  const float dly1 = hostParameterValue(kParamDly1);
  if (shouldApplyDiscrete(kDly1, dly1)) synth_->set303DelayEnabled(0, dly1 >= 0.5f);
  const float vol1 = hostParameterValue(kParamVol1);
  if (shouldApplyContinuous(kVol1, vol1)) synth_->set303Parameter(TB303ParamId::MainVolume, vol1, 0);

  const float cut2 = hostParameterValue(kParamCut2);
  if (shouldApplyContinuous(kCut2, cut2)) synth_->set303Parameter(TB303ParamId::Cutoff, cut2, 1);
  const float res2 = hostParameterValue(kParamRes2);
  if (shouldApplyContinuous(kRes2, res2)) synth_->set303Parameter(TB303ParamId::Resonance, res2, 1);
  const float env2 = hostParameterValue(kParamEnv2);
  if (shouldApplyContinuous(kEnv2, env2)) synth_->set303Parameter(TB303ParamId::EnvAmount, env2, 1);
  const float dec2 = hostParameterValue(kParamDec2);
  if (shouldApplyContinuous(kDec2, dec2)) synth_->set303Parameter(TB303ParamId::EnvDecay, dec2, 1);
  const float osc2 = hostParameterValue(kParamOsc2);
  if (shouldApplyDiscrete(kOsc2, osc2)) synth_->set303Parameter(TB303ParamId::Oscillator, osc2, 1);
  const float dist2 = hostParameterValue(kParamDist2);
  if (shouldApplyDiscrete(kDist2, dist2)) synth_->set303DistortionEnabled(1, dist2 >= 0.5f);
  const float dly2 = hostParameterValue(kParamDly2);
  if (shouldApplyDiscrete(kDly2, dly2)) synth_->set303DelayEnabled(1, dly2 >= 0.5f);
  const float vol2 = hostParameterValue(kParamVol2);
  if (shouldApplyContinuous(kVol2, vol2)) synth_->set303Parameter(TB303ParamId::MainVolume, vol2, 1);

  const float drmcomp = hostParameterValue(kParamDrmComp);
  if (shouldApplyContinuous(kDrmComp, drmcomp)) synth_->setParameter(MiniAcidParamId::DrumCompression, drmcomp);
  const float drmdist = hostParameterValue(kParamDrmDist);
  if (shouldApplyContinuous(kDrmDist, drmdist)) synth_->setParameter(MiniAcidParamId::DrumDistortion, drmdist);
  const float drmsus = hostParameterValue(kParamDrmSus);
  if (shouldApplyContinuous(kDrmSus, drmsus)) synth_->setParameter(MiniAcidParamId::DrumTransientSustain, drmsus);
  const float drevmix = hostParameterValue(kParamDrmRevMix);
  if (shouldApplyContinuous(kDrmRevMix, drevmix)) synth_->setParameter(MiniAcidParamId::DrumReverbMix, drevmix);
  const float drevdec = hostParameterValue(kParamDrmRevDec);
  if (shouldApplyContinuous(kDrmRevDec, drevdec)) synth_->setParameter(MiniAcidParamId::DrumReverbDecay, drevdec);
  const float drmkit = hostParameterValue(kParamDrmKit);
  if (shouldApplyDiscrete(kDrmKit, drmkit)) synth_->setParameter(MiniAcidParamId::DrumEngine, drmkit);
  const float drmvol = hostParameterValue(kParamDrmVol);
  if (shouldApplyContinuous(kDrmVol, drmvol)) synth_->setParameter(MiniAcidParamId::DrumVolume, drmvol);

  hostParameterCacheInitialized_ = true;
}

void MiniAcidAudioProcessor::syncEngineStateToHostParameters() {
  struct EngineSnapshot {
    float cut1 = 800.0f;
    float res1 = 0.6f;
    float env1 = 400.0f;
    float dec1 = 420.0f;
    float osc1 = 0.0f;
    float dist1 = 0.0f;
    float dly1 = 0.0f;
    float vol1 = 0.8f;
    float cut2 = 800.0f;
    float res2 = 0.6f;
    float env2 = 400.0f;
    float dec2 = 420.0f;
    float osc2 = 0.0f;
    float dist2 = 0.0f;
    float dly2 = 0.0f;
    float vol2 = 0.8f;
    float drmcomp = 0.0f;
    float drmdist = 0.0f;
    float drmsus = 0.0f;
    float drevmix = 0.0f;
    float drevdec = 0.3f;
    float drmkit = 0.0f;
    float drmvol = 1.0f;
  } snapshot;

  {
    juce::SpinLock::ScopedLockType lock(audioLock_);
    if (!synth_) return;

    snapshot.cut1 = synth_->parameter303(TB303ParamId::Cutoff, 0).value();
    snapshot.res1 = synth_->parameter303(TB303ParamId::Resonance, 0).value();
    snapshot.env1 = synth_->parameter303(TB303ParamId::EnvAmount, 0).value();
    snapshot.dec1 = synth_->parameter303(TB303ParamId::EnvDecay, 0).value();
    snapshot.osc1 = synth_->parameter303(TB303ParamId::Oscillator, 0).value();
    snapshot.dist1 = synth_->is303DistortionEnabled(0) ? 1.0f : 0.0f;
    snapshot.dly1 = synth_->is303DelayEnabled(0) ? 1.0f : 0.0f;
    snapshot.vol1 = synth_->parameter303(TB303ParamId::MainVolume, 0).value();

    snapshot.cut2 = synth_->parameter303(TB303ParamId::Cutoff, 1).value();
    snapshot.res2 = synth_->parameter303(TB303ParamId::Resonance, 1).value();
    snapshot.env2 = synth_->parameter303(TB303ParamId::EnvAmount, 1).value();
    snapshot.dec2 = synth_->parameter303(TB303ParamId::EnvDecay, 1).value();
    snapshot.osc2 = synth_->parameter303(TB303ParamId::Oscillator, 1).value();
    snapshot.dist2 = synth_->is303DistortionEnabled(1) ? 1.0f : 0.0f;
    snapshot.dly2 = synth_->is303DelayEnabled(1) ? 1.0f : 0.0f;
    snapshot.vol2 = synth_->parameter303(TB303ParamId::MainVolume, 1).value();

    snapshot.drmcomp = synth_->miniParameter(MiniAcidParamId::DrumCompression).value();
    snapshot.drmdist = synth_->miniParameter(MiniAcidParamId::DrumDistortion).value();
    snapshot.drmsus = synth_->miniParameter(MiniAcidParamId::DrumTransientSustain).value();
    snapshot.drevmix = synth_->miniParameter(MiniAcidParamId::DrumReverbMix).value();
    snapshot.drevdec = synth_->miniParameter(MiniAcidParamId::DrumReverbDecay).value();
    snapshot.drmkit = synth_->miniParameter(MiniAcidParamId::DrumEngine).value();
    snapshot.drmvol = synth_->miniParameter(MiniAcidParamId::DrumVolume).value();
  }

  setHostParameterValue(kParamCut1, snapshot.cut1);
  setHostParameterValue(kParamRes1, snapshot.res1);
  setHostParameterValue(kParamEnv1, snapshot.env1);
  setHostParameterValue(kParamDec1, snapshot.dec1);
  setHostParameterValue(kParamOsc1, snapshot.osc1);
  setHostParameterValue(kParamDist1, snapshot.dist1);
  setHostParameterValue(kParamDly1, snapshot.dly1);
  setHostParameterValue(kParamVol1, snapshot.vol1);
  setHostParameterValue(kParamCut2, snapshot.cut2);
  setHostParameterValue(kParamRes2, snapshot.res2);
  setHostParameterValue(kParamEnv2, snapshot.env2);
  setHostParameterValue(kParamDec2, snapshot.dec2);
  setHostParameterValue(kParamOsc2, snapshot.osc2);
  setHostParameterValue(kParamDist2, snapshot.dist2);
  setHostParameterValue(kParamDly2, snapshot.dly2);
  setHostParameterValue(kParamVol2, snapshot.vol2);
  setHostParameterValue(kParamDrmComp, snapshot.drmcomp);
  setHostParameterValue(kParamDrmDist, snapshot.drmdist);
  setHostParameterValue(kParamDrmSus, snapshot.drmsus);
  setHostParameterValue(kParamDrmRevMix, snapshot.drevmix);
  setHostParameterValue(kParamDrmRevDec, snapshot.drevdec);
  setHostParameterValue(kParamDrmKit, snapshot.drmkit);
  setHostParameterValue(kParamDrmVol, snapshot.drmvol);

  resetHostParameterCache();
}

void MiniAcidAudioProcessor::rebuildSynth(float sampleRate) {
  std::string snapshot;
  if (synth_) {
    snapshot = synth_->exportSceneJson();
  }

  synth_ = std::make_unique<MiniAcid>(sampleRate > 0.0f ? sampleRate : static_cast<float>(SAMPLE_RATE), &storage_);
  synth_->init();
  midiRouter_.setEngine(synth_.get());
  midiRouter_.setSampleRate(sampleRate > 0.0f ? sampleRate : static_cast<float>(SAMPLE_RATE));
  lastSyncedHostTempoBpm_.reset();
  lastHostPlaying_.reset();
  resetHostParameterCache();

  if (!snapshot.empty()) {
    synth_->importSceneJson(snapshot);
  }
}

HostTransportState MiniAcidAudioProcessor::readHostTransportState() const {
  HostTransportState state;
  auto* playHead = getPlayHead();
  if (playHead == nullptr) return state;

  auto position = playHead->getPosition();
  if (!position.hasValue()) return state;

  auto hostBpm = position->getBpm();
  if (hostBpm.hasValue()) {
    state.hasTempo = true;
    state.tempoBpm = static_cast<float>(*hostBpm);
  }

  state.hasIsPlaying = true;
  state.isPlaying = position->getIsPlaying();

  return state;
}

void MiniAcidAudioProcessor::applyHostTransportSync(const HostTransportState& hostState) {
  if (!synth_) return;

  if (hostState.hasTempo && std::isfinite(hostState.tempoBpm)) {
    constexpr float kTempoEpsilon = 0.001f;
    if (!lastSyncedHostTempoBpm_.has_value() ||
        std::fabs(hostState.tempoBpm - *lastSyncedHostTempoBpm_) > kTempoEpsilon) {
      synth_->setBpm(hostState.tempoBpm);
      lastSyncedHostTempoBpm_ = hostState.tempoBpm;
    }
  }

  if (hostState.hasIsPlaying) {
    if (!lastHostPlaying_.has_value() || hostState.isPlaying != *lastHostPlaying_) {
      if (hostState.isPlaying) {
        synth_->start();
      } else {
        synth_->stop();
      }
      lastHostPlaying_ = hostState.isPlaying;
    }
  }
}
