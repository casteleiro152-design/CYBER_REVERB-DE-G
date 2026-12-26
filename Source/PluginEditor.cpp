#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// NeonMeter
//==============================================================================
void NeonMeter::setLevels(float left, float right)
{
    levelL = juce::jlimit(0.0f, 1.0f, left * 0.65f + levelL * 0.35f);
    levelR = juce::jlimit(0.0f, 1.0f, right * 0.65f + levelR * 0.35f);
    repaint();
}

void NeonMeter::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    const int numSegments = 20;
    const float gap = 2.0f;
    const float segH = (bounds.getHeight() - gap * (numSegments - 1)) / static_cast<float>(numSegments);
    const float colW = (bounds.getWidth() - 6.0f) * 0.5f;

    auto drawColumn = [&](float x, float level)
    {
        // Recessed track
        g.setColour(juce::Colour(0xff080916));
        g.fillRoundedRectangle(x - 1.0f, bounds.getY() - 1.0f, colW + 2.0f, bounds.getHeight() + 2.0f, 2.0f);
        g.setColour(juce::Colour(0xff2c2558));
        g.drawRoundedRectangle(x - 1.0f, bounds.getY() - 1.0f, colW + 2.0f, bounds.getHeight() + 2.0f, 2.0f, 1.0f);

        const float db = juce::Decibels::gainToDecibels(level, -60.0f);
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const int litSegments = static_cast<int>(std::round(norm * static_cast<float>(numSegments)));

        for (int i = 0; i < numSegments; ++i)
        {
            const float segY = bounds.getBottom() - static_cast<float>(i + 1) * segH - static_cast<float>(i) * gap;
            const bool lit = i < litSegments;

            juce::Colour segCol;
            if (i >= numSegments - 3)
                segCol = juce::Colour(0xffff2a85); // Neon magenta/pink peak
            else if (i >= numSegments - 7)
                segCol = juce::Colour(0xff9d4edd); // Electric purple
            else
                segCol = juce::Colour(0xff00e5ff); // Electric cyan

            if (lit)
            {
                g.setColour(segCol.withAlpha(0.35f));
                g.fillRect(x - 1.0f, segY - 0.5f, colW + 2.0f, segH + 1.0f);
                g.setColour(segCol);
                g.fillRect(x + 1.0f, segY, colW - 2.0f, segH);
            }
            else
            {
                g.setColour(segCol.withAlpha(0.10f));
                g.fillRect(x + 1.0f, segY, colW - 2.0f, segH);
            }
        }
    };

    drawColumn(bounds.getX() + 1.0f, levelL);
    drawColumn(bounds.getX() + colW + 5.0f, levelR);
}

//==============================================================================
// NeonTunnelVisualizer
//==============================================================================
void NeonTunnelVisualizer::setEnergy(float newEnergy, float gateEnv)
{
    energy = juce::jlimit(0.0f, 1.0f, newEnergy * 0.4f + energy * 0.6f);
    gateLevel = juce::jlimit(0.0f, 1.0f, gateEnv * 0.4f + gateLevel * 0.6f);
    phase += 0.03f + energy * 0.08f;
    if (phase > 1.0f) phase -= 1.0f;
    repaint();
}

