#include "metronome.h"
#include "BinaryData.h"
#include "UISet.h"
#include "constants.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_audio_formats/juce_audio_formats.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_audio_processors_headless/juce_audio_processors_headless.h"
#include "juce_core/juce_core.h"
#include "juce_core/system/juce_PlatformDefs.h"
#include "juce_data_structures/juce_data_structures.h"
#include "juce_events/juce_events.h"
#include "juce_graphics/juce_graphics.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "mathFunc.h"
#include "table.h"
#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "dspFilters.h"

metronomeMachineEditor::metronomeMachineEditor(metronomeMachineProcessor& p, juce::AudioProcessorValueTreeState& apvts)
    : apvts(apvts), processor(p), mBeatBlock(p), mMetronomeSetupBlock(apvts,p)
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
        openCloseButton.setToggleState(false,juce::dontSendNotification);
        processor.isOpen.store(false);
        resetMetronome();
        processor.resetMetronome();
    };

    mMetronomeSetupBlock.getReturnButton().onClick = [this]{
        setup(false);
        
        mMetronomeSetupBlock.myDIYArea.saveDIYVector();
        updateBeatBlockState();//改为返回时再更新主界面的beat数目
        processor.isReturnClicked.store(true);
    };//因为设置界面本质是节拍器主页面的子组件，二者不是平行状态，所以把返回按键放在主界面的构造函数中比较合适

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
    updateBeatBlockState();

}

