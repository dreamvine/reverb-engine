#include "Plugin/Parameters.h"

#include "Engine/Engine.h"

namespace reverb {
namespace {

juce::NormalisableRange<float> logRange(float min, float max) {
  juce::NormalisableRange<float> range(min, max);
  range.setSkewForCentre(std::sqrt(min * max));
  return range;
}

} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout() {
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::mix, 1}, "Mix",
      juce::NormalisableRange<float> {0.0f, 100.0f, 0.01f}, 50.0f,
      juce::AudioParameterFloatAttributes().withLabel("%")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::width, 1}, "Width",
      juce::NormalisableRange<float> {-100.0f, 100.0f, 0.01f}, 100.0f,
      juce::AudioParameterFloatAttributes().withLabel("%")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::delayMs, 1}, "Delay",
      juce::NormalisableRange<float> {0.0f, 2000.0f, 0.01f, 0.3f}, 250.0f,
      juce::AudioParameterFloatAttributes().withLabel("ms")));

  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      juce::ParameterID {ParamIDs::delaySync, 1}, "Delay Sync",
      juce::StringArray {"Msec", "Note", "Dotted", "Triplet"}, 0));

  juce::StringArray notes;
  for (int i = 0; i < Engine::delayNoteCount(); ++i)
    notes.add(Engine::delayNoteName(i));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      juce::ParameterID {ParamIDs::delayNote, 1}, "Delay Note", notes, 4));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::warp, 1}, "Warp",
      juce::NormalisableRange<float> {0.0f, 100.0f, 0.01f}, 50.0f,
      juce::AudioParameterFloatAttributes().withLabel("%")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::feedback, 1}, "Feedback",
      juce::NormalisableRange<float> {0.0f, 100.0f, 0.01f}, 60.0f,
      juce::AudioParameterFloatAttributes().withLabel("%")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::density, 1}, "Density",
      juce::NormalisableRange<float> {0.0f, 100.0f, 0.01f}, 50.0f,
      juce::AudioParameterFloatAttributes().withLabel("%")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::modRate, 1}, "Mod Rate",
      logRange(0.01f, 10.0f), 0.25f,
      juce::AudioParameterFloatAttributes().withLabel("Hz")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::modDepth, 1}, "Mod Depth",
      juce::NormalisableRange<float> {0.0f, 100.0f, 0.01f}, 25.0f,
      juce::AudioParameterFloatAttributes().withLabel("%")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::lowCut, 1}, "Low Cut",
      logRange(10.0f, 2000.0f), 120.0f,
      juce::AudioParameterFloatAttributes().withLabel("Hz")));

  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID {ParamIDs::highCut, 1}, "High Cut",
      logRange(200.0f, 20000.0f), 8000.0f,
      juce::AudioParameterFloatAttributes().withLabel("Hz")));

  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      juce::ParameterID {ParamIDs::mode, 1}, "Mode",
      juce::StringArray {"FastCloud", "DampedHall", "SlowSwell"}, 0));

  params.push_back(std::make_unique<juce::AudioParameterBool>(
      juce::ParameterID {ParamIDs::clear, 1}, "Clear", false));

  return {params.begin(), params.end()};
}

} // namespace reverb
