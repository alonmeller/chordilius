#include "Presets.h"

namespace chd
{
namespace
{
struct FxSet { float rev = 0, dly = 0, cho = 0, pha = 0, fla = 0, drv = 0, trm = 0, ens = 0; };

Sound make (const char* name, int engine, int mainFx, const FxSet& f)
{
    Sound s;
    s.setName (name);
    s.engine = engine;
    s.fxMain = mainFx;
    s.fx[kFxReverb] = f.rev;  s.fx[kFxDelay] = f.dly;   s.fx[kFxChorus] = f.cho;  s.fx[kFxPhaser] = f.pha;
    s.fx[kFxFlanger] = f.fla; s.fx[kFxDrive] = f.drv;   s.fx[kFxTremolo] = f.trm; s.fx[kFxEnsemble] = f.ens;
    return s;
}

//---------------------------------------------------------------- reed piano
Sound reed (const char* name, float bark, float bright, float decay, float knock, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngReed, mainFx, f);
    s.reed.bark = bark; s.reed.bright = bright; s.reed.decay = decay; s.reed.knock = knock;
    s.reed.thunk = 0.25f + knock * 0.3f;
    return s;
}

//---------------------------------------------------------------- FM families
Sound fmEP (const char* name, float tine, float bark, float decay, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngFM, mainFx, f);
    FmP& p = s.fm;
    p.op[0] = { 1.0f, 0.0f, 1.0f, { 0.002f, decay * 2.4f, 0.0f, 0.22f }, 0.35f, -0.10f };
    p.op[1] = { 1.0f, 0.0f, 1.0f, { 0.002f, decay * 0.9f, 0.10f, 0.20f }, 0.90f, -0.35f };
    p.op[2] = { 1.0f, 0.9f, 0.85f, { 0.002f, decay * 1.7f, 0.0f, 0.22f }, 0.40f, -0.10f };
    p.op[3] = { 14.0f, 0.0f, 1.0f, { 0.001f, 0.09f + 0.25f * tine, 0.0f, 0.10f }, 0.90f, -0.60f };
    p.mod[0][1] = 0.9f + bark * 2.4f;
    p.mod[2][3] = 0.5f + tine * 1.7f;
    p.out[0] = 0.70f; p.out[1] = 0.0f; p.out[2] = 0.50f; p.out[3] = 0.0f;
    p.velAmp = 0.75f;
    return s;
}

Sound fmBell (const char* name, float ratio, float index, float decay, float shimmer, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngFM, mainFx, f);
    FmP& p = s.fm;
    p.op[0] = { 1.0f, 0.0f, 1.0f, { 0.001f, decay, 0.0f, decay * 0.45f }, 0.40f, -0.10f };
    p.op[1] = { ratio, 0.0f, 1.0f, { 0.001f, decay * 0.7f, 0.0f, decay * 0.35f }, 0.80f, -0.40f };
    p.op[2] = { 1.0f, 1.6f, 0.7f, { 0.001f, decay * 0.8f, 0.0f, decay * 0.4f }, 0.40f, -0.10f };
    p.op[3] = { ratio * 2.0f + 0.013f, 0.0f, 1.0f, { 0.001f, decay * 0.35f, 0.0f, 0.2f }, 0.80f, -0.60f };
    p.mod[0][1] = index;
    p.mod[2][3] = index * shimmer;
    p.out[0] = 0.65f; p.out[2] = 0.40f;
    p.velAmp = 0.7f;
    return s;
}

Sound fmMallet (const char* name, float ratio, float index, float decay, float strike, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngFM, mainFx, f);
    FmP& p = s.fm;
    p.op[0] = { 1.0f, 0.0f, 1.0f, { 0.001f, decay, 0.0f, decay * 0.5f }, 0.45f, -0.15f };
    p.op[1] = { ratio, 0.0f, 1.0f, { 0.001f, 0.05f + strike * 0.12f, 0.0f, 0.08f }, 0.85f, -0.50f };
    p.op[2] = { 2.0f, 0.0f, 0.25f, { 0.001f, decay * 0.4f, 0.0f, 0.2f }, 0.50f, -0.30f };
    p.mod[0][1] = index;
    p.out[0] = 0.85f; p.out[2] = 0.25f;
    p.velAmp = 0.75f;
    return s;
}

Sound fmOrgan (const char* name, float d16, float d8, float d4, float d3, float bite, float attack, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngFM, mainFx, f);
    FmP& p = s.fm;
    const EnvP e { attack, 0.2f, 1.0f, 0.07f };
    p.op[0] = { 0.5f, 0.0f, d16, e, 0.05f, 0.0f };
    p.op[1] = { 1.0f, 0.3f, d8, e, 0.05f, 0.0f };
    p.op[2] = { 2.0f, 0.0f, d4, e, 0.05f, -0.10f };
    p.op[3] = { 3.0f, 0.5f, d3, e, 0.05f, -0.20f };
    p.fb = bite;
    p.out[0] = 0.5f; p.out[1] = 0.5f; p.out[2] = 0.5f; p.out[3] = 0.5f;
    p.velAmp = 0.1f;
    return s;
}

Sound fmPluck (const char* name, float ratio, float index, float decay, float fb, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngFM, mainFx, f);
    FmP& p = s.fm;
    p.op[0] = { 1.0f, 0.0f, 1.0f, { 0.001f, decay, 0.0f, decay * 0.4f }, 0.45f, -0.10f };
    p.op[1] = { ratio, 0.0f, 1.0f, { 0.001f, decay * 0.22f, 0.04f, 0.1f }, 0.85f, -0.45f };
    p.op[3] = { 1.0f, 0.0f, 0.0f, { 0.001f, 0.1f, 0.0f, 0.1f }, 0.0f, 0.0f };
    p.mod[0][1] = index;
    p.fb = fb;
    p.out[0] = 1.0f;
    p.velAmp = 0.75f;
    return s;
}

