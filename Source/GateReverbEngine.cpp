#include "GateReverbEngine.h"
#include <cmath>
#include <algorithm>

void GateReverbEngine::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate > 0.0 ? spec.sampleRate : 44100.0;
    maxBlockSize = static_cast<int>(spec.maximumBlockSize);

    juce::dsp::ProcessSpec monoSpec { sampleRate, spec.maximumBlockSize, 1 };

    const int maxDelaySamples = static_cast<int>(sampleRate * 0.25) + 64;
    preDelayL.setMaximumDelayInSamples(maxDelaySamples);
    preDelayR.setMaximumDelayInSamples(maxDelaySamples);
    preDelayL.prepare(monoSpec);
    preDelayR.prepare(monoSpec);

    hpFilterL.prepare(monoSpec);
    hpFilterR.prepare(monoSpec);
    hpFilterL.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    hpFilterR.setType(juce::dsp::StateVariableTPTFilterType::highpass);

    lpFilterL.prepare(monoSpec);
    lpFilterR.prepare(monoSpec);
    lpFilterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    lpFilterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);

    reverb.prepare(spec);
    wetBuffer.setSize(2, std::max(maxBlockSize, 2048));

    smoothedPreDelaySamples.reset(sampleRate, 0.02);
    smoothedMix.reset(sampleRate, 0.02);
    smoothedGateBypass.reset(sampleRate, 0.015);

    attackCoeff = std::exp(-1.0f / (0.002f * static_cast<float>(sampleRate)));

    reset();
}

void GateReverbEngine::reset()
{
    preDelayL.reset();
    preDelayR.reset();
    hpFilterL.reset();
    hpFilterR.reset();
    lpFilterL.reset();
    lpFilterR.reset();
    reverb.reset();
    wetBuffer.clear();

    holdCounter = 0;
    gateGain = 0.0f;
    detectorEnv = 0.0f;

    inputLevelL.store(0.0f);
    inputLevelR.store(0.0f);
    outputLevelL.store(0.0f);
    outputLevelR.store(0.0f);
    gateEnvVisual.store(0.0f);
}

void GateReverbEngine::updateParameters(const Parameters& p)
{
    const float hp = juce::jlimit(20.0f, 2000.0f, p.highPassHz);
    const float lp = juce::jlimit(1000.0f, 20000.0f, p.lowPassHz);

    hpFilterL.setCutoffFrequency(hp);
    hpFilterR.setCutoffFrequency(hp);
    lpFilterL.setCutoffFrequency(lp);
    lpFilterR.setCutoffFrequency(lp);

    const float preDelaySamples = (juce::jlimit(0.0f, 200.0f, p.preDelayMs) / 1000.0f) * static_cast<float>(sampleRate);
    smoothedPreDelaySamples.setTargetValue(preDelaySamples);

    // Map size (0-100%) and decay (0.1-10s) to JUCE Reverb roomSize (0.0 - 0.99)
    const float sizeNorm = juce::jlimit(0.0f, 1.0f, p.sizePct / 100.0f);
    const float decayNorm = juce::jlimit(0.0f, 1.0f, (p.decaySec - 0.1f) / 9.9f);
    const float roomSize = juce::jlimit(0.05f, 0.99f, 0.35f * sizeNorm + 0.64f * std::pow(decayNorm, 0.6f));
    const float damping  = juce::jlimit(0.0f, 1.0f, p.dampPct / 100.0f);

    juce::dsp::Reverb::Parameters revParams;
    revParams.roomSize   = roomSize;
    revParams.damping    = damping;
    revParams.wetLevel   = 1.0f;
    revParams.dryLevel   = 0.0f;
    revParams.width      = 1.0f;
    revParams.freezeMode = 0.0f;
    reverb.setParameters(revParams);

    smoothedMix.setTargetValue(juce::jlimit(0.0f, 1.0f, p.mixPct / 100.0f));

    gateEnabled = p.gateOn;
    smoothedGateBypass.setTargetValue(gateEnabled ? 1.0f : 0.0f);
    gateThresholdLin = juce::Decibels::decibelsToGain(juce::jlimit(-60.0f, 0.0f, p.gateThreshDb));
    holdTimeSamples = static_cast<int>((juce::jlimit(10.0f, 1000.0f, p.gateHoldMs) / 1000.0f) * sampleRate);

    const float relSec = juce::jlimit(0.01f, 2.0f, p.gateReleaseMs / 1000.0f);
    releaseCoeff = std::exp(-4.6f / (relSec * static_cast<float>(sampleRate)));
}

