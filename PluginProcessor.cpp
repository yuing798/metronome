#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "metronome.h"
#include "constants.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include <vector>
#include <chrono>
//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
        #if ! JucePlugin_IsMidiEffect
        #if ! JucePlugin_IsSynth
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        #endif
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
        #endif
        ),
        apvts(*this, //apvts的生命周期和插件处理器绑定
            nullptr, //撤销记录管理器
            "Parameters", //根节点标签名
            createParameterLayout()),
        mMetronomeMachineProcessor(apvts)
                        
{

}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

//==============================================================================
//提供参数清单
juce::AudioProcessorValueTreeState::ParameterLayout
    AudioPluginAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    metronomeMachineProcessor::createParameterLayout(parameters);

    return { parameters.begin(), parameters.end() };
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    inputNumChannels  = getTotalNumInputChannels();
    outputNumChannels = getTotalNumOutputChannels();
    mCurrentSampleRate = sampleRate; //保存当前采样率

    mMetronomeMachineProcessor.prepareToPlay(sampleRate,outputNumChannels);
    smoothedMetronomeVolume.reset(mCurrentSampleRate,0.05);
}


//核心音频流函数 ！ ！ ！
void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    
    auto numSamples = buffer.getNumSamples();

    juce::ScopedNoDenormals noDenormals;//我也不知道这一行是干嘛用的，反正不能删除
    if(smoothedMetronomeVolume.getTargetValue() == 0.0f && smoothedMetronomeVolume.getCurrentValue() < 0.01f) return;

    mMetronomeMachineProcessor.produceMetronome(buffer);

    if(mMetronomeMachineProcessor.isOpen.load()){        
        smoothedMetronomeVolume.setTargetValue(1.0f);
    }else{
        smoothedMetronomeVolume.setTargetValue(0.0f);   
    }

    for(int index = 0;index < numSamples; index++){
        float currentVolume = smoothedMetronomeVolume.getNextValue();
        for(int channel = 0; channel < buffer.getNumChannels(); channel++){
            auto* channelData = buffer.getWritePointer(channel);
            channelData[index] *= currentVolume;
        }
    }
}

void AudioPluginAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}
//==============================================================================


//下面那些函数不要动!
//下面那些函数不要动!!
//下面那些函数不要动!!!
//下面那些函数不要动!!!!
//下面那些函数不要动!!!!!
//下面那些函数不要动!!!!!!
//下面那些函数不要动!!!!!!!
//下面那些函数不要动!!!!!!!!
//下面那些函数不要动!!!!!!!!!
//下面那些函数不要动!!!!!!!!!!
//下面那些函数不要动!!!!!!!!!!!
//下面那些函数不要动!!!!!!!!!!!!
//下面那些函数不要动!!!!!!!!!!!!!
//下面那些函数不要动!!!!!!!!!!!!!!
//下面那些函数不要动!!!!!!!!!!!!!!!
//下面那些函数不要动!!!!!!!!!!!!!!!!

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

//当用户保存 DAW 工程或保存预设时调用，你应该在这里将插件的参数状态保存到 destData 中
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

//加载缓存的插件参数状态，当用户加载 DAW 工程或预设时调用，你应该在这里从 data 中恢复插件的参数状态
void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (
        getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName (
        apvts.state.getType())){
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
        }
        
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}

//==============================================================================
bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor (*this);
}
