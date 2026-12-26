#include "PluginProcessor.h"
#include "PluginEditor.h"

CyberReverbAudioProcessor::CyberReverbAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
#else
    :
#endif
      apvts(*this, nullptr, "CyberReverbState", createParameterLayout()),
      presetManager(apvts)
{
    highPassParam    = apvts.getRawParameterValue("highPass");
    lowPassParam     = apvts.getRawParameterValue("lowPass");
    gateOnParam      = apvts.getRawParameterValue("gateOn");
    gateThreshParam  = apvts.getRawParameterValue("gateThresh");
    gateHoldParam    = apvts.getRawParameterValue("gateHold");
    gateReleaseParam = apvts.getRawParameterValue("gateRelease");
    preDelayParam    = apvts.getRawParameterValue("preDelay");
    sizeParam        = apvts.getRawParameterValue("size");
    decayParam       = apvts.getRawParameterValue("decay");
    dampParam        = apvts.getRawParameterValue("damp");
    mixParam         = apvts.getRawParameterValue("mix");
}

juce::AudioProcessorValueTreeState::ParameterLayout CyberReverbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("highPass", 1), "High Pass",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 1.0f, 0.35f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("lowPass", 1), "Low Pass",
        juce::NormalisableRange<float>(1000.0f, 20000.0f, 10.0f, 0.35f), 12000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("gateOn", 1), "Gate Reverb On", true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("gateThresh", 1), "Gate Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.5f), -24.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("gateHold", 1), "Gate Hold",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.5f), 250.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("gateRelease", 1), "Gate Release",
        juce::NormalisableRange<float>(10.0f, 2000.0f, 1.0f, 0.5f), 600.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preDelay", 1), "Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 200.0f, 1.0f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("size", 1), "Size",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 75.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("decay", 1), "Decay",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.1f, 0.5f), 2.8f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("damp", 1), "Damp",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    return { params.begin(), params.end() };
}

void CyberReverbAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    engine.prepare(spec);
}

void CyberReverbAudioProcessor::releaseResources()
{
    engine.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CyberReverbAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void CyberReverbAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    GateReverbEngine::Parameters params;
    params.highPassHz    = highPassParam->load();
    params.lowPassHz     = lowPassParam->load();
    params.gateOn        = gateOnParam->load() > 0.5f;
    params.gateThreshDb  = gateThreshParam->load();
    params.gateHoldMs    = gateHoldParam->load();
    params.gateReleaseMs = gateReleaseParam->load();
    params.preDelayMs    = preDelayParam->load();
    params.sizePct       = sizeParam->load();
    params.decaySec      = decayParam->load();
    params.dampPct       = dampParam->load();
    params.mixPct        = mixParam->load();

    engine.updateParameters(params);
    engine.process(buffer);
}

int CyberReverbAudioProcessor::getNumPrograms()
{
    return presetManager.getNumFactoryPresets();
}

int CyberReverbAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentPresetIndex();
}

void CyberReverbAudioProcessor::setCurrentProgram(int index)
{
    presetManager.loadFactoryPreset(index);
}

const juce::String CyberReverbAudioProcessor::getProgramName(int index)
{
    auto names = presetManager.getPresetNames();
    if (index >= 0 && index < names.size())
        return names[index];
    return {};
}

void CyberReverbAudioProcessor::changeProgramName(int, const juce::String&) {}

void CyberReverbAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void CyberReverbAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* CyberReverbAudioProcessor::createEditor()
{
    return new CyberReverbAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CyberReverbAudioProcessor();
}