void GateReverbEngine::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    if (wetBuffer.getNumSamples() < numSamples)
        wetBuffer.setSize(2, numSamples, false, false, true);

    const float* inL = buffer.getReadPointer(0);
    const float* inR = numChannels > 1 ? buffer.getReadPointer(1) : inL;

    float peakInL = 0.0f;
    float peakInR = 0.0f;

    float* wetL = wetBuffer.getWritePointer(0);
    float* wetR = wetBuffer.getWritePointer(1);

    // 1. Meter input, apply pre-delay and prepare wet buffer
    for (int i = 0; i < numSamples; ++i)
    {
        const float sL = inL[i];
        const float sR = inR[i];

        peakInL = std::max(peakInL, std::abs(sL));
        peakInR = std::max(peakInR, std::abs(sR));

        const float dSamples = smoothedPreDelaySamples.getNextValue();
        preDelayL.pushSample(0, sL);
        preDelayR.pushSample(0, sR);

        wetL[i] = preDelayL.popSample(0, dSamples, true);
        wetR[i] = preDelayR.popSample(0, dSamples, true);
    }

    inputLevelL.store(peakInL);
    inputLevelR.store(peakInR);

    // 2. Process stereo reverb on wet buffer
    {
        juce::dsp::AudioBlock<float> wetBlock(wetBuffer.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
        juce::dsp::ProcessContextReplacing<float> ctx(wetBlock);
        reverb.process(ctx);
    }

    // 3. Apply HP/LP filters, Gate Reverb envelope, and Dry/Wet mix
    float* outL = buffer.getWritePointer(0);
    float* outR = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

    float peakOutL = 0.0f;
    float peakOutR = 0.0f;
    float maxGateVis = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = inL[i];
        const float dryR = inR[i];

        // Trigger gate from dry input signal (classic 80s gated reverb technique)
        const float triggerLevel = std::max(std::abs(dryL), std::abs(dryR));
        detectorEnv = std::max(triggerLevel, detectorEnv * 0.995f);

        if (detectorEnv >= gateThresholdLin)
        {
            holdCounter = holdTimeSamples;
            gateGain = 1.0f - attackCoeff * (1.0f - gateGain);
        }
        else if (holdCounter > 0)
        {
            --holdCounter;
            gateGain = 1.0f - attackCoeff * (1.0f - gateGain);
        }
        else
        {
            gateGain *= releaseCoeff;
            if (gateGain < 1.0e-5f)
                gateGain = 0.0f;
        }

        const float gateAmount = smoothedGateBypass.getNextValue();
        const float effectiveGate = (1.0f - gateAmount) * 1.0f + gateAmount * gateGain;
        maxGateVis = std::max(maxGateVis, effectiveGate);

        // Filter wet signal
        float wL = lpFilterL.processSample(0, hpFilterL.processSample(0, wetL[i])) * effectiveGate;
        float wR = lpFilterR.processSample(0, hpFilterR.processSample(0, wetR[i])) * effectiveGate;

        const float mix = smoothedMix.getNextValue();
        const float finalL = dryL * (1.0f - mix) + wL * mix;
        const float finalR = dryR * (1.0f - mix) + wR * mix;

        outL[i] = finalL;
        peakOutL = std::max(peakOutL, std::abs(finalL));

        if (outR != nullptr)
        {
            outR[i] = finalR;
            peakOutR = std::max(peakOutR, std::abs(finalR));
        }
        else
        {
            peakOutR = peakOutL;
        }
    }

    outputLevelL.store(peakOutL);
    outputLevelR.store(peakOutR);
    gateEnvVisual.store(maxGateVis);
}