void metronomeMachineEditor::resetMetronome(){
    mBeatBlock.stopTimer();
    mBeatBlock.repaint();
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

BeatBlock::BeatBlock(metronomeMachineProcessor& p)
    :processor(p){
    
}

void BeatBlock::resized(){

    auto bounds = getLocalBounds();
    
    float beatLength = static_cast<float>(bounds.getWidth()) / numBeats;//每个拍子矩形的长度

    beatRects.clear();

    for(int i = 0; i < numBeats; i++){

        auto singleBeatRect = bounds.removeFromLeft(beatLength).toFloat();
        //每个拍子的区域，包括空白区域和实际区域
        singleBeatRect.removeFromLeft(3.0f);//每个拍子矩形之间的空白区域
        beatRects.push_back(singleBeatRect);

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
    int beatSamplesInterval = processor.getBeatInterval();
    
    currentBeat = currentBeat % beatSamplesInterval;  

    float brightIndex = static_cast<float>(currentBeat) / static_cast<float>(beatSamplesInterval);

    brightness = 2.0f - 1.35f * brightIndex;

    //不需要在这个节拍结束后把亮度重置，因为在paint()函数中到达下一拍后直接使用原始的颜色

    repaint();
}

MetronomeSetupBlock::MetronomeSetupBlock(juce::AudioProcessorValueTreeState& apvts,metronomeMachineProcessor& p)
    :apvts(apvts),processor(p),myDIYArea(p){

    addAndMakeVisible(stressLabel);
    addAndMakeVisible(stressComboBox);
    addAndMakeVisible(secondStressLabel);
    addAndMakeVisible(secondStressBox);
    addAndMakeVisible(lightLabel);
    addAndMakeVisible(lightBox);
    addAndMakeVisible(timeSigLabel);
    addAndMakeVisible(timeSigBox);

    addAndMakeVisible(returnButton);

    addChildComponent(myDIYArea);

    
    for(int index = 0; index < 3; index++){
        addAndMakeVisible(tryListenButtons[index]);
        tryListenButtons[index].onClick = [this,index](){
            processor.tryListenTone[index].store(true);
        };
    }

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
        "2/4","3/4","4/4","6/8",U("自定义")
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
    

    timeSigBox.onChange = [this]{
        
        setDIYVisible();
    };

    setDIYVisible();

}

void MetronomeSetupBlock::setDIYVisible(){
    if(timeSigBox.getSelectedId() == 5){//如果是自定义状态
        myDIYArea.setVisible(true);
    }else{
        myDIYArea.setVisible(false);
    }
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
        case 5:
            mBeatBlock.getNumBeats() = static_cast<int>( mMetronomeSetupBlock.myDIYArea.toneVector.size());
            break;
        default:
            break;
    }
    mBeatBlock.resized();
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
    DIYRect = local.removeFromTop(slideHeight).reduced(10.0f);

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

    DIYRect.removeFromLeft(20.0f);
    DIYRect.removeFromRight(20.0f);

    myDIYArea.setBounds(DIYRect);

    stressLabel.setBounds(stressRect.removeFromLeft(80));
    stressComboBox.setBounds(stressRect.removeFromLeft(250));
    stressRect.removeFromLeft(10);
    tryListenButtons[2].setBounds(stressRect.removeFromLeft(60));

    secondStressLabel.setBounds(secondStressRect.removeFromLeft(80));
    secondStressBox.setBounds(secondStressRect.removeFromLeft(250));
    secondStressRect.removeFromLeft(10);
    tryListenButtons[1].setBounds(secondStressRect.removeFromLeft(60));

    lightLabel.setBounds(lightRect.removeFromLeft(80));
    lightBox.setBounds(lightRect.removeFromLeft(250));
    lightRect.removeFromLeft(10);
    tryListenButtons[0].setBounds(lightRect.removeFromLeft(60));

    timeSigLabel.setBounds(timeSigRect.removeFromLeft(80));
    timeSigBox.setBounds(timeSigRect.removeFromLeft(250));
}
DIYArea::DIYArea(metronomeMachineProcessor& p)
    :processor(p){
    addAndMakeVisible(mPlayStopButton);
    addAndMakeVisible(mPlusAndMinusButton.yPlusButton);
    addAndMakeVisible(mPlusAndMinusButton.yMinusButton);
    addAndMakeVisible(tipButton);
    for(int i = 0; i < 16; i++){
        addAndMakeVisible(buttons[i]);

        buttons[i].onClick = [this,i](){
            toneVector[i] ++;
            if(toneVector[i] > 3){
                toneVector[i] -= 4;
            }
        };
    }

    tipButton.setTooltip (U("点击改变矩形颜色：\n红色:强音\n橙色:次强音\n绿色:弱音\n灰色:不发声\n加减号:改变小节拍数"));

    mPlusAndMinusButton.yPlusButton.onClick = [this](){
        if(numBeats == 16){//最高设定为16拍
            return;
        }
        numBeats++;
        toneVector.push_back(0);//新拍子默认为弱音
        resized();
        repaint();
    };
    mPlusAndMinusButton.yMinusButton.onClick = [this](){
        if(numBeats == 2){//最少设定为2拍
            return;
        }
        numBeats--;
        toneVector.pop_back();
        resized();
        repaint();
    };
    // processor.diyVector.store(std::make_shared<std::vector<int>>(toneVector));//在构造函数中先赋值，防止空指针崩溃
    if(auto ptr = processor.diyVector.load()){
        toneVector = *ptr;
        numBeats = static_cast<int>(toneVector.size());
    }
}

void DIYArea::resized(){
    auto local = getLocalBounds();
    
    auto height = local.getHeight();
    
    DIYBeatBlock = local.removeFromTop(height * 0.5f);//上面一半的区域给人看

    auto width = local.getWidth();

    auto tempBeatBlock = DIYBeatBlock;//防止对原有矩形破坏性操作
    auto beatLength = width * 1.0f / numBeats;
    beatRects.clear();
    for(int i = 0; i < numBeats; i++){

        auto eachBeatRect = tempBeatBlock.removeFromLeft(beatLength).toFloat();
        eachBeatRect.removeFromLeft(3.0f);
        beatRects.push_back(eachBeatRect);
        buttons[i].setBounds(eachBeatRect.toNearestInt());
    }

    // 把超出 numBeats 的按钮全部隐藏/归零，防止旧布局残留导致点击越界
    for(int i = numBeats; i < 16; i++){
        buttons[i].setBounds(0, 0, 0, 0);
    }

    auto buttonHeight = local.getHeight();
    float x1_3 = width * 0.33333f;//三分之一的位置放置减号
    float x1_2 = width * 0.5f;//二分之一的位置放置播放按钮
    float x2_3 = width * 0.66667f;//三分之二的位置放置加号

    mPlusAndMinusButton.yMinusButton.setBounds(
        local.getX() + x1_3 - buttonHeight * 0.5f,
        local.getY(),
        buttonHeight,
        buttonHeight//这玩意绝逼是正方形的
    );
    mPlusAndMinusButton.yPlusButton.setBounds(
        local.getX() + x2_3 - buttonHeight * 0.5f,
        local.getY(),
        buttonHeight,
        buttonHeight
    );
    mPlayStopButton.setBounds(
        local.getX() + x1_2 - buttonHeight * 0.5f,
        local.getY(),
        buttonHeight,
        buttonHeight
    );
    tipButton.setBounds(local.removeFromRight(buttonHeight).reduced(3.0f));
}

void DIYArea::paint(juce::Graphics& g){

    if(beatRects.size() != static_cast<size_t>(numBeats)) return;//防止resized()还没被调用时越界崩溃

    for(int i = 0; i < numBeats; i++){
        g.setColour(colorArray[toneVector[i]]);//记住colorArray的索引从0开始，而toneVector[i]可以取值到-1
        g.fillRect(beatRects[i]);
    }

}

void DIYArea::saveDIYVector(){//按下返回按钮的时候调用
    processor.diyVector.store(std::make_shared<std::vector<int>>(toneVector));
}

metronomeMachineProcessor::metronomeMachineProcessor(juce::AudioProcessorValueTreeState& apvts)
    :
    apvts(apvts)
{
    registerAudioFile();
    if(!diyVector.load())
        diyVector.store(std::make_shared<std::vector<int>>(std::vector<int>{0,0,0,0}));
}
metronomeMachineProcessor::~metronomeMachineProcessor(){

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

    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(
        MetronomePitchShifterId,
        MetronomePitchShifterId,
        juce::NormalisableRange<float>(-12.0f,12.0f,0.5f),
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
        juce::StringArray{"2/4","3/4","4/4","6/8",U("自定义")},
        2
    ));
}

