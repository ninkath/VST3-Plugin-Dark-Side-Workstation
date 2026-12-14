#include "Engine.h"

#include <cmath>

using namespace juce;

const char* DarkSideEngine::divisionName (int i)
{
    static const char* names[numDivisions] = { "1/4", "1/8 Dotted", "1/8", "1/8 Triplet" };
    return names[jlimit (0, numDivisions - 1, i)];
}

float DarkSideEngine::divisionBeats (int i)
{
    static const float beats[numDivisions] = { 1.0f, 0.75f, 0.5f, 1.0f / 3.0f };
    return beats[jlimit (0, numDivisions - 1, i)];
}

void DarkSideEngine::prepare (double sampleRate, int maxBlockSize)
{
    fs = sampleRate;
    fuzz.prepare (fs, maxBlockSize);
    flanger.prepare (fs);
    rotary.prepare (fs);
    vibe.prepare (fs);
    phaser.prepare (fs);
    echo.prepare (fs);

    modMix.reset (fs, 0.02);
    blend.reset (fs, 0.05);
    echoLevel.reset (fs, 0.05);
    modGain.reset (fs, 0.03);
    duckStep = 1.0f / (float) (0.008 * fs);

    active = settings;
    setSettings (settings);
    reset();
}

void DarkSideEngine::reset()
{
    fuzz.reset(); flanger.reset(); rotary.reset(); vibe.reset(); phaser.reset(); echo.reset();
    for (auto* s : { &modMix, &blend, &echoLevel })
        s->setCurrentAndTargetValue (s->getTargetValue());
    modGain.setCurrentAndTargetValue (modGain.getTargetValue());
    active = settings;
    duck = 1.0f;
    switching = false;
}

float DarkSideEngine::currentSpacingMs() const
{
    if (active.sync)
        return (float) (60000.0 / jmax (20.0, active.bpm)) * divisionBeats (active.division);
    return spacingMs (active.depth);
}

void DarkSideEngine::setSettings (const Settings& s)
{
    settings = s;
    settings.mode = jlimit (0, 2, s.mode);
    settings.order = jlimit (0, 1, s.order);

    if (settings.order != active.order || settings.mode != active.mode)
        switching = true;

    const int keepMode = active.mode, keepOrder = active.order;
    active = settings;
    if (switching) { active.mode = keepMode; active.order = keepOrder; }

    fuzz.setParameters (s.fuzz / 10.0f, s.filter / 10.0f, s.voicing, fuzzLevelDb (s.fuzzLevel), s.fuzzOn);
    modMix.setTargetValue (s.modOn ? 1.0f : 0.0f);
    blend.setTargetValue (jlimit (0.0f, 1.0f, s.blend / 10.0f));
    echoLevel.setTargetValue (echoGain (s.level));
    modGain.setTargetValue (Decibels::decibelsToGain (modLevelDb (s.level)));
}

void DarkSideEngine::processModulation (AudioBuffer<float>& buf, int n)
{
    float* L = buf.getWritePointer (0);
    float* R = buf.getWritePointer (1);
    const float depth = active.depth / 10.0f;

    switch (active.mode)
    {
        case flangeRotary:
            flanger.setParameters (flangerHz (active.rate), depth);
            rotary.setParameters (rotaryHz (active.rate), depth, 0.0f);
            break;
        case vibePhase:
            vibe.setParameters (vibeHz (active.rate), depth);
            phaser.setParameters (phaserHz (active.rate), depth);
            break;
        default:
            echo.setParameters (currentSpacingMs(), feedbackFor (active.rate), patternForBlend (active.blend));
            break;
    }

    for (int i = 0; i < n; ++i)
    {
        const float mix = modMix.getNextValue();
        const float b = blend.getNextValue();
        const float g = modGain.getNextValue();
        const float el = echoLevel.getNextValue();
        const float inL = L[i], inR = R[i];

        if (active.mode == tapeDelay)
        {
            // Dry stays untouched; the footswitch only stops feeding the tape, so echoes ring out
            float l = 0.0f, r = 0.0f;
            echo.process (0.5f * (inL + inR) * mix, l, r);
            L[i] = inL + el * l;
            R[i] = inR + el * r;
            continue;
        }

        float aL = inL, aR = inR, bL = inL, bR = inR;
        if (active.mode == flangeRotary)
        {
            flanger.process (inL, inR, aL, aR);
            rotary.process (inL, inR, bL, bR);
        }
        else
        {
            vibe.process (aL, aR);
            phaser.process (bL, bR);
        }

        const float wL = (aL + b * (bL - aL)) * g;
        const float wR = (aR + b * (bR - aR)) * g;
        L[i] = inL + mix * (wL - inL);
        R[i] = inR + mix * (wR - inR);
    }
}

void DarkSideEngine::process (AudioBuffer<float>& buf, int n)
{
    if (n <= 0) return;

    if (active.order == 0) { fuzz.process (buf, n); processModulation (buf, n); }
    else                   { processModulation (buf, n); fuzz.process (buf, n); }

    // Short dip around ORDER / MODE changes so switching never clicks
    for (int i = 0; i < n; ++i)
    {
        if (switching)
        {
            duck -= duckStep;
            if (duck <= 0.0f)
            {
                duck = 0.0f;
                if (settings.mode != active.mode)
                {
                    flanger.reset(); rotary.reset(); vibe.reset(); phaser.reset(); echo.reset();
                }
                active.mode = settings.mode;
                active.order = settings.order;
                switching = false;
            }
        }
        else if (duck < 1.0f)
            duck = jmin (1.0f, duck + duckStep);

        if (duck < 1.0f)
        {
            buf.getWritePointer (0)[i] *= duck;
            buf.getWritePointer (1)[i] *= duck;
        }
    }
}
