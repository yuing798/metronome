#pragma once
#include "constants.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_events/juce_events.h"
#include "juce_graphics/juce_graphics.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include <JuceHeader.h>


struct YColor{
    juce::Colour black = juce::Colours::black;
    juce::Colour shallowGrey = juce::Colour::fromString("#d2cfcfc3");
    juce::Colour midGrey = juce::Colour::fromString("#d2cfcf92");
    juce::Colour drakGrey = juce::Colour::fromString("#d2cfcf3c");
    juce::Colour white = juce::Colours::white;
    juce::Colour greyBlue = juce::Colour::fromString("#6e75ddd8");
    juce::Colour greyGreen = juce::Colour::fromString("#33c5dec6");
    
}ycolor;

struct yLookAndFeel : public juce::LookAndFeel_V4{

    //重写圆形旋钮外观
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                        float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                        juce::Slider& slider) override;

    //重写竖状条形旋钮外观
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
        float sliderPos, float minSliderPos, float maxSliderPos,
        const juce::Slider::SliderStyle style, juce::Slider& slider) override;

};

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

struct rotarySlider : public juce::Slider{

    rotarySlider();
    
};

struct verticalSlider : public juce::Slider{
    verticalSlider();
};
