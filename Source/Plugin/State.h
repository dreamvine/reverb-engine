#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace reverb {

class MixLock;

juce::MemoryBlock serializeState(juce::AudioProcessorValueTreeState& apvts, const MixLock& mixLock);
bool deserializeState(const void* data, int sizeInBytes, juce::AudioProcessorValueTreeState& apvts, MixLock& mixLock);

} // namespace reverb
