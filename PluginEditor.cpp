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
    mMetronomeMachineEditor(p.getMetronome(), p.getAPVTS()),tooltipWindow(this,400)
{
    setLookAndFeel(&myUIDIY);
    addAndMakeVisible(mMetronomeMachineEditor);

    setSize (1000, 600);
    
}

AudioPluginAudioProcessorEditor::~AudioPluginAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

//==============================================================================
void AudioPluginAudioProcessorEditor::paint (juce::Graphics& g)
{

}

void AudioPluginAudioProcessorEditor::resized()
{
    auto local = getLocalBounds();

    mMetronomeMachineEditor.setBounds(local);
}

