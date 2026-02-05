#include "miniacid_processor.h"

#include <cmath>

#include "miniacid_editor.h"

MiniAcidAudioProcessor::MiniAcidAudioProcessor()
    : juce::AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      storage_(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("MiniAcid"),
               true) {
  rebuildSynth(static_cast<float>(SAMPLE_RATE));
}

MiniAcidAudioProcessor::~MiniAcidAudioProcessor() = default;

void MiniAcidAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  (void)samplesPerBlock;
  rebuildSynth(static_cast<float>(sampleRate));
}

void MiniAcidAudioProcessor::releaseResources() {}

bool MiniAcidAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  auto outputSet = layouts.getMainOutputChannelSet();
  return outputSet == juce::AudioChannelSet::mono() || outputSet == juce::AudioChannelSet::stereo();
}

void MiniAcidAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
  juce::ScopedNoDenormals noDenormals;
  (void)midiMessages;

  const int numSamples = buffer.getNumSamples();
  const int numChannels = buffer.getNumChannels();

  if (numSamples <= 0 || numChannels <= 0 || !synth_) {
    buffer.clear();
    return;
  }

  if (audioScratch_.size() < static_cast<size_t>(numSamples)) {
    audioScratch_.resize(static_cast<size_t>(numSamples));
  }

  {
    juce::SpinLock::ScopedLockType lock(audioLock_);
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
  return JucePlugin_Name;
}

bool MiniAcidAudioProcessor::acceptsMidi() const {
  return false;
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

  synth_->saveSceneAs(storage_.getCurrentSceneName());
  const auto json = storage_.exportCurrentSceneJson();
  destData.replaceWith(json.data(), json.size());
}

void MiniAcidAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
  if (!data || sizeInBytes <= 0) return;

  std::string json(static_cast<const char*>(data), static_cast<size_t>(sizeInBytes));

  juce::SpinLock::ScopedLockType lock(audioLock_);
  storage_.importCurrentSceneJson(json);
  if (synth_) {
    synth_->loadSceneByName(storage_.getCurrentSceneName());
  }
}

MiniAcid& MiniAcidAudioProcessor::synth() {
  return *synth_;
}

IAudioRecorder& MiniAcidAudioProcessor::recorder() {
  return recorder_;
}

void MiniAcidAudioProcessor::runWithAudioGuard(const std::function<void()>& fn) {
  juce::SpinLock::ScopedLockType lock(audioLock_);
  fn();
}

void MiniAcidAudioProcessor::rebuildSynth(float sampleRate) {
  std::string snapshot;
  if (synth_) {
    synth_->saveSceneAs(storage_.getCurrentSceneName());
    snapshot = storage_.exportCurrentSceneJson();
  }

  synth_ = std::make_unique<MiniAcid>(sampleRate > 0.0f ? sampleRate : static_cast<float>(SAMPLE_RATE), &storage_);
  synth_->init();

  if (!snapshot.empty()) {
    storage_.importCurrentSceneJson(snapshot);
    synth_->loadSceneByName(storage_.getCurrentSceneName());
  }
}
