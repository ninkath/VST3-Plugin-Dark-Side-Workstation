#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>

/*  1977-style op-amp fuzz, stereo, 4x oversampled.

    input coupling -> op-amp stage 1 with diode clipping (FUZZ) -> interstage filtering
    -> op-amp stage 2 with diode clipping -> mid voicing (FLAT / FULL / SCOOP)
    -> FILTER low-pass -> level

    Two cascaded soft-clipping stages give the long, violin-like sustain. The bypass
    crossfade happens inside the oversampled block, so latency is the same on and off.
*/
class OpAmpFuzz
{
public:
    enum Voicing { flat = 0, full = 1, scoop = 2 };

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    /** fuzz 0..1, filter 0..1, voicing, levelDb, on/off. Call before process(). */
    void setParameters (float fuzz, float filter, int voicing, float levelDb, bool on);

    void process (juce::AudioBuffer<float>& stereo, int numSamples);

    int getLatencySamples() const noexcept { return latency; }
    static float filterHz (float filter01) noexcept { return 450.0f * std::pow (30.0f, filter01); }

private:
    void updateTone();

    struct Channel
    {
        juce::dsp::IIR::Filter<float> coupling, interHp, interLp, voice, tone, post;
        float dcIn = 0.0f, dcOut = 0.0f;
    };

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    std::array<Channel, 2> chans;
    double osRate = 176400.0;
    int latency = 0;

    float filterTarget = 0.6f, filterNow = -1.0f;
    int voicing = flat, voicingNow = -1;

    juce::SmoothedValue<float> mix { 0.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> drive { 1.0f }, level { 1.0f };
    float dcCoeff = 0.0f;
};
