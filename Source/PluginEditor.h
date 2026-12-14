#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/StompLookAndFeel.h"
#include "GUI/StompComponents.h"

class StompPanel final : public juce::Component, private juce::AudioProcessorValueTreeState::Listener,
                         private juce::AsyncUpdater, private juce::Timer
{
public:
    static constexpr int designWidth  = 1300;
    static constexpr int designHeight = 724;

    explicit StompPanel (DarkSideProcessor&);
    ~StompPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::String title;
    };

    void addKnob (Knob&, const char* paramID, const juce::String& title, const juce::String& tooltip);
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override;
    void timerCallback() override;
    void renderStatic();
    juce::String knobText (const Knob&, double value) const;
    float param (const char* id) const { return processor.apvts.getRawParameterValue (id)->load(); }

    DarkSideProcessor& processor;
    StompLookAndFeel lookAndFeel;

    Knob level, blend, depth, rate, fuzzLevel, filter, fuzz;
    std::unique_ptr<FootSwitch> modSwitch, fuzzSwitch;
    std::unique_ptr<ToggleLever> modeLever, voicingLever, orderLever;
    std::unique_ptr<LedButton> syncButton;
    std::unique_ptr<DivisionSelector> divisions;
    juce::ComboBox presets;
    juce::TooltipWindow tooltips { this, 700 };

    juce::Image background;
    int mode = 0;
    juce::String delayReadout;
};

class DarkSideEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DarkSideEditor (DarkSideProcessor&);
    ~DarkSideEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    StompPanel panel;
};
