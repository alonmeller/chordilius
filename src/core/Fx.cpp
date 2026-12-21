#include "Fx.h"

namespace chd
{
//------------------------------------------------------------------------------
void PlateReverb::prepare (float sr)
{
    scale = sr / 29761.0f;
    auto len = [this] (int n) { return std::max (2, (int) std::lround ((float) n * scale)); };

    preLen = std::max (2, (int) (0.012f * sr));
    pre.resize (preLen + 8);

    auto setAp = [&] (Allpass& a, int n, float g, int extra = 0)
    {
        a.len = len (n);
        a.g = g;
        a.d.resize (a.len + len (extra) + 8);
    };
    setAp (in1, 142, 0.75f);
    setAp (in2, 107, 0.75f);
    setAp (in3, 379, 0.625f);
    setAp (in4, 277, 0.625f);
    setAp (modL, 672, 0.70f, 40);
    setAp (modR, 908, 0.70f, 40);
    setAp (apL, 1800, 0.50f);
    setAp (apR, 2656, 0.50f);

    lL1 = len (4453); lL2 = len (3720); lR1 = len (4217); lR2 = len (3163);
    dL1.resize (lL1 + 8); dL2.resize (lL2 + 8); dR1.resize (lR1 + 8); dR2.resize (lR2 + 8);

    static const int taps[14] = { 266, 2974, 1913, 1996, 1990, 187, 1066, 353, 3627, 1228, 2673, 2111, 335, 121 };
    for (int i = 0; i < 14; ++i) tap[i] = len (taps[i]);

    modBaseL = (float) modL.len;
    modBaseR = (float) modR.len;
    modDepth = 12.0f * scale;
    lfoInc = 0.7f / sr;
    clear();
}

void PlateReverb::clear()
{
    pre.clear();
    for (Allpass* a : { &in1, &in2, &in3, &in4, &modL, &modR, &apL, &apR }) a->d.clear();
    dL1.clear(); dL2.clear(); dR1.clear(); dR2.clear();
    lpIn = dampL = dampR = tankL = tankR = 0.0f;
}

void PlateReverb::process (float inL, float inR, float& outL, float& outR)
{
    float x = (inL + inR) * 0.5f;
    pre.write (x);
    x = pre.read (preLen - 1);
    lpIn += (x - lpIn) * 0.85f;                      // input bandwidth
    x = in4.tick (in3.tick (in2.tick (in1.tick (lpIn))));

    lfo += lfoInc; if (lfo >= 1.0f) lfo -= 1.0f;
    const float m = fastSin (lfo) * modDepth;

    // left half of the tank (fed by the right half)
    float a = x + decay * tankR;
    a = modL.tickMod (a, modBaseL + m);
    dL1.write (a);
    a = dL1.read (lL1 - 1);
    dampL += (a - dampL) * (1.0f - damping);
    a = dampL * decay;
    a = apL.tick (a);
    dL2.write (a);
    const float nextTankL = dL2.read (lL2 - 1);

    // right half
    float b = x + decay * tankL;
    b = modR.tickMod (b, modBaseR - m);
    dR1.write (b);
    b = dR1.read (lR1 - 1);
    dampR += (b - dampR) * (1.0f - damping);
    b = dampR * decay;
    b = apR.tick (b);
    dR2.write (b);
    const float nextTankR = dR2.read (lR2 - 1);

    tankL = nextTankL;
    tankR = nextTankR;

    outL = 0.6f * (dR1.read (tap[0]) + dR1.read (tap[1]) - apR.d.read (tap[2]) + dR2.read (tap[3])
                   - dL1.read (tap[4]) - apL.d.read (tap[5]) - dL2.read (tap[6]));
    outR = 0.6f * (dL1.read (tap[7]) + dL1.read (tap[8]) - apL.d.read (tap[9]) + dL2.read (tap[10])
                   - dR1.read (tap[11]) - apR.d.read (tap[12]) - dR2.read (tap[13]));
}

//------------------------------------------------------------------------------
void FxChain::prepare (float sampleRate)
{
    sr = sampleRate;
    flL.resize ((int) (0.02f * sr)); flR.resize ((int) (0.02f * sr));
    chL.resize ((int) (0.05f * sr)); chR.resize ((int) (0.05f * sr));
    enL.resize ((int) (0.03f * sr)); enR.resize ((int) (0.03f * sr));
    dlL.resize ((int) (2.2f * sr));  dlR.resize ((int) (2.2f * sr));
    reverb.prepare (sr);
    dlTime = 0.75f * 60.0f / tempo * sr;
    clear();
}

void FxChain::clear()
{
    flL.clear(); flR.clear(); chL.clear(); chR.clear(); enL.clear(); enR.clear(); dlL.clear(); dlR.clear();
    reverb.clear();
    for (auto& ch : phZ) for (auto& z : ch) z = 0.0f;
    phFb[0] = phFb[1] = 0.0f;
    drvLpL = drvLpR = flFbL = flFbR = dlLpL = dlLpR = 0.0f;
    for (int i = 0; i < kNumFx; ++i) amt[i] = target[i];
}

void FxChain::process (float* L, float* R, const float* sendL, const float* sendR, int n)
{
    // smooth the amounts once per call (calls are short sub-blocks)
    const float sm = 1.0f - std::exp (-(float) n / (0.03f * sr));
    for (int i = 0; i < kNumFx; ++i) amt[i] += (target[i] - amt[i]) * sm;

    const float aDrive = amt[kFxDrive], aPhaser = amt[kFxPhaser], aFlanger = amt[kFxFlanger];
    const float aChorus = amt[kFxChorus], aEns = amt[kFxEnsemble], aTrem = amt[kFxTremolo];
    const float aDelay = amt[kFxDelay], aRev = amt[kFxReverb];

    const float drvGain = 1.0f + aDrive * aDrive * 24.0f;
    const float drvNorm = 1.0f / std::tanh (std::min (drvGain, 3.0f) * 0.6f + 0.4f);
    const float drvMix = std::min (1.0f, aDrive * 4.0f);
    const float drvLpC = 1.0f - std::exp (-kTwoPi * (9000.0f - 4500.0f * aDrive) / sr);

    const float targetDelay = clampv (0.75f * 60.0f / tempo * sr, 64.0f, (float) dlL.capacity() - 8.0f);
    const float dlFb = 0.22f + 0.45f * aDelay;
    const float dlLpC = 1.0f - std::exp (-kTwoPi * 4200.0f / sr);

    reverb.setDecay (0.50f + 0.42f * aRev);
    reverb.setDamping (0.45f - 0.2f * aRev);
    const float revWet = std::sqrt (aRev) * 0.55f;
    const bool revOn = aRev > 0.002f || sendL != nullptr;

    float phCoef[2] = { 0.0f, 0.0f };
    if (aPhaser > 0.002f)
    {
        phLfo += (0.25f + 0.5f * aPhaser) * (float) n / sr;
        phLfo -= std::floor (phLfo);
        for (int c = 0; c < 2; ++c)
        {
            const float lf = fastSin (phLfo + (c == 0 ? 0.0f : 0.25f));
            const float t = std::tan (kPi * 700.0f * std::exp2 (lf * 1.6f) / sr);
            phCoef[c] = (t - 1.0f) / (t + 1.0f);
        }
    }
    const float phMix = 0.5f * std::min (1.0f, aPhaser * 2.0f);

    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];

