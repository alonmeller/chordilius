#include "Synth.h"

namespace chd
{
const char* fxName (int fx)
{
    static const char* names[kNumFx] = { "Reverb", "Delay", "Chorus", "Phaser", "Flanger", "Drive", "Tremolo", "Ensemble" };
    return (fx >= 0 && fx < kNumFx) ? names[fx] : "";
}

void Adsr::configure (const EnvP& p, float sr)
{
    aInc  = 1.0f / (std::max (0.0005f, p.a) * sr);
    dCoef = std::exp (-4.6f / (std::max (0.002f, p.d) * sr));
    sus   = clampv (p.s, 0.0f, 1.0f);
    rCoef = std::exp (-4.6f / (std::max (0.004f, p.r) * sr));
}

static inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

static inline float oscSample (int wave, float ph, float inc, float pw)
{
    switch (wave)
    {
        case kSaw:
            return 2.0f * ph - 1.0f - polyBlep (ph, inc);
        case kPulse:
        {
            float y = (ph < pw ? 1.0f : -1.0f) - (2.0f * pw - 1.0f);
            y += polyBlep (ph, inc);
            float t2 = ph - pw;
            if (t2 < 0.0f) t2 += 1.0f;
            y -= polyBlep (t2, inc);
            return y;
        }
        case kTri:
            return 1.0f - 4.0f * std::fabs (ph - 0.5f);
        default:
            return fastSin (ph);
    }
}

static inline void panGains (float pan, float& l, float& r)
{
    const float ang = (clampv (pan, -1.0f, 1.0f) + 1.0f) * (kPi * 0.25f);
    l = std::cos (ang);
    r = std::sin (ang);
}

//------------------------------------------------------------------------------
void Voice::start (const Sound& s, int midiNote, float velocity, int sourceTag, float sr, uint64_t ageStamp, float glideFromSemis)
{
    active = true; held = true; sustained = false; dying = false; usePrev = false;
    dieGain = 1.0f;
    note = midiNote; vel = clampv (velocity, 0.0f, 1.0f); tag = sourceTag; age = ageStamp;
    rng.seed ((uint32_t) (ageStamp * 2654435761ull) ^ (uint32_t) (midiNote * 7919 + 17));
    lfoPhase = rng.uni();
    lfoTime = 0.0f;
    glideOffset = glideFromSemis;

    switch (s.engine)
    {
        case kEngVA:
        {
            const VaP& p = s.va;
            drift = rng.bip() * p.drift;
            const int u = clampv (p.uni, 1, kMaxUni);
            for (int i = 0; i < u; ++i)
            {
                const float pos = (u == 1) ? 0.0f : ((float) i / (float) (u - 1)) * 2.0f - 1.0f;
                uniRatio[i] = std::exp2 (pos * p.det * 0.5f / 1200.0f);
                panGains (pos * p.spread, uniL[i], uniR[i]);
                phA[i] = rng.uni();
                phB[i] = rng.uni();
            }
            subPhase = 0.0f;
            pitchEnvLevel = 1.0f;
            f1L.reset(); f2L.reset(); f1R.reset(); f2R.reset();
            aenv.configure (p.aenv, sr); aenv.reset(); aenv.gateOn();
            fenv.configure (p.fenv, sr); fenv.reset(); fenv.gateOn();
            panL = panR = 1.0f;
            break;
        }
        case kEngFM:
        {
            const FmP& p = s.fm;
            drift = rng.bip() * 1.5f;
            for (int i = 0; i < 4; ++i)
            {
                fph[i] = 0.0f;
                oenv[i].configure (p.op[i].env, sr);
                oenv[i].reset();
                oenv[i].gateOn();
                const float ks = clampv (std::exp2 (p.op[i].ks * (float) (note - 60) / 12.0f), 0.03f, 2.5f);
                opLevel[i] = p.op[i].level * (1.0f - p.op[i].vel + p.op[i].vel * vel) * ks;
            }
            fbz1 = fbz2 = 0.0f;
            panGains ((float) (note - 60) / 30.0f * p.spread, panL, panR);
            break;
        }
        default:
        {
            const ReedP& p = s.reed;
            drift = rng.bip() * 2.0f;
            rph = 0.0f; rph2 = 0.0f; rTime = 0.0f; rRel = 1.0f; rLp = 0.0f; rDc = 0.0f; rDcIn = 0.0f;
            rE1 = 0.62f; rE2 = 0.38f; rE3 = 1.0f;
            knockEnv = 1.0f; thunkEnv = 0.0f; nz1 = nz2 = 0.0f;
            rReleased = false;
            panGains ((float) (note - 60) / 30.0f * p.spread, panL, panR);
            break;
        }
    }
}

void Voice::release (const Sound& s)
{
    held = false; sustained = false;
    switch (s.engine)
    {
        case kEngVA: aenv.gateOff(); fenv.gateOff(); break;
        case kEngFM: for (auto& e : oenv) e.gateOff(); break;
        default:
            if (! rReleased) { rReleased = true; thunkEnv = s.reed.thunk * (0.4f + 0.6f * vel); }
            break;
    }
}

void Voice::kill (float sr)
{
    if (! active) return;
    dying = true; held = false; sustained = false;
    dieStep = 1.0f / (0.006f * sr);
}

void Voice::render (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx)
{
    float tl[kMaxChunk], tr[kMaxChunk];
    n = std::min (n, (int) kMaxChunk);
    for (int i = 0; i < n; ++i) tl[i] = tr[i] = 0.0f;

    if (s.glide > 0.0f && glideOffset != 0.0f)
    {
        glideOffset *= std::exp (-(float) n / (s.glide * ctx.sr));
        if (std::fabs (glideOffset) < 0.01f) glideOffset = 0.0f;
    }
    else glideOffset = 0.0f;

    switch (s.engine)
    {
        case kEngVA: renderVa (s, tl, tr, n, ctx); break;
        case kEngFM: renderFm (s, tl, tr, n, ctx); break;
        default:     renderReed (s, tl, tr, n, ctx); break;
    }

    const float g = s.gain;
    if (dying)
    {
        for (int i = 0; i < n; ++i)
        {
            L[i] += tl[i] * g * dieGain;
            R[i] += tr[i] * g * dieGain;
            dieGain -= dieStep;
            if (dieGain <= 0.0f) { dieGain = 0.0f; active = false; }
        }
    }
    else
    {
        for (int i = 0; i < n; ++i) { L[i] += tl[i] * g; R[i] += tr[i] * g; }
    }
}

//------------------------------------------------------------------------------
void Voice::renderVa (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx)
{
    const VaP& p = s.va;
    const float sr = ctx.sr;

    lfoTime += (float) n / sr;
    const float lfoFade = p.lfoDelay <= 0.0f ? 1.0f : clampv ((lfoTime - p.lfoDelay) / (p.lfoDelay * 0.5f + 0.05f), 0.0f, 1.0f);
    lfoPhase += p.lfoRate * (float) n / sr;
    lfoPhase -= std::floor (lfoPhase);
    const float lfo = fastSin (lfoPhase);

    float pitchDrop = 0.0f;
    if (p.pitchEnv != 0.0f)
    {
        pitchDrop = p.pitchEnv * pitchEnvLevel;
        pitchEnvLevel *= std::exp (-(float) n / (std::max (0.002f, p.pitchEnvTime) * sr));
    }

    const float cents = (p.vib * lfoFade + ctx.modWheel * 35.0f) * lfo + drift;
    const float f0 = midiToHz ((float) note + ctx.bend + glideOffset + pitchDrop + cents * 0.01f);
    // The fine detune is split between the two oscillators (weighted by their mix) so the pair stays centred on pitch.
    const float mixForTune = clampv (p.mixB, 0.0f, 1.0f);
    const float fA = f0 * std::exp2 (p.octA - (p.fineB * mixForTune * 0.01f) / 12.0f);
    const float fB = f0 * std::exp2 (p.octB + (p.semiB + p.fineB * (1.0f - mixForTune) * 0.01f) / 12.0f);

    const int u = clampv (p.uni, 1, kMaxUni);
    float incA[kMaxUni], incB[kMaxUni];
    for (int i = 0; i < u; ++i)
    {
        incA[i] = std::min (0.45f, fA * uniRatio[i] / sr);
        incB[i] = std::min (0.45f, fB * uniRatio[i] / sr);
    }
    const float incSub = f0 * 0.5f / sr;

    const float pw = clampv (p.pw + p.lfoPwm * lfo, 0.06f, 0.94f);
    const float cutoff = p.cut * std::exp2 (p.envAmt * fenv.level
                                            + p.kt * (float) (note - 60) / 12.0f
                                            + p.velCut * (vel - 0.7f)
                                            + p.lfoCut * lfo * lfoFade);
    const float damp = 2.0f - 1.9f * clampv (p.res, 0.0f, 1.0f);
    const bool four = (p.ftype == kLP24);
    f1L.set (cutoff, four ? 1.2f : damp, sr); f1R.g = f1L.g; f1R.k = f1L.k; f1R.a1 = f1L.a1; f1R.a2 = f1L.a2; f1R.a3 = f1L.a3;
    if (four) { f2L.set (cutoff, damp, sr); f2R.g = f2L.g; f2R.k = f2L.k; f2R.a1 = f2L.a1; f2R.a2 = f2L.a2; f2R.a3 = f2L.a3; }

    const float gA = (1.0f - p.mixB) / std::sqrt ((float) u);
    const float gB = p.mixB / std::sqrt ((float) u);
    const float velGain = 1.0f - p.velAmp + p.velAmp * vel;
    const float trem = 1.0f - p.lfoAmp * lfoFade * (0.5f - 0.5f * lfo);
    const bool useB = p.mixB > 0.001f;
    const bool useA = p.mixB < 0.999f;

    for (int i = 0; i < n; ++i)
    {
        const float e = aenv.tick();
        fenv.tick();

        float sl = 0.0f, sr2 = 0.0f;
        for (int k = 0; k < u; ++k)
        {
            float v = 0.0f;
            if (useA) v += oscSample (p.waveA, phA[k], incA[k], pw) * gA;
            if (useB) v += oscSample (p.waveB, phB[k], incB[k], pw) * gB;
            phA[k] += incA[k]; if (phA[k] >= 1.0f) phA[k] -= 1.0f;
            phB[k] += incB[k]; if (phB[k] >= 1.0f) phB[k] -= 1.0f;
            sl += v * uniL[k];
            sr2 += v * uniR[k];
        }
        if (p.sub > 0.0f)
        {
            subPhase += incSub; if (subPhase >= 1.0f) subPhase -= 1.0f;
            const float sb = fastSin (subPhase) * p.sub * 0.7071f;
            sl += sb; sr2 += sb;
        }
        if (p.noise > 0.0f)
        {
            const float nz = rng.bip() * p.noise * 0.7071f;
            sl += nz; sr2 += nz;
        }

        float lpL, bpL, hpL, lpR, bpR, hpR;
        f1L.tick (sl, lpL, bpL, hpL);
        f1R.tick (sr2, lpR, bpR, hpR);
        float yl, yr;
        switch (p.ftype)
        {
            case kLP24: yl = f2L.lowpass (lpL); yr = f2R.lowpass (lpR); break;
            case kBP:   yl = bpL; yr = bpR; break;
            case kHP:   yl = hpL; yr = hpR; break;
            default:    yl = lpL; yr = lpR; break;
        }
        const float amp = e * velGain * trem;
        L[i] += yl * amp;
        R[i] += yr * amp;
    }

    if (! aenv.active()) active = false;
}

//------------------------------------------------------------------------------
void Voice::renderFm (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx)
{
    const FmP& p = s.fm;
    const float sr = ctx.sr;
    constexpr float inv2pi = 1.0f / kTwoPi;

    lfoTime += (float) n / sr;
    const float lfoFade = p.lfoDelay <= 0.0f ? 1.0f : clampv ((lfoTime - p.lfoDelay) / (p.lfoDelay * 0.5f + 0.05f), 0.0f, 1.0f);
    lfoPhase += p.lfoRate * (float) n / sr;
    lfoPhase -= std::floor (lfoPhase);
    const float lfo = fastSin (lfoPhase);
    const float cents = (p.vib * lfoFade + ctx.modWheel * 35.0f) * lfo + drift;
    const float f0 = midiToHz ((float) note + ctx.bend + glideOffset + cents * 0.01f);

    float inc[4];
    for (int i = 0; i < 4; ++i)
        inc[i] = std::min (0.49f, (f0 * p.op[i].ratio + p.op[i].hz) / sr);

    const float m01 = p.mod[0][1] * inv2pi, m02 = p.mod[0][2] * inv2pi, m03 = p.mod[0][3] * inv2pi;
    const float m12 = p.mod[1][2] * inv2pi, m13 = p.mod[1][3] * inv2pi, m23 = p.mod[2][3] * inv2pi;
    const float fb = p.fb * inv2pi;
    const float velGain = 1.0f - p.velAmp + p.velAmp * vel;
    const float gl = panL * velGain, gr = panR * velGain;

    for (int i = 0; i < n; ++i)
    {
        const float e0 = oenv[0].tick() * opLevel[0];
        const float e1 = oenv[1].tick() * opLevel[1];
        const float e2 = oenv[2].tick() * opLevel[2];
        const float e3 = oenv[3].tick() * opLevel[3];

        const float y3 = fastSin (fph[3] + fb * (fbz1 + fbz2) * 0.5f) * e3;
        fbz2 = fbz1; fbz1 = y3;
        const float y2 = fastSin (fph[2] + m23 * y3) * e2;
        const float y1 = fastSin (fph[1] + m12 * y2 + m13 * y3) * e1;
        const float y0 = fastSin (fph[0] + m01 * y1 + m02 * y2 + m03 * y3) * e0;

        for (int k = 0; k < 4; ++k) { fph[k] += inc[k]; if (fph[k] >= 1.0f) fph[k] -= 1.0f; }

        const float out = p.out[0] * y0 + p.out[1] * y1 + p.out[2] * y2 + p.out[3] * y3;
        L[i] += out * gl;
        R[i] += out * gr;
    }

    bool any = false;
    for (int k = 0; k < 4; ++k)
        if (p.out[k] > 0.0f && oenv[k].active()) any = true;
    if (! any) active = false;
}

//------------------------------------------------------------------------------
void Voice::renderReed (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx)
{
    const ReedP& p = s.reed;
    const float sr = ctx.sr;

    lfoPhase += 5.2f * (float) n / sr;
    lfoPhase -= std::floor (lfoPhase);
    const float cents = ctx.modWheel * 30.0f * fastSin (lfoPhase) + drift;
    const float f0 = midiToHz ((float) note + ctx.bend + glideOffset + cents * 0.01f);
    const float inc = std::min (0.45f, f0 / sr);
    const float f2 = f0 * 6.27f;
    const bool partial = f2 < sr * 0.42f;
    const float inc2 = partial ? f2 / sr : 0.0f;

    const float pitchScale = std::exp2 (-(float) (note - 60) / 30.0f);
    const float c1 = std::exp (-1.0f / (std::max (0.02f, p.decay * 0.20f * pitchScale) * sr));
    const float c2 = std::exp (-1.0f / (std::max (0.05f, p.decay * 1.15f * pitchScale) * sr));
    const float c3 = std::exp (-1.0f / (0.030f * sr));
    const float cKnock = std::exp (-1.0f / (0.007f * sr));
    const float cThunk = std::exp (-1.0f / (0.018f * sr));
    const float cRel = std::exp (-1.0f / (std::max (0.01f, p.release) * sr));
    const float k = clampv (p.bark * (0.30f + 0.80f * vel), 0.0f, 0.75f);
    const float norm = std::pow (1.0f - k, 0.7f);
    const float lpCoef = 1.0f - std::exp (-kTwoPi * (1700.0f + 5200.0f * p.bright + 1800.0f * vel) / sr);
    const float velGain = 1.0f - p.velAmp + p.velAmp * vel;
    const float gl = panL * velGain, gr = panR * velGain;
    const float attInc = 1.0f / (0.0025f * sr);

    for (int i = 0; i < n; ++i)
    {
        rTime = std::min (1.0f, rTime + attInc);
        rE1 *= c1; rE2 *= c2; rE3 *= c3;
        if (rReleased) rRel *= cRel;

        float x = rTime * (rE1 + rE2) * fastSin (rph);
        if (partial) x += rTime * rE3 * p.bright * 0.22f * fastSin (rph2);
        rph += inc;   if (rph >= 1.0f) rph -= 1.0f;
        rph2 += inc2; if (rph2 >= 1.0f) rph2 -= 1.0f;

        const float nz = rng.bip();
        nz1 += (nz - nz1) * 0.30f;
        nz2 += (nz1 - nz2) * 0.04f;
        knockEnv *= cKnock;
        x += (nz1 - nz2) * knockEnv * p.knock * 0.8f * (0.3f + 0.7f * vel);

        float y = x / (1.0f + k * x) * norm;                 // electrostatic pickup curve
        const float dc = y - rDcIn + 0.9985f * rDc;
        rDcIn = y; rDc = dc;
        rLp += (dc - rLp) * lpCoef;

        thunkEnv *= cThunk;
        const float out = rLp * rRel + nz2 * thunkEnv * 2.2f;
        L[i] += out * gl;
        R[i] += out * gr;
    }

    if ((rReleased && rRel < 1.0e-4f && thunkEnv < 1.0e-4f) || (rE1 + rE2) < 2.0e-4f)
        active = false;
}

//------------------------------------------------------------------------------
void PolySynth::prepare (float sampleRate, int voiceLimit, bool monophonic)
{
    ctx.sr = sampleRate;
    limit = clampv (voiceLimit, 1, (int) kMaxVoices);
    mono = monophonic;
    sustain = false;
    for (auto& v : voices) v.active = false;
}

void PolySynth::setSound (const Sound& s)
{
    bool anyActive = false;
    for (auto& v : voices)
    {
        if (! v.active) continue;
        if (v.usePrev) { v.active = false; continue; }   // already fading from an older sound
        v.usePrev = true;
        v.kill (ctx.sr);
        anyActive = true;
    }
    if (anyActive) prevSound = sound;
    sound = s;
}

void PolySynth::noteOn (int note, float velocity, int tag)
{
    note = clampv (note, 0, 127);
    float glideFrom = 0.0f;

    if (mono)
    {
        for (auto& v : voices)
            if (v.active && ! v.dying)
            {
                if (sound.glide > 0.0f) glideFrom = (float) v.note + v.glideOffset - (float) note;
                v.kill (ctx.sr);
            }
    }
    else
    {
        for (auto& v : voices)
            if (v.active && ! v.dying && v.note == note && v.tag == tag)
                v.kill (ctx.sr);
    }

    int sounding = 0;
    for (auto& v : voices)
        if (v.active && ! v.dying) ++sounding;

    if (sounding >= limit)
    {
        Voice* victim = nullptr;
        for (auto& v : voices)          // prefer the oldest released voice
            if (v.active && ! v.dying && ! v.held && (victim == nullptr || v.age < victim->age)) victim = &v;
        if (victim == nullptr)
            for (auto& v : voices)
                if (v.active && ! v.dying && (victim == nullptr || v.age < victim->age)) victim = &v;
        if (victim != nullptr) victim->kill (ctx.sr);
    }

    Voice* slot = nullptr;
    for (auto& v : voices)
        if (! v.active) { slot = &v; break; }
    if (slot == nullptr)
        for (auto& v : voices)
            if (v.dying && (slot == nullptr || v.dieGain < slot->dieGain)) slot = &v;
    if (slot == nullptr) slot = &voices[0];

    slot->start (sound, note, velocity, tag, ctx.sr, ++counter, glideFrom);
    lastNote = note;
}

void PolySynth::noteOff (int note, int tag)
{
    for (auto& v : voices)
    {
        if (! v.active || v.dying || ! v.held || v.note != note || v.tag != tag) continue;
        if (sustain && tag != 1) { v.held = false; v.sustained = true; }
        else v.release (v.usePrev ? prevSound : sound);
    }
}

void PolySynth::allNotesOff (int tag, bool immediately)
{
    for (auto& v : voices)
    {
        if (! v.active || v.dying) continue;
        if (tag >= 0 && v.tag != tag) continue;
        if (immediately) v.kill (ctx.sr);
        else v.release (v.usePrev ? prevSound : sound);
    }
}

void PolySynth::setSustain (bool down)
{
    sustain = down;
    if (! down)
        for (auto& v : voices)
            if (v.active && v.sustained) v.release (v.usePrev ? prevSound : sound);
}

void PolySynth::render (float* L, float* R, int n)
{
    for (auto& v : voices)
        if (v.active)
            v.render (v.usePrev ? prevSound : sound, L, R, n, ctx);
}

int PolySynth::activeVoices() const
{
    int c = 0;
    for (auto& v : voices) if (v.active) ++c;
    return c;
}

void PolySynth::collectNotes (uint32_t mask[4]) const
{
    for (auto& v : voices)
        if (v.active && ! v.dying && (v.held || v.sustained))
            mask[(v.note >> 5) & 3] |= (1u << (v.note & 31));
}
} // namespace chd
