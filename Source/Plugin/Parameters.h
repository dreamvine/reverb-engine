#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace reverb {

struct ParamIDs {
  static constexpr const char* mix = "mix";
  static constexpr const char* width = "width";
  static constexpr const char* delayMs = "delayMs";
  static constexpr const char* delaySync = "delaySync";
  static constexpr const char* delayNote = "delayNote";
  static constexpr const char* warp = "warp";
  static constexpr const char* feedback = "feedback";
  static constexpr const char* density = "density";
  static constexpr const char* modRate = "modRate";
  static constexpr const char* modDepth = "modDepth";
  static constexpr const char* lowCut = "lowCut";
  static constexpr const char* highCut = "highCut";
  static constexpr const char* mode = "mode";
  static constexpr const char* clear = "clear";
};

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace reverb
