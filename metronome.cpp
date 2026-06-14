#include "metronome.h"
#include "BinaryData.h"
#include "UISet.h"
#include "constants.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_audio_formats/juce_audio_formats.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_core/juce_core.h"
#include "juce_core/system/juce_PlatformDefs.h"
#include "juce_events/juce_events.h"
#include "juce_graphics/juce_graphics.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "mathFunc.h"
#include "table.h"
#include <JuceHeader.h>
#include <cmath>
#include <memory>
#include <string>
#include <vector>
#include "dspFilters.h"

metronomeMachineEditor::metronomeMachineEditor(metronomeMachineProcessor& p, juce::AudioProcessorValueTreeState& apvts)
    : apvts(apvts), processor(p), mBeatBlock(p, *this), mMetronomeSetupBlock(apvts)
{
    addAndMakeVisible(openCloseButton);
    addAndMakeVisible(bpmSlider);
    addAndMakeVisible(bpmLabel);
    addAndMakeVisible(pitchShiftLabel);
    addAndMakeVisible(pitchShiftSlider);
    addAndMakeVisible(volumeSlider);
    addAndMakeVisible(volumeLabel);
    addAndMakeVisible(setupButton);
    addAndMakeVisible(mBeatBlock);
    mMetronomeSetupBlock.setVisible(false);
    addChildComponent(mMetronomeSetupBlock);

    volumeLabel.setText("volume", juce::dontSendNotification);
    pitchShiftLabel.setText("pitchShift",juce::dontSendNotification);
    bpmLabel.setText("bpm", juce::dontSendNotification);

    openCloseButton.onClick = [this] {
        auto isOpenState = openCloseButton.getToggleState();
        processor.isOpen.store(isOpenState);//isOpen是用来通信的
        if(isOpenState){
            mBeatBlock.startTimerHz(30);
            processor.beginMetronome();
        }else{
            resetMetronome();
            processor.resetMetronome();
        } //计时器的开关状态和节拍器开启关闭同步
    };

    setupButton.onClick = [this]{       
        setup(true);
        processor.isOpen.store(false);//进入设置界面节拍器强制停止，但是退出设置界面节拍器还是停止，除非手动开启
        openCloseButton.setToggleState(false,juce::dontSendNotification);
        resetMetronome();
        processor.resetMetronome();
    };

    mMetronomeSetupBlock.getReturnButton().onClick = [this]{
        setup(false);
    };
    bpmAttachment = std::make_unique<SliderAttachment>(
        apvts,
        MetronomeBpmId,
        bpmSlider
    );

    gainDBAttachment = std::make_unique<SliderAttachment>(
        apvts,
        MetronomeGainId,
        volumeSlider
    );

    pitchShiftAttachment = std::make_unique<SliderAttachment>(
        apvts,
        MetronomePitchShifterId,
        pitchShiftSlider
    );

    mMetronomeSetupBlock.getTimeSigBox().onChange = [this]{
        updateBeatBlockState();
    };
    updateBeatBlockState();

}

void metronomeMachineEditor::resetMetronome(){
    mBeatBlock.stopTimer();
    mBeatBlock.repaint();
}

void metronomeMachineEditor::updateBeatBlockState(){
    switch(mMetronomeSetupBlock.getTimeSigBox().getSelectedId()){
        case 1:
            mBeatBlock.getNumBeats() = 2;
            break;
        case 2:
            mBeatBlock.getNumBeats() = 3;
            break;
        case 3:
            mBeatBlock.getNumBeats() = 4;
            break;
        case 4:
            mBeatBlock.getNumBeats() = 6;
            break;
        default:
            break;
    }
    mBeatBlock.resized();
}


