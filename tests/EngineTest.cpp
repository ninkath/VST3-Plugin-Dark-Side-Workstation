// Offline measurements of the Dark Side engine.
#include <juce_dsp/juce_dsp.h>
#include "../Source/DSP/Engine.h"
#include "../Source/Presets.h"
#include <cstdio>
#include <cmath>

using namespace juce;
using Signal = std::vector<float>;
using S = DarkSideEngine::Settings;

static constexpr double fs = 48000.0;
static constexpr int block = 256;

static Signal sine (double f, float dbfs, double seconds)
{
    Signal s ((size_t) (fs * seconds));
    const float a = Decibels::decibelsToGain (dbfs);
    for (size_t i = 0; i < s.size(); ++i) s[i] = a * (float) std::sin (MathConstants<double>::twoPi * f * (double) i / fs);
    return s;
}

static Signal plucks (float peakDb, double seconds)
{
    const double notes[] = { 164.8, 196.0, 220.0, 293.7, 246.9, 329.6 };
    const int n = (int) (fs * seconds), step = (int) (fs * 0.6);
    Signal out ((size_t) n, 0.0f);
    Random rng (5);
    for (int k = 0; k * step < n; ++k)
    {
        const int d = (int) std::round (fs / notes[k % 6]);
        std::vector<float> line ((size_t) d);
        for (auto& v : line) v = rng.nextFloat() * 2 - 1;
        int idx = 0;
        for (int i = k * step; i < n; ++i)
        {
            const int nx = (idx + 1) % d;
            const float v = line[(size_t) idx];
            line[(size_t) idx] = 0.997f * 0.5f * (v + line[(size_t) nx]);
            out[(size_t) i] += v;
            idx = nx;
        }
    }
    float pk = 0; for (auto v : out) pk = jmax (pk, std::abs (v));
    for (auto& v : out) v *= Decibels::decibelsToGain (peakDb) / pk;
    return out;
}

struct Stereo { Signal l, r; };

static Stereo run (const Signal& in, S s, std::function<void (int, S&)> change = {})
{
    DarkSideEngine e; e.setSettings (s); e.prepare (fs, block);
    AudioBuffer<float> buf (2, block);
    Stereo out;
    int b = 0;
    for (size_t pos = 0; pos < in.size(); pos += block, ++b)
    {
        if (change) change (b, s);
        const int n = (int) jmin ((size_t) block, in.size() - pos);
        for (int i = 0; i < n; ++i) { buf.setSample (0, i, in[pos + (size_t) i]); buf.setSample (1, i, in[pos + (size_t) i]); }
        e.setSettings (s); e.process (buf, n);
        for (int i = 0; i < n; ++i) { out.l.push_back (buf.getSample (0, i)); out.r.push_back (buf.getSample (1, i)); }
    }
    return out;
}

