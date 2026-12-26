#include "CyberLookAndFeel.h"
#include <cmath>

CyberLookAndFeel::CyberLookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0b0c1e));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xffe8f4ff));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4a3a8a));
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff0d0e24));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe8f4ff));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff7b2cbf));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void CyberLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                        int x, int y, int width, int height,
                                        float sliderPos,
                                        float rotaryStartAngle,
                                        float rotaryEndAngle,
                                        juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float centreX = bounds.getCentreX();
    const float centreY = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const auto accentColour = slider.findColour(juce::Slider::rotarySliderFillColourId);
    const auto trackColour  = juce::Colour(0xff1a1736);

    // Outer ambient neon glow
    for (int i = 3; i >= 1; --i)
    {
        g.setColour(accentColour.withAlpha(0.08f * static_cast<float>(4 - i)));
        g.drawEllipse(centreX - radius - static_cast<float>(i) * 1.5f,
                      centreY - radius - static_cast<float>(i) * 1.5f,
                      (radius + static_cast<float>(i) * 1.5f) * 2.0f,
                      (radius + static_cast<float>(i) * 1.5f) * 2.0f,
                      2.5f);
    }

    // Background arc
    const float arcRadius = radius - 3.0f;
    juce::Path bgArc;
    bgArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(trackColour);
    g.strokePath(bgArc, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active neon arc
    juce::Path valueArc;
    valueArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);

    g.setColour(accentColour.withAlpha(0.35f));
    g.strokePath(valueArc, juce::PathStrokeType(8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(accentColour);
    g.strokePath(valueArc, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(juce::Colours::white.withAlpha(0.75f));
    g.strokePath(valueArc, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Metallic 3D knob body
    const float knobR = radius * 0.78f;
    juce::ColourGradient bodyGrad(juce::Colour(0xff252246), centreX - knobR * 0.5f, centreY - knobR * 0.5f,
                                  juce::Colour(0xff080814), centreX + knobR * 0.6f, centreY + knobR * 0.6f, true);
    g.setGradientFill(bodyGrad);
    g.fillEllipse(centreX - knobR, centreY - knobR, knobR * 2.0f, knobR * 2.0f);

    // Metallic bevel rim
    juce::ColourGradient rimGrad(juce::Colour(0xff7870b5).withAlpha(0.7f), centreX, centreY - knobR,
                                 juce::Colour(0xff14122b), centreX, centreY + knobR, false);
    g.setGradientFill(rimGrad);
    g.drawEllipse(centreX - knobR, centreY - knobR, knobR * 2.0f, knobR * 2.0f, 1.8f);

    // Inner recessed cap
    const float innerR = knobR * 0.78f;
    juce::ColourGradient innerGrad(juce::Colour(0xff111026), centreX, centreY - innerR,
                                   juce::Colour(0xff1d1a3b), centreX, centreY + innerR, false);
    g.setGradientFill(innerGrad);
    g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

    // Pointer indicator line with neon glow
    juce::Path pointer;
    const float pointerLength = knobR * 0.68f;
    const float pointerThickness = 2.6f;
    pointer.addRoundedRectangle(-pointerThickness * 0.5f, -knobR + 4.0f, pointerThickness, pointerLength, 1.2f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

    g.setColour(accentColour.withAlpha(0.55f));
    g.strokePath(pointer, juce::PathStrokeType(3.0f));
    g.setColour(juce::Colours::white);
    g.fillPath(pointer);
}

void CyberLookAndFeel::drawToggleButton(juce::Graphics& g,
                                        juce::ToggleButton& button,
                                        bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    const bool isOn = button.getToggleState();

    const auto glowCol = isOn ? juce::Colour(0xffe040fb) : juce::Colour(0xff3a3560);

    if (isOn)
    {
        g.setColour(glowCol.withAlpha(0.35f));
        g.fillRoundedRectangle(bounds.expanded(2.0f), bounds.getHeight() * 0.5f);
    }

    g.setColour(isOn ? juce::Colour(0xff6a1b9a) : juce::Colour(0xff16142e));
    g.fillRoundedRectangle(bounds, bounds.getHeight() * 0.5f);

    g.setColour(glowCol);
    g.drawRoundedRectangle(bounds, bounds.getHeight() * 0.5f, 1.6f);

    const float thumbD = bounds.getHeight() - 4.0f;
    const float thumbX = isOn ? (bounds.getRight() - thumbD - 2.0f) : (bounds.getX() + 2.0f);
    const float thumbY = bounds.getY() + 2.0f;

    g.setColour(isOn ? juce::Colours::white : juce::Colour(0xff8e88b8));
    g.fillEllipse(thumbX, thumbY, thumbD, thumbD);
}

void CyberLookAndFeel::drawComboBox(juce::Graphics& g,
                                    int width, int height,
                                    bool,
                                    int, int, int, int,
                                    juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(1.0f);

    g.setColour(juce::Colour(0xff0b0c1e));
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(box.hasKeyboardFocus(true) ? juce::Colour(0xff00e5ff) : juce::Colour(0xff4a3a8a));
    g.drawRoundedRectangle(bounds, 4.0f, 1.4f);

    // Dropdown arrow
    const float arrowX = static_cast<float>(width) - 18.0f;
    const float arrowY = static_cast<float>(height) * 0.5f - 2.0f;
    juce::Path arrow;
    arrow.addTriangle(arrowX, arrowY, arrowX + 8.0f, arrowY, arrowX + 4.0f, arrowY + 5.0f);
    g.setColour(juce::Colour(0xff80d8ff));
    g.fillPath(arrow);
}

void CyberLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                            juce::Button& button,
                                            const juce::Colour&,
                                            bool isHovered,
                                            bool isDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto bg = juce::Colour(0xff10112a);
    if (isDown)
        bg = juce::Colour(0xff2b1b54);
    else if (isHovered)
        bg = juce::Colour(0xff1a1b42);

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(isHovered ? juce::Colour(0xff00e5ff) : juce::Colour(0xff4a3a8a));
    g.drawRoundedRectangle(bounds, 4.0f, 1.3f);
}
