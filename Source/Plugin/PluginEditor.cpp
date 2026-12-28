#include "Plugin/PluginEditor.h"

#include "UI/EditorLayout.h"

ReverbEngineEditor::ReverbEngineEditor(ReverbEngineProcessor& pluginProcessor)
    : AudioProcessorEditor(&pluginProcessor), processor_(pluginProcessor) {
  mixLockButton_.setLocked(processor_.mixLock().isLocked());
  mixLockButton_.onToggle = [this](bool locked) { processor_.setMixLockEnabled(locked); };
  addAndMakeVisible(mixLockButton_);

  genericEditor_ = std::make_unique<juce::GenericAudioProcessorEditor>(processor_);
  addAndMakeVisible(*genericEditor_);

  setResizable(true, true);
  setSize(420, 560);
}

void ReverbEngineEditor::paint(juce::Graphics& g) {
  g.fillAll(juce::Colour(0xff1b1d21));
}

void ReverbEngineEditor::resized() {
  auto bounds = getLocalBounds();
  mixLockButton_.setBounds(bounds.removeFromTop(reverb::ui::kMixLockBarHeight).reduced(8, 4));
  if (genericEditor_ != nullptr)
    genericEditor_->setBounds(bounds);
}