        // ---- drive
        if (aDrive > 0.002f)
        {
            float dl = std::tanh (l * drvGain) * drvNorm, dr = std::tanh (r * drvGain) * drvNorm;
            drvLpL += (dl - drvLpL) * drvLpC; drvLpR += (dr - drvLpR) * drvLpC;
            const float comp = 1.0f / (1.0f + aDrive * 1.6f);
            l += (drvLpL * comp - l) * drvMix;
            r += (drvLpR * comp - r) * drvMix;
        }

        // ---- phaser (six all-pass stages per side)
        if (aPhaser > 0.002f)
        {
            for (int c = 0; c < 2; ++c)
            {
                const float a = phCoef[c];
                float x = (c == 0 ? l : r) + phFb[c] * 0.55f;
                for (int st = 0; st < 6; ++st)
                {
                    const float y = a * x + phZ[c][st];
                    phZ[c][st] = x - a * y;
                    x = y;
                }
                phFb[c] = x;
                if (c == 0) l += (x - l) * phMix;
                else        r += (x - r) * phMix;
            }
        }

        // ---- flanger
        if (aFlanger > 0.002f)
        {
            flLfo += 0.22f / sr; if (flLfo >= 1.0f) flLfo -= 1.0f;
            const float lf = fastSin (flLfo);
            const float dL = (0.0030f + 0.0024f * lf) * sr, dR = (0.0030f - 0.0024f * lf) * sr;
            const float fb = 0.35f + 0.5f * aFlanger;
            flL.write (l + flFbL * fb);
            flR.write (r + flFbR * fb);
            flFbL = flL.readFrac (dL);
            flFbR = flR.readFrac (dR);
            const float mix = 0.5f * std::min (1.0f, aFlanger * 2.0f);
            l += flFbL * mix; r += flFbR * mix;
        }

