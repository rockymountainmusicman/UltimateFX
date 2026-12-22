// UltimateFX engine checks: every machine and program runs clean, and each core does what it says
#include "dsp/UltimateEngine.h"
#include <cstdio>
#include <vector>

using namespace ufx;
static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { std::printf ("FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); ++fails; } } while (0)

constexpr double SR = 48000.0;
struct Out { std::vector<float> l, r; };

// runs x (mono, both sides) through p in blocks of 256
static Out run (Processor& p, const std::vector<float>& x)
{
    Out o { x, x };
    for (size_t i = 0; i < x.size(); i += 256)
    {
        const int n = (int) std::min<size_t> (256, x.size() - i);
        p.process (o.l.data() + i, o.r.data() + i, n);
    }
    return o;
}
static double energy (const std::vector<float>& v, double from, double to)
{
    double e = 0; const size_t a = (size_t) (from * SR), b = std::min (v.size(), (size_t) (to * SR));
    for (size_t i = a; i < b; ++i) e += (double) v[i] * v[i];
    return e / std::max<size_t> (1, b - a);
}
static double db (double e) { return 10.0 * std::log10 (std::max (1e-30, e)); }
static std::vector<float> impulse (double secs) { std::vector<float> x ((size_t) (secs * SR), 0.0f); x[0] = 1.0f; return x; }
static std::vector<float> sine (double hz, double secs, float a = 0.5f)
{
    std::vector<float> x ((size_t) (secs * SR));
    for (size_t i = 0; i < x.size(); ++i) x[i] = a * (float) std::sin (2.0 * kPi * hz * (double) i / SR);
    return x;
}
// the main frequency of v[from..to) by zero crossings
static double freqOf (const std::vector<float>& v, double from, double to)
{
    int z = 0; const size_t a = (size_t) (from * SR), b = (size_t) (to * SR);
    for (size_t i = a + 1; i < b; ++i) if ((v[i - 1] < 0) != (v[i] < 0)) ++z;
    return z / 2.0 / (to - from);
}
static Processor& fresh (Processor& p, int machine, int program, float mix = 1.0f)
{
    p.loadStyleDefaults (machine); p.set (pProgram, (float) program); p.set (pMix, mix); p.prepare (SR);
    return p;
}

int main()
{
    // every machine and program: finite, bounded, and mix 0 is the dry signal
    for (int m = 0; m < kMachines; ++m)
        for (int g = 0; g < machines()[(size_t) m].programs; ++g)
        {
            Processor p; fresh (p, m, g);
            auto o = run (p, sine (440, 1.0));
            float pk = 0; bool finite = true;
            for (size_t i = 0; i < o.l.size(); ++i) { finite = finite && std::isfinite (o.l[i]) && std::isfinite (o.r[i]); pk = std::max ({ pk, std::abs (o.l[i]), std::abs (o.r[i]) }); }
            const auto& mc = machines()[(size_t) m];
            CHECK (finite && pk < 4.0f, "%s / %s: finite and bounded (peak %.2f)", mc.name, mc.prog[g].name, pk);
            CHECK (pk > 0.01f, "%s / %s: makes sound (peak %.4f)", mc.name, mc.prog[g].name, pk);
            Processor d; fresh (d, m, g, 0.0f);
            const auto in = sine (440, 0.2);
            auto od = run (d, in);
            double err = 0; for (size_t i = 0; i < in.size(); ++i) err = std::max (err, (double) std::abs (od.l[i] - in[i]));
            CHECK (err < 1e-6, "%s / %s: mix 0 is the dry signal (%.2g)", mc.name, mc.prog[g].name, err);
        }

    {   // a hall's tail: about 60 dB per DECAY
        Processor p; fresh (p, kLumen48, 0); p.set (pDecay, 2.0f); p.set (pModDepth, 0); p.set (pHiCut, 20000);
        auto o = run (p, impulse (3.0));
        const double a = db (energy (o.l, 0.4, 0.6)), b = db (energy (o.l, 1.4, 1.6));
        CHECK (a - b > 18 && a - b < 45, "hall decays about 30 dB a second at DECAY 2 s (%.1f dB)", a - b);
        CHECK (energy (o.l, 0.2, 0.4) > 1e-9, "hall has a tail");
        CHECK (std::abs (db (energy (o.l, 0.3, 1.0)) - db (energy (o.r, 0.3, 1.0))) < 6, "hall tail on both sides");
    }
    {   // pre-delay: nothing before it
        Processor p; fresh (p, kLumen48, 0); p.set (pPredelay, 100);
        auto o = run (p, impulse (0.5));
        CHECK (energy (o.l, 0.0, 0.09) < 1e-12 && energy (o.l, 0.1, 0.3) > 1e-9, "pre-delay holds the reverb back 100 ms");
    }
    {   // the nonlinear gate: full, then cut after its time
        Processor p; fresh (p, kAmbitRoom, 2); p.set (pDecay, 1.0f);   // a 0.4 s gate
        std::vector<float> x ((size_t) (1.5 * SR), 0.0f); for (int i = 0; i < 2000; ++i) x[(size_t) i] = 0.8f * (float) std::sin (0.3 * i);
        auto o = run (p, x);
        const double on = db (energy (o.l, 0.1, 0.35)), off = db (energy (o.l, 0.6, 0.9));
        CHECK (on - off > 30, "nonlinear gate cuts the tail (%.1f dB down)", on - off);
    }
    {   // reverse: the reverb rises, then is cut
        Processor p; fresh (p, kAmbitRoom, 3); p.set (pDecay, 1.0f);
        std::vector<float> x ((size_t) (1.5 * SR), 0.0f); for (int i = 0; i < 2000; ++i) x[(size_t) i] = 0.8f * (float) std::sin (0.3 * i);
        auto o = run (p, x);
        CHECK (energy (o.l, 0.25, 0.38) > energy (o.l, 0.03, 0.12) * 1.5, "reverse rises (%.2g vs %.2g)", energy (o.l, 0.25, 0.38), energy (o.l, 0.03, 0.12));
        CHECK (db (energy (o.l, 0.25, 0.38)) - db (energy (o.l, 0.6, 0.9)) > 30, "reverse is cut after its time");
    }
    {   // freeze holds the tail
        Processor p; fresh (p, kLumen48, 0); p.set (pDecay, 0.5f);
        auto x = sine (300, 0.5); x.resize ((size_t) (2.5 * SR), 0.0f);
        Out o { x, x };
        for (size_t i = 0; i < x.size(); i += 256)
        {
            if (i == (size_t) (0.45 * SR) / 256 * 256) p.set (pFreeze, 1);
            p.process (o.l.data() + i, o.r.data() + i, (int) std::min<size_t> (256, x.size() - i));
        }
        CHECK (db (energy (o.l, 0.6, 0.8)) - db (energy (o.l, 2.2, 2.4)) < 3, "freeze holds the reverb (%.1f dB)", db (energy (o.l, 0.6, 0.8)) - db (energy (o.l, 2.2, 2.4)));
    }
    {   // delay: the echo at TIME, the next one down by FEEDBACK
        Processor p; fresh (p, kLumen42, 0); p.set (pTimeL, 100); p.set (pTimeR, 150); p.set (pFeedback, 0.5f); p.set (pModDepth, 0);
        p.set (pHiCut, 20000); p.set (pLowCut, 20); p.set (pCharacter, 0); p.set (pWidth, 1);
        auto o = run (p, impulse (0.5));
        auto peakAt = [&] (const std::vector<float>& v, double t) { float m = 0; for (int i = -40; i < 40; ++i) m = std::max (m, std::abs (v[(size_t) (t * SR) + i])); return m; };
        const float e1 = peakAt (o.l, 0.100), e2 = peakAt (o.l, 0.200), r1 = peakAt (o.r, 0.150);
        CHECK (e1 > 0.5f && std::abs (e2 / e1 - 0.5f) < 0.12f, "echo at 100 ms, the next at half (%.3f, %.3f)", e1, e2);
        CHECK (r1 > 0.5f && peakAt (o.r, 0.100) < 0.05f, "the right side at its own time");
    }
    {   // hold: the loop keeps playing with the input gone
        Processor p; fresh (p, kAmbitEcho, 3); p.set (pTimeL, 200); p.set (pTimeR, 200); p.set (pFeedback, 0.5f); p.set (pFreeze, 1); p.set (pCharacter, 0);
        p.set (pFreeze, 0);
        auto x = sine (500, 0.3); x.resize ((size_t) (2.0 * SR), 0.0f);
        Out o { x, x };
        for (size_t i = 0; i < x.size(); i += 256)
        {
            if (i >= (size_t) (0.25 * SR)) p.set (pFreeze, 1);
            p.process (o.l.data() + i, o.r.data() + i, (int) std::min<size_t> (256, x.size() - i));
        }
        CHECK (energy (o.l, 1.6, 1.9) > 0.3 * energy (o.l, 0.4, 0.6), "hold keeps the loop going (%.3g vs %.3g)", energy (o.l, 1.6, 1.9), energy (o.l, 0.4, 0.6));
    }
    {   // pitch: an octave up on the left, a fifth down on the right
        Processor p; fresh (p, kPolyshift, 0); p.set (pPitchA, 12); p.set (pPitchB, -7); p.set (pFine, 0); p.set (pCharacter, 0); p.set (pLowCut, 20);
        auto o = run (p, sine (220, 1.0));
        const double fl = freqOf (o.l, 0.3, 0.9), fr = freqOf (o.r, 0.3, 0.9);
        CHECK (std::abs (fl - 440) < 25, "pitch A +12: 440 Hz (%.1f)", fl);
        CHECK (std::abs (fr - 220 * std::pow (2.0, -7 / 12.0)) < 15, "pitch B -7: %.1f Hz (%.1f)", 220 * std::pow (2.0, -7 / 12.0), fr);
        fresh (p, kPolyshift, 1); p.set (pFine, 15); p.set (pCharacter, 0); p.set (pLowCut, 20);
        auto m = run (p, sine (440, 1.0));
        CHECK (std::abs (freqOf (m.l, 0.3, 0.9) - 440) < 12, "micro shift stays near the note (%.1f)", freqOf (m.l, 0.3, 0.9));
    }
    {   // chorus: a wide stereo image that keeps its level
        Processor p; fresh (p, kQuadSpace, 3);
        auto o = run (p, sine (440, 1.0));
        double diff = 0; for (size_t i = 0; i < o.l.size(); ++i) diff += std::abs (o.l[i] - o.r[i]);
        CHECK (diff / o.l.size() > 0.02, "chorus spreads left and right (%.3f)", diff / o.l.size());
        const double lv = db (energy (o.l, 0.3, 1.0)), iv = db (0.125);
        CHECK (std::abs (lv - iv) < 6, "chorus keeps the level (%.1f dB vs %.1f)", lv, iv);
    }
    {   // enhancer: PROCESS lifts the top, LO CONTOUR the bottom, and at 0 / 0 it is flat
        Processor p; fresh (p, kClarity, 0); p.set (pProcess, 10); p.set (pLoContour, 0);
        auto hi = run (p, sine (8000, 0.5));
        CHECK (db (energy (hi.l, 0.2, 0.5)) - db (0.125) > 8, "process lifts 8 kHz (%.1f dB)", db (energy (hi.l, 0.2, 0.5)) - db (0.125));
        fresh (p, kClarity, 0); p.set (pProcess, 0); p.set (pLoContour, 10);
        auto lo = run (p, sine (50, 0.8));
        CHECK (db (energy (lo.l, 0.3, 0.8)) - db (0.125) > 8, "lo contour lifts 50 Hz (%.1f dB)", db (energy (lo.l, 0.3, 0.8)) - db (0.125));
        fresh (p, kClarity, 0); p.set (pProcess, 0); p.set (pLoContour, 0);
        auto flat = run (p, sine (1000, 0.5));
        CHECK (std::abs (db (energy (flat.l, 0.2, 0.5)) - db (0.125)) < 1.0, "enhancer at 0 / 0 is flat");
    }
    {   // the vintage converters narrow the bandwidth
        Processor p; fresh (p, kLumen42, 0); p.set (pTimeL, 10); p.set (pTimeR, 10); p.set (pFeedback, 0); p.set (pModDepth, 0); p.set (pHiCut, 20000);
        p.set (pCharacter, 1);
        auto o = run (p, sine (15000, 0.5));
        fresh (p, kLumen42, 0); p.set (pTimeL, 10); p.set (pTimeR, 10); p.set (pFeedback, 0); p.set (pModDepth, 0); p.set (pHiCut, 20000); p.set (pCharacter, 0);
        auto c = run (p, sine (15000, 0.5));
        CHECK (db (energy (c.l, 0.2, 0.5)) - db (energy (o.l, 0.2, 0.5)) > 6, "character 1 darkens a vintage machine (%.1f dB)", db (energy (c.l, 0.2, 0.5)) - db (energy (o.l, 0.2, 0.5)));
    }

    std::printf (fails == 0 ? "EngineTest passed\n" : "EngineTest: %d failed\n", fails);
    return fails == 0 ? 0 : 1;
}
