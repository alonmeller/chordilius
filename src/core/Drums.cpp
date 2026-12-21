#include "Drums.h"

namespace chd
{
const char* drumName (int drum)
{
    static const char* n[kNumDrums] = { "KCK", "SNR", "RIM", "CH", "OH", "LT", "MT", "HT" };
    return (drum >= 0 && drum < kNumDrums) ? n[drum] : "";
}

int drumMidiNote (int drum)
{
    static const int n[kNumDrums] = { 36, 38, 37, 42, 46, 43, 47, 50 };
    return (drum >= 0 && drum < kNumDrums) ? n[drum] : 36;
}

int drumFromMidiNote (int note)
{
    for (int d = 0; d < kNumDrums; ++d)
        if (drumMidiNote (d) == note) return d;
    return -1;
}

int drumForPad (int pad)
{
    static const int map[8] = { kHighTom, kMidTom, kLowTom, kOpenHat, kClosedHat, kRim, kSnare, kKick };
    return map[pad & 7];
}

static const KitP kKits[] =
{
    { "Classic",
      52.0f, 2.2f, 0.035f, 0.26f, 0.30f, 0.15f,
      186.0f, 0.085f, 0.15f, 1700.0f, 0.60f, false,
      830.0f, 0.020f,
      1.00f, 0.042f, 0.30f, 7000.0f,
      { 96.0f, 136.0f, 188.0f }, 0.24f, 0.45f,
      { 1.00f, 0.72f, 0.55f, 0.36f, 0.34f, 0.70f, 0.70f, 0.66f } },
    { "Night",
      45.0f, 2.9f, 0.050f, 0.62f, 0.55f, 0.60f,
      205.0f, 0.060f, 0.20f, 1250.0f, 0.28f, true,
      1120.0f, 0.012f,
      1.26f, 0.028f, 0.20f, 8600.0f,
      { 82.0f, 122.0f, 172.0f }, 0.34f, 0.85f,
      { 1.00f, 0.74f, 0.50f, 0.33f, 0.30f, 0.72f, 0.72f, 0.68f } },
};

int numKits() { return (int) (sizeof (kKits) / sizeof (kKits[0])); }
const KitP& kit (int index) { return kKits[clampv (index, 0, numKits() - 1)]; }

void DrumSynth::prepare (float sampleRate)
{
    sr = sampleRate;
    for (auto& x : v) x.on = false;
    hatF.reset(); hatF2.reset(); snF.reset();
    clickT = -1.0f;
}

void DrumSynth::trigger (int drum, float velocity)
{
    if (drum < 0 || drum >= kNumDrums) return;
    V& x = v[drum];
    x.on = true; x.t = 0.0f; x.vel = clampv (velocity, 0.05f, 1.0f);
    x.ph1 = 0.0f; x.ph2 = 0.0f; x.env = 1.0f;
    if (drum == kClosedHat) { v[kOpenHat].env = 0.0f; choke = 0.0f; }
    if (drum == kOpenHat)   choke = 1.0f;
}

void DrumSynth::click (bool accent, bool hatStyle)
{
    clickT = 0.0f;
    clickHat = hatStyle;
    clickFreq = accent ? 1760.0f : 1175.0f;
    clickGain = accent ? 0.55f : 0.38f;
}

void DrumSynth::render (float* L, float* R, int n)
{
    const KitP& k = kit (kitIndex);
    const float dt = 1.0f / sr;

    const bool hatsOn = v[kClosedHat].on || v[kOpenHat].on || (clickT >= 0.0f && clickHat);
    if (hatsOn)
    {
        hatF.set (k.hHp, 0.9f, sr);
        hatF2.set (k.hHp * 1.35f, 1.4f, sr);
    }
    if (v[kSnare].on) snF.set (k.sHp, 1.2f, sr);

    static const float hatFreqs[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
    static const float panL[kNumDrums] = { 0.707f, 0.707f, 0.78f, 0.60f, 0.57f, 0.86f, 0.707f, 0.50f };
    static const float panR[kNumDrums] = { 0.707f, 0.707f, 0.62f, 0.80f, 0.82f, 0.50f, 0.707f, 0.86f };

    for (int i = 0; i < n; ++i)
    {
        float l = 0.0f, r = 0.0f;

        // ---- kick
        if (v[kKick].on)
        {
            V& x = v[kKick];
            const float f = k.kFreq * std::exp2 (k.kSweep * std::exp (-x.t / k.kSweepT));
            x.ph1 += f * dt; if (x.ph1 >= 1.0f) x.ph1 -= 1.0f;
            const float amp = std::exp (-x.t / k.kDecay) * std::min (1.0f, x.t / 0.0008f);
            float y = fastSin (x.ph1) * amp;
            y += rng.bip() * std::exp (-x.t / 0.0025f) * k.kClick * 0.5f;
            y = std::tanh (y * (1.0f + k.kDrive * 3.5f)) / (1.0f + k.kDrive * 0.9f);
            y *= x.vel * k.level[kKick];
            l += y * panL[kKick]; r += y * panR[kKick];
            x.t += dt;
            if (x.t > k.kDecay * 7.0f) x.on = false;
        }

        // ---- snare
        if (v[kSnare].on)
        {
            V& x = v[kSnare];
            const float f = k.sTone * (1.0f + 0.35f * std::exp (-x.t / 0.012f));
            x.ph1 += f * dt;          if (x.ph1 >= 1.0f) x.ph1 -= 1.0f;
            x.ph2 += f * 1.78f * dt;  if (x.ph2 >= 1.0f) x.ph2 -= 1.0f;
            const float tone = (fastSin (x.ph1) + 0.55f * fastSin (x.ph2)) * std::exp (-x.t / k.sToneDecay) * k.sSnap;
            float nEnv = std::exp (-x.t / k.sNoiseDecay);
            if (k.sClap)
            {
                const float t = x.t;
                const float burst = std::exp (-std::fmod (t, 0.011f) / 0.004f);
                nEnv = t < 0.033f ? 0.9f * burst : std::exp (-(t - 0.033f) / k.sNoiseDecay);
            }
            float lp, bp, hp;
            snF.tick (rng.bip(), lp, bp, hp);
            float y = (tone + (hp * 0.6f + bp * 0.5f) * nEnv) * std::min (1.0f, x.t / 0.0005f);
            y *= x.vel * k.level[kSnare];
            l += y * panL[kSnare]; r += y * panR[kSnare];
            x.t += dt;
            if (x.t > 0.033f + k.sNoiseDecay * 7.0f) x.on = false;
        }

        // ---- rim
        if (v[kRim].on)
        {
            V& x = v[kRim];
            x.ph1 += k.rFreq * dt;          if (x.ph1 >= 1.0f) x.ph1 -= 1.0f;
            x.ph2 += k.rFreq * 2.37f * dt;  if (x.ph2 >= 1.0f) x.ph2 -= 1.0f;
            float y = (fastSin (x.ph1) + 0.6f * fastSin (x.ph2)) * std::exp (-x.t / k.rDecay);
            y += rng.bip() * std::exp (-x.t / 0.0015f) * 0.5f;
            y *= x.vel * k.level[kRim];
            l += y * panL[kRim]; r += y * panR[kRim];
            x.t += dt;
            if (x.t > k.rDecay * 8.0f) x.on = false;
        }

        // ---- hats (shared metallic oscillator bank)
        if (hatsOn)
        {
            float metal = 0.0f;
            for (int h = 0; h < 6; ++h)
            {
                hatPh[h] += hatFreqs[h] * k.hTune * 1.9f * dt;
                if (hatPh[h] >= 1.0f) hatPh[h] -= 1.0f;
                metal += hatPh[h] < 0.5f ? 1.0f : -1.0f;
            }
            metal = metal * 0.16f + rng.bip() * 0.35f;
            float lp, bp, hp, lp2, bp2, hp2;
            hatF.tick (metal, lp, bp, hp);
            hatF2.tick (hp, lp2, bp2, hp2);
            const float tone = hp2 * 0.8f + bp2 * 0.5f;

            if (v[kClosedHat].on)
            {
                V& x = v[kClosedHat];
                const float y = tone * std::exp (-x.t / k.hClosed) * x.vel * k.level[kClosedHat];
                l += y * panL[kClosedHat]; r += y * panR[kClosedHat];
                x.t += dt;
                if (x.t > k.hClosed * 8.0f) x.on = false;
            }
            if (v[kOpenHat].on)
            {
                V& x = v[kOpenHat];
                if (choke < 1.0f) x.env *= 0.995f;      // closed hat cuts the open one
                const float y = tone * std::exp (-x.t / k.hOpen) * x.env * x.vel * k.level[kOpenHat];
                l += y * panL[kOpenHat]; r += y * panR[kOpenHat];
                x.t += dt;
                if (x.t > k.hOpen * 8.0f || x.env < 0.001f) x.on = false;
            }
            if (clickT >= 0.0f && clickHat)
            {
                const float y = tone * std::exp (-clickT / 0.03f) * clickGain * 0.9f;
                l += y * 0.7f; r += y * 0.7f;
            }
        }

        // ---- toms
        for (int tI = 0; tI < 3; ++tI)
        {
            V& x = v[kLowTom + tI];
            if (! x.on) continue;
            const float f = k.tFreq[tI] * std::exp2 (k.tSweep * std::exp (-x.t / 0.045f));
            x.ph1 += f * dt; if (x.ph1 >= 1.0f) x.ph1 -= 1.0f;
            float y = fastSin (x.ph1) * std::exp (-x.t / k.tDecay) * std::min (1.0f, x.t / 0.001f);
            y += rng.bip() * std::exp (-x.t / 0.004f) * 0.18f;
            y *= x.vel * k.level[kLowTom + tI];
            l += y * panL[kLowTom + tI]; r += y * panR[kLowTom + tI];
            x.t += dt;
            if (x.t > k.tDecay * 7.0f) x.on = false;
        }

        // ---- metronome click
        if (clickT >= 0.0f)
        {
            if (! clickHat)
            {
                const float y = fastSin (clickT * clickFreq) * std::exp (-clickT / 0.018f) * clickGain;
                l += y * 0.7f; r += y * 0.7f;
            }
            clickT += dt;
            if (clickT > 0.25f) clickT = -1.0f;
        }

        L[i] += l;
        R[i] += r;
    }
}

float beatStepVelocity (char c)
{
    switch (c)
    {
        case 'X': return 1.0f;
        case 'x': return 0.78f;
        case 'o': return 0.42f;
        default:  return 0.0f;
    }
}

//------------------------------------------------------------------------------
// Row order: kick, snare, rim, closed hat, open hat, low tom, mid tom, high tom.
#define NONE16 "................"
#define NONE12 "............"
#define NONE32 "................................"

static const Beat kBeats[] =
{
    // ---------------------------------------------------------------- core set
    { "Straight Eight", 16, 4.0f, 1, 0.0f, 0,
      { "X.......x.x.....", "....X.......X...", NONE16, "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Four on the Floor", 16, 4.0f, 1, 0.0f, 0,
      { "X...X...X...X...", "....x.......x...", NONE16, "x...x...x...x...", "..x...x...x...x.", NONE16, NONE16, NONE16 } },
    { "Mirror Ball", 16, 4.0f, 1, 0.0f, 0,
      { "X...X...X...X...", "....X.......X...", NONE16, "xoxoxoxoxoxoxoxo", "..x...x...x...x.", NONE16, NONE16, NONE16 } },
    { "Boom Bap", 16, 4.0f, 1, 0.20f, 0,
      { "X.....x...X..x..", "....X.......X...", NONE16, "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Half Time", 16, 4.0f, 1, 0.0f, 0,
      { "X.........x.....", "........X.......", NONE16, "x.x.x.x.x.x.x.x.", "..............x.", NONE16, NONE16, NONE16 } },
    { "Autobahn", 16, 4.0f, 1, 0.0f, 0,
      { "X...X.x.X...X.x.", "....X.......X...", NONE16, "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Soul Shuffle", 12, 4.0f, 1, 0.0f, 0,
      { "X.....X..x..", "...X.....X..", NONE12, "x.xx.xx.xx.x", NONE12, NONE12, NONE12, NONE12 } },
    { "Bossa", 16, 4.0f, 2, 0.0f, 0,
      { "X..x....X..x....X..x....X..x....", NONE32, "x..x..x...x..x....x..x...x..x...", "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", NONE32, NONE32, NONE32, NONE32 } },
    { "Sixteen Funk", 16, 4.0f, 1, 0.06f, 0,
      { "X..x..x...x..x..", "....X..o.o..X..o", NONE16, "XoxoXoxoXoxoXoxo", NONE16, NONE16, NONE16, NONE16 } },
    { "One Drop", 16, 4.0f, 1, 0.14f, 0,
      { "........X.......", NONE16, "........X.......", "x.x.x.x.x.x.x.x.", "......x.......x.", NONE16, NONE16, NONE16 } },
    { "Trap Hats", 16, 4.0f, 1, 0.0f, 1,
      { "X.........x..x..", "........X.......", NONE16, "x.x.x.x.x.xxx.xx", "......x.........", NONE16, NONE16, NONE16 } },
    { "Dusty Tape", 16, 4.0f, 1, 0.24f, 0,
      { "X......x..X.....", "....X.......X..o", NONE16, "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Waltz", 12, 3.0f, 1, 0.0f, 0,
      { "X...........", "....x...x...", NONE12, "x.x.x.x.x.x.", NONE12, NONE12, NONE12, NONE12 } },
    { "Six Eight", 12, 3.0f, 1, 0.0f, 0,
      { "X.........x.", "......X.....", NONE12, "x.x.x.x.x.x.", NONE12, NONE12, NONE12, NONE12 } },
    { "Lagos", 16, 4.0f, 1, 0.08f, 0,
      { "X.....x.X..x....", NONE16, "....x..x....x.x.", "x.xxx.xxx.xxx.xx", NONE16, NONE16, NONE16, NONE16 } },
    { "Dembow", 16, 4.0f, 1, 0.0f, 0,
      { "X...X...X...X...", "...x..x....x..x.", NONE16, "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Breakneck", 16, 4.0f, 1, 0.0f, 0,
      { "X.........X.....", "....X..o.o..X...", NONE16, "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Warehouse", 16, 4.0f, 1, 0.0f, 0,
      { "X...X...X...X...", "....x.......x...", NONE16, "ooxoooxoooxoooxo", "..x...x...x...x.", NONE16, NONE16, NONE16 } },
    { "Slow Dance", 16, 4.0f, 1, 0.0f, 0,
      { "X.........x.....", NONE16, "....X.......X...", "x.x.x.x.x.x.x.x.", "..............x.", NONE16, NONE16, NONE16 } },
    { "Tom Tom Club", 16, 4.0f, 1, 0.0f, 0,
      { "X.....x.X.......", "....X.......X...", NONE16, "x.x.x.x.x.x.x.x.", NONE16, "..........x...x.", ".............x..", "......x........." } },

    // ---------------------------------------------------------------- night set
    { "Dusk", 16, 4.0f, 1, 0.0f, 1,
      { "X..x......x..x..", "....X.......X...", NONE16, "x.xxx.x.x.xxx.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Neon", 16, 4.0f, 1, 0.0f, 1,
      { "X.....x....x....", "........X.......", NONE16, "x.x.x.x.x.x.x.x.", "....x.........x.", NONE16, NONE16, NONE16 } },
    { "Chrome", 16, 4.0f, 1, 0.0f, 1,
      { "X......x..x.....", "....X.......X...", NONE16, "xxx.xxx.xxx.xxxx", NONE16, NONE16, NONE16, NONE16 } },
    { "Velour", 16, 4.0f, 1, 0.12f, 1,
      { "X.....x.x...x...", "....X.......X...", "..x......x......", "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Drift", 16, 4.0f, 1, 0.0f, 1,
      { "X.........X.x...", "....X.......X...", NONE16, "..x...x...x...x.", "x.......x.......", NONE16, NONE16, NONE16 } },
    { "Lowlight", 16, 4.0f, 1, 0.0f, 1,
      { "X..x..x..x..x...", "....X.......X...", NONE16, "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Skitter", 16, 4.0f, 1, 0.10f, 1,
      { "X.........x.....", "....X.......X...", NONE16, "x.x.x.xxx.x.x.xx", "..x.......x.....", NONE16, NONE16, NONE16 } },
    { "Static", 16, 4.0f, 2, 0.0f, 1,
      { "X.....x...x.....X..x..x...x..x..", "........X...............X.......", NONE32, "x.x.x.x.x.x.x.x.x.x.x.xxx.x.xxxx", "......x...............x.........", NONE32, NONE32, NONE32 } },
    { "Pulse", 16, 4.0f, 1, 0.0f, 1,
      { "X...x...X...x.x.", "....X.......X...", NONE16, "oxoxoxoxoxoxoxox", NONE16, NONE16, NONE16, NONE16 } },
    { "Canyon", 16, 4.0f, 1, 0.0f, 1,
      { "X.......x..x....", "........X.......", "..x..x....x..x..", "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Vapor", 12, 4.0f, 1, 0.0f, 1,
      { "X.....x..x..", "...X.....X..", NONE12, "xxxxxxxxxxxx", NONE12, NONE12, NONE12, NONE12 } },
    { "Ember", 16, 4.0f, 1, 0.16f, 1,
      { "X..x......X.....", "....X..o....X...", NONE16, "x.x.x.x.x.x.x.x.", "..............x.", NONE16, NONE16, NONE16 } },
    { "Onyx", 16, 4.0f, 1, 0.0f, 1,
      { "X.x.......x..x..", "........X.......", NONE16, "x.x.xxx.x.x.xxx.", NONE16, "..............x.", NONE16, NONE16 } },
    { "Mirage", 16, 4.0f, 1, 0.0f, 1,
      { "X.....x.....x...", "....X.......X.x.", NONE16, "x..x..x.x..x..x.", "..x.......x.....", NONE16, NONE16, NONE16 } },
    { "Tunnel", 16, 4.0f, 1, 0.0f, 1,
      { "X...X...X...X...", "....X.......X...", NONE16, "..x...x...x...x.", "..x...x...x...x.", NONE16, NONE16, NONE16 } },
    { "Orbit", 16, 4.0f, 2, 0.0f, 1,
      { "X..x....x.x.....X..x....x.x..x..", "....X.......X.......X.......X.xx", NONE32, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", NONE32, NONE32, NONE32, NONE32 } },
    { "Sway", 16, 4.0f, 1, 0.18f, 1,
      { "X.....x.x.......", "....X.......X...", "..........x..x..", "x.x.x.x.x.x.x.x.", NONE16, NONE16, NONE16, NONE16 } },
    { "Flicker", 16, 4.0f, 1, 0.0f, 1,
      { "X.........x.x...", "........X.......", NONE16, "xxxxx.x.xxxxx.xx", "......x.........", NONE16, NONE16, NONE16 } },
};

int numBeats() { return (int) (sizeof (kBeats) / sizeof (kBeats[0])); }
const Beat& beat (int index) { return kBeats[clampv (index, 0, numBeats() - 1)]; }
} // namespace chd
