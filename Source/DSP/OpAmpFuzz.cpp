#include "OpAmpFuzz.h"

#include <cmath>

using namespace juce;
using C = dsp::IIR::Coefficients<float>;

static void assign (dsp::IIR::Filter<float>& f, const C::Ptr& c)
{
    if (f.coefficients == nullptr) f.coefficients = new C (*c);
    else                           *f.coefficients = *c;
}

// Diodes in an op-amp's feedback loop: a soft, symmetric knee
static inline float diodeClip (float x) noexcept
{
    return x / std::sqrt (1.0f + x * x);
}

void OpAmpFuzz::prepare (double sampleRate, int maxBlockSize)
{
    oversampler = std::make_unique<dsp::Oversampling<float>> (2, 2, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampler->initProcessing ((size_t) jmax (1, maxBlockSize));
    latency = (int) std::lround (oversampler->getLatencyInSamples());
    osRate = sampleRate * 4.0;

    for (auto& ch : chans)
    {
        assign (ch.coupling, C::makeFirstOrderHighPass (osRate, 70.0f));
        assign (ch.interHp,  C::makeFirstOrderHighPass (osRate, 110.0f));
        assign (ch.interLp,  C::makeFirstOrderLowPass (osRate, 6000.0f));
        assign (ch.post,     C::makeFirstOrderLowPass (osRate, 9000.0f));
    }

    dcCoeff = (float) std::exp (-MathConstants<double>::twoPi * 10.0 / osRate);
    drive.reset (osRate, 0.03);
    level.reset (osRate, 0.03);
    mix.reset (osRate, 0.02);

    filterNow = -1.0f;
    voicingNow = -1;
    updateTone();
    reset();
}

void OpAmpFuzz::reset()
{
    if (oversampler) oversampler->reset();
    for (auto& ch : chans)
    {
        for (auto* f : { &ch.coupling, &ch.interHp, &ch.interLp, &ch.voice, &ch.tone, &ch.post })
            f->reset();
        ch.dcIn = ch.dcOut = 0.0f;
    }
    drive.setCurrentAndTargetValue (drive.getTargetValue());
    level.setCurrentAndTargetValue (level.getTargetValue());
    mix.setCurrentAndTargetValue (mix.getTargetValue());
}

void OpAmpFuzz::setParameters (float fuzz, float filter, int v, float levelDb, bool on)
{
    // FUZZ: gain into the first op-amp stage, +10 to +46 dB
    drive.setTargetValue (Decibels::decibelsToGain (10.0f + 36.0f * jlimit (0.0f, 1.0f, fuzz)));
    level.setTargetValue (Decibels::decibelsToGain (levelDb));
    mix.setTargetValue (on ? 1.0f : 0.0f);
    filterTarget = jlimit (0.0f, 1.0f, filter);
    voicing = jlimit (0, 2, v);
}

void OpAmpFuzz::updateTone()
{
    // FILTER glides towards the knob, so sweeping it is smooth
    const float f = filterNow < 0.0f ? filterTarget : filterNow + jlimit (-0.03f, 0.03f, filterTarget - filterNow);
    if (std::abs (f - filterNow) > 1.0e-4f)
    {
        filterNow = f;
        const auto tone = C::makeLowPass (osRate, filterHz (f), 0.62f);
        for (auto& ch : chans) assign (ch.tone, tone);
    }

    if (voicing != voicingNow)
    {
        voicingNow = voicing;
        C::Ptr v;
        if (voicing == full)       v = C::makePeakFilter (osRate, 750.0f, 0.9f, Decibels::decibelsToGain (6.0f));    // solo mid push
        else if (voicing == scoop) v = C::makePeakFilter (osRate, 1000.0f, 0.55f, Decibels::decibelsToGain (-9.0f)); // classic scooped curve
        else                       v = C::makePeakFilter (osRate, 1000.0f, 0.7f, 1.0f);                              // flat
        for (auto& ch : chans) assign (ch.voice, v);
    }
}

void OpAmpFuzz::process (AudioBuffer<float>& buffer, int numSamples)
{
    updateTone();

    dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), 2, 0, (size_t) numSamples);
    auto up = oversampler->processSamplesUp (block);

    for (size_t i = 0; i < up.getNumSamples(); ++i)
    {
        const float g = drive.getNextValue();
        const float m = mix.getNextValue();
        const float lv = level.getNextValue();

        // Output calibrated so LEVEL 5 is close to unity loudness across the FUZZ range
        const float fz = (std::log10 (g) * 20.0f - 10.0f) / 36.0f;
        const float outScale = 0.30f * std::pow (10.0f, (-12.8f + 3.5f * (1.0f - fz) * (1.0f - fz)) / 20.0f);

        for (size_t c = 0; c < 2; ++c)
        {
            auto& ch = chans[c];
            float* d = up.getChannelPointer (c);
            const float dry = d[i];

            float x = diodeClip (ch.coupling.processSample (dry) * g);
            x = ch.interLp.processSample (ch.interHp.processSample (x));
            x = diodeClip (x * 8.0f);
            x = ch.post.processSample (ch.tone.processSample (ch.voice.processSample (x)));

            const float y = x - ch.dcIn + dcCoeff * ch.dcOut;
            ch.dcIn = x; ch.dcOut = y;

            d[i] = dry + m * (y * outScale * lv - dry);
        }
    }

    oversampler->processSamplesDown (block);
}