void metronomeMachineEditor::resized(){

    auto local = getLocalBounds();
    auto width = local.getWidth();
    auto height = local.getHeight();
    auto sliderHeight = height * 0.6667f;

    auto setupRect = local;
    mMetronomeSetupBlock.setBounds(setupRect);

    auto sliderRect = local.removeFromTop(sliderHeight);//上面三分之二为滑块区

    juce::Rectangle<float> pitchShiftRect;
    juce::Rectangle<float> bpmRect;
    juce::Rectangle<float> volumeRect;

    auto slideLength = width / 7.0f;//每次切下来七分之一的长度
    sliderRect.removeFromLeft(slideLength);
    pitchShiftRect = sliderRect.removeFromLeft(slideLength).toFloat();
    sliderRect.removeFromLeft(slideLength);
    bpmRect = sliderRect.removeFromLeft(slideLength).toFloat();
    sliderRect.removeFromLeft(slideLength);
    volumeRect = sliderRect.removeFromLeft(slideLength).toFloat();

    volumeLabel.setBounds(volumeRect.removeFromBottom(40.0f).reduced(5.0f).toNearestInt());
    bpmLabel.setBounds(bpmRect.removeFromBottom(40.0f).reduced(5.0f).toNearestInt());
    pitchShiftLabel.setBounds(pitchShiftRect.removeFromBottom(40.0f).reduced(5.0f).toNearestInt());

    pitchShiftSlider.setBounds(pitchShiftRect.toNearestInt());
    bpmSlider.setBounds(bpmRect.toNearestInt());
    volumeSlider.setBounds(volumeRect.toNearestInt());

    auto openAndProcessBarRectHeight = (height - sliderHeight) * 0.5f;
    auto openAndProcessBarRect = local.removeFromTop(openAndProcessBarRectHeight);
    openAndProcessBarRect.removeFromLeft(slideLength);
    openCloseButton.setBounds(openAndProcessBarRect.removeFromLeft(openAndProcessBarRectHeight).reduced(8.0f));
    openAndProcessBarRect.removeFromRight(slideLength);
    auto beatRect = openAndProcessBarRect.reduced(15.0f);
    mBeatBlock.setBounds(beatRect);

    setupButton.setBounds(10,height - 50,100,40);
    
}

void metronomeMachineEditor::paint(juce::Graphics& g){

    g.setColour(ycolor.shallowGrey);
    g.fillAll();

}

void metronomeMachineEditor::setup(bool setupState){

    //设置界面其他的组件都变成不可见
    openCloseButton.setVisible(!setupState);
    bpmSlider.setVisible(!setupState);
    bpmLabel.setVisible(!setupState);
    pitchShiftLabel.setVisible(!setupState);
    pitchShiftSlider.setVisible(!setupState);
    volumeSlider.setVisible(!setupState);
    volumeLabel.setVisible(!setupState);
    setupButton.setVisible(!setupState);
    mBeatBlock.setVisible(!setupState);

    mMetronomeSetupBlock.setVisible(setupState);
    processor.isSetup.store(setupState);

}

int metronomeMachineEditor::getBeatInterval(){
    return static_cast<int>(60.0f/apvts.getRawParameterValue(MetronomeBpmId)->load() * processor.getSampleRate());
}

BeatBlock::BeatBlock(metronomeMachineProcessor& p,metronomeMachineEditor& e)
    :processor(p), editor(e){
    
}

void BeatBlock::resized(){

    auto bounds = getLocalBounds();
    
    float beatLength = static_cast<float>(bounds.getWidth()) / numBeats;//每个拍子矩形的长度

    beatRects.clear();

    for(int i = 0; i < numBeats; i++){

        auto singleBeatRect = bounds.removeFromLeft(beatLength).toFloat();
        //每个拍子的区域，包括空白区域和实际区域
        singleBeatRect.removeFromLeft(3.0f);//每个拍子矩形之间的空白区域
        auto eachBeatRect = singleBeatRect;//每个拍子的实际区域
        beatRects.push_back(eachBeatRect);

    }
}

