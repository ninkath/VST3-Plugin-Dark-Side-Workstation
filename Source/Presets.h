#pragma once

#include <array>

/*  Built-in presets, in parameter units:
    mode 0 = Flange/Rotary, 1 = Tape Delay, 2 = Vibe/Phase; knobs 0..10;
    division 0 = 1/4, 1 = 1/8 dotted, 2 = 1/8, 3 = triplet;
    voicing 0 = flat, 1 = full, 2 = scoop; order 0 = FUZZ -> MOD/DELAY.

    Tape Delay: BLEND picks the head pattern (0 -> pattern 1 ... 10 -> pattern 12),
    DEPTH the head spacing (25 ms * 16^(depth/10)), RATE the feedback, LEVEL the echo level. */
struct DarkSidePreset
{
    const char* name;
    bool modOn; int mode; float level, blend, depth, rate; bool sync; int division;
    bool fuzzOn; float fuzzLevel, filter, fuzz; int voicing, order;
};

inline const std::array<DarkSidePreset, 8>& getDarkSidePresets()
{
    static const std::array<DarkSidePreset, 8> presets { {
        //  name                mod   mode lvl   blend  depth rate  sync  div   fuzz   flvl  filt  fz   voice ord
        { "Breathe",            true,  2,  5.0f, 1.0f,  6.0f, 3.0f, false, 1,  false, 5.0f, 6.0f, 5.0f, 0, 0 },  // lush vibe, fuzz off
        { "Time",               true,  1,  3.5f, 8.2f,  5.7f, 3.0f, false, 1,  true,  5.0f, 6.0f, 7.0f, 1, 0 },  // solo fuzz + heads 1+2+3
        { "Money",              true,  1,  4.5f, 0.0f,  4.6f, 0.8f, false, 1,  true,  5.0f, 6.5f, 5.0f, 1, 0 },  // mid-forward fuzz + slapback
        { "Us & Them",          true,  0,  5.0f, 10.0f, 6.0f, 4.0f, false, 1,  false, 5.0f, 6.0f, 5.0f, 0, 0 },  // swirling rotary
        { "Shine On",           true,  2,  5.0f, 10.0f, 8.0f, 1.5f, false, 1,  false, 5.0f, 6.0f, 5.0f, 0, 0 },  // clean, slow deep phaser
        { "Comfortably Numb",   true,  1,  3.5f, 0.9f,  7.9f, 3.5f, false, 1,  true,  5.5f, 5.5f, 8.0f, 1, 0 },  // singing lead + head 2 echo
        { "Run Like Hell",      true,  1,  6.5f, 0.0f,  5.0f, 4.0f, true,  1,  false, 5.0f, 6.0f, 5.0f, 0, 0 },  // dotted 1/8 synced gallop
        { "Another Brick",      true,  0,  5.0f, 0.0f,  6.0f, 2.5f, false, 1,  true,  5.0f, 6.0f, 2.0f, 0, 0 },  // flanger + edge-of-breakup fuzz
    } };
    return presets;
}