void metronomeMachineProcessor::prepareToPlay(double targetSampleRate,int samplesPerBlock){

    auto originSampleRate = presetTonesLibrary[0]->sampleRate;
    currentSampleRate = targetSampleRate;
    
    smoothedBpm.reset(currentSampleRate,0.05);
    smoothedGainDB.reset(currentSampleRate,0.05);
    smoothedPitchShift.reset(currentSampleRate,0.05);

    for(auto& toneBuffer : presetTonesLibrary){
        if(originSampleRate != targetSampleRate){
            ReSampling reSampling(originSampleRate,targetSampleRate);
            //反正采样率都一样，直接共用就可以了
            toneBuffer->sampleRate = targetSampleRate;
            toneBuffer->buffer = reSampling.processReSampling(toneBuffer->buffer);
        }
    }

    syncParametersFromAPVTS();
    resetMetronome();

    timeSigID = apvts.getRawParameterValue(MetronomeTimeSigId)->load();
    updateTimeSigID(timeSigID);

    int blockSamples = static_cast<int>(targetSampleRate  * 0.024);
    int intervalSamples = blockSamples / 4;//窗函数的步长

    pitchShifterStretch.configure(numChannels, blockSamples, intervalSamples);
    pitchShiftedBuffer.setSize(numChannels, samplesPerBlock, false, true);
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
    // currentToneIndex = 2;//加入了自定义逻辑后，第一个音不一定是强拍
    currentToneIndex = metronomeTimeSigVector[currentBeat.load()];
    currentToneLength = toneVector[currentToneIndex]->buffer.getNumSamples();
    
    isOpen.store(true);
}