void BeatBlock::paint(juce::Graphics& g){
    //下面绘制节拍器进度条矩形
    auto baseBeatColour = ycolor.drakGrey;
    for(int index = 0; index < numBeats; index++){
        if(index == processor.currentBeat.load()){
            g.setColour(baseBeatColour.withBrightness(brightness));
            g.fillRect(beatRects[index]);//如果运行到这一拍亮度会发生改变
        }else{
            g.setColour(baseBeatColour);
            g.fillRect(beatRects[index]);
        }
    }
}

void BeatBlock::timerCallback(){

    int currentBeat = processor.atomicSamplesCount.load();
    int beatSamplesInterval = editor.getBeatInterval();
    
    currentBeat = currentBeat % beatSamplesInterval;  

    float brightIndex = static_cast<float>(currentBeat) / static_cast<float>(beatSamplesInterval);

    brightness = 2.0f - 1.35f * brightIndex;

    //不需要在这个节拍结束后把亮度重置，因为在paint()函数中到达下一拍后直接使用原始的颜色

    repaint();
}

MetronomeSetupBlock::MetronomeSetupBlock(juce::AudioProcessorValueTreeState& apvts)
    :apvts(apvts){

    addAndMakeVisible(stressLabel);
    addAndMakeVisible(stressComboBox);
    addAndMakeVisible(secondStressLabel);
    addAndMakeVisible(secondStressBox);
    addAndMakeVisible(lightLabel);
    addAndMakeVisible(lightBox);
    addAndMakeVisible(timeSigLabel);
    addAndMakeVisible(timeSigBox);

    addAndMakeVisible(returnButton);
    addAndMakeVisible(stressTryListenButton);
    addAndMakeVisible(secondStressTryListenButton);
    addAndMakeVisible(lightTryListenButton);

    stressLabel.setText(U("强音"), juce::dontSendNotification);
    secondStressLabel.setText(U("次强音"), juce::dontSendNotification);
    lightLabel.setText(U("弱音"), juce::dontSendNotification);
    timeSigLabel.setText(U("拍号"), juce::dontSendNotification);

    const juce::StringArray toneNames {
        "Agogo", "Castanets", "close hat", "drum brush",
        "kick drum", "woodblock", "xylophone2"
    };
    for (int i = 0; i < toneNames.size(); ++i) {
        stressComboBox.addItem(toneNames[i], i + 1);
        secondStressBox.addItem(toneNames[i], i + 1);
        lightBox.addItem(toneNames[i], i + 1);
    }

    stressComboBox.setSelectedId(1);
    secondStressBox.setSelectedId(1);
    lightBox.setSelectedId(1);

    juce::StringArray timeSigNames{
        "2/4","3/4","4/4","6/8"
    };
    for(int i = 0; i < timeSigNames.size(); i++){
        timeSigBox.addItem(timeSigNames[i], i + 1);
    }
    timeSigBox.setSelectedId(1);

    stressAttachment = std::make_unique<ComboBoxAttachment>(
        apvts,
        MetronomeStressToneId,
        stressComboBox
    );

    secondStressAttachment = std::make_unique<ComboBoxAttachment>(
        apvts,
        MetronomeSecondStressToneId,
        secondStressBox
    );

    lightAttachment = std::make_unique<ComboBoxAttachment>(
        apvts,
        MetronomeLightToneId,
        lightBox
    );

    timeSigAttachment = std::make_unique<ComboBoxAttachment>(
        apvts,
        MetronomeTimeSigId,
        timeSigBox
    );

}