        // ---- chorus (two voices per side)
        if (aChorus > 0.002f)
        {
            chLfo += 0.55f / sr; if (chLfo >= 1.0f) chLfo -= 1.0f;
            chL.write (l); chR.write (r);
            const float d1 = (0.0125f + 0.0034f * fastSin (chLfo)) * sr;
            const float d2 = (0.0165f + 0.0038f * fastSin (chLfo + 0.33f)) * sr;
            const float d3 = (0.0140f + 0.0034f * fastSin (chLfo + 0.5f)) * sr;
            const float d4 = (0.0180f + 0.0038f * fastSin (chLfo + 0.83f)) * sr;
            const float wl = chL.readFrac (d1) + chR.readFrac (d2) * 0.6f;
            const float wr = chR.readFrac (d3) + chL.readFrac (d4) * 0.6f;
            const float mix = 0.45f * std::min (1.0f, aChorus * 1.5f);
            l = l * (1.0f - mix * 0.3f) + wl * mix;
            r = r * (1.0f - mix * 0.3f) + wr * mix;
        }

        // ---- ensemble (three phases, slow + fast modulation)
        if (aEns > 0.002f)
        {
            enSlow += 0.61f / sr; if (enSlow >= 1.0f) enSlow -= 1.0f;
            enFast += 5.9f / sr;  if (enFast >= 1.0f) enFast -= 1.0f;
            const float in = (l + r) * 0.5f;
            enL.write (in);
            float v[3];
            for (int k = 0; k < 3; ++k)
            {
                const float ph = (float) k / 3.0f;
                const float d = (0.0065f + 0.0019f * fastSin (enSlow + ph) + 0.00025f * fastSin (enFast + ph)) * sr;
                v[k] = enL.readFrac (d);
            }
            const float mix = 0.6f * std::min (1.0f, aEns * 1.4f);
            l = l * (1.0f - mix * 0.5f) + (v[0] + v[1] * 0.5f) * mix;
            r = r * (1.0f - mix * 0.5f) + (v[2] + v[1] * 0.5f) * mix;
        }

        // ---- tremolo
        if (aTrem > 0.002f)
        {
            trLfo += (3.8f + 2.6f * aTrem) / sr; if (trLfo >= 1.0f) trLfo -= 1.0f;
            const float depth = std::min (0.9f, aTrem * 1.1f);
            l *= 1.0f - depth * (0.5f - 0.5f * fastSin (trLfo));
            r *= 1.0f - depth * (0.5f - 0.5f * fastSin (trLfo + 0.12f));
        }

        // ---- tempo delay (dotted eighth, ping-pong)
        dlTime += (targetDelay - dlTime) * 0.0004f;
        if (aDelay > 0.002f)
        {
            const float tapL = dlL.readFrac (dlTime), tapR = dlR.readFrac (dlTime);
            dlLpL += (tapL - dlLpL) * dlLpC; dlLpR += (tapR - dlLpR) * dlLpC;
            dlL.write ((l + r) * 0.5f + dlLpR * dlFb);
            dlR.write (dlLpL * dlFb);
            const float wet = std::min (0.65f, aDelay * 0.8f);
            l += tapL * wet; r += tapR * wet;
        }
        else
        {
            dlL.write (0.0f); dlR.write (0.0f);
        }

        // ---- reverb
        if (revOn)
        {
            float wl, wr;
            const float sl = sendL != nullptr ? sendL[i] : 0.0f, sr2 = sendR != nullptr ? sendR[i] : 0.0f;
            reverb.process (l * revWet + sl, r * revWet + sr2, wl, wr);
            l += wl; r += wr;
        }

        L[i] = l; R[i] = r;
    }
}
} // namespace chd
