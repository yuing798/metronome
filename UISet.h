#pragma once
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_events/juce_events.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include <JuceHeader.h>

struct YLabel : public juce::Label
{
    YLabel();
    
};

class YSlider : public juce::Slider{

public:
    YSlider();
};

//经典的音频开启关闭按钮
class PlayStopButton : public juce::ToggleButton
{
public:

    void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};