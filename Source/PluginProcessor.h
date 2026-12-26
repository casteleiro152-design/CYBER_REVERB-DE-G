#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "GateReverbEngine.h"
#include "PresetManager.h"

class CyberReverbAudioProcessor : public juce::AudioProcessor
{
public:
    CyberReverbAudioProcessor();
    ~CyberReverbAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    PresetManager& getPresetManager() noexcept { return presetManager; }
    const GateReverbEngine& getEngine() const noexcept { return engine; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;
    GateReverbEngine engine;

    std::atomic<float>* highPassParam    = nullptr;
    std::atomic<float>* lowPassParam     = nullptr;
    std::atomic<float>* gateOnParam      = nullptr;
    std::atomic<float>* gateThreshParam  = nullptr;
    std::atomic<float>* gateHoldParam    = nullptr;
    std::atomic<float>* gateReleaseParam = nullptr;
    std::atomic<float>* preDelayParam    = nullptr;
    std::atomic<float>* sizeParam        = nullptr;
    std::atomic<float>* decayParam       = nullptr;
    std::atomic<float>* dampParam        = nullptr;
    std::atomic<float>* mixParam         = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CyberReverbAudioProcessor)
};
