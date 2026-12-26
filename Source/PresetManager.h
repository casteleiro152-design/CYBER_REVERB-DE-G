#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

struct CyberPreset
{
    juce::String name;
    float highPass;
    float lowPass;
    bool  gateOn;
    float gateThresh;
    float gateHold;
    float gateRelease;
    float preDelay;
    float size;
    float decay;
    float damp;
    float mix;
};

class PresetManager
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvtsRef);

    int getNumFactoryPresets() const noexcept { return static_cast<int>(factoryPresets.size()); }
    juce::StringArray getPresetNames() const;
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex; }

    void loadFactoryPreset(int index);
    void loadNextPreset();
    void loadPreviousPreset();

    bool savePresetToFile(const juce::File& file);
    bool loadPresetFromFile(const juce::File& file);

private:
    void initFactoryPresets();
    void setParamValue(const juce::String& paramID, float plainValue);

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<CyberPreset> factoryPresets;
    int currentPresetIndex = 0;
};