void NeonTunnelVisualizer::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2.0f);

    // Deep space background
    juce::ColourGradient bg(juce::Colour(0xff060718), b.getCentreX(), b.getY(),
                            juce::Colour(0xff140a2e), b.getCentreX(), b.getBottom(), false);
    g.setGradientFill(bg);
    g.fillRoundedRectangle(b, 6.0f);

    const float cx = b.getCentreX();
    const float cy = b.getCentreY() + 6.0f;

    // Central neon glow
    const float glowAlpha = 0.22f + energy * 0.45f;
    juce::ColourGradient centerGlow(juce::Colour(0xff00e5ff).withAlpha(glowAlpha), cx, cy,
                                    juce::Colours::transparentBlack, cx, cy - b.getHeight() * 0.55f, true);
    g.setGradientFill(centerGlow);
    g.fillRoundedRectangle(b, 6.0f);

    // Perspective radial lines
    g.setColour(juce::Colour(0xff2979ff).withAlpha(0.5f));
    const int numRays = 12;
    for (int i = 0; i <= numRays; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numRays);
        const float tx = b.getX() + t * b.getWidth();
        g.drawLine(cx, cy, tx, b.getY(), 1.0f);
        g.drawLine(cx, cy, tx, b.getBottom(), 1.0f);
    }
    for (int i = 1; i < 4; ++i)
    {
        const float t = static_cast<float>(i) / 4.0f;
        const float ty = b.getY() + t * b.getHeight();
        g.drawLine(cx, cy, b.getX(), ty, 1.0f);
        g.drawLine(cx, cy, b.getRight(), ty, 1.0f);
    }

    // Concentric perspective rectangles
    for (int i = 0; i < 5; ++i)
    {
        float depth = std::fmod(static_cast<float>(i) * 0.2f + phase * 0.2f, 1.0f);
        float scale = 0.15f + depth * 0.85f;
        float rw = b.getWidth() * scale;
        float rh = b.getHeight() * scale;
        g.setColour(juce::Colour(0xff00e5ff).withAlpha(0.18f + depth * 0.45f));
        g.drawRect(cx - rw * 0.5f, cy - rh * 0.5f, rw, rh, 1.2f);
    }

    // Vertical neon pillars reacting to audio + gate
    const float pillarOffsets[4] = { -0.36f, -0.22f, 0.22f, 0.36f };
    for (int i = 0; i < 4; ++i)
    {
        const float px = cx + pillarOffsets[i] * b.getWidth();
        const float hScale = (i == 0 || i == 3) ? 0.78f : 0.55f;
        const float halfH = b.getHeight() * 0.45f * hScale * (0.75f + 0.25f * gateLevel + 0.2f * energy);
        const auto col = (i == 0 || i == 3) ? juce::Colour(0xffe040fb) : juce::Colour(0xff00e5ff);

        g.setColour(col.withAlpha(0.35f));
        g.drawLine(px, cy - halfH, px, cy + halfH, 6.0f);
        g.setColour(col);
        g.drawLine(px, cy - halfH, px, cy + halfH, 2.2f);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.drawLine(px, cy - halfH, px, cy + halfH, 1.0f);
    }

    // Outer metallic/neon frame
    g.setColour(juce::Colour(0xff5b3fa8));
    g.drawRoundedRectangle(b, 6.0f, 1.6f);
}

//==============================================================================
// CyberReverbAudioProcessorEditor
//==============================================================================
CyberReverbAudioProcessorEditor::CyberReverbAudioProcessorEditor(CyberReverbAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&cyberLookAndFeel);
    setSize(960, 540);

    // Preset bar
    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(nextPresetBtn);
    addAndMakeVisible(presetBox);
    addAndMakeVisible(savePresetBtn);
    addAndMakeVisible(loadPresetBtn);

    auto presetNames = audioProcessor.getPresetManager().getPresetNames();
    for (int i = 0; i < presetNames.size(); ++i)
        presetBox.addItem(presetNames[i], i + 1);
    presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);

    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.getPresetManager().loadFactoryPreset(idx);
    };

    prevPresetBtn.onClick = [this]()
    {
        audioProcessor.getPresetManager().loadPreviousPreset();
        presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);
    };

    nextPresetBtn.onClick = [this]()
    {
        audioProcessor.getPresetManager().loadNextPreset();
        presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);
    };

    savePresetBtn.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Guardar Preset de Cyber Reverb",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
            "*.xml");
        auto flags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File{})
                audioProcessor.getPresetManager().savePresetToFile(file.withFileExtension(".xml"));
        });
    };

    loadPresetBtn.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Cargar Preset de Cyber Reverb",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
            "*.xml");
        auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
                audioProcessor.getPresetManager().loadPresetFromFile(file);
        });
    };

    // Colors
    const auto cyanGlow    = juce::Colour(0xff00e5ff);
    const auto magentaGlow = juce::Colour(0xffe040fb);
    const auto purpleGlow  = juce::Colour(0xff9d4edd);

    setupKnob(highPassSlider, cyanGlow);
    setupKnob(lowPassSlider, cyanGlow);

    setupKnob(gateThreshSlider, magentaGlow);
    setupKnob(gateHoldSlider, magentaGlow);
    setupKnob(gateReleaseSlider, magentaGlow);

    setupKnob(preDelaySlider, purpleGlow);
    setupKnob(sizeSlider, cyanGlow);
    setupKnob(decaySlider, magentaGlow);
    setupKnob(dampSlider, cyanGlow);
    setupKnob(mixSlider, purpleGlow);

    addAndMakeVisible(gateOnToggle);
    addAndMakeVisible(inMeter);
    addAndMakeVisible(outMeter);
    addAndMakeVisible(tunnelVis);

    auto setupValLabel = [this](juce::Label& lbl)
    {
        lbl.setJustificationType(juce::Justification::centred);
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xffa8c8ff));
        lbl.setFont(juce::Font(juce::FontOptions(12.5f)));
        addAndMakeVisible(lbl);
    };

    setupValLabel(hpValLbl);
    setupValLabel(lpValLbl);
    setupValLabel(threshValLbl);
    setupValLabel(holdValLbl);
    setupValLabel(relValLbl);
    setupValLabel(preDelayValLbl);
    setupValLabel(sizeValLbl);
    setupValLabel(decayValLbl);
    setupValLabel(dampValLbl);
    setupValLabel(mixValLbl);

    auto& apvts = audioProcessor.getAPVTS();
    hpAtt       = std::make_unique<SliderAttachment>(apvts, "highPass", highPassSlider);
    lpAtt       = std::make_unique<SliderAttachment>(apvts, "lowPass", lowPassSlider);
    gateOnAtt   = std::make_unique<ButtonAttachment>(apvts, "gateOn", gateOnToggle);
    threshAtt   = std::make_unique<SliderAttachment>(apvts, "gateThresh", gateThreshSlider);
    holdAtt     = std::make_unique<SliderAttachment>(apvts, "gateHold", gateHoldSlider);
    relAtt      = std::make_unique<SliderAttachment>(apvts, "gateRelease", gateReleaseSlider);
    preDelayAtt = std::make_unique<SliderAttachment>(apvts, "preDelay", preDelaySlider);
    sizeAtt     = std::make_unique<SliderAttachment>(apvts, "size", sizeSlider);
    decayAtt    = std::make_unique<SliderAttachment>(apvts, "decay", decaySlider);
    dampAtt     = std::make_unique<SliderAttachment>(apvts, "damp", dampSlider);
    mixAtt      = std::make_unique<SliderAttachment>(apvts, "mix", mixSlider);

    updateValueLabels();
    startTimerHz(30);
}

