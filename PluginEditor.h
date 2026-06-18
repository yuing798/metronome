#pragma once
//该文件定义插件的用户界面类，包含了插件的外观和交互功能实现
#include "PluginProcessor.h"
#include "UISet.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "constants.h"
#include "metronome.h"

//==============================================================================
class AudioPluginAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    //禁止隐式转换
    explicit AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor&);
    ~AudioPluginAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:

    AudioPluginAudioProcessor& processorRef;

    metronomeMachineEditor mMetronomeMachineEditor;//节拍器
    YLookAndFeel myUIDIY;

    juce::TooltipWindow tooltipWindow;//悬停说明
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessorEditor)
};
