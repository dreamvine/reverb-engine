#pragma once

#include "Engine/Engine.h"
#include "Plugin/MixLock.h"

#include <juce_audio_processors/juce_audio_processors.h>

class ReverbEngineProcessor : public juce::AudioProcessor {
public:
  ReverbEngineProcessor();
  ~ReverbEngineProcessor() override = default;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  using juce::AudioProcessor::processBlock;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override { return JucePlugin_Name; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 8.0; }

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return "Default"; }
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  juce::AudioProcessorValueTreeState& apvts() noexcept { return apvts_; }
  reverb::MixLock& mixLock() noexcept { return mixLock_; }
  void setMixLockEnabled(bool enabled);

private:
  reverb::EngineParams readParams() const;
  float readBpm() const;

  juce::AudioProcessorValueTreeState apvts_;
  reverb::Engine engine_;
  reverb::MixLock mixLock_;
  bool lastClear_ = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReverbEngineProcessor)
};