void MetronomeSetupBlock::resized(){

    auto local = getLocalBounds();
    auto height = local.getHeight();
    auto slideHeight = local.getHeight() * 0.1666667f;//切为六等分

    returnButton.setBounds(10,height - 50,100,40);;

    auto stressRect = local.removeFromTop(slideHeight).reduced(15.0f);
    auto secondStressRect = local.removeFromTop(slideHeight).reduced(15.0f);
    auto lightRect = local.removeFromTop(slideHeight).reduced(15.0f);
    auto timeSigRect = local.removeFromTop(slideHeight).reduced(15.0f);
    DIYRect = local.removeFromTop(slideHeight).reduced(15.0f);

    stressRect.removeFromTop(30.0f);
    stressRect.removeFromLeft(50.0f);
    stressRect.removeFromRight(50.0f);
    
    secondStressRect.removeFromTop(30.0f);
    secondStressRect.removeFromLeft(50.0f);
    secondStressRect.removeFromRight(50.0f);

    lightRect.removeFromTop(30.0f);
    lightRect.removeFromLeft(50.0f);
    lightRect.removeFromRight(50.0f);

    timeSigRect.removeFromTop(30.0f);
    timeSigRect.removeFromLeft(50.0f);
    timeSigRect.removeFromRight(50.0f);

    DIYRect.removeFromTop(30.0f);
    DIYRect.removeFromLeft(50.0f);
    DIYRect.removeFromRight(50.0f);


    stressLabel.setBounds(stressRect.removeFromLeft(80));
    stressComboBox.setBounds(stressRect.removeFromLeft(250));
    stressRect.removeFromLeft(10);
    stressTryListenButton.setBounds(stressRect.removeFromLeft(60));

    secondStressLabel.setBounds(secondStressRect.removeFromLeft(80));
    secondStressBox.setBounds(secondStressRect.removeFromLeft(250));
    secondStressRect.removeFromLeft(10);
    secondStressTryListenButton.setBounds(secondStressRect.removeFromLeft(60));

    lightLabel.setBounds(lightRect.removeFromLeft(80));
    lightBox.setBounds(lightRect.removeFromLeft(250));
    lightRect.removeFromLeft(10);
    lightTryListenButton.setBounds(lightRect.removeFromLeft(60));

    timeSigLabel.setBounds(timeSigRect.removeFromLeft(80));
    timeSigBox.setBounds(timeSigRect.removeFromLeft(250));
}

metronomeMachineProcessor::metronomeMachineProcessor(juce::AudioProcessorValueTreeState& apvts)
    :
    apvts(apvts)
{
    registerAudioFile();
}

void metronomeMachineProcessor::registerAudioFile(){
    juce::AudioFormatManager formatManager;//检查格式(.wav或者.mp3)
    formatManager.registerBasicFormats();

    struct resourceItem{
        const char* audioName;
        size_t size;
    };

    using namespace BinaryData;

    std::vector<resourceItem> resourceList{
        {Agogo_wav,Agogo_wavSize},
        {Castanets_wav,Castanets_wavSize},
        {close_hat_wav,close_hat_wavSize},
        {Drum_Brush_Kit_wav,Drum_Brush_Kit_wavSize},
        {kick_drum_wav,kick_drum_wavSize},
        {Woodblock_wav,Woodblock_wavSize},
        {Xylophone2_wav,Xylophone2_wavSize}
    };//节拍器的预设音色

    for(auto& resource : resourceList){

        auto inputStream = std::make_unique<juce::MemoryInputStream>(
            resource.audioName, 
            resource.size, 
            false);//bool值指明拷贝变量还是引用变量
            //包装二进制数据
        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor(std::move(inputStream)));
        //移交管理权给格式化读取器

        if(reader != nullptr){
            jassert(reader != nullptr);
            auto tone = std::make_unique<ToneBuffer>();
            tone->sampleRate = reader->sampleRate;
            tone->buffer.setSize(reader->numChannels, reader->lengthInSamples);
            reader->read(
                &tone->buffer,
                0,
                reader->lengthInSamples,
                0,
                true,
                false);
            presetTonesLibrary.push_back(std::move(tone));
        }
    }

}

