#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

class GateReverbEngine
{
public:
    GateReverbEngine() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    struct Parameters
    {
        float highPassHz = 120.0f;
        float lowPassHz  = 12000.0f;
        bool  gateOn     = true;
        float gateThreshDb = -24.0f;
        float gateHoldMs   = 250.0f;
        float gateReleaseMs = 600.0f;
        float preDelayMs = 20.0f;
        float sizePct    = 75.0f;
        float decaySec   = 2.8f;
        float dampPct    = 50.0f;
        float mixPct     = 35.0f;
    };

    void updateParameters(const Parameters& params);
    void process(juce::AudioBuffer<float>& buffer);

    float getInputLevelL() const noexcept  { return inputLevelL.load(); }
    float getInputLevelR() const noexcept  { return inputLevelR.load(); }
    float getOutputLevelL() const noexcept { return outputLevelL.load(); }
    float getOutputLevelR() const noexcept { return outputLevelR.load(); }
    float getGateEnvelope() const noexcept { return gateEnvVisual.load(); }

private:
    double sampleRate = 44100.0;
    int maxBlockSize = 512;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelayL { 48000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelayR { 48000 };

    juce::dsp::StateVariableTPTFilter<float> hpFilterL;
    juce::dsp::StateVariableTPTFilter<float> hpFilterR;
    juce::dsp::StateVariableTPTFilter<float> lpFilterL;
    juce::dsp::StateVariableTPTFilter<float> lpFilterR;

    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> wetBuffer;

    // Gate state
    bool gateEnabled = true;
    float gateThresholdLin = 0.063f;
    int holdTimeSamples = 11025;
    float releaseCoeff = 0.999f;
    float attackCoeff = 0.9f;

    int holdCounter = 0;
    float gateGain = 1.0f;
    float detectorEnv = 0.0f;

    // Smoothed parameters
    juce::SmoothedValue<float> smoothedPreDelaySamples;
    juce::SmoothedValue<float> smoothedMix;
    juce::SmoothedValue<float> smoothedGateBypass;

    // Metering atomics
    std::atomic<float> inputLevelL  { 0.0f };
    std::atomic<float> inputLevelR  { 0.0f };
    std::atomic<float> outputLevelL { 0.0f };
    std::atomic<float> outputLevelR { 0.0f };
    std::atomic<float> gateEnvVisual { 0.0f };
};
