#include "miniacid_processor.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "miniacid_editor.h"

namespace {
constexpr uint8_t kStateMagic[4] = {'M', 'A', 'C', 'D'};
constexpr int kStateVersion = 1;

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
}

MiniAcidAudioProcessor::~MiniAcidAudioProcessor() = default;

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
    return;
  }

  {
    juce::SpinLock::ScopedLockType lock(audioLock_);
    if (synth_ && synth_->importSceneJson(json)) {
      return;
    }
  }

  // Safe fallback for invalid/corrupt payloads.
  juce::SpinLock::ScopedLockType lock(audioLock_);
  rebuildSynth(static_cast<float>(getSampleRate()));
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

  juce::SpinLock::ScopedLockType lock(audioLock_);
  if (!synth_) return false;
  return synth_->importSceneJson(json);
}

juce::File MiniAcidAudioProcessor::sceneWorkingDirectory() const {
  return storage_.workingDirectory();
}

void MiniAcidAudioProcessor::runWithAudioGuard(const std::function<void()>& fn) {
  juce::SpinLock::ScopedLockType lock(audioLock_);
  fn();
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