static double amp (const Signal& x, size_t from, double f)
{
    double re = 0, im = 0;
    for (size_t i = from; i < x.size(); ++i)
    {
        const double ph = MathConstants<double>::twoPi * f * (double) i / fs;
        re += x[i] * std::cos (ph); im += x[i] * std::sin (ph);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (double) (x.size() - from);
}
static double db (double v) { return Decibels::gainToDecibels (v, -200.0); }
static double rmsDb (const Signal& x, size_t from = 0, size_t to = 0)
{
    if (to == 0) to = x.size();
    double s = 0; for (size_t i = from; i < to; ++i) s += x[i] * x[i];
    return db (std::sqrt (s / (double) (to - from)));
}
static S off() { S s; s.modOn = false; s.fuzzOn = false; return s; }

int main()
{
    { DarkSideEngine e; e.prepare (fs, block); std::printf ("Latency: %d samples\n", e.getLatencySamples()); }

    // ---- Fuzz
    const auto guitar = plucks (-8.0f, 4.0);
    std::printf ("\nFuzz on plucked notes (input RMS %.1f dBFS), LEVEL 5, FILTER 6, FLAT:\n", rmsDb (guitar));
    for (float fz : { 0.0f, 3.0f, 6.0f, 10.0f })
    {
        auto s = off(); s.fuzzOn = true; s.fuzz = fz;
        auto y = run (guitar, s).l;
        // Sustain: level 0.5 s into a note relative to its attack
        const double attack = rmsDb (y, (size_t) (0.6 * fs), (size_t) (0.65 * fs)), late = rmsDb (y, (size_t) (1.1 * fs), (size_t) (1.15 * fs));
        auto thdAt = [&] (float lvl) { auto t = run (sine (196, lvl, 0.5), s).l; double h = 0; for (int k = 2; k <= 10; ++k) h += std::pow (amp (t, 12000, 196.0 * k), 2); return 100 * std::sqrt (h) / amp (t, 12000, 196); };
        std::printf ("  FUZZ %4.1f: out RMS %6.1f dBFS, note decay over 0.5 s %5.1f dB, THD %5.1f%% (soft) %5.1f%% (hard)\n",
                     fz, rmsDb (y, 4800), late - attack, thdAt (-30), thdAt (-8));
    }
    {
        auto d = run (guitar, off()).l;
        std::printf ("  (no fuzz, note decay over 0.5 s: %5.1f dB)\n", rmsDb (d, (size_t) (1.1 * fs), (size_t) (1.15 * fs)) - rmsDb (d, (size_t) (0.6 * fs), (size_t) (0.65 * fs)));
    }

    // Voicing and filter on a near-linear (quiet, low gain) signal
    std::printf ("Voicing (FUZZ 0, -46 dBFS probes, re FLAT):");
    for (int v : { 1, 2 })
    {
        std::printf ("  %s:", v == 1 ? "FULL" : "SCOOP");
        for (double f : { 200.0, 750.0, 1000.0, 3000.0 })
        {
            auto s = off(); s.fuzzOn = true; s.fuzz = 0; s.filter = 10; s.voicing = v;
            auto s0 = s; s0.voicing = 0;
            const double a = amp (run (sine (f, -46, 0.5), s).l, 12000, f), b0 = amp (run (sine (f, -46, 0.5), s0).l, 12000, f);
            std::printf (" %.0f %+.1f", f, db (a / b0));
        }
    }
    std::printf ("\nFILTER sweep (re FILTER 10), 4 kHz probe:");
    for (float fl : { 0.0f, 3.0f, 6.0f, 8.0f })
    {
        auto s = off(); s.fuzzOn = true; s.fuzz = 0; s.filter = fl;
        auto ref = s; ref.filter = 10;
        std::printf ("  F%.0f (%.0f Hz) %+.1f dB", fl, OpAmpFuzz::filterHz (fl / 10), db (amp (run (sine (4000, -46, 0.5), s).l, 12000, 4000) / amp (run (sine (4000, -46, 0.5), ref).l, 12000, 4000)));
    }
    std::printf ("\n");

    // ---- Tape echo: impulse response
    auto impulse = [] (double seconds) { Signal x ((size_t) (fs * seconds), 0.0f); x[100] = 0.5f; return x; };
    auto echoes = [] (const Signal& y, int maxEchoes)
    {
        std::vector<std::pair<double, float>> found;
        const int guard = (int) (0.02 * fs);
        for (size_t i = (size_t) guard + 100; i < y.size() && (int) found.size() < maxEchoes; ++i)
        {
            float pk = 0; size_t at = i;
            for (size_t k = i; k < jmin (y.size(), i + (size_t) guard); ++k) if (std::abs (y[k]) > pk) { pk = std::abs (y[k]); at = k; }
            if (pk > 0.004f)
            {
                // refine: the true peak can sit just after the window
                for (size_t k = at; k < jmin (y.size(), at + (size_t) guard); ++k) if (std::abs (y[k]) > pk) { pk = std::abs (y[k]); at = k; }
                found.push_back ({ (double) (at - 100) / fs * 1000.0, pk });
                i = at + (size_t) guard;
            }
        }
        return found;
    };
    {
        auto s = off(); s.modOn = true; s.mode = DarkSideEngine::tapeDelay; s.blend = 10; s.depth = 10.0f * std::log (100.0f / 25.0f) / std::log (16.0f); s.rate = 0; s.level = 10;
        auto y = run (impulse (1.0), s);
        std::printf ("\nTape echo, pattern 12 (all heads), spacing %.0f ms, no feedback, echo times ms (L, R peaks):\n ", DarkSideEngine::spacingMs (s.depth));
        auto el = echoes (y.l, 6), er = echoes (y.r, 6);
        for (size_t i = 0; i < el.size(); ++i) std::printf ("  %.1f (%.3f / %.3f)", el[i].first, el[i].second, i < er.size() ? er[i].second : 0.0f);
        std::printf ("\n");

        s.blend = 0; s.sync = true; s.division = 1; s.bpm = 120; s.rate = 5;
        y = run (impulse (3.0), s);
        std::printf ("Synced dotted 1/8 at 120 BPM (expect 375 ms steps), head 1, feedback RATE 5:\n ");
        for (auto [t, a] : echoes (y.l, 6)) std::printf ("  %.1f ms (%.1f dB)", t, db (a / 0.5));
        std::printf ("\n");

        // Darkening: level of 4 kHz vs 400 Hz content in the 1st and 4th repeat (noise burst input)
        Signal burst ((size_t) (fs * 3.0), 0.0f); Random r (2);
        for (int i = 0; i < (int) (0.02 * fs); ++i) burst[(size_t) i] = (r.nextFloat() * 2 - 1) * 0.3f;
        s.sync = false; s.depth = 10.0f * std::log (300.0f / 25.0f) / std::log (16.0f); s.rate = 7;
        y = run (burst, s);
        auto band = [&] (int rep, double f) { const size_t st = (size_t) (rep * 0.3 * fs); return amp (Signal (y.l.begin() + (long) st, y.l.begin() + (long) (st + 0.04 * fs)), 0, f); };
        std::printf ("Repeats get darker: 4 kHz re 400 Hz, repeat 1 %+.1f dB, repeat 4 %+.1f dB\n",
                     db (band (1, 4000) / band (1, 400)), db (band (4, 4000) / band (4, 400)));

        // Spillover: switch the section off just after a note; echoes must continue
        const auto on = run (impulse (2.0), s);
        auto sp = run (impulse (2.0), s, [] (int b, S& st) { if (b == (int) (0.1 * fs / block)) st.modOn = false; });
        std::printf ("Spillover after switching off: echo energy 0.6-1.2 s %.1f dBFS (on: %.1f dBFS)\n",
                     rmsDb (sp.l, (size_t) (0.6 * fs), (size_t) (1.2 * fs)), rmsDb (on.l, (size_t) (0.6 * fs), (size_t) (1.2 * fs)));
    }

    // ---- Modulation levels and stereo on guitar
    std::printf ("\nModulation modes on plucked notes (input RMS %.1f dBFS), LEVEL 5:\n", rmsDb (guitar));
    for (auto [mode, b, name] : { std::tuple<int, float, const char*> { 0, 0.0f, "Flanger" }, { 0, 10.0f, "Rotary" }, { 2, 0.0f, "Vibe" }, { 2, 10.0f, "Phaser" } })
    {
        auto s = off(); s.modOn = true; s.mode = mode; s.blend = b; s.depth = 6; s.rate = 4;
        auto y = run (guitar, s);
        double corr = 0, ll = 0, rr = 0;
        for (size_t i = 4800; i < y.l.size(); ++i) { corr += y.l[i] * y.r[i]; ll += y.l[i] * y.l[i]; rr += y.r[i] * y.r[i]; }
        std::printf ("  %-8s RMS L %6.1f R %6.1f dBFS, L/R correlation %.2f\n", name, rmsDb (y.l, 4800), rmsDb (y.r, 4800), corr / std::sqrt (ll * rr));
    }

    // ---- Presets
    std::printf ("\nPresets on plucked notes (input RMS %.1f dBFS, peak -8):\n", rmsDb (guitar));
    for (const auto& p : getDarkSidePresets())
    {
        S s;
        s.modOn = p.modOn; s.mode = p.mode; s.level = p.level; s.blend = p.blend; s.depth = p.depth; s.rate = p.rate;
        s.sync = p.sync; s.division = p.division; s.fuzzOn = p.fuzzOn; s.fuzzLevel = p.fuzzLevel; s.filter = p.filter;
        s.fuzz = p.fuzz; s.voicing = p.voicing; s.order = p.order;
        auto y = run (guitar, s);
        float pk = 0; for (size_t i = 4800; i < y.l.size(); ++i) pk = jmax (pk, jmax (std::abs (y.l[i]), std::abs (y.r[i])));
        std::printf ("  %-17s RMS L %6.1f R %6.1f  peak %6.1f dBFS\n", p.name, rmsDb (y.l, 4800), rmsDb (y.r, 4800), db (pk));
    }

    // ---- Stress and speed
    {
        DarkSideEngine e; S s; s.fuzz = 10; s.fuzzLevel = 10; s.level = 10; s.depth = 10; s.rate = 10; s.blend = 5;
        e.setSettings (s); e.prepare (fs, block);
        AudioBuffer<float> buf (2, block); Random r (9); bool finite = true; float peak = 0;
        const double t0 = Time::getMillisecondCounterHiRes();
        for (int b = 0; b < (int) (10 * fs / block); ++b)
        {
            if (b % 150 == 0) { s.order = 1 - s.order; s.mode = (s.mode + 1) % 3; s.voicing = (s.voicing + 1) % 3; s.sync = ! s.sync; s.blend = r.nextFloat() * 10; }
            for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) buf.setSample (c, i, (r.nextFloat() * 2 - 1) * 0.5f);
            e.setSettings (s); e.process (buf, block);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) { const float v = buf.getSample (c, i); finite &= std::isfinite (v); peak = jmax (peak, std::abs (v)); }
        }
        const double ms = Time::getMillisecondCounterHiRes() - t0;
        std::printf ("\nStress (all max, max feedback, switching): finite=%s, peak %.1f dBFS\nSpeed: 10 s stereo in %.0f ms (%.1f%% of one core)\n",
                     finite ? "yes" : "NO", db (peak), ms, ms / 100.0);
    }
    return 0;
}
