#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/MixLockButton.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>

class ReverbEngineEditor : public juce::AudioProcessorEditor {
public:
  explicit ReverbEngineEditor(ReverbEngineProcessor&);
  ~ReverbEngineEditor() override = default;

  void paint(juce::Graphics&) override;
  void resized() override;

private:
  ReverbEngineProcessor& processor_;
  MixLockButton mixLockButton_;
  std::unique_ptr<juce::GenericAudioProcessorEditor> genericEditor_;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReverbEngineEditor)
};