void metronomeMachineProcessor::produceMetronome(juce::AudioBuffer<float>& buffer){

    int numSamples = buffer.getNumSamples();
    
    syncParametersFromAPVTS();

    if(isSetup.load()){//试听逻辑

        tryListen(buffer);
        return;
    }

    if(!isOpen.load()) return;


    for(int sampleIndex = 0; sampleIndex < numSamples; sampleIndex++){
        float currentBpm = smoothedBpm.getNextValue();//现在的bpm大小
        float currentGainDB = smoothedGainDB.getNextValue();//现在的音量增益
        if(smoothedGainDB.isSmoothing()) currentGain = juce::Decibels::decibelsToGain(currentGainDB);//对数运算太伤cpu性能了
        currentPitchShift = smoothedPitchShift.getNextValue();

        int currentBeatIndex = currentBeat.load();//现在在第几拍
        
        //计算每一拍的起点相互间隔了多少个样本
        float beatSamplesInterval = static_cast<float>(currentSampleRate) * 60.0f / currentBpm;
        
        if(samplesCount >= beatSamplesInterval){
            samplesCount = std::fmod(samplesCount,beatSamplesInterval);
            
            currentBeatIndex++;
            currentBeatIndex = currentBeatIndex % metronomeTimeSigVector.size();
            currentBeat.store(currentBeatIndex);

            currentToneIndex = metronomeTimeSigVector[currentBeatIndex];
            if(currentToneIndex != 3){
                currentToneLength = toneVector[currentToneIndex]->buffer.getNumSamples();
            }else{
                currentToneLength = 0;
            }

            isPlayTone = true;
            sampleReadIndex = 0;//这个变量直接归零的原因是音色包的长度一定比beatSamplesInterval短
        }
        //下一拍开始时回到原点附近
        //不使用整数取模以及不使用直接归零的原因是防止节拍器变化速度不统一，以防每拍的时间差距有微弱的听感差别

        if(sampleReadIndex >= currentToneLength){
            isPlayTone = false;
        }

        float sample = 0.0f;
        if(isPlayTone && (currentToneIndex!= 3)){//3代表不发声
            auto* toneData = toneVector[currentToneIndex]->buffer.getReadPointer(0);
            sample = toneData[sampleReadIndex];
            sampleReadIndex++;
        }
        for(int channel = 0; channel < numChannels; channel++){
            auto* originChannelData = buffer.getWritePointer(channel);
            originChannelData[sampleIndex] = sample * currentGain;
            // originChannelData[sampleIndex] *= (1.0f - currentBypassGain);
        }

        if(samplesCount > static_cast<int>(currentSampleRate/30.0)){
            atomicSamplesCount.store(samplesCount);//30Hz发送一次通信绘图请求
        }
        samplesCount++;
    }

    
    pitchShifterStretch.setTransposeSemitones(currentPitchShift);

    pitchShifterStretch.process(
        buffer.getArrayOfReadPointers(), 
        numSamples,
        pitchShiftedBuffer.getArrayOfWritePointers(), 
        numSamples
    );

    for(int ch = 0; ch < numChannels; ch++){
        std::copy(
            pitchShiftedBuffer.getReadPointer(ch),
            pitchShiftedBuffer.getReadPointer(ch) + numSamples,
            buffer.getWritePointer(ch)
        );
    }
}

void metronomeMachineProcessor::tryListen(juce::AudioBuffer<float>& buffer){

    int numSamples = buffer.getNumSamples();

    int toneLength[3];//每一种音色的长度

    for(int i = 0; i < 3; i++){
        toneLength[i] = toneVector[i]->buffer.getNumSamples();
    }//每种音色包的长度

    for(int sampleIndex = 0; sampleIndex < numSamples; sampleIndex++){

        float gain{0.0f};

        for(int toneIndex = 0; toneIndex < 3; toneIndex++){//弱音，次强音，强音
            if(tryListenTone[toneIndex].load()){

                tryListenTone[toneIndex].store(false);//这个变量和UI界面的按钮通信

                tryListenTimer[tryListenTimerIndex].index = toneIndex;
                tryListenTimer[tryListenTimerIndex].hadWalkedDistance = 0;//复用槽时必须归零，防止残余值越界
                tryListenTimer[tryListenTimerIndex].isPlay = true;//这个变量只作用在DSP循环中

                tryListenTimerIndex++;
                tryListenTimerIndex = tryListenTimerIndex % 5;//循环缓冲区维护
            }
        }
        for(int i = 0; i < 5; i++){//把5个通道的增益叠加到最终增益上面
            if(tryListenTimer[i].isPlay){
                auto* toneData = toneVector[tryListenTimer[i].index]->buffer.getReadPointer(0);
                gain += toneData[tryListenTimer[i].hadWalkedDistance];

                tryListenTimer[i].hadWalkedDistance++;
                if(tryListenTimer[i].hadWalkedDistance >= toneLength[tryListenTimer[i].index]){
                    tryListenTimer[i].hadWalkedDistance = 0;
                    tryListenTimer[i].isPlay = false;
                }
            }


        }

        for(int ch = 0; ch < buffer.getNumChannels(); ch++){
            auto* channelData = buffer.getWritePointer(ch);
            channelData[sampleIndex] += gain;
        }
    }
}

