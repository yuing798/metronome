#pragma once
#include <JuceHeader.h>
#include <cmath>

//此处放置所有模块都需要用到的常量定义
static constexpr int bufferSize{ 1024 };
static constexpr float two_pi{ 2.0f * 3.14159265358979323846f };
static constexpr float pi{ 3.14159265358979323846f };
static constexpr float half_pi{1.57079632679f};
static constexpr float defaultSampleRate{ 44100.0f };
static constexpr float Exp{2.718281828459f};


//节拍器ID
static constexpr const char* MetronomeBpmId = "metronomeBpm";
static constexpr const char* MetronomeGainId = "metronomeGainDB";
static constexpr const char* MetronomeStressToneId = "metronomeStressTone";
static constexpr const char* MetronomeSecondStressToneId = "metronomeSecondStressTone";
static constexpr const char* MetronomeLightToneId{"metronomeLightTone"};
static constexpr const char* MetronomeTimeSigId{"metronomeTimeSig"};
static constexpr const char* MetronomePitchShifterId{"MetronomePitchShifterId"};

static constexpr int beatBlockTimerMs{static_cast<int>(1.0f / 30.0f * 1000.0f)};//节拍器的进度条自带的计时器的响应周期，刷新频率为30Hz

//静态音高偏移器ID
static constexpr const char* StaticPitchShifterOpenId{"StaticPitchShifterOpen"};
static constexpr const char* StaticPitchShifterSemitoneId{"staticPitchShifterSemitone"};
static constexpr const char* StaticPitchShifterCentsId{"staticPitchShifterCents"};

//attachment别名
using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

//用来序列化的ID
static constexpr const char* TotalAppId{"TotalAppId"};
static constexpr const char* UICacheId{"UICacheId"};
static constexpr const char* AudioArrayId{"AudioArrayId"};//用来存储音频数组,因为数组不能直接交给APVTS管理
static constexpr const char* DIYArrayId{"DIYArrayId"};

//这个函数支持中文字符显示
inline juce::String U(const char* str) {
    return juce::String::fromUTF8(str);
}
