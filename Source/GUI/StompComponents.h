#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "StompLookAndFeel.h"

/** Heavy chrome footswitch for an on/off parameter. */
class FootSwitch final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit FootSwitch (juce::RangedAudioParameter&);
    bool isOn() const noexcept { return on; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onChange;

private:
    juce::ParameterAttachment attachment;
    bool on = true, pressed = false;
};

/*  Metal bat toggle with its legends listed to the right, top to bottom.
    2 or 3 positions; legend i sets parameter value values[i]. Click a legend or the lever. */
class ToggleLever final : public juce::Component, public juce::SettableTooltipClient
{
public:
    ToggleLever (juce::RangedAudioParameter&, juce::StringArray legends, juce::Array<int> values, float legendGap = 20.0f);
    int getPosition() const noexcept { return position; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onChange;

private:
    juce::ParameterAttachment attachment;
    juce::StringArray legends;
    juce::Array<int> values;
    float gap;
    int position = 0;
};

/** Small rectangular latching button with an LED, for DAW SYNC. */
class LedButton final : public juce::Component, public juce::SettableTooltipClient
{
public:
    LedButton (juce::RangedAudioParameter&, const juce::String& text, juce::Colour ledColour);
    bool isOn() const noexcept { return on; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void enablementChanged() override { repaint(); }

private:
    juce::ParameterAttachment attachment;
    juce::String text;
    juce::Colour led;
    bool on = false;
};

/** Four small latching buttons in a 2 x 2 grid for a 4-choice parameter (delay division). */
class DivisionSelector final : public juce::Component, public juce::SettableTooltipClient
{
public:
    DivisionSelector (juce::RangedAudioParameter&, juce::StringArray labels, juce::Colour ledColour);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void enablementChanged() override { repaint(); }

private:
    juce::Rectangle<float> cell (int i) const;
    juce::ParameterAttachment attachment;
    juce::StringArray labels;
    juce::Colour led;
    int index = 0;
};

/** Renders the glass prism with its light beam and spectrum (procedural, original artwork).
    area: the whole graphic in design pixels; the beam starts at its left edge and the
    spectrum ends at its right edge. */
juce::Image renderPrism (juce::Rectangle<float> area, float scale);

/** Glowing jewel LED. */
void drawLed (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, bool lit);