CyberReverbAudioProcessorEditor::~CyberReverbAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void CyberReverbAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Colour glowColour)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour(juce::Slider::rotarySliderFillColourId, glowColour);
    addAndMakeVisible(slider);
}

void CyberReverbAudioProcessorEditor::updateValueLabels()
{
    const float hp = static_cast<float>(highPassSlider.getValue());
    hpValLbl.setText(juce::String(static_cast<int>(hp)) + " Hz", juce::dontSendNotification);

    const float lp = static_cast<float>(lowPassSlider.getValue());
    lpValLbl.setText(juce::String(lp / 1000.0f, 1) + " kHz", juce::dontSendNotification);

    threshValLbl.setText(juce::String(static_cast<int>(gateThreshSlider.getValue())) + " dB", juce::dontSendNotification);
    holdValLbl.setText(juce::String(static_cast<int>(gateHoldSlider.getValue())) + " ms", juce::dontSendNotification);
    relValLbl.setText(juce::String(static_cast<int>(gateReleaseSlider.getValue())) + " ms", juce::dontSendNotification);

    preDelayValLbl.setText(juce::String(static_cast<int>(preDelaySlider.getValue())) + " ms", juce::dontSendNotification);
    sizeValLbl.setText(juce::String(static_cast<int>(sizeSlider.getValue())) + " %", juce::dontSendNotification);
    decayValLbl.setText(juce::String(decaySlider.getValue(), 1) + " s", juce::dontSendNotification);
    dampValLbl.setText(juce::String(static_cast<int>(dampSlider.getValue())) + " %", juce::dontSendNotification);
    mixValLbl.setText(juce::String(static_cast<int>(mixSlider.getValue())) + " %", juce::dontSendNotification);
}

void CyberReverbAudioProcessorEditor::timerCallback()
{
    const auto& eng = audioProcessor.getEngine();
    inMeter.setLevels(eng.getInputLevelL(), eng.getInputLevelR());
    outMeter.setLevels(eng.getOutputLevelL(), eng.getOutputLevelR());

    const float avgOut = 0.5f * (eng.getOutputLevelL() + eng.getOutputLevelR());
    tunnelVis.setEnergy(avgOut, eng.getGateEnvelope());

    updateValueLabels();
}

