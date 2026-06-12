#include "PluginProcessor.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "metronome.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_graphics/juce_graphics.h"
#include "PluginEditor.h"

//==============================================================================
AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor (
    AudioPluginAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p),
    mMetronomeMachineEditor(p.getMetronome(), p.getAPVTS())
{

    addAndMakeVisible(mMetronomeMachineEditor);

    // 在父组件的构造函数中
    getLookAndFeel().setColour (juce::ComboBox::textColourId, juce::Colours::white); 

    setSize (1000, 600);
    
}

AudioPluginAudioProcessorEditor::~AudioPluginAudioProcessorEditor()
{
}

//==============================================================================
void AudioPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    
}

void AudioPluginAudioProcessorEditor::resized()
{
    auto local = getLocalBounds();

    mMetronomeMachineEditor.setBounds(local);
}

