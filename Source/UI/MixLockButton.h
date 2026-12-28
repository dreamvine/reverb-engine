#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

class MixLockButton : public juce::Component {
public:
  MixLockButton();

  void setLocked(bool locked);
  bool isLocked() const { return button_.getToggleState(); }

  std::function<void(bool)> onToggle;

  void resized() override;

private:
  juce::ToggleButton button_ {"Mix Lock"};
};