void CyberReverbAudioProcessorEditor::drawNeonPanel(juce::Graphics& g, juce::Rectangle<float> bounds,
                                                    const juce::String& title, juce::Colour borderColour)
{
    // Dark metallic interior
    juce::ColourGradient panelGrad(juce::Colour(0xff100d24), bounds.getX(), bounds.getY(),
                                   juce::Colour(0xff080716), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(panelGrad);
    g.fillRoundedRectangle(bounds, 8.0f);

    // Subtle outer glow
    g.setColour(borderColour.withAlpha(0.22f));
    g.drawRoundedRectangle(bounds.expanded(1.5f), 9.0f, 3.0f);

    // Sharp neon border
    g.setColour(borderColour.withAlpha(0.85f));
    g.drawRoundedRectangle(bounds, 8.0f, 1.5f);

    // Title
    if (title.isNotEmpty())
    {
        g.setFont(juce::Font(juce::FontOptions(15.0f, juce::Font::bold)));
        g.setColour(borderColour.interpolatedWith(juce::Colours::white, 0.45f));
        g.drawText(title, bounds.withHeight(28.0f).translated(0.0f, 4.0f), juce::Justification::centred);
    }
}

void CyberReverbAudioProcessorEditor::drawCyberLogo(juce::Graphics& g, juce::Rectangle<float> area)
{
    // "Cyber" in neon magenta italic
    g.setFont(juce::Font(juce::FontOptions(44.0f, juce::Font::italic | juce::Font::bold)));
    g.setColour(juce::Colour(0xffff2a85).withAlpha(0.4f));
    g.drawText("Cyber", area.translated(2.0f, -12.0f), juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffff66c4));
    g.drawText("Cyber", area.translated(0.0f, -14.0f), juce::Justification::centredLeft);

    // "REVERB" in bold metallic cyan-purple
    g.setFont(juce::Font(juce::FontOptions(42.0f, juce::Font::bold | juce::Font::italic)));
    g.setColour(juce::Colour(0xff00e5ff).withAlpha(0.35f));
    g.drawText("REVERB", area.translated(2.0f, 26.0f), juce::Justification::centredLeft);

    juce::ColourGradient revGrad(juce::Colour(0xffe0f7fa), area.getX(), area.getY() + 30.0f,
                                 juce::Colour(0xff9d4edd), area.getX(), area.getBottom(), false);
    g.setGradientFill(revGrad);
    g.drawText("REVERB", area.translated(0.0f, 24.0f), juce::Justification::centredLeft);
}

void CyberReverbAudioProcessorEditor::drawSynthwaveSun(juce::Graphics& g, juce::Rectangle<float> area)
{
    const float cx = area.getCentreX();
    const float cy = area.getCentreY() + 4.0f;
    const float r  = 44.0f;

    // Sun glow
    juce::ColourGradient sunGlow(juce::Colour(0xffff2a85).withAlpha(0.45f), cx, cy,
                                 juce::Colours::transparentBlack, cx, cy - r * 1.5f, true);
    g.setGradientFill(sunGlow);
    g.fillEllipse(cx - r * 1.6f, cy - r * 1.6f, r * 3.2f, r * 3.2f);

    // Sun body
    juce::ColourGradient sunGrad(juce::Colour(0xffff66c4), cx, cy - r,
                                 juce::Colour(0xff7b2cbf), cx, cy + r, false);
    g.setGradientFill(sunGrad);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    // Retro horizontal stripes cutting the lower sun
    g.setColour(juce::Colour(0xff0b091c));
    for (int i = 0; i < 5; ++i)
    {
        const float y = cy + 6.0f + static_cast<float>(i) * 7.5f;
        g.fillRect(cx - r, y, r * 2.0f, 2.2f + static_cast<float>(i) * 0.5f);
    }

    // Horizon perspective grid
    const float horizonY = cy + 28.0f;
    g.setColour(juce::Colour(0xff9d4edd).withAlpha(0.65f));
    g.drawLine(area.getX(), horizonY, area.getRight(), horizonY, 1.5f);
    for (int i = -4; i <= 4; ++i)
    {
        g.drawLine(cx + static_cast<float>(i) * 14.0f, horizonY,
                   cx + static_cast<float>(i) * 34.0f, area.getBottom(), 1.0f);
    }
    for (int j = 1; j <= 3; ++j)
    {
        const float gy = horizonY + static_cast<float>(j * j) * 3.8f;
        if (gy < area.getBottom())
            g.drawLine(area.getX() + 10.0f, gy, area.getRight() - 10.0f, gy, 1.0f);
    }
}

void CyberReverbAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Main futuristic dark purple/black background
    juce::ColourGradient bg(juce::Colour(0xff090818), 0.0f, 0.0f,
                            juce::Colour(0xff140c2b), 0.0f, bounds.getBottom(), false);
    g.setGradientFill(bg);
    g.fillAll();

    // Outer metallic neon chassis border
    g.setColour(juce::Colour(0xff4c3a8a));
    g.drawRoundedRectangle(bounds.reduced(4.0f), 10.0f, 2.0f);

    // Header: Logo + Synthwave Sun + Preset Label
    drawCyberLogo(g, { 28.0f, 12.0f, 280.0f, 95.0f });
    drawSynthwaveSun(g, { 340.0f, 10.0f, 240.0f, 120.0f });

    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    g.setColour(juce::Colour(0xffc8b6ff));
    g.drawText("PRESET", 590, 26, 120, 20, juce::Justification::centredLeft);

    // Middle Row Panels
    drawNeonPanel(g, { 20.0f, 145.0f, 270.0f, 165.0f }, "FILTERS", juce::Colour(0xff00e5ff));
    drawNeonPanel(g, { 650.0f, 145.0f, 290.0f, 165.0f }, "GATE REVERB", juce::Colour(0xffe040fb));

    // Bottom Row Main Reverb Panel
    drawNeonPanel(g, { 115.0f, 325.0f, 730.0f, 195.0f }, "REVERB", juce::Colour(0xffb5179e));

    // Knob Titles
    auto drawKnobTitle = [&](const juce::String& text, int cx, int y)
    {
        g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
        g.setColour(juce::Colour(0xffeef6ff));
        g.drawText(text, cx - 50, y, 100, 18, juce::Justification::centred);
    };

    // Filters titles
    drawKnobTitle("HIGH PASS", 90, 268);
    drawKnobTitle("LOW PASS",  220, 268);

    // Gate titles
    drawKnobTitle("THRESH",  705, 268);
    drawKnobTitle("HOLD",    795, 268);
    drawKnobTitle("RELEASE", 885, 268);

    // Reverb titles
    drawKnobTitle("PRE-DELAY", 200, 474);
    drawKnobTitle("SIZE",      335, 474);
    drawKnobTitle("DECAY",     480, 480);
    drawKnobTitle("DAMP",      625, 474);
    drawKnobTitle("MIX",       760, 474);

    // Meter labels
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    g.setColour(juce::Colour(0xffa8c8ff));
    g.drawText("IN",  28,  496, 65, 20, juce::Justification::centred);
    g.drawText("OUT", 867, 496, 65, 20, juce::Justification::centred);
}

void CyberReverbAudioProcessorEditor::resized()
{
    // Preset bar (top right)
    prevPresetBtn.setBounds(585, 52, 30, 32);
    presetBox.setBounds(620, 52, 195, 32);
    nextPresetBtn.setBounds(820, 52, 30, 32);
    savePresetBtn.setBounds(858, 52, 42, 32);
    loadPresetBtn.setBounds(904, 52, 42, 32);

    // Middle left: Filters
    highPassSlider.setBounds(48, 182, 84, 84);
    hpValLbl.setBounds(40, 284, 100, 18);

    lowPassSlider.setBounds(178, 182, 84, 84);
    lpValLbl.setBounds(170, 284, 100, 18);

    // Middle center: Neon Tunnel Visualizer
    tunnelVis.setBounds(304, 150, 332, 158);

    // Middle right: Gate Reverb
    gateOnToggle.setBounds(884, 154, 44, 22);
    gateThreshSlider.setBounds(666, 186, 78, 78);
    threshValLbl.setBounds(655, 284, 100, 18);

    gateHoldSlider.setBounds(756, 186, 78, 78);
    holdValLbl.setBounds(745, 284, 100, 18);

    gateReleaseSlider.setBounds(846, 186, 78, 78);
    relValLbl.setBounds(835, 284, 100, 18);

    // Bottom: Meters
    inMeter.setBounds(42, 336, 38, 155);
    outMeter.setBounds(880, 336, 38, 155);

    // Bottom center: Reverb Knobs
    preDelaySlider.setBounds(154, 376, 92, 92);
    preDelayValLbl.setBounds(150, 492, 100, 18);

    sizeSlider.setBounds(289, 376, 92, 92);
    sizeValLbl.setBounds(285, 492, 100, 18);

    // Hero Decay knob
    decaySlider.setBounds(422, 360, 116, 116);
    decayValLbl.setBounds(430, 496, 100, 18);

    dampSlider.setBounds(579, 376, 92, 92);
    dampValLbl.setBounds(575, 492, 100, 18);

    mixSlider.setBounds(714, 376, 92, 92);
    mixValLbl.setBounds(710, 492, 100, 18);
}
