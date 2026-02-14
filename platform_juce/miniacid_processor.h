#pragma once

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

#include "../src/audio/audio_recorder.h"
#include "../src/dsp/miniacid_engine.h"
#include "../src/dsp/transport_sync.h"
#include "../src/midi/mini_midi.h"
#include "scene_storage_juce.h"

class MiniAcidAudioProcessor : public juce::AudioProcessor {
public:
  MiniAcidAudioProcessor();
  ~MiniAcidAudioProcessor() override;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;

  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override;

  const juce::String getName() const override;
  bool acceptsMidi() const override;
  bool producesMidi() const override;
  bool isMidiEffect() const override;
  double getTailLengthSeconds() const override;

  int getNumPrograms() override;
  int getCurrentProgram() override;
  void setCurrentProgram(int index) override;
  const juce::String getProgramName(int index) override;
  void changeProgramName(int index, const juce::String& newName) override;

  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  MiniAcid& synth();
  IAudioRecorder& recorder();
  bool isSplashDismissed() const;
  void markSplashDismissed();
  bool exportSceneToFile(const juce::File& file);
  bool importSceneFromFile(const juce::File& file);
  juce::File sceneWorkingDirectory() const;

  void runWithAudioGuard(const std::function<void()>& fn);

private:
  class NullAudioRecorder : public IAudioRecorder {
  public:
    bool start(int sampleRate, int channels) override {
      (void)sampleRate;
      (void)channels;
      recording_ = true;
      return true;
    }

    void stop() override { recording_ = false; }
    bool isRecording() const override { return recording_; }

    void writeSamples(const int16_t* samples, size_t sampleCount) override {
      (void)samples;
      (void)sampleCount;
    }

    const std::string& filename() const override { return filename_; }

  private:
    bool recording_ = false;
    std::string filename_ = "miniacid-noop.wav";
  };

  static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
  void applyHostParametersToEngine();
  void syncEngineStateToHostParameters();
  float hostParameterValue(const char* paramId) const;
  void setHostParameterValue(const char* paramId, float value);
  void resetHostParameterCache();

  void rebuildSynth(float sampleRate);
  HostTransportState readHostTransportState() const;
  void applyHostTransportSync(const HostTransportState& hostState);

  juce::SpinLock audioLock_;
  juce::AudioProcessorValueTreeState apvts_;
  SceneStorageJuce storage_;
  std::unique_ptr<MiniAcid> synth_;
  std::vector<int16_t> audioScratch_;
  NullAudioRecorder recorder_;
  MiniMidiRouter midiRouter_;
  std::optional<float> lastSyncedHostTempoBpm_;
  std::optional<bool> lastHostPlaying_;
  std::array<float, 23> lastAppliedHostParameterValues_{};
  bool hostParameterCacheInitialized_ = false;
  bool splashDismissed_ = false;
};
