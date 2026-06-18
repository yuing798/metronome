#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "juce_core/juce_core.h"
#include "juce_data_structures/juce_data_structures.h"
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

//代码变量——》二进制:序列化:保存
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree appTree(TotalAppId);//总根节点
    appTree.appendChild(apvts.copyState(), nullptr);
    juce::ValueTree audioArrayTree(AudioArrayId);
    appTree.appendChild(audioArrayTree, nullptr);
    mMetronomeMachineProcessor.serial(audioArrayTree);

    juce::MemoryOutputStream stream(destData,false);
    appTree.writeToStream(stream);
}

//二进制——》代码变量:反序列化:加载
void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
        
    //读取纯二进制数据流
    juce::MemoryInputStream stream (data, static_cast<size_t> (sizeInBytes), false);

    //读取并重建整个 ValueTree
    auto appTree = juce::ValueTree::readFromStream (stream);

    if (appTree.isValid())
    {
        auto apvtsTree = appTree.getChildWithName(apvts.state.getType());
        if(apvtsTree.isValid()) apvts.replaceState(apvtsTree);

        auto audioArrayTree = appTree.getChildWithName(AudioArrayId);
        if(audioArrayTree.isValid()){
            mMetronomeMachineProcessor.antiSerial(audioArrayTree);
        }
    }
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
