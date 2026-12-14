#pragma once

#include <juce_dsp/juce_dsp.h>
#include "OpAmpFuzz.h"
#include "Modulation.h"

/*  Dark Side signal path (always stereo inside).

    FUZZ -> MOD/DELAY or MOD/DELAY -> FUZZ (ORDER).

    MOD/DELAY modes and what the knobs do:
      FLANGE/ROTARY  BLEND flanger <-> rotary, DEPTH intensity, RATE speed, LEVEL output
      TAPE DELAY     BLEND head pattern 1-12, DEPTH head spacing (or tempo sync),
                     RATE feedback, LEVEL echo level. Echoes ring out when switched off.
      VIBE/PHASE     BLEND vibe <-> phaser, DEPTH intensity, RATE speed, LEVEL output
*/
class DarkSideEngine
{
public:
    enum Mode { flangeRotary = 0, tapeDelay = 1, vibePhase = 2 };

    struct Settings
    {
        bool  modOn = true;
        int   mode = flangeRotary;
        float level = 5.0f, blend = 5.0f, depth = 5.0f, rate = 4.0f;   // 0..10
        bool  sync = false;
        int   division = 1;              // 1/4, dotted 1/8, 1/8, triplet
        double bpm = 120.0;
        bool  fuzzOn = true;
        float fuzzLevel = 5.0f, filter = 6.0f, fuzz = 6.0f;      // 0..10
        int   voicing = 0;               // flat, full, scoop
        int   order = 0;                 // 0 = FUZZ -> MOD/DELAY, 1 = MOD/DELAY -> FUZZ
    };

    static constexpr int numDivisions = 4;
    static const char* divisionName (int i);
    static float divisionBeats (int i);
    static int   patternForBlend (float blend)  { return juce::jlimit (0, TapeEcho::numPatterns - 1, juce::roundToInt (blend / 10.0f * (TapeEcho::numPatterns - 1))); }
    static float spacingMs (float depth)        { return 25.0f * std::pow (16.0f, depth / 10.0f); }   // 25 to 400 ms between heads
    static float feedbackFor (float rate)       { return 0.95f * rate / 10.0f; }
    static float flangerHz (float rate)         { return 0.05f * std::pow (80.0f, rate / 10.0f); }
    static float rotaryHz (float rate)          { return 0.6f * std::pow (12.0f, rate / 10.0f); }
    static float vibeHz (float rate)            { return 0.4f * std::pow (25.0f, rate / 10.0f); }
    static float phaserHz (float rate)          { return 0.05f * std::pow (120.0f, rate / 10.0f); }
    static float modLevelDb (float v)           { return (v - 5.0f) * 2.4f; }
    static float echoGain (float v)             { return 1.2f * v / 10.0f; }
    static float fuzzLevelDb (float v)          { return (v - 5.0f) * 3.6f; }

    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void setSettings (const Settings&);
    void process (juce::AudioBuffer<float>& stereo, int numSamples);
    int getLatencySamples() const noexcept { return fuzz.getLatencySamples(); }

    /** Head spacing in ms actually used (tempo-synced or from DEPTH). */
    float currentSpacingMs() const;

private:
    void processModulation (juce::AudioBuffer<float>&, int numSamples);

    double fs = 44100.0;
    Settings settings, active;
    OpAmpFuzz fuzz;
    Flanger flanger;
    RotarySpeaker rotary;
    PhotoVibe vibe;
    Phaser phaser;
    TapeEcho echo;

    juce::SmoothedValue<float> modMix { 1.0f }, blend { 0.5f }, echoLevel { 0.6f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> modGain { 1.0f };

    float duck = 1.0f, duckStep = 0.0f;
    bool switching = false;
};
