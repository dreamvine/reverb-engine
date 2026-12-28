#include "Plugin/State.h"

#include "Engine/Engine.h"
#include "Engine/ModeDef.h"
#include "Plugin/MixLock.h"
#include "Plugin/Parameters.h"

namespace reverb {
namespace {

constexpr const char* kRootTag = "ReverbEngineState";

void writeFloat(juce::XmlElement& parent, const char* tag, float value) {
  auto* child = parent.createNewChildElement(tag);
  child->setAttribute("value", value);
}

void writeString(juce::XmlElement& parent, const char* tag, const juce::String& value) {
  auto* child = parent.createNewChildElement(tag);
  child->setAttribute("name", value);
}

float readFloat(const juce::XmlElement& parent, const char* tag, float fallback) {
  if (auto* child = parent.getChildByName(tag))
    return static_cast<float>(child->getDoubleAttribute("value", fallback));
  return fallback;
}

juce::String readName(const juce::XmlElement& parent, const char* tag, const juce::String& fallback) {
  if (auto* child = parent.getChildByName(tag))
    return child->getStringAttribute("name", fallback);
  return fallback;
}

void setFloatParam(juce::AudioProcessorValueTreeState& apvts, const char* id, float value) {
  if (auto* param = apvts.getParameter(id))
    param->setValueNotifyingHost(param->convertTo0to1(value));
}

void setChoiceByName(juce::AudioProcessorValueTreeState& apvts, const char* id, const juce::String& name) {
  if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id))) {
    const int index = choice->choices.indexOf(name);
    if (index >= 0)
      choice->setValueNotifyingHost(choice->convertTo0to1(static_cast<float>(index)));
  }
}

} // namespace

juce::MemoryBlock serializeState(juce::AudioProcessorValueTreeState& apvts, const MixLock& mixLock) {
  juce::XmlElement root(kRootTag);
  root.setAttribute("version", 1);

  writeFloat(root, ParamIDs::mix, apvts.getRawParameterValue(ParamIDs::mix)->load());
  writeFloat(root, ParamIDs::width, apvts.getRawParameterValue(ParamIDs::width)->load());
  writeFloat(root, ParamIDs::delayMs, apvts.getRawParameterValue(ParamIDs::delayMs)->load());

  const int syncIndex = static_cast<int>(apvts.getRawParameterValue(ParamIDs::delaySync)->load());
  const juce::StringArray syncNames {"Msec", "Note", "Dotted", "Triplet"};
  writeString(root, ParamIDs::delaySync, syncNames[juce::jlimit(0, 3, syncIndex)]);

  const int noteIndex = static_cast<int>(apvts.getRawParameterValue(ParamIDs::delayNote)->load());
  writeString(root, ParamIDs::delayNote, Engine::delayNoteName(noteIndex));

  writeFloat(root, ParamIDs::warp, apvts.getRawParameterValue(ParamIDs::warp)->load());
  writeFloat(root, ParamIDs::feedback, apvts.getRawParameterValue(ParamIDs::feedback)->load());
  writeFloat(root, ParamIDs::density, apvts.getRawParameterValue(ParamIDs::density)->load());
  writeFloat(root, ParamIDs::modRate, apvts.getRawParameterValue(ParamIDs::modRate)->load());
  writeFloat(root, ParamIDs::modDepth, apvts.getRawParameterValue(ParamIDs::modDepth)->load());
  writeFloat(root, ParamIDs::lowCut, apvts.getRawParameterValue(ParamIDs::lowCut)->load());
  writeFloat(root, ParamIDs::highCut, apvts.getRawParameterValue(ParamIDs::highCut)->load());

  const int modeIndex = static_cast<int>(apvts.getRawParameterValue(ParamIDs::mode)->load());
  writeString(root, ParamIDs::mode, modeName(static_cast<Mode>(juce::jlimit(0, 2, modeIndex))));

  auto* lock = root.createNewChildElement("mixLock");
  lock->setAttribute("enabled", mixLock.isLocked() ? 1 : 0);

  juce::MemoryBlock block;
  const auto xml = root.toString();
  block.append(xml.toRawUTF8(), xml.getNumBytesAsUTF8());
  return block;
}

bool deserializeState(const void* data, int sizeInBytes, juce::AudioProcessorValueTreeState& apvts, MixLock& mixLock) {
  if (data == nullptr || sizeInBytes <= 0)
    return false;

  const auto xmlText = juce::String::fromUTF8(static_cast<const char*>(data), sizeInBytes);
  auto xml = juce::parseXML(xmlText);
  if (xml == nullptr || !xml->hasTagName(kRootTag))
    return false;

  const bool locked = mixLock.isLocked();
  const float heldMix = apvts.getRawParameterValue(ParamIDs::mix)->load();

  setFloatParam(apvts, ParamIDs::mix, readFloat(*xml, ParamIDs::mix, 50.0f));
  setFloatParam(apvts, ParamIDs::width, readFloat(*xml, ParamIDs::width, 100.0f));
  setFloatParam(apvts, ParamIDs::delayMs, readFloat(*xml, ParamIDs::delayMs, 250.0f));
  setChoiceByName(apvts, ParamIDs::delaySync, readName(*xml, ParamIDs::delaySync, "Msec"));
  setChoiceByName(apvts, ParamIDs::delayNote, readName(*xml, ParamIDs::delayNote, "1/4"));
  setFloatParam(apvts, ParamIDs::warp, readFloat(*xml, ParamIDs::warp, 50.0f));
  setFloatParam(apvts, ParamIDs::feedback, readFloat(*xml, ParamIDs::feedback, 60.0f));
  setFloatParam(apvts, ParamIDs::density, readFloat(*xml, ParamIDs::density, 50.0f));
  setFloatParam(apvts, ParamIDs::modRate, readFloat(*xml, ParamIDs::modRate, 0.25f));
  setFloatParam(apvts, ParamIDs::modDepth, readFloat(*xml, ParamIDs::modDepth, 25.0f));
  setFloatParam(apvts, ParamIDs::lowCut, readFloat(*xml, ParamIDs::lowCut, 120.0f));
  setFloatParam(apvts, ParamIDs::highCut, readFloat(*xml, ParamIDs::highCut, 8000.0f));

  const auto mode = juce::String(modeName(modeFromName(readName(*xml, ParamIDs::mode, "FastCloud").toRawUTF8())));
  setChoiceByName(apvts, ParamIDs::mode, mode);

  if (auto* lock = xml->getChildByName("mixLock"))
    mixLock.setLocked(lock->getIntAttribute("enabled", 0) != 0);

  if (locked) {
    mixLock.capture(heldMix);
    setFloatParam(apvts, ParamIDs::mix, heldMix);
    mixLock.setLocked(true);
  }

  return true;
}

} // namespace reverb
