#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "CyberLookAndFeel.h"

class NeonMeter : public juce::Component
{
public:
    void setLevels(float left, float right);
    void paint(juce::Graphics& g) override;

private:
    float levelL = 0.0f;
    float levelR = 0.0f;
};

class NeonTunnelVisualizer : public juce::Component
{
public:
    void setEnergy(float newEnergy, float gateEnv);
    void paint(juce::Graphics& g) override;

private:
    float energy = 0.0f;
    float gateLevel = 0.0f;
    float phase = 0.0f;
};

class CyberReverbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit CyberReverbAudioProcessorEditor(CyberReverbAudioProcessor&);
    ~CyberReverbAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& slider, juce::Colour glowColour);
    void updateValueLabels();

    void drawNeonPanel(juce::Graphics& g, juce::Rectangle<float> bounds,
                       const juce::String& title, juce::Colour borderColour);
    void drawCyberLogo(juce::Graphics& g, juce::Rectangle<float> area);
    void drawSynthwaveSun(juce::Graphics& g, juce::Rectangle<float> area);

    CyberReverbAudioProcessor& audioProcessor;
    CyberLookAndFeel cyberLookAndFeel;

    // Preset controls
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::ComboBox presetBox;
    juce::TextButton savePresetBtn { "SAVE" };
    juce::TextButton loadPresetBtn { "LOAD" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Knobs
    juce::Slider highPassSlider, lowPassSlider;
    juce::Slider gateThreshSlider, gateHoldSlider, gateReleaseSlider;
    juce::Slider preDelaySlider, sizeSlider, decaySlider, dampSlider, mixSlider;

    juce::ToggleButton gateOnToggle;

    // Labels (Name + Live Value)
    juce::Label hpValLbl, lpValLbl;
    juce::Label threshValLbl, holdValLbl, relValLbl;
    juce::Label preDelayValLbl, sizeValLbl, decayValLbl, dampValLbl, mixValLbl;

    // Meters & Visualizer
    NeonMeter inMeter;
    NeonMeter outMeter;
    NeonTunnelVisualizer tunnelVis;

    // APVTS Attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> hpAtt, lpAtt;
    std::unique_ptr<ButtonAttachment> gateOnAtt;
    std::unique_ptr<SliderAttachment> threshAtt, holdAtt, relAtt;
    std::unique_ptr<SliderAttachment> preDelayAtt, sizeAtt, decayAtt, dampAtt, mixAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CyberReverbAudioProcessorEditor)
};
