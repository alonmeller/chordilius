// The eight treble effects plus the master section helpers.
#pragma once

#include "Common.h"
#include "Synth.h"

namespace chd
{
class DelayLine
{
public:
    void resize (int samples)
    {
        int size = 16;
        while (size < samples + 4) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    inline void write (float v) { buf[(size_t) w] = v; w = (w + 1) & mask; }
    inline float read (int delay) const { return buf[(size_t) ((w - 1 - delay) & mask)]; }
    inline float readFrac (float delay) const
    {
        const int d = (int) delay;
        const float f = delay - (float) d;
        const float a = buf[(size_t) ((w - 1 - d) & mask)];
        const float b = buf[(size_t) ((w - 2 - d) & mask)];
        return a + (b - a) * f;
    }
    int capacity() const { return mask; }
private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

/** Plate reverb after Dattorro's 1997 topology. */
class PlateReverb
{
public:
    void prepare (float sr);
    void clear();
    void setDecay (float d)   { decay = clampv (d, 0.0f, 0.97f); }
    void setDamping (float d) { damping = clampv (d, 0.0f, 0.95f); }
    void process (float inL, float inR, float& outL, float& outR);
private:
    struct Allpass
    {
        DelayLine d; int len = 1; float g = 0.5f;
        inline float tick (float x)
        {
            const float z = d.read (len - 1);
            const float y = x - g * z;       // feed-forward/back lattice
            d.write (y);
            return z + g * y;
        }
        inline float tickMod (float x, float delay)
        {
            const float z = d.readFrac (delay);
            const float y = x + g * z;
            d.write (y);
            return z - g * y;
        }
    };
    float scale = 1.0f, decay = 0.6f, damping = 0.35f, lpIn = 0.0f, dampL = 0.0f, dampR = 0.0f;
    float tankL = 0.0f, tankR = 0.0f, lfo = 0.0f, lfoInc = 0.0f;
    DelayLine pre;
    int preLen = 1;
    Allpass in1, in2, in3, in4, modL, modR, apL, apR;
    DelayLine dL1, dL2, dR1, dR2;
    int lL1 = 1, lL2 = 1, lR1 = 1, lR2 = 1;
    int tap[14] {};
    float modBaseL = 0.0f, modBaseR = 0.0f, modDepth = 0.0f;
};

/** All treble effects in a fixed chain. Amounts are 0..1; zero bypasses the stage. */
class FxChain
{
public:
    void prepare (float sampleRate);
    void clear();
    void setAmount (int fx, float amount) { if (fx >= 0 && fx < kNumFx) target[fx] = clampv (amount, 0.0f, 1.0f); }
    void setTempo (float bpm)             { tempo = clampv (bpm, 30.0f, 300.0f); }
    /** Extra signal (e.g. drums) sent straight into the reverb. */
    void process (float* L, float* R, const float* sendL, const float* sendR, int n);
private:
    float sr = 48000.0f, tempo = 110.0f;
    float target[kNumFx] {}, amt[kNumFx] {};
    // drive
    float drvLpL = 0.0f, drvLpR = 0.0f;
    // phaser
    float phZ[2][6] {}, phFb[2] {}, phLfo = 0.0f;
    // flanger
    DelayLine flL, flR; float flLfo = 0.0f, flFbL = 0.0f, flFbR = 0.0f;
    // chorus
    DelayLine chL, chR; float chLfo = 0.0f;
    // ensemble
    DelayLine enL, enR; float enSlow = 0.0f, enFast = 0.0f;
    // tremolo
    float trLfo = 0.0f;
    // delay
    DelayLine dlL, dlR; float dlLpL = 0.0f, dlLpR = 0.0f, dlTime = 0.0f;
    PlateReverb reverb;
};

/** Smooth soft clipper for the master bus. */
inline float softClip (float x)
{
    const float a = std::fabs (x);
    if (a <= 0.7f) return x;
    const float y = 0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f);
    return x < 0.0f ? -y : y;
}
} // namespace chd
