#pragma once
#include <cstddef>
#include <vector>
#include "constants.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_dsp/juce_dsp.h"
#include "mathFunc.h"

class ReSampling{//重采样一般倍数为分数,分数重采样统一先上采样然后下采样
private:
    double sampleRateIn{defaultSampleRate};
    double sampleRateOut{48000};

    int numCoefficients;
    int FIROrders;

    int upSamplingFactor;
    int downSamplingFactor;
    int columns;//每个多相分解分支的系数个数
    std::vector<float> FIRCoefficients;//FIR滤波器系数
    juce::AudioBuffer<float> FIRCoefficientsMatrix;//多相分解的FIR系数矩阵
    juce::AudioBuffer<float> upSamplingBuffer;
    //计算FIR系数，使用sinc函数生成理想低通滤波器的冲激响应，并应用汉宁窗进行加窗处理
    std::vector<float> setFIRCoefficients();

    //将FIR系数填充到多相分解矩阵中，用于多相分解的矩阵
    void setMultiPhaseFIRCoefficientsMatrix(int numPhases);

    juce::AudioBuffer<float> audioPreProcess(juce::AudioBuffer<float> buffer);//数据预处理，使用对称延拓在输入信号两端补点
    juce::AudioBuffer<float> audioPostProcess(juce::AudioBuffer<float> buffer);//数据后处理，截断临时的两侧无用数据

public:

    ReSampling(double srIn, double srOut);
    ~ReSampling() = default;

    juce::AudioBuffer<float> processReSampling(juce::AudioBuffer<float> buffer);
};

//一阶低通滤波器
struct lowPassFilter{
    float b0{1.0f};
    float a1{0.0f};

    float y1{0.0f};//上一个输出样本

    void prepareToPlay(float dampLevel);

    void setValue(float dampLevel);

    float processSample(float inputSample);
};



