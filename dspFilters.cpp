#include "dspFilters.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "mathFunc.h"
#include <algorithm>

ReSampling::ReSampling(double srIn, double srOut)
    :sampleRateIn(srIn),sampleRateOut(srOut)
{

    int gcdNum = gcd(static_cast<int>(sampleRateIn),static_cast<int>(sampleRateOut));

    upSamplingFactor = static_cast<int>(sampleRateOut) / gcdNum;
    downSamplingFactor = static_cast<int>(sampleRateIn) / gcdNum;

    //多相分解的原理这个高速滤波器拆成 L 个并行的子滤波器，所以直接设定为上采样倍数
    //而下采样倍数控制多相分解的选择分支，m = (k * 下采样倍数) % 上采样倍数
    //系数个数乘以64的原因是防止上采样倍数太小，比如48000——》96000
    //这样只需要2倍上采样，但是如果FIR系数个数为2,那就和普通的线性插值没啥区别了，
    //会造成严重的高频衰减
    int rows = upSamplingFactor;//多相分解支路数一般等于上采样倍数
    //系数越多，计算精度越高，反正重采样逻辑不会在processBlock中执行，那当然是尽可能高最好
    numCoefficients = rows * 64 ;//滤波器系数一般为奇数，为了防止半数的影响
    FIROrders = numCoefficients - 1;

    FIRCoefficients = setFIRCoefficients();//设置FIR滤波器系数

    setMultiPhaseFIRCoefficientsMatrix(rows);
}

//计算FIR系数，使用sinc函数生成理想低通滤波器的冲激响应，并应用汉宁窗进行加窗处理
std::vector<float> ReSampling::setFIRCoefficients(){

    //滤波器的阶数定义为滤波器差分方程中最大延迟的样本数
    std::vector<float> coefficients;
    coefficients.resize(numCoefficients, 0.0f);
    //阶数等于系数个数-1

    for(int index = 0; index < numCoefficients;index++){
        coefficients[index] = sinc(static_cast<float>(index - static_cast<float>(FIROrders) / 2));
    }//sinc函数的傅里叶变化为矩形窗，是理想的低通滤波器的冲激响应
    //这里让sinc函数进行时移，目的是保证因果性
    juce::dsp::WindowingFunction<float> window{static_cast<size_t>(numCoefficients), juce::dsp::WindowingFunction<float>::hann};
    window.multiplyWithWindowingTable(coefficients.data(), static_cast<size_t>(numCoefficients));
    //加窗是为了抑制sinc函数的旁瓣，减少频谱泄漏对过采样性能的影响

    return coefficients;
}

//将FIR系数填充到多相分解矩阵中，用于多相分解的矩阵
void ReSampling::setMultiPhaseFIRCoefficientsMatrix(int numPhases){
    int rows = numPhases;
    columns = static_cast<int>(numCoefficients / numPhases);//每个分支的系数个数
    FIRCoefficientsMatrix.setSize(
        numPhases, 
        columns);
    for(int phase = 0; phase < rows; phase++){
        auto* phaseFirBuffer = FIRCoefficientsMatrix.getWritePointer(phase);
        for(int column = 0; column < columns; column++){
            phaseFirBuffer[column] = FIRCoefficients[column * rows + phase];
            //矩阵形状
            // 0  4  8  ......
            // 1  5  9  ......
            // 2  6  10 ......
            // 3  7  11 ......
        }
    }
}

juce::AudioBuffer<float> ReSampling::audioPreProcess(juce::AudioBuffer<float> buffer){

    int numCompensate = static_cast<int>(FIROrders / 2) + 1;

    juce::AudioBuffer<float> tempBuffer = buffer;
    buffer.setSize(
        buffer.getNumChannels(), 
        buffer.getNumSamples() + numCompensate * 2,
        false,//因为数组的前后都必须要填充，所以索性直接把原数据全部归零
        true,
        false
    );

    for(int channel = 0; channel < buffer.getNumChannels(); channel++){
        auto* channelData = buffer.getWritePointer(channel);
        std::copy(
            tempBuffer.getReadPointer(channel),
            tempBuffer.getReadPointer(channel) + buffer.getNumSamples() , //std::copy要求左闭右开区间
            channelData + numCompensate
        );
        for(int index = 0; index < numCompensate; index++){
            channelData[numCompensate - 1 - index] = channelData[numCompensate + index];
            channelData[numCompensate + buffer.getNumSamples() + index] = channelData[numCompensate + buffer.getNumSamples() - 1 - index]; 
        }//对称延拓
    }
    return buffer;
}

juce::AudioBuffer<float> ReSampling::processReSampling(juce::AudioBuffer<float> buffer){

    juce::AudioBuffer<float> preBuffer = audioPreProcess(buffer);

    juce::AudioBuffer<float> outputBuffer;
    outputBuffer.setSize(
        preBuffer.getNumChannels(), 
        static_cast<int>(preBuffer.getNumSamples() * upSamplingFactor / downSamplingFactor) + 1
    );
    for(int channel = 0; channel < preBuffer.getNumChannels(); channel++){

        auto* channelData = outputBuffer.getWritePointer(channel);
        auto* originChannelData = preBuffer.getReadPointer(channel);

        for(int index =0; index < outputBuffer.getNumSamples(); index++){

            int alpha = (downSamplingFactor * index) % upSamplingFactor;
            int belta =static_cast<int>(downSamplingFactor * index / upSamplingFactor); 
            auto* phaseFirBuffer = FIRCoefficientsMatrix.getReadPointer(alpha);
            float outputSample = 0.0f;

            for(int j =0; j < columns; j++){
                outputSample +=phaseFirBuffer[j] * originChannelData[columns + belta - j];
                //这里的columns是为了防止采样到负数索引
            }
            channelData[index] = outputSample;
        }
    }   
    return audioPostProcess(outputBuffer);
}


juce::AudioBuffer<float> ReSampling::audioPostProcess(juce::AudioBuffer<float> buffer){

    juce::AudioBuffer<float> tempBuffer;
    tempBuffer = buffer;
    int cancelSamples = static_cast<int>(FIROrders / 2 * upSamplingFactor / downSamplingFactor) + 1;
    buffer.setSize(
        buffer.getNumChannels(), 
        buffer.getNumSamples() - 2 * (cancelSamples)
    );
    for(int channel = 0; channel < buffer.getNumChannels(); channel++){
        auto* originChannelData = tempBuffer.getReadPointer(channel);
        auto* outputChannelData = buffer.getWritePointer(channel);

        std::copy(originChannelData + cancelSamples,originChannelData + buffer.getNumSamples() - cancelSamples,outputChannelData);
    }
    return buffer;
}

void lowPassFilter::prepareToPlay(float dampLevel){
    a1 = -dampLevel;
    b0 = 1.0f - dampLevel;
}

void lowPassFilter::setValue(float dampLevel){
    prepareToPlay(dampLevel);
}

float lowPassFilter::processSample(float inputSample){
    float outputSample = b0 * inputSample - a1 * y1;
    y1 = outputSample;
    return outputSample;
}