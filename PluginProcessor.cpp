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
    outputNumChannels = getTotalNumOutputChannels();
    mCurrentSampleRate = sampleRate;

    mMetronomeMachineProcessor.prepareToPlay(sampleRate,outputNumChannels);
}


//核心音频流函数 ！ ！ ！
void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{

    juce::ScopedNoDenormals noDenormals;//我也不知道这一行是干嘛用的，反正不能删除

    mMetronomeMachineProcessor.produceMetronome(buffer);
}

void AudioPluginAudioProcessor::releaseResources()
{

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
    // std::unique_ptr<juce::XmlElement> xml (state.createXml());
    // copyXmlToBinary (*xml, destData);

    //创建一个内存输出流，直接绑定到 JUCE 的 destData 上
    juce::MemoryOutputStream stream (destData, false);
    
    //用 writeToStream 把整棵树压缩成纯二进制写进去
    state.writeToStream (stream);
}

//加载缓存的插件参数状态，当用户加载 DAW 工程或预设时调用，你应该在这里从 data 中恢复插件的参数状态
void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // std::unique_ptr<juce::XmlElement> xmlState (
    //     getXmlFromBinary (data, sizeInBytes));

    // if (xmlState != nullptr && xmlState->hasTagName (
    //     apvts.state.getType())){
    //         apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
    //     }
        
    // 1. 🌟 核心：直接读取纯二进制数据流
    juce::MemoryInputStream stream (data, static_cast<size_t> (sizeInBytes), false);

    // 2. 🌟 逆向恢复：直接从流里读取并重建整个 ValueTree
    auto loadedTree = juce::ValueTree::readFromStream (stream);

    if (loadedTree.isValid() && loadedTree.hasType (apvts.state.getType()))
    {
        apvts.replaceState (loadedTree);

        // 3. 【照常】：拔出你的自定义数组
        // if (apvts.state.hasProperty ("myCustomBeatPattern")) { /* 恢复数组逻辑 */ }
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