void metronomeMachineProcessor::tryListenTimeSig(juce::AudioBuffer<float>& buffer){

}

void metronomeMachineProcessor::syncParametersFromAPVTS(){

    bpm = apvts.getRawParameterValue(MetronomeBpmId)->load();
    smoothedBpm.setTargetValue(bpm);

    volume = apvts.getRawParameterValue(MetronomeGainId)->load();
    smoothedGainDB.setTargetValue(volume);
    currentGain = juce::Decibels::decibelsToGain(volume);

    pitchShift = apvts.getRawParameterValue(MetronomePitchShifterId)->load();
    smoothedPitchShift.setTargetValue(pitchShift);

    stressID = apvts.getRawParameterValue(MetronomeStressToneId)->load();
    toneVector[2] = presetTonesLibrary[stressID];

    secondStressID = apvts.getRawParameterValue(MetronomeSecondStressToneId)->load();
    toneVector[1] = presetTonesLibrary[secondStressID];

    lightID = apvts.getRawParameterValue(MetronomeLightToneId)->load();
    toneVector[0] = presetTonesLibrary[lightID];

    auto nowTimeSigID = apvts.getRawParameterValue(MetronomeTimeSigId)->load();
    if(nowTimeSigID != timeSigID){
        updateTimeSigID(nowTimeSigID);
        timeSigID = nowTimeSigID;
    }
    if(isReturnClicked.load()){
        isReturnClicked.store(false);
        updateTimeSigID(timeSigID);
    }
        
}

int metronomeMachineProcessor::getBeatInterval() const{
    return static_cast<int>(60.0f/bpm*currentSampleRate);
}

void metronomeMachineProcessor::updateTimeSigID(int id){
    //反正在暂停状态才会更新，我为什么要管他是不是在processBlock中分配内存
    switch(id){
        case 0:
            metronomeTimeSigVector = {2,0};
            break;
        case 1:
            metronomeTimeSigVector = {2,0,0};
            break;
        case 2:
            metronomeTimeSigVector = {2,0,1,0};
            break;
        case 3:
            metronomeTimeSigVector = {2,0,0,1,0,0};
            break;
        case 4:
            if(!diyVector.load()) break;//空指针保护
            metronomeTimeSigVector = *diyVector.load();
            break;

        default:
            break;
    }
}

void metronomeMachineProcessor::serial(juce::ValueTree& tree){
    juce::MemoryBlock vectorBytes;
    auto vec = diyVector.load();
    vectorBytes.append(vec->data(), vec->size() * sizeof(int));
    tree.setProperty(DIYArrayId, vectorBytes, nullptr);
}

void metronomeMachineProcessor::antiSerial(juce::ValueTree& tree){
    if(tree.hasProperty(DIYArrayId)){
        auto vectorBytes = tree.getProperty(DIYArrayId).getBinaryData();
        auto totalInts = vectorBytes->getSize() / sizeof(int);
        std::vector<int> mVector;
        mVector.resize(totalInts);
        vectorBytes->copyTo(mVector.data(), 0, vectorBytes->getSize());
        diyVector.store(std::make_shared<std::vector<int>>(std::move(mVector)));

    }
}