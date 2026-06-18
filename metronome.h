#pragma once
#include "constants.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_core/juce_core.h"
#include "juce_data_structures/juce_data_structures.h"
#include "juce_events/juce_events.h"
#include "juce_graphics/juce_graphics.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include "UISet.h"
#include <signalsmith-stretch/signalsmith-stretch.h>

//节拍器的遗留问题：;2.音色包未做调整;4.未添加移调器

class metronomeMachineProcessor{

private:
    
    int sampleReadIndex{0};//这个变量需要和上一个变量区分，
    // 因为一个音色文件的采样点总数一般不会占满一个拍子，这个音色文件播放完成就没有节拍器的声音了，等到下一个拍子开始再播放节拍器声音
    double samplesCount{0.0};//这个和atomicSamplesCount的区别是这个变量一直更新，下面那个变量只有当采样点计算积累到一定值后才更新
    
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> 
        smoothedBpm,
        smoothedGainDB,
        smoothedPitchShift
    ;

    int stressID{1};
    int secondStressID{1};
    int lightID{1};
    int timeSigID{1};
    float bpm{0.0f};
    float volume{0.0f};
    float bypassGain{0.0f};
    float pitchShift{0.0f};

    float currentPitchShift{0.0f};

    bool isPlayTone{true};

    double currentSampleRate{defaultSampleRate};
    int numChannels{2};
    float currentGain{1.0f};
    int currentToneIndex{2};
    int currentToneLength{0};
    
    struct ToneBuffer{
        juce::AudioBuffer<float> buffer;
        double sampleRate{defaultSampleRate};
    };

    std::vector<std::shared_ptr<ToneBuffer>> presetTonesLibrary;//保存所有解析完成的预设音色
    std::vector<std::shared_ptr<ToneBuffer>> toneVector{3};//这个是选择好了的强音次强音弱音音色
    juce::AudioProcessorValueTreeState& apvts;//apvts都是设置在全局中的,所以processor和editor都要使用引用

    struct tryListenTimerInfo{
        int index{0};
        int hadWalkedDistance{0};
        bool isPlay{false};
    };

    tryListenTimerInfo tryListenTimer[5];//防止有人连续快速点击出现爆音
    int tryListenTimerIndex{0};

    signalsmith::stretch::SignalsmithStretch<float> pitchShifterStretch;
    juce::AudioBuffer<float> pitchShiftedBuffer;

public:
    std::vector<int> metronomeTimeSigVector;//节拍器拍号状态，比如四四拍就存储{2,0,1,0},八六拍就存储{2,0,0,1,0,0}
    std::atomic<std::shared_ptr<std::vector<int>>> diyVector;//将diy设置的toneVector进行通信

    std::atomic<bool> tryListenTone[3]{0,0,0};

    std::atomic<bool> isSetup{false};//是否在设置界面，设置界面有试听功能
    std::atomic<bool> isOpen{false};
    std::atomic<int> currentBeat{-1};//记录现在在哪一个节拍(最大数值为metronomeTimeSig.size() - 1)
    //-1表示暂停状态
    std::atomic<int> atomicSamplesCount{0};//节拍器的计数器(记录样本数)
    //最大值为sampleRate * 60 / BPM - 1,也就是等到下一拍开始时，这个变量需要归零
    //这个是用来通信绘图的
    double& getSamplesCount(){return samplesCount;}
    int getBeatInterval() const;
    //	这个节拍器中不做juce::FileChooser（文件选择），用户只允许通过comboBox选择程序中的预设音色
    void registerAudioFile();//将**所有音色**注册到程序中

    void resetMetronome();//重置节拍器状态(在手动暂停和进入节拍器设置页面调用)
    void beginMetronome();//开始调用节拍器(在点击播放按钮时调用)

    void updateTimeSigID(int id);//根据拍号的ID进行更新
    static void createParameterLayout(std::vector<std::unique_ptr<juce::RangedAudioParameter>>& parameters);
    //将apvts控制的参数进行全局注册
    void syncParametersFromAPVTS();
    //在每个音频块中调用，将音频线程参数和apvts同步
    void prepareToPlay(double targetSampleRate,int samplesPerBlock);
    //音色文件的采样率和通道数都可能和实际音频流不同，需要根据实际音频流状态进行更新
    void produceMetronome(juce::AudioBuffer<float>& buffer);//音频线程调用，正式启用节拍器，返回一个增益值大小，直接加在原始音频流上面

    void tryListen(juce::AudioBuffer<float>&);//这个是在做音色试听
    void tryListenTimeSig(juce::AudioBuffer<float>&);//这个是在做自定义拍号试听

    explicit metronomeMachineProcessor(juce::AudioProcessorValueTreeState& apvts);
    ~metronomeMachineProcessor();

    std::atomic<bool> isReturnClicked{false};//是否点击了节拍器的返回按键，点击了的话更新拍号逻辑

    void serial(juce::ValueTree&);//保存
    void antiSerial(juce::ValueTree&);//加载
};

class metronomeMachineEditor; // 前向声明

class BeatBlock : public juce::Component, public juce::Timer{//节拍器进度条需要有自己的一套计时器逻辑
private:

    int numBeats{4};

    metronomeMachineProcessor& processor;
    float brightness{1.0f};//拍子颜色的亮度,1.0表示和原始亮度相同
    
public:
    int& getNumBeats(){return numBeats;}
    void resized() override;//组件布局(已完成)
    void paint(juce::Graphics& g) override;//绘制颜色(已完成)
    void timerCallback() override;
    std::vector<juce::Rectangle<float>> beatRects;

    explicit BeatBlock(metronomeMachineProcessor& p);

};

class DIYArea : public juce::Component{//这地方是试听专用区域，不提供bpm和音量改动功能

private:
    metronomeMachineProcessor& processor;

    std::array<juce::Colour, 4> colorArray{juce::Colours::green,juce::Colours::orange,juce::Colours::red,ycolor.midGrey};

    PlayStopButton mPlayStopButton;
    plusAndMinusButton mPlusAndMinusButton;
        
    std::vector<juce::Rectangle<float>> beatRects;//存储每个拍子对应的矩形位置
    std::array<noneButton,16> buttons;

    int numBeats{4};//现在有几拍，默认四拍
    yTextButton tipButton{"?"};//鼠标悬停显示说明
    juce::Rectangle<int> DIYBeatBlock;

public:
    std::vector<int> toneVector{0,0,0,0};//储存音色索引，2为红色，代表强拍，3为灰色，代表不发声
    void resized() override;
    void paint(juce::Graphics& g) override;
    explicit DIYArea(metronomeMachineProcessor&);

    void saveDIYVector();//保存自定义的音色数组，在返回的时候调用
};

class MetronomeSetupBlock : public juce::Component{//节拍器的设置界面

private:
    juce::AudioProcessorValueTreeState& apvts;
    metronomeMachineProcessor& processor;//引用音频线程是为了试听功能

    yTextButton returnButton{U("返回")};

    yComboBox stressComboBox;
    yComboBox secondStressBox;
    yComboBox lightBox;
    yComboBox timeSigBox;

    YLabel stressLabel{U("强音")};
    YLabel secondStressLabel{U("次强音")};
    YLabel lightLabel{U("弱音")};
    YLabel timeSigLabel{U("拍号")};

    yTextButton tryListenButtons[3]{U("试听"),U("试听"),U("试听")};

    juce::Rectangle<int> DIYRect;

    std::unique_ptr<ComboBoxAttachment> stressAttachment;
    std::unique_ptr<ComboBoxAttachment> secondStressAttachment;
    std::unique_ptr<ComboBoxAttachment> lightAttachment;
    std::unique_ptr<ComboBoxAttachment> timeSigAttachment;

public:
    DIYArea myDIYArea;

    void resized() override;
    yTextButton& getReturnButton(){return returnButton;}
    yComboBox& getTimeSigBox(){return timeSigBox;}
    
    explicit MetronomeSetupBlock(
        juce::AudioProcessorValueTreeState& apvts,
        metronomeMachineProcessor &
    );
    ~MetronomeSetupBlock() = default;

    void setDIYVisible();//设置diy区域的可见状态
};

class metronomeMachineEditor : public juce::Component
{
private:

    PlayStopButton openCloseButton;//打开应用时节拍器必定关闭，不用参与apvts管理


    yTextButton setupButton{"metronome setup"};

    YLabel volumeLabel{"volume"};
    YLabel bpmLabel{"bpm"};
    YLabel pitchShiftLabel{"pitch-shift"};

    verticalSlider volumeSlider;
    verticalSlider bpmSlider;
    verticalSlider pitchShiftSlider;

    std::unique_ptr<SliderAttachment> gainDBAttachment;
    std::unique_ptr<SliderAttachment> bpmAttachment;
    std::unique_ptr<SliderAttachment> pitchShiftAttachment;

    juce::AudioProcessorValueTreeState& apvts;
    metronomeMachineProcessor& processor;
    BeatBlock mBeatBlock;
    MetronomeSetupBlock mMetronomeSetupBlock;

public:

    void resized() override;//组件布局(已完成)
    void paint(juce::Graphics& g) override;//(已完成)
    void setup(bool setupState);//进入节拍器设置页面（点击打开一个新页面）
    // （设置音色和拍号），进入设置页面时节拍器自动停止（这个时候全部音频停止）

    void resetMetronome();
    explicit metronomeMachineEditor(metronomeMachineProcessor& p, juce::AudioProcessorValueTreeState& apvts);
    ~metronomeMachineEditor() = default;

    void updateBeatBlockState();

};