Sound fmBrass (const char* name, float index, float attack, float fb, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngFM, mainFx, f);
    FmP& p = s.fm;
    p.op[0] = { 1.0f, 0.0f, 1.0f, { attack * 0.6f, 0.3f, 0.9f, 0.18f }, 0.40f, 0.0f };
    p.op[1] = { 1.0f, 0.4f, 1.0f, { attack, 0.5f, 0.65f, 0.2f }, 0.85f, -0.35f };
    p.op[2] = { 1.0f, -0.6f, 0.6f, { attack * 0.6f, 0.3f, 0.9f, 0.18f }, 0.40f, 0.0f };
    p.op[3] = { 2.0f, 0.0f, 1.0f, { attack * 1.2f, 0.4f, 0.5f, 0.2f }, 0.85f, -0.5f };
    p.mod[0][1] = index;
    p.mod[2][3] = index * 0.5f;
    p.fb = fb;
    p.out[0] = 0.7f; p.out[2] = 0.4f;
    p.vib = 5.0f; p.lfoDelay = 0.45f; p.lfoRate = 5.2f;
    p.velAmp = 0.6f;
    return s;
}

Sound fmPad (const char* name, float ratio, float index, float attack, float release, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngFM, mainFx, f);
    FmP& p = s.fm;
    p.op[0] = { 1.0f, 0.0f, 1.0f, { attack, 2.0f, 0.85f, release }, 0.25f, 0.0f };
    p.op[1] = { ratio, 0.3f, 1.0f, { attack * 1.6f, 3.0f, 0.5f, release }, 0.6f, -0.4f };
    p.op[2] = { 1.0f, -1.1f, 0.8f, { attack * 1.2f, 2.0f, 0.85f, release }, 0.25f, 0.0f };
    p.op[3] = { ratio * 2.0f, 0.7f, 1.0f, { attack * 2.0f, 2.5f, 0.3f, release }, 0.6f, -0.6f };
    p.mod[0][1] = index;
    p.mod[2][3] = index * 0.6f;
    p.out[0] = 0.6f; p.out[2] = 0.5f;
    p.velAmp = 0.35f;
    p.spread = 0.5f;
    return s;
}

//---------------------------------------------------------------- analogue families
Sound vaPad (const char* name, float cut, float res, float envAmt, float attack, float release, int uni, float det,
             int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngVA, mainFx, f);
    VaP& p = s.va;
    p.waveA = kSaw; p.waveB = kSaw; p.fineB = 9.0f; p.mixB = 0.5f;
    p.uni = uni; p.det = det; p.spread = 0.85f;
    p.ftype = kLP24; p.cut = cut; p.res = res; p.envAmt = envAmt; p.kt = 0.4f;
    p.fenv = { attack * 0.8f, 2.5f, 0.6f, release };
    p.aenv = { attack, 1.5f, 0.85f, release };
    p.lfoRate = 0.23f; p.lfoDelay = 0.0f; p.lfoCut = 0.18f;
    p.velAmp = 0.35f; p.velCut = 0.6f; p.drift = 4.0f;
    return s;
}

Sound vaStrings (const char* name, float cut, float attack, float release, float vib, float octB, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngVA, mainFx, f);
    VaP& p = s.va;
    p.waveA = kSaw; p.waveB = kSaw; p.octB = octB; p.fineB = 6.0f; p.mixB = 0.38f;
    p.uni = 2; p.det = 14.0f; p.spread = 0.7f;
    p.ftype = kLP12; p.cut = cut; p.res = 0.05f; p.envAmt = 0.6f; p.kt = 0.6f;
    p.fenv = { attack, 1.0f, 0.8f, release };
    p.aenv = { attack, 0.8f, 0.9f, release };
    p.lfoRate = 5.4f; p.lfoDelay = 0.35f; p.vib = vib;
    p.velAmp = 0.5f; p.velCut = 0.8f;
    return s;
}

Sound vaBrass (const char* name, float cut, float envAmt, float attack, int uni, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngVA, mainFx, f);
    VaP& p = s.va;
    p.waveA = kSaw; p.waveB = kPulse; p.pw = 0.42f; p.fineB = 5.0f; p.mixB = 0.35f;
    p.uni = uni; p.det = 10.0f; p.spread = 0.5f;
    p.ftype = kLP24; p.cut = cut; p.res = 0.12f; p.envAmt = envAmt; p.kt = 0.5f;
    p.fenv = { attack * 1.4f, 0.45f, 0.5f, 0.25f };
    p.aenv = { attack, 0.3f, 0.85f, 0.2f };
    p.lfoRate = 5.0f; p.lfoDelay = 0.45f; p.vib = 4.0f;
    p.velAmp = 0.6f; p.velCut = 1.4f;
    return s;
}

Sound vaPoly (const char* name, float cut, float res, float envAmt, float decay, float sus, float pwm, float sub,
              int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngVA, mainFx, f);
    VaP& p = s.va;
    p.waveA = kPulse; p.waveB = kSaw; p.pw = 0.5f; p.lfoPwm = pwm; p.fineB = 6.0f; p.mixB = 0.4f; p.sub = sub;
    p.uni = 1;
    p.ftype = kLP24; p.cut = cut; p.res = res; p.envAmt = envAmt; p.kt = 0.5f;
    p.fenv = { 0.004f, decay, sus * 0.6f, 0.35f };
    p.aenv = { 0.004f, decay * 1.5f, sus, 0.35f };
    p.lfoRate = 0.8f; p.lfoDelay = 0.0f;
    p.velAmp = 0.55f; p.velCut = 1.0f;
    return s;
}

Sound vaPluck (const char* name, float cut, float envAmt, float decay, float res, int waveB, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngVA, mainFx, f);
    VaP& p = s.va;
    p.waveA = kSaw; p.waveB = waveB; p.fineB = 4.0f; p.mixB = 0.4f;
    p.ftype = kLP24; p.cut = cut; p.res = res; p.envAmt = envAmt; p.kt = 0.6f;
    p.fenv = { 0.001f, decay, 0.0f, decay };
    p.aenv = { 0.001f, decay * 2.6f, 0.0f, decay * 1.4f };
    p.velAmp = 0.65f; p.velCut = 1.5f; p.drift = 2.0f;
    return s;
}

