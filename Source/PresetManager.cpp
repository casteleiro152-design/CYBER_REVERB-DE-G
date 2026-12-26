#include "PresetManager.h"

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts(apvtsRef)
{
    initFactoryPresets();
}

void PresetManager::initFactoryPresets()
{
    // name, highPass, lowPass, gateOn, thresh, hold, release, preDelay, size, decay, damp, mix
    factoryPresets = {
        { "80s Gate Snare",       120.0f, 12000.0f, true,  -24.0f, 250.0f,  600.0f, 20.0f, 75.0f, 2.8f, 50.0f, 35.0f },
        { "Big 80s Drums",        100.0f, 14000.0f, true,  -28.0f, 320.0f,  450.0f, 25.0f, 85.0f, 3.5f, 40.0f, 42.0f },
        { "Phil Collins Style",   150.0f, 10000.0f, true,  -22.0f, 280.0f,  180.0f, 15.0f, 80.0f, 4.0f, 35.0f, 48.0f },
        { "Retro Snare",          180.0f, 11000.0f, true,  -20.0f, 190.0f,  300.0f, 18.0f, 68.0f, 2.2f, 55.0f, 38.0f },
        { "Stadium Drums",         80.0f, 15000.0f, true,  -30.0f, 420.0f,  750.0f, 35.0f, 92.0f, 5.2f, 30.0f, 45.0f },
        { "Vintage Digital Hall", 110.0f,  9500.0f, false, -24.0f, 250.0f,  600.0f, 30.0f, 82.0f, 3.8f, 48.0f, 32.0f },
        { "Massive Gated Reverb",  90.0f, 16000.0f, true,  -32.0f, 500.0f,  220.0f, 40.0f, 98.0f, 6.5f, 25.0f, 55.0f },
        { "80s Synth Reverb",     160.0f, 13500.0f, false, -24.0f, 250.0f,  600.0f, 45.0f, 88.0f, 4.8f, 38.0f, 40.0f },
        { "Dreamy Plate",         200.0f, 12500.0f, false, -24.0f, 250.0f,  600.0f, 22.0f, 78.0f, 4.2f, 42.0f, 36.0f },
        { "Dark Cyber Space",      60.0f,  4800.0f, false, -24.0f, 250.0f,  600.0f, 60.0f, 95.0f, 7.8f, 75.0f, 50.0f },
        { "Neon Hall",            130.0f, 16500.0f, false, -24.0f, 250.0f,  600.0f, 28.0f, 90.0f, 5.0f, 28.0f, 38.0f },
        { "Classic 1985",         140.0f, 11500.0f, true,  -25.0f, 240.0f,  350.0f, 20.0f, 76.0f, 3.0f, 45.0f, 40.0f }
    };
}

juce::StringArray PresetManager::getPresetNames() const
{
    juce::StringArray names;
    for (const auto& p : factoryPresets)
        names.add(p.name);
    return names;
}

void PresetManager::setParamValue(const juce::String& paramID, float plainValue)
{
    if (auto* param = apvts.getParameter(paramID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
        param->endChangeGesture();
    }
}

void PresetManager::loadFactoryPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(factoryPresets.size()))
        return;

    currentPresetIndex = index;
    const auto& p = factoryPresets[static_cast<size_t>(index)];

    setParamValue("highPass",    p.highPass);
    setParamValue("lowPass",     p.lowPass);
    setParamValue("gateOn",      p.gateOn ? 1.0f : 0.0f);
    setParamValue("gateThresh",  p.gateThresh);
    setParamValue("gateHold",    p.gateHold);
    setParamValue("gateRelease", p.gateRelease);
    setParamValue("preDelay",    p.preDelay);
    setParamValue("size",        p.size);
    setParamValue("decay",       p.decay);
    setParamValue("damp",        p.damp);
    setParamValue("mix",         p.mix);
}

void PresetManager::loadNextPreset()
{
    if (factoryPresets.empty())
        return;
    const int next = (currentPresetIndex + 1) % static_cast<int>(factoryPresets.size());
    loadFactoryPreset(next);
}

void PresetManager::loadPreviousPreset()
{
    if (factoryPresets.empty())
        return;
    const int prev = (currentPresetIndex - 1 + static_cast<int>(factoryPresets.size())) % static_cast<int>(factoryPresets.size());
    loadFactoryPreset(prev);
}

bool PresetManager::savePresetToFile(const juce::File& file)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr)
        return xml->writeTo(file);
    return false;
}

bool PresetManager::loadPresetFromFile(const juce::File& file)
{
    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(file));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        return true;
    }
    return false;
}