void metronomeMachineProcessor::createParameterLayout(std::vector<std::unique_ptr<juce::RangedAudioParameter>>& parameters){
    parameters.push_back(std::make_unique<juce::AudioParameterInt>(
        MetronomeBpmId,
        MetronomeBpmId,
        20,
        300,
        60
    ));

    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(
        MetronomeGainId,
        MetronomeGainId,
        juce::NormalisableRange<float>(-20.0f,6.0f,0.1f),
        0.0f
    ));

    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        MetronomeStressToneId,
        MetronomeStressToneId,
        juce::StringArray{"Agogo","Castanets","close hat","drum brush",
            "kick drum","woodblock","xylophone2"},
        5
    ));

    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        MetronomeSecondStressToneId,
        MetronomeSecondStressToneId,
        juce::StringArray{"Agogo","Castanets","close hat","drum brush",
            "kick drum","woodblock","xylophone2"},
        5
    ));

    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        MetronomeLightToneId,
        MetronomeLightToneId,
        juce::StringArray{"Agogo","Castanets","close hat","drum brush",
            "kick drum","woodblock","xylophone2"},
        5
    ));

    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        MetronomeTimeSigId,
        MetronomeTimeSigId,
        juce::StringArray{"2/4","3/4","4/4","6/8"},
        2
    ));
}

void metronomeMachineProcessor::prepareToPlay(double targetSampleRate,int targetChannels){

    auto originSampleRate = presetTonesLibrary[0]->sampleRate;
    currentSampleRate = targetSampleRate;
    
    

    smoothedBpm.reset(currentSampleRate,0.05);
    smoothedGainDB.reset(currentSampleRate,0.05);
    

    for(auto& toneBuffer : presetTonesLibrary){
        if(originSampleRate != targetSampleRate){
            ReSampling reSampling(originSampleRate,targetSampleRate);
            //反正采样率都一样，直接共用就可以了
            toneBuffer->sampleRate = targetSampleRate;
            toneBuffer->buffer = reSampling.processReSampling(toneBuffer->buffer);
        }
    }
    toneVector[0] = presetTonesLibrary[apvts.getRawParameterValue(MetronomeLightToneId)->load()].get();
    toneVector[1] = presetTonesLibrary[apvts.getRawParameterValue(MetronomeSecondStressToneId)->load()].get();
    toneVector[2] = presetTonesLibrary[apvts.getRawParameterValue(MetronomeStressToneId)->load()].get();
    updateTimeSigID(apvts.getRawParameterValue(MetronomeTimeSigId)->load());

    resetMetronome();
    isSetup.store(false);

    smoothedBpm.setCurrentAndTargetValue(apvts.getRawParameterValue(MetronomeBpmId)->load());
    smoothedGainDB.setTargetValue(apvts.getRawParameterValue(MetronomeGainId)->load());
    currentGain = juce::Decibels::decibelsToGain(apvts.getRawParameterValue(MetronomeGainId)->load());
}

void metronomeMachineProcessor::resetMetronome(){
    isOpen.store(false);
    samplesCount = 0.0;
    sampleReadIndex = 0;
    currentBeat.store(-1);
    isPlayTone = false;
    currentToneLength = toneVector[currentToneIndex]->buffer.getNumSamples();
}

void metronomeMachineProcessor::beginMetronome(){
    currentBeat.store(0);
    isPlayTone = true;
    samplesCount = 0.0;
    sampleReadIndex = 0;
    currentToneLength = toneVector[currentToneIndex]->buffer.getNumSamples();
    currentToneIndex = 2;
}