Sound vaLead (const char* name, int waveA, int waveB, float cut, float res, float vib, int uni, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngVA, mainFx, f);
    VaP& p = s.va;
    p.waveA = waveA; p.waveB = waveB; p.fineB = 8.0f; p.mixB = 0.45f;
    p.uni = uni; p.det = 12.0f; p.spread = 0.5f;
    p.ftype = kLP24; p.cut = cut; p.res = res; p.envAmt = 1.2f; p.kt = 0.7f;
    p.fenv = { 0.005f, 0.35f, 0.5f, 0.2f };
    p.aenv = { 0.008f, 0.2f, 0.9f, 0.16f };
    p.lfoRate = 5.6f; p.lfoDelay = 0.3f; p.vib = vib;
    p.velAmp = 0.5f; p.velCut = 0.8f;
    return s;
}

Sound vaChoir (const char* name, float formant, float attack, float release, float breath, int mainFx, const FxSet& f)
{
    Sound s = make (name, kEngVA, mainFx, f);
    VaP& p = s.va;
    p.waveA = kSaw; p.waveB = kPulse; p.pw = 0.3f; p.fineB = 7.0f; p.mixB = 0.4f; p.noise = breath;
    p.uni = 3; p.det = 16.0f; p.spread = 0.8f;
    p.ftype = kBP; p.cut = formant; p.res = 0.32f; p.envAmt = 0.3f; p.kt = 0.2f;
    p.fenv = { attack, 1.5f, 0.7f, release };
    p.aenv = { attack, 1.0f, 0.9f, release };
    p.lfoRate = 5.0f; p.lfoDelay = 0.5f; p.vib = 5.0f;
    p.velAmp = 0.4f; p.velCut = 0.4f;
    return s;
}

//---------------------------------------------------------------- bass families
Sound bassVA (const char* name, int waveA, int waveB, float mixB, float sub, float cut, float res, float envAmt,
              float decay, float sus, float drive)
{
    Sound s = make (name, kEngVA, kFxDrive, {});
    VaP& p = s.va;
    // No sub-oscillator on bass sounds: an octave below the bass register is only rumble and costs headroom.
    (void) sub;
    p.waveA = waveA; p.waveB = waveB; p.fineB = 6.0f; p.mixB = mixB; p.sub = 0.0f;
    p.uni = 1; p.spread = 0.0f; p.drift = 1.0f;
    p.ftype = kLP24; p.cut = cut; p.res = res; p.envAmt = envAmt; p.kt = 0.3f;
    p.fenv = { 0.002f, decay, sus * 0.5f, 0.12f };
    p.aenv = { 0.003f, decay * 3.0f, sus, 0.12f };
    p.velAmp = 0.45f; p.velCut = 0.8f;
    s.drive = drive;
    return s;
}

Sound bass808 (const char* name, float decay, float drop, float drive, float click)
{
    Sound s = make (name, kEngVA, kFxDrive, {});
    VaP& p = s.va;
    (void) click;                                   // the attack comes from the pitch drop alone
    p.waveA = kSine; p.waveB = kTri; p.mixB = 0.12f; p.noise = 0.0f;
    p.uni = 1; p.spread = 0.0f; p.drift = 0.0f;
    p.ftype = kLP12; p.cut = 900.0f; p.res = 0.0f; p.envAmt = 1.0f; p.kt = 0.2f;
    p.fenv = { 0.001f, 0.2f, 0.0f, 0.1f };
    p.aenv = { 0.002f, decay, 0.0f, 0.18f };
    p.pitchEnv = drop; p.pitchEnvTime = 0.035f;
    p.velAmp = 0.35f; p.velCut = 0.3f;
    s.drive = drive;
    return s;
}

Sound bassFM (const char* name, float ratio, float index, float decay, float sus, float fb, float drive)
{
    Sound s = make (name, kEngFM, kFxDrive, {});
    FmP& p = s.fm;
    p.op[0] = { 1.0f, 0.0f, 1.0f, { 0.002f, decay * 3.0f, sus, 0.12f }, 0.4f, 0.0f };
    p.op[1] = { ratio, 0.0f, 1.0f, { 0.001f, decay, sus * 0.3f, 0.1f }, 0.8f, 0.0f };
    p.op[3] = { 1.0f, 0.0f, 0.0f, { 0.001f, 0.1f, 0.0f, 0.1f }, 0.0f, 0.0f };
    p.mod[0][1] = index;
    p.fb = fb;
    p.out[0] = 1.0f;
    p.spread = 0.0f; p.velAmp = 0.5f;
    s.drive = drive;
    return s;
}

