#include "Plugin/PluginProcessor.h"

#include "Plugin/Parameters.h"
#include "Plugin/PluginEditor.h"
#include "Plugin/State.h"

#include <cmath>

ReverbEngineProcessor::ReverbEngineProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "ReverbEngineParams", reverb::createParameterLayout()) {}

void ReverbEngineProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
  engine_.prepare(sampleRate, samplesPerBlock);
  engine_.setParams(readParams());
}

void ReverbEngineProcessor::releaseResources() { engine_.reset(); }

bool ReverbEngineProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  const auto& out = layouts.getMainOutputChannelSet();
  const auto& in = layouts.getMainInputChannelSet();
  if (out != juce::AudioChannelSet::stereo())
    return false;
  return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

reverb::EngineParams ReverbEngineProcessor::readParams() const {
  reverb::EngineParams p;
  p.mix = apvts_.getRawParameterValue(reverb::ParamIDs::mix)->load() * 0.01f;
  p.width = apvts_.getRawParameterValue(reverb::ParamIDs::width)->load() * 0.01f;
  p.delayMs = apvts_.getRawParameterValue(reverb::ParamIDs::delayMs)->load();
  p.delaySync = static_cast<reverb::DelaySync>(
      juce::jlimit(0, 3, static_cast<int>(apvts_.getRawParameterValue(reverb::ParamIDs::delaySync)->load())));
  p.delayNoteIndex = juce::jlimit(0, reverb::Engine::delayNoteCount() - 1,
                                  static_cast<int>(apvts_.getRawParameterValue(reverb::ParamIDs::delayNote)->load()));
  p.warp = apvts_.getRawParameterValue(reverb::ParamIDs::warp)->load() * 0.01f;
  p.feedback = apvts_.getRawParameterValue(reverb::ParamIDs::feedback)->load() * 0.01f;
  p.density = apvts_.getRawParameterValue(reverb::ParamIDs::density)->load() * 0.01f;
  p.modRateHz = apvts_.getRawParameterValue(reverb::ParamIDs::modRate)->load();
  p.modDepth = apvts_.getRawParameterValue(reverb::ParamIDs::modDepth)->load() * 0.01f;
  p.lowCutHz = apvts_.getRawParameterValue(reverb::ParamIDs::lowCut)->load();
  p.highCutHz = apvts_.getRawParameterValue(reverb::ParamIDs::highCut)->load();
  p.mode = static_cast<reverb::Mode>(
      juce::jlimit(0, 2, static_cast<int>(apvts_.getRawParameterValue(reverb::ParamIDs::mode)->load())));
  p.bpm = readBpm();
  return p;
}

float ReverbEngineProcessor::readBpm() const {
  if (auto* hostPlayHead = getPlayHead()) {
    if (auto position = hostPlayHead->getPosition()) {
      if (auto bpm = position->getBpm()) {
        if (*bpm > 1.0)
          return static_cast<float>(*bpm);
      }
    }
  }
  return reverb::Engine::kFallbackBpm;
}

void ReverbEngineProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
  juce::ScopedNoDenormals noDenormals;
  const int numSamples = buffer.getNumSamples();
  const int numCh = buffer.getNumChannels();
  if (numSamples <= 0 || numCh <= 0)
    return;

  if (mixLock_.isLocked()) {
    const float held = mixLock_.heldMix();
    const float current = apvts_.getRawParameterValue(reverb::ParamIDs::mix)->load();
    if (std::abs(current - held) > 0.0001f)
      mixLock_.capture(current);
  }

  engine_.setParams(readParams());

  const bool clearNow = apvts_.getRawParameterValue(reverb::ParamIDs::clear)->load() >= 0.5f;
  if (clearNow && !lastClear_)
    engine_.triggerClear();
  lastClear_ = clearNow;

  const float* inL = buffer.getReadPointer(0);
  const float* inR = numCh > 1 ? buffer.getReadPointer(1) : inL;
  float* outL = buffer.getWritePointer(0);
  float* outR = numCh > 1 ? buffer.getWritePointer(1) : outL;
  engine_.process(inL, inR, outL, outR, numSamples);
}

juce::AudioProcessorEditor* ReverbEngineProcessor::createEditor() {
  return new ReverbEngineEditor(*this);
}

void ReverbEngineProcessor::getStateInformation(juce::MemoryBlock& destData) {
  destData = reverb::serializeState(apvts_, mixLock_);
}

void ReverbEngineProcessor::setStateInformation(const void* data, int sizeInBytes) {
  reverb::deserializeState(data, sizeInBytes, apvts_, mixLock_);
}

void ReverbEngineProcessor::setMixLockEnabled(bool enabled) {
  if (enabled)
    mixLock_.capture(apvts_.getRawParameterValue(reverb::ParamIDs::mix)->load());
  mixLock_.setLocked(enabled);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new ReverbEngineProcessor();
}