void metronomeMachineProcessor::produceMetronome(juce::AudioBuffer<float>& buffer){

    int numSamples = buffer.getNumSamples();
    
    syncParametersFromAPVTS();

    for(int sampleIndex = 0; sampleIndex < numSamples; sampleIndex++){
        float currentBpm = smoothedBpm.getNextValue();//现在的bpm大小
        float currentGainDB = smoothedGainDB.getNextValue();//现在的音量增益
        if(smoothedGainDB.isSmoothing()) currentGain = juce::Decibels::decibelsToGain(currentGainDB);//对数运算太伤cpu性能了
        int currentBeatIndex = currentBeat.load();//现在在第几拍
        
        //计算每一拍的起点相互间隔了多少个样本
        float beatSamplesInterval = static_cast<float>(currentSampleRate) * 60.0f / currentBpm;
        
        if(samplesCount >= beatSamplesInterval){
            samplesCount = std::fmod(samplesCount,beatSamplesInterval);
            
            currentBeatIndex++;
            currentBeatIndex = currentBeatIndex % metronomeTimeSigVector.size();
            currentBeat.store(currentBeatIndex);

            currentToneIndex = metronomeTimeSigVector[currentBeatIndex];
            currentToneLength = toneVector[currentToneIndex]->buffer.getNumSamples();

            isPlayTone = true;
            sampleReadIndex = 0;//这个变量直接归零的原因是音色包的长度一定比beatSamplesInterval短
        }
        //下一拍开始时回到原点附近
        //不使用整数取模以及不使用直接归零的原因是防止节拍器变化速度不统一，以防每拍的时间差距有微弱的听感差别

        if(sampleReadIndex >= currentToneLength){
            isPlayTone = false;
        }

        float sample = 0.0f;
        if(isPlayTone){
            auto* toneData = toneVector[currentToneIndex]->buffer.getReadPointer(0);
            sample = toneData[sampleReadIndex];
            sampleReadIndex++;
        }
        for(int channel = 0; channel < numChannels; channel++){
            auto* originChannelData = buffer.getWritePointer(channel);
            originChannelData[sampleIndex] += sample * currentGain;
        }

        if(samplesCount > static_cast<int>(currentSampleRate/30.0)){
            atomicSamplesCount.store(samplesCount);//30Hz发送一次通信绘图请求
        }
        samplesCount++;
    }
}

void metronomeMachineProcessor::syncParametersFromAPVTS(){
    if(auto* bpm = apvts.getRawParameterValue(MetronomeBpmId))
        smoothedBpm.setTargetValue(bpm->load());       
    if(auto* gainDB = apvts.getRawParameterValue(MetronomeGainId))
        smoothedGainDB.setTargetValue(gainDB->load());
    if(auto* stress = apvts.getRawParameterValue(MetronomeStressToneId)){
        int nowStressID = stress->load();
        if(nowStressID != stressID) toneVector[2] = presetTonesLibrary[nowStressID].get();
        stressID = nowStressID;
    }
        
    if(auto* secondStress = apvts.getRawParameterValue(MetronomeSecondStressToneId)){
        int now2stressID = secondStress->load();
        if(now2stressID != secondStressID) toneVector[1] = presetTonesLibrary[now2stressID].get();
        secondStressID = now2stressID;
    }
        
    if(auto* light = apvts.getRawParameterValue(MetronomeLightToneId)){
        int nowLightID = light->load();
        if(nowLightID !=lightID) toneVector[0] = presetTonesLibrary[nowLightID].get();
        lightID = nowLightID;
    }
        
    if(auto* timeSig = apvts.getRawParameterValue(MetronomeTimeSigId)){
        int nowTimeSigID = timeSig->load();
        if(nowTimeSigID != preTimeSigID) updateTimeSigID(nowTimeSigID);
        preTimeSigID = nowTimeSigID;
    }
        
}

void metronomeMachineProcessor::updateTimeSigID(int id){
    //反正在暂停状态才会更新，我为什么要管他是不是在processBlock中分配内存
    switch(id){
        case 0:
            metronomeTimeSigVector.resize(2);
            metronomeTimeSigVector = {2,0};
            break;
        case 1:
            metronomeTimeSigVector.resize(3);
            metronomeTimeSigVector = {2,0,0};
            break;
        case 2:
            metronomeTimeSigVector.resize(4);
            metronomeTimeSigVector = {2,0,1,0};
            break;
        case 3:
            metronomeTimeSigVector.resize(6);
            metronomeTimeSigVector = {2,0,0,1,0,0};
            break;
        default:
            break;
    }
}
