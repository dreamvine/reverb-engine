#include "UI/MixLockButton.h"

MixLockButton::MixLockButton() {
  button_.setClickingTogglesState(true);
  button_.onClick = [this] {
    if (onToggle)
      onToggle(button_.getToggleState());
  };
  addAndMakeVisible(button_);
}

void MixLockButton::setLocked(bool locked) {
  button_.setToggleState(locked, juce::dontSendNotification);
}

void MixLockButton::resized() {
  button_.setBounds(getLocalBounds());
}
