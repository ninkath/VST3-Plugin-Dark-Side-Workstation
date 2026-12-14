#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/Engine.h"
#include "Presets.h"

namespace ParamIDs
{
    inline constexpr const char* modOn     = "modOn";
    inline constexpr const char* mode      = "mode";
    inline constexpr const char* level     = "level";
    inline constexpr const char* blend     = "blend";
    inline constexpr const char* depth     = "depth";
    inline constexpr const char* rate      = "rate";
    inline constexpr const char* sync      = "sync";
    inline constexpr const char* division  = "division";
    inline constexpr const char* fuzzOn    = "fuzzOn";
    inline constexpr const char* fuzzLevel = "fuzzLevel";
    inline constexpr const char* filter    = "filter";
    inline constexpr const char* fuzz      = "fuzz";
    inline constexpr const char* voicing   = "voicing";
    inline constexpr const char* order     = "order";
}

class DarkSideProcessor final : public juce::AudioProcessor
{
public:
    DarkSideProcessor();
    ~DarkSideProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Dark Side Workstation"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }   // tape echoes

    int getNumPrograms() override { return (int) getDarkSidePresets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** Tempo last reported by the host (for the delay readout in the editor). */
    double getHostBpm() const noexcept { return hostBpm.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorEditor* createEditor() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    DarkSideEngine::Settings readSettings() const;

    DarkSideEngine engine;
    juce::AudioBuffer<float> work;
    int maxBlock = 512;
    int currentPreset = 0;
    std::atomic<double> hostBpm { 120.0 };
    std::array<std::atomic<float>*, 14> raw {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DarkSideProcessor)
};