std::vector<Sound> buildTreble()
{
    std::vector<Sound> v;
    v.reserve (96);

    // ---------------------------------------------------------------- keys
    v.push_back (reed ("Reed Sixty-Six", 0.50f, 0.50f, 2.2f, 0.30f, kFxTremolo,  { 0.14f, 0, 0.10f, 0, 0, 0, 0.18f, 0 }));
    v.push_back (reed ("Reed Bark",      0.85f, 0.65f, 1.8f, 0.45f, kFxDrive,    { 0.10f, 0, 0, 0, 0, 0.22f, 0, 0 }));
    v.push_back (reed ("Reed Velvet",    0.25f, 0.30f, 2.8f, 0.15f, kFxChorus,   { 0.20f, 0, 0.45f, 0, 0, 0, 0, 0 }));
    v.push_back (reed ("Reed Tremor",    0.55f, 0.45f, 2.3f, 0.30f, kFxTremolo,  { 0.16f, 0, 0, 0, 0, 0, 0.62f, 0 }));
    v.push_back (reed ("Reed Phase",     0.55f, 0.55f, 2.4f, 0.30f, kFxPhaser,   { 0.14f, 0, 0, 0.55f, 0, 0, 0, 0 }));
    v.push_back (reed ("Dusty Reed",     0.70f, 0.35f, 1.9f, 0.50f, kFxDrive,    { 0.12f, 0, 0.12f, 0, 0, 0.42f, 0.10f, 0 }));
    v.push_back (fmEP ("Tine Morning",   0.45f, 0.40f, 1.7f, kFxChorus,          { 0.18f, 0, 0.32f, 0, 0, 0, 0, 0 }));
    v.push_back (fmEP ("Tine Glass",     0.90f, 0.25f, 2.0f, kFxChorus,          { 0.24f, 0, 0.50f, 0, 0, 0, 0, 0 }));
    v.push_back (fmEP ("Tine Mellow",    0.20f, 0.15f, 2.2f, kFxTremolo,         { 0.18f, 0, 0.15f, 0, 0, 0, 0.30f, 0 }));
    v.push_back (fmEP ("Tine Bite",      0.70f, 0.90f, 1.4f, kFxDrive,           { 0.12f, 0, 0.10f, 0, 0, 0.18f, 0, 0 }));
    v.push_back (fmEP ("Tine Wide",      0.55f, 0.35f, 1.9f, kFxEnsemble,        { 0.20f, 0, 0, 0, 0, 0, 0, 0.55f }));
    v.push_back (fmEP ("Night Keys",     0.60f, 0.30f, 1.8f, kFxDelay,           { 0.26f, 0.30f, 0.20f, 0, 0, 0, 0, 0 }));

    // ---------------------------------------------------------------- organs
    v.push_back (fmOrgan ("Parlor Organ",  0.55f, 0.90f, 0.35f, 0.10f, 0.0f, 0.008f, kFxChorus,  { 0.18f, 0, 0.30f, 0, 0, 0, 0, 0 }));
    v.push_back (fmOrgan ("Full Drawbars", 0.85f, 0.90f, 0.75f, 0.60f, 0.6f, 0.004f, kFxDrive,   { 0.14f, 0, 0.35f, 0, 0, 0.18f, 0, 0 }));
    {
        Sound s = fmOrgan ("Percussive Organ", 0.70f, 0.85f, 0.10f, 0.0f, 0.0f, 0.003f, kFxTremolo, { 0.14f, 0, 0.20f, 0, 0, 0, 0.25f, 0 });
        s.fm.op[3] = { 4.0f, 0.0f, 0.9f, { 0.001f, 0.18f, 0.0f, 0.08f }, 0.3f, -0.2f };
        v.push_back (s);
    }
    v.push_back (fmOrgan ("Chapel",        0.60f, 0.80f, 0.70f, 0.45f, 0.2f, 0.060f, kFxReverb,  { 0.55f, 0, 0, 0, 0, 0, 0, 0.15f }));
    {
        Sound s = vaPoly ("Transistor Organ", 4200.0f, 0.05f, 0.2f, 0.4f, 1.0f, 0.0f, 0.0f, kFxTremolo, { 0.12f, 0, 0, 0, 0, 0.10f, 0.35f, 0 });
        s.va.waveA = kPulse; s.va.waveB = kPulse; s.va.octB = 1.0f; s.va.mixB = 0.45f; s.va.pw = 0.5f;
        s.va.aenv = { 0.004f, 0.2f, 1.0f, 0.06f }; s.va.velAmp = 0.1f;
        v.push_back (s);
    }

    // ---------------------------------------------------------------- bells & mallets
    v.push_back (fmBell ("Glass Bell",   3.50f, 2.4f, 4.0f, 0.7f, kFxReverb,  { 0.42f, 0.10f, 0, 0, 0, 0, 0, 0 }));
    v.push_back (fmBell ("Tubular",      2.76f, 3.2f, 5.5f, 0.4f, kFxReverb,  { 0.50f, 0, 0, 0, 0, 0, 0, 0 }));
    v.push_back (fmBell ("Music Box",    7.00f, 1.3f, 1.6f, 0.3f, kFxDelay,   { 0.30f, 0.22f, 0, 0, 0, 0, 0, 0 }));
    {
        Sound s = fmMallet ("Vibes", 4.0f, 1.1f, 3.2f, 0.6f, kFxTremolo, { 0.28f, 0, 0, 0, 0, 0, 0.42f, 0 });
        s.fm.op[0].env.r = 0.9f;
        v.push_back (s);
    }
    v.push_back (fmMallet ("Marimba",    4.0f, 1.8f, 0.55f, 0.2f, kFxReverb,  { 0.22f, 0, 0, 0, 0, 0, 0, 0 }));
    v.push_back (fmMallet ("Kalimba",    6.5f, 1.4f, 0.80f, 0.5f, kFxDelay,   { 0.24f, 0.20f, 0, 0, 0, 0, 0, 0 }));
    v.push_back (fmBell ("Celesta",      4.00f, 1.6f, 1.8f, 0.5f, kFxReverb,  { 0.34f, 0, 0.15f, 0, 0, 0, 0, 0 }));

    // ---------------------------------------------------------------- plucks
    v.push_back (fmPluck ("Clav Funk",   3.0f, 3.6f, 0.50f, 0.8f, kFxPhaser,  { 0.08f, 0, 0, 0.35f, 0, 0.08f, 0, 0 }));
    v.push_back (fmPluck ("Harp",        2.0f, 1.5f, 1.60f, 0.0f, kFxReverb,  { 0.36f, 0, 0, 0, 0, 0, 0, 0 }));
    v.push_back (fmPluck ("Silk Pluck",  5.0f, 2.2f, 0.90f, 0.3f, kFxDelay,   { 0.26f, 0.26f, 0, 0, 0, 0, 0, 0 }));
    v.push_back (fmPluck ("Soft Nylon",  1.0f, 1.6f, 1.10f, 0.2f, kFxChorus,  { 0.24f, 0, 0.22f, 0, 0, 0, 0, 0 }));
    v.push_back (vaPluck ("Synth Pluck", 260.0f, 4.6f, 0.20f, 0.20f, kPulse, kFxDelay,  { 0.20f, 0.28f, 0.20f, 0, 0, 0, 0, 0 }));
    v.push_back (vaPluck ("Pizzicato",   420.0f, 3.2f, 0.11f, 0.05f, kSaw,   kFxReverb, { 0.34f, 0, 0, 0, 0, 0, 0, 0.20f }));
    v.push_back (vaPluck ("Dewdrop",     320.0f, 4.2f, 0.26f, 0.35f, kTri,   kFxDelay,  { 0.30f, 0.42f, 0.15f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaPluck ("Staccato Saw", 600.0f, 3.4f, 0.16f, 0.15f, kSaw, kFxChorus, { 0.18f, 0.12f, 0.40f, 0, 0, 0, 0, 0 });
        s.va.uni = 3; s.va.det = 18.0f;
        v.push_back (s);
    }

    // ---------------------------------------------------------------- pads
    v.push_back (vaPad ("Warm Pad",     900.0f, 0.10f, 1.6f, 0.45f, 1.2f, 3, 18.0f, kFxChorus,   { 0.30f, 0, 0.40f, 0, 0, 0, 0, 0 }));
    v.push_back (vaPad ("Slow Dawn",    520.0f, 0.15f, 2.6f, 1.60f, 2.4f, 3, 20.0f, kFxReverb,   { 0.52f, 0.12f, 0.25f, 0, 0, 0, 0, 0 }));
    v.push_back (fmPad ("Glass Pad",    2.0f, 1.1f, 0.50f, 1.6f, kFxChorus,                      { 0.40f, 0, 0.45f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaPad ("Hollow Pad", 1300.0f, 0.10f, 1.0f, 0.50f, 1.4f, 2, 12.0f, kFxPhaser, { 0.32f, 0, 0.15f, 0.40f, 0, 0, 0, 0 });
        s.va.waveA = kPulse; s.va.waveB = kPulse; s.va.pw = 0.5f; s.va.lfoPwm = 0.28f; s.va.lfoRate = 0.4f;
        v.push_back (s);
    }
    {
        Sound s = vaPad ("Sweep Pad", 350.0f, 0.55f, 4.2f, 0.30f, 1.8f, 2, 14.0f, kFxDelay, { 0.34f, 0.25f, 0.20f, 0, 0, 0, 0, 0 });
        s.va.fenv = { 2.2f, 3.5f, 0.3f, 1.8f };
        v.push_back (s);
    }
    v.push_back (vaChoir ("Air Choir",  1050.0f, 0.35f, 1.1f, 0.05f, kFxEnsemble,                { 0.44f, 0, 0, 0, 0, 0, 0, 0.45f }));
    {
        Sound s = vaPad ("Tape Pad", 1100.0f, 0.08f, 1.2f, 0.25f, 1.0f, 2, 22.0f, kFxEnsemble, { 0.30f, 0, 0, 0, 0, 0.12f, 0, 0.50f });
        s.va.vib = 9.0f; s.va.lfoRate = 0.7f; s.va.lfoDelay = 0.0f; s.va.lfoCut = 0.0f;
        v.push_back (s);
    }
    v.push_back (fmPad ("Deep Space",   3.5f, 1.6f, 1.40f, 3.0f, kFxReverb,                      { 0.68f, 0.25f, 0.20f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaPad ("Halo", 2600.0f, 0.12f, 1.0f, 0.60f, 1.8f, 5, 26.0f, kFxReverb, { 0.50f, 0.10f, 0.30f, 0, 0, 0, 0, 0 });
        s.va.octB = 1.0f; s.va.mixB = 0.35f;
        v.push_back (s);
    }
    {
        Sound s = vaPad ("Dark Matter", 300.0f, 0.20f, 1.4f, 0.90f, 2.6f, 3, 24.0f, kFxReverb, { 0.50f, 0, 0.20f, 0.20f, 0, 0, 0, 0 });
        s.va.octA = -1.0f; s.va.sub = 0.3f;
        v.push_back (s);
    }
    v.push_back (fmPad ("Shimmer",      4.0f, 0.9f, 0.90f, 2.4f, kFxDelay,                       { 0.52f, 0.34f, 0.25f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaPad ("Velvet Fog", 700.0f, 0.05f, 0.8f, 0.80f, 1.6f, 3, 15.0f, kFxEnsemble, { 0.42f, 0, 0, 0, 0, 0, 0, 0.60f });
        s.va.waveA = kTri; s.va.waveB = kSaw; s.va.mixB = 0.3f; s.va.noise = 0.04f;
        v.push_back (s);
    }

    // ---------------------------------------------------------------- strings
    v.push_back (vaStrings ("Ensemble Strings", 3000.0f, 0.22f, 0.60f, 5.0f, 0.0f, kFxEnsemble, { 0.34f, 0, 0, 0, 0, 0, 0, 0.70f }));
    {
        Sound s = vaStrings ("Chamber", 2400.0f, 0.12f, 0.35f, 7.0f, 0.0f, kFxReverb, { 0.40f, 0, 0, 0, 0, 0, 0, 0.25f });
        s.va.uni = 1;
        v.push_back (s);
    }
    v.push_back (vaStrings ("Slow Strings",     2200.0f, 0.90f, 1.20f, 4.0f, 0.0f, kFxReverb,   { 0.50f, 0, 0, 0, 0, 0, 0, 0.50f }));
    v.push_back (vaStrings ("String Machine",   4200.0f, 0.06f, 0.45f, 0.0f, 1.0f, kFxEnsemble, { 0.22f, 0, 0, 0.18f, 0, 0, 0, 0.85f }));
    v.push_back (vaStrings ("Octave Strings",   3400.0f, 0.30f, 0.80f, 5.0f, 1.0f, kFxEnsemble, { 0.38f, 0, 0.15f, 0, 0, 0, 0, 0.55f }));

    // ---------------------------------------------------------------- brass
    v.push_back (vaBrass ("Soft Brass",   420.0f, 2.6f, 0.060f, 1, kFxReverb,  { 0.28f, 0, 0.15f, 0, 0, 0, 0, 0 }));
    v.push_back (vaBrass ("Synth Brass",  520.0f, 3.6f, 0.025f, 2, kFxChorus,  { 0.20f, 0, 0.35f, 0, 0, 0, 0, 0 }));
    v.push_back (vaBrass ("Fanfare",      700.0f, 4.0f, 0.015f, 3, kFxReverb,  { 0.34f, 0.10f, 0.20f, 0, 0, 0, 0, 0 }));
    v.push_back (fmBrass ("FM Horns",     2.6f, 0.050f, 0.6f, kFxReverb,       { 0.30f, 0, 0.12f, 0, 0, 0, 0, 0 }));
    v.push_back (fmBrass ("Mellow Horn",  1.3f, 0.090f, 0.2f, kFxReverb,       { 0.36f, 0, 0, 0, 0, 0, 0, 0 }));

    // ---------------------------------------------------------------- poly synths
    v.push_back (vaPoly ("Chorus Poly",   1700.0f, 0.15f, 1.6f, 0.60f, 0.70f, 0.00f, 0.25f, kFxChorus,  { 0.20f, 0, 0.70f, 0, 0, 0, 0, 0 }));
    v.push_back (vaPoly ("PWM Poly",      2200.0f, 0.10f, 1.0f, 0.80f, 0.80f, 0.32f, 0.00f, kFxChorus,  { 0.24f, 0, 0.35f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaPoly ("Saw Stack", 2600.0f, 0.10f, 1.2f, 0.50f, 0.75f, 0.0f, 0.0f, kFxReverb, { 0.30f, 0.12f, 0.25f, 0, 0, 0, 0, 0 });
        s.va.waveA = kSaw; s.va.waveB = kSaw; s.va.uni = 5; s.va.det = 30.0f; s.va.spread = 0.9f;
        v.push_back (s);
    }
    {
        Sound s = vaPoly ("Soft Square", 1100.0f, 0.05f, 0.8f, 0.90f, 0.85f, 0.0f, 0.15f, kFxChorus, { 0.26f, 0, 0.30f, 0, 0, 0, 0, 0 });
        s.va.mixB = 0.0f;
        v.push_back (s);
    }
    {
        Sound s = vaPoly ("Detuned Dream", 1500.0f, 0.12f, 1.4f, 1.20f, 0.70f, 0.0f, 0.0f, kFxDelay, { 0.36f, 0.30f, 0.30f, 0, 0, 0, 0, 0 });
        s.va.waveA = kSaw; s.va.fineB = 22.0f; s.va.mixB = 0.5f; s.va.aenv.a = 0.04f;
        v.push_back (s);
    }
    v.push_back (vaPoly ("Res Comp",      800.0f, 0.55f, 2.6f, 0.30f, 0.35f, 0.00f, 0.00f, kFxPhaser,  { 0.18f, 0.15f, 0, 0.35f, 0, 0, 0, 0 }));
    {
        Sound s = vaPoly ("Fifth Poly", 1900.0f, 0.10f, 1.2f, 0.70f, 0.75f, 0.0f, 0.0f, kFxChorus, { 0.28f, 0, 0.40f, 0, 0, 0, 0, 0 });
        s.va.waveA = kSaw; s.va.semiB = 7.0f; s.va.fineB = 0.0f; s.va.mixB = 0.4f;
        v.push_back (s);
    }
    {
        Sound s = vaPoly ("Octave Poly", 2400.0f, 0.08f, 1.0f, 0.60f, 0.70f, 0.15f, 0.2f, kFxFlanger, { 0.22f, 0, 0, 0, 0.40f, 0, 0, 0 });
        s.va.octB = 1.0f; s.va.mixB = 0.35f;
        v.push_back (s);
    }

    // ---------------------------------------------------------------- leads
    {
        Sound s = vaLead ("Sine Lead", kSine, kTri, 5000.0f, 0.0f, 9.0f, 1, kFxDelay, { 0.26f, 0.30f, 0, 0, 0, 0, 0, 0 });
        s.va.mixB = 0.2f;
        v.push_back (s);
    }
    v.push_back (vaLead ("Saw Lead",    kSaw,   kSaw,   2600.0f, 0.20f, 8.0f, 2, kFxDelay,  { 0.20f, 0.28f, 0.15f, 0, 0, 0, 0, 0 }));
    v.push_back (vaLead ("Square Lead", kPulse, kPulse, 2200.0f, 0.15f, 7.0f, 1, kFxChorus, { 0.20f, 0.18f, 0.25f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaLead ("Whistle", kSine, kSine, 6000.0f, 0.0f, 11.0f, 1, kFxReverb, { 0.40f, 0.14f, 0, 0, 0, 0, 0, 0 });
        s.va.noise = 0.05f; s.va.mixB = 0.0f; s.va.aenv = { 0.05f, 0.2f, 0.9f, 0.2f };
        v.push_back (s);
    }
    {
        Sound s = vaLead ("Soft Lead", kTri, kSaw, 1500.0f, 0.10f, 6.0f, 1, kFxChorus, { 0.28f, 0.16f, 0.30f, 0, 0, 0, 0, 0 });
        s.va.mixB = 0.25f;
        v.push_back (s);
    }

    // ---------------------------------------------------------------- misc keys
    {
        Sound s = fmEP ("Digital Piano", 0.35f, 1.20f, 2.6f, kFxReverb, { 0.26f, 0, 0.10f, 0, 0, 0, 0, 0 });
        s.fm.op[1].ratio = 3.0f; s.fm.op[3].ratio = 9.0f; s.fm.mod[0][1] = 1.9f;
        v.push_back (s);
    }
    {
        Sound s = fmMallet ("Toy Piano", 8.2f, 2.4f, 0.9f, 0.9f, kFxReverb, { 0.20f, 0, 0, 0, 0, 0, 0, 0 });
        v.push_back (s);
    }
    v.push_back (reed ("Lounge Keys", 0.40f, 0.40f, 2.6f, 0.20f, kFxChorus, { 0.30f, 0, 0.38f, 0, 0, 0, 0.14f, 0 }));

    // ================================================================= night bank
    {
        Sound s = vaPad ("Afterglow", 1200.0f, 0.12f, 1.4f, 0.35f, 2.0f, 5, 34.0f, kFxDrive, { 0.40f, 0.18f, 0.25f, 0, 0, 0.22f, 0, 0 });
        v.push_back (s);
    }
    v.push_back (fmBell ("Nightshade",  1.41f, 2.8f, 3.6f, 0.9f, kFxReverb,  { 0.56f, 0.20f, 0, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaPoly ("Blacklight", 3200.0f, 0.10f, 0.8f, 0.60f, 0.80f, 0.0f, 0.0f, kFxChorus, { 0.30f, 0.16f, 0.45f, 0, 0, 0.10f, 0, 0 });
        s.va.waveA = kSaw; s.va.waveB = kSaw; s.va.uni = 5; s.va.det = 42.0f; s.va.spread = 1.0f; s.va.fineB = 12.0f;
        v.push_back (s);
    }
    v.push_back (vaPad ("Haze",         620.0f, 0.08f, 1.0f, 1.20f, 3.2f, 3, 22.0f, kFxReverb,  { 0.78f, 0.28f, 0.30f, 0, 0, 0, 0, 0 }));
    {
        Sound s = fmEP ("Cold Keys", 0.80f, 0.20f, 1.5f, kFxDelay, { 0.34f, 0.44f, 0.30f, 0, 0, 0, 0, 0 });
        s.fm.op[3].ratio = 11.0f;
        v.push_back (s);
    }
    v.push_back (vaChoir ("Smoke",      720.0f, 0.60f, 1.8f, 0.10f, kFxPhaser,                  { 0.50f, 0.15f, 0, 0.35f, 0, 0, 0, 0.30f }));
    v.push_back (vaPluck ("Halogen",    900.0f, 3.8f, 0.14f, 0.30f, kPulse, kFxDelay,           { 0.26f, 0.40f, 0.30f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaPad ("Undertow", 380.0f, 0.18f, 1.2f, 0.70f, 2.2f, 2, 16.0f, kFxChorus, { 0.36f, 0, 0.40f, 0, 0, 0.14f, 0, 0 });
        s.va.octA = -1.0f; s.va.sub = 0.45f; s.va.waveB = kPulse;
        v.push_back (s);
    }
    v.push_back (fmPluck ("Glass Rain", 7.0f, 1.8f, 0.70f, 0.0f, kFxDelay,   { 0.40f, 0.50f, 0.15f, 0, 0, 0, 0, 0 }));
    {
        Sound s = vaLead ("Vapor Lead", kSaw, kPulse, 1900.0f, 0.25f, 10.0f, 2, kFxDelay, { 0.36f, 0.38f, 0.25f, 0, 0, 0.10f, 0, 0 });
        s.va.aenv = { 0.03f, 0.3f, 0.85f, 0.4f };
        v.push_back (s);
    }
    v.push_back (fmOrgan ("Night Organ", 0.90f, 0.60f, 0.20f, 0.35f, 0.9f, 0.006f, kFxDrive,    { 0.30f, 0, 0.25f, 0, 0, 0.36f, 0.12f, 0 }));
    v.push_back (vaChoir ("Phantom Choir", 1350.0f, 0.90f, 2.6f, 0.12f, kFxReverb,              { 0.72f, 0.20f, 0, 0, 0, 0, 0, 0.40f }));
    {
        Sound s = fmPad ("Moonstone", 5.0f, 1.3f, 0.02f, 2.8f, kFxReverb, { 0.60f, 0.26f, 0.30f, 0, 0, 0, 0, 0 });
        s.fm.op[0].env = { 0.004f, 3.0f, 0.35f, 2.8f };
        s.fm.op[1].env = { 0.002f, 1.2f, 0.10f, 1.5f };
        v.push_back (s);
    }
    {
        Sound s = vaBrass ("Slow Burn", 300.0f, 3.2f, 0.45f, 3, kFxReverb, { 0.44f, 0.14f, 0.25f, 0, 0, 0.12f, 0, 0 });
        s.va.aenv.r = 0.9f; s.va.fenv.r = 0.9f; s.va.det = 20.0f;
        v.push_back (s);
    }
    v.push_back (reed ("Satin Reed",    0.35f, 0.60f, 2.9f, 0.20f, kFxFlanger,  { 0.30f, 0.12f, 0, 0, 0.45f, 0, 0, 0 }));
    v.push_back (vaPluck ("Echo Pluck", 480.0f, 4.0f, 0.22f, 0.45f, kSaw, kFxDelay,             { 0.32f, 0.62f, 0.20f, 0, 0, 0, 0, 0 }));
    v.push_back (fmBell ("Hollow Bell", 2.00f, 1.9f, 2.8f, 1.4f, kFxFlanger,  { 0.46f, 0.18f, 0, 0, 0.30f, 0, 0, 0 }));
    {
        Sound s = vaPad ("Wide Fifths", 1500.0f, 0.10f, 1.3f, 0.25f, 1.6f, 3, 24.0f, kFxEnsemble, { 0.38f, 0.14f, 0, 0, 0, 0, 0, 0.55f });
        s.va.semiB = 7.0f; s.va.fineB = 3.0f; s.va.mixB = 0.42f;
        v.push_back (s);
    }
    {
        Sound s = fmEP ("Tape Flutter", 0.50f, 0.45f, 1.8f, kFxEnsemble, { 0.28f, 0, 0, 0, 0, 0.18f, 0.10f, 0.50f });
        s.fm.vib = 11.0f; s.fm.lfoRate = 0.9f; s.fm.lfoDelay = 0.0f;
        v.push_back (s);
    }
    v.push_back (reed ("Last Call",     0.60f, 0.40f, 2.5f, 0.35f, kFxTremolo,  { 0.48f, 0.16f, 0.15f, 0, 0, 0.10f, 0.45f, 0 }));

    return v;
}

std::vector<Sound> buildBass()
{
    std::vector<Sound> v;
    v.reserve (24);

    // ---------------------------------------------------------------- core
    {
        Sound s = bassVA ("Sub Sine", kSine, kTri, 0.15f, 0.0f, 500.0f, 0.0f, 0.5f, 0.5f, 1.0f, 0.0f);
        s.va.ftype = kLP12;
        v.push_back (s);
    }
    v.push_back (bassVA ("Round Bass",  kTri,   kSaw,   0.20f, 0.35f, 420.0f, 0.05f, 1.2f, 0.35f, 0.80f, 0.05f));
    v.push_back (bassVA ("Finger Bass", kSaw,   kPulse, 0.25f, 0.20f, 330.0f, 0.08f, 2.4f, 0.28f, 0.45f, 0.08f));
    v.push_back (bassVA ("Pick Bass",   kSaw,   kPulse, 0.45f, 0.10f, 480.0f, 0.12f, 3.6f, 0.13f, 0.30f, 0.12f));
    v.push_back (bassVA ("Fuzz Bass",   kSaw,   kSaw,   0.50f, 0.20f, 900.0f, 0.10f, 1.5f, 0.40f, 0.85f, 0.85f));
    {
        Sound s = make ("Pedal Organ", kEngFM, kFxDrive, {});
        const EnvP e { 0.006f, 0.2f, 1.0f, 0.09f };
        s.fm.op[0] = { 1.0f, 0.0f, 1.0f, e, 0.1f, 0.0f };
        s.fm.op[1] = { 2.0f, 0.0f, 0.55f, e, 0.1f, 0.0f };
        s.fm.op[2] = { 3.0f, 0.0f, 0.25f, e, 0.1f, 0.0f };
        s.fm.op[3] = { 1.0f, 0.0f, 0.0f, e, 0.0f, 0.0f };
        s.fm.out[0] = 0.7f; s.fm.out[1] = 0.5f; s.fm.out[2] = 0.35f; s.fm.out[3] = 0.0f;
        s.fm.spread = 0.0f; s.fm.velAmp = 0.15f; s.drive = 0.15f;
        v.push_back (s);
    }
    v.push_back (bassVA ("Acid Line",   kSaw,   kSaw,   0.00f, 0.00f, 260.0f, 0.72f, 3.4f, 0.20f, 0.25f, 0.25f));
    v.push_back (bassVA ("Fat Saw",     kSaw,   kSaw,   0.50f, 0.45f, 270.0f, 0.15f, 2.6f, 0.30f, 0.70f, 0.20f));
    v.push_back (bass808 ("Long 808",   2.6f, 14.0f, 0.30f, 0.0f));
    {
        Sound s = bassVA ("Reese", kSaw, kSaw, 0.50f, 0.20f, 520.0f, 0.10f, 0.6f, 0.60f, 0.95f, 0.20f);
        s.va.fineB = 28.0f;
        v.push_back (s);
    }
    v.push_back (bassFM ("FM Solid",    1.0f, 2.6f, 0.28f, 0.55f, 0.0f, 0.10f));
    {
        Sound s = bassVA ("Upright", kTri, kSaw, 0.15f, 0.25f, 700.0f, 0.02f, 1.6f, 0.10f, 0.0f, 0.0f);
        s.va.aenv = { 0.003f, 1.1f, 0.0f, 0.15f }; s.va.noise = 0.03f;
        v.push_back (s);
    }

    // ---------------------------------------------------------------- night
    v.push_back (bass808 ("Short 808",  0.9f, 12.0f, 0.35f, 0.0f));
    v.push_back (bass808 ("Dirty 808",  2.2f, 16.0f, 0.95f, 0.0f));
    {
        Sound s = bassVA ("Sub Glide", kSine, kTri, 0.10f, 0.0f, 600.0f, 0.0f, 0.4f, 0.6f, 1.0f, 0.10f);
        s.va.ftype = kLP12; s.glide = 0.09f;
        v.push_back (s);
    }
    v.push_back (bassVA ("Rubber",      kPulse, kSaw,   0.30f, 0.20f, 220.0f, 0.55f, 3.0f, 0.16f, 0.20f, 0.15f));
    v.push_back (bassFM ("Growl",       0.5f, 3.4f, 0.50f, 0.75f, 1.6f, 0.40f));
    {
        Sound s = bassVA ("Dark Reese", kSaw, kSaw, 0.50f, 0.35f, 300.0f, 0.18f, 0.5f, 0.70f, 0.95f, 0.45f);
        s.va.fineB = 38.0f; s.va.octA = 0.0f;
        v.push_back (s);
    }
    {
        Sound s = bass808 ("Sine Punch", 0.55f, 20.0f, 0.15f, 0.0f);
        s.va.pitchEnvTime = 0.02f;
        v.push_back (s);
    }
    {
        Sound s = bassVA ("Square Sub", kPulse, kPulse, 0.0f, 0.55f, 380.0f, 0.05f, 0.8f, 0.40f, 0.90f, 0.10f);
        v.push_back (s);
    }
    {
        Sound s = bassVA ("Wobble", kSaw, kPulse, 0.40f, 0.30f, 380.0f, 0.45f, 0.8f, 0.50f, 0.90f, 0.30f);
        s.va.lfoRate = 3.0f; s.va.lfoDelay = 0.0f; s.va.lfoCut = 1.6f;
        v.push_back (s);
    }
    {
        Sound s = bassVA ("Tape Sub", kSine, kTri, 0.30f, 0.20f, 450.0f, 0.0f, 0.6f, 0.50f, 0.95f, 0.50f);
        s.va.ftype = kLP12; s.va.vib = 6.0f; s.va.lfoRate = 0.8f; s.va.lfoDelay = 0.0f;
        v.push_back (s);
    }
    return v;
}

// Loudness trims measured by tests/render (see PresetGains.inc).
#include "PresetGains.inc"

void applyGains (std::vector<Sound>& v, const float* gains, int count)
{
    for (int i = 0; i < (int) v.size() && i < count; ++i)
        if (gains[i] > 0.0f) v[(size_t) i].gain = gains[i];
}
} // namespace

const std::vector<Sound>& factorySounds()
{
    static const std::vector<Sound> sounds = []
    {
        auto v = buildTreble();
        applyGains (v, kTrebleGains, (int) (sizeof (kTrebleGains) / sizeof (float)));
        return v;
    }();
    return sounds;
}

const std::vector<Sound>& bassSounds()
{
    static const std::vector<Sound> sounds = []
    {
        auto v = buildBass();
        applyGains (v, kBassGains, (int) (sizeof (kBassGains) / sizeof (float)));
        return v;
    }();
    return sounds;
}

int numCoreSounds()     { return 70; }
int numCoreBassSounds() { return 12; }

const char* soundCategory (int index)
{
    if (index < 0)   return "";
    if (index < 12)  return "Keys";
    if (index < 17)  return "Organ";
    if (index < 24)  return "Bells";
    if (index < 32)  return "Pluck";
    if (index < 44)  return "Pad";
    if (index < 49)  return "Strings";
    if (index < 54)  return "Brass";
    if (index < 62)  return "Poly";
    if (index < 67)  return "Lead";
    if (index < 70)  return "Keys";
    if (index < 90)  return "Night";
    return "User";
}
} // namespace chd
