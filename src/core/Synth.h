// Sound engines: virtual-analogue, 4-operator FM and a reed electric piano model.
#pragma once

#include "Common.h"

namespace chd
{
struct EnvP { float a = 0.005f, d = 0.3f, s = 0.7f, r = 0.25f; };

enum Wave   { kSaw = 0, kPulse, kTri, kSine };
enum Filter { kLP12 = 0, kLP24, kBP, kHP };
enum EngineType { kEngVA = 0, kEngFM, kEngReed };

/** Effects, in the order they appear in the FX menu. */
enum Fx { kFxReverb = 0, kFxDelay, kFxChorus, kFxPhaser, kFxFlanger, kFxDrive, kFxTremolo, kFxEnsemble, kNumFx };
const char* fxName (int fx);

struct VaP
{
    int   waveA = kSaw, waveB = kSaw;
    float octA = 0.0f, octB = 0.0f;       // octave offsets
    float semiB = 0.0f, fineB = 7.0f;     // oscillator B detune (semitones, cents)
    float mixB = 0.5f;                    // 0 = only A, 1 = only B
    float sub = 0.0f, noise = 0.0f;
    float pw = 0.5f, lfoPwm = 0.0f;
    int   uni = 1;
    float det = 12.0f, spread = 0.7f;     // unison detune (cents) and stereo width
    int   ftype = kLP24;
    float cut = 2000.0f, res = 0.1f, envAmt = 2.0f, kt = 0.5f;
    EnvP  fenv { 0.01f, 0.4f, 0.4f, 0.3f };
    EnvP  aenv { 0.005f, 0.3f, 0.8f, 0.25f };
    float lfoRate = 5.0f, lfoDelay = 0.3f, vib = 0.0f, lfoCut = 0.0f, lfoAmp = 0.0f;
    float velAmp = 0.6f, velCut = 1.0f;
    float drift = 3.0f;                   // random cents per note
    float pitchEnv = 0.0f, pitchEnvTime = 0.05f;   // semitone drop at the start of a note
};

struct FmOp
{
    float ratio = 1.0f, hz = 0.0f, level = 1.0f;
    EnvP  env { 0.002f, 1.0f, 0.0f, 0.2f };
    float vel = 0.5f;     // how strongly key velocity scales this operator
    float ks = 0.0f;      // level change per octave above middle C (negative = softer at the top)
};

struct FmP
{
    FmOp  op[4];
    float mod[4][4] {};           // mod[i][j]: index with which operator j (j > i) modulates operator i
    float fb = 0.0f;              // self-feedback of operator 4
    float out[4] { 1.0f, 0.0f, 0.0f, 0.0f };
    float vib = 0.0f, lfoRate = 5.0f, lfoDelay = 0.3f;
    float velAmp = 0.6f;
    float spread = 0.35f;
};

struct ReedP
{
    float bark = 0.5f;      // pickup non-linearity
    float bright = 0.5f;
    float decay = 2.2f;
    float release = 0.11f;
    float knock = 0.3f;     // hammer noise
    float thunk = 0.3f;     // damper noise on release
    float velAmp = 0.85f;
    float spread = 0.3f;
};

/** A complete sound. Plain data so it can be copied on the audio thread. */
struct Sound
{
    char  name[32] {};
    int   engine = kEngVA;
    float gain = 1.0f;
    VaP   va;
    FmP   fm;
    ReedP reed;
    float fx[kNumFx] {};
    int   fxMain = kFxReverb;
    float drive = 0.0f;      // used by bass sounds
    float glide = 0.0f;      // seconds, mono sounds only
    void setName (const char* n)
    {
        size_t i = 0;
        for (; n != nullptr && n[i] != 0 && i + 1 < sizeof (name); ++i) name[i] = n[i];
        for (; i < sizeof (name); ++i) name[i] = 0;
    }
};

//------------------------------------------------------------------------------
struct Adsr
{
    enum Stage { kIdle, kAttack, kDecay, kRelease };
    float level = 0.0f;
    Stage stage = kIdle;
    float aInc = 0.0f, dCoef = 0.0f, sus = 0.0f, rCoef = 0.0f;

    void configure (const EnvP& p, float sr);
    void gateOn()  { stage = kAttack; }
    void gateOff() { if (stage != kIdle) stage = kRelease; }
    void reset()   { level = 0.0f; stage = kIdle; }
    bool active() const { return stage != kIdle; }

    inline float tick()
    {
        switch (stage)
        {
            case kAttack:
                level += aInc;
                if (level >= 1.0f) { level = 1.0f; stage = kDecay; }
                break;
            case kDecay:
                level = sus + (level - sus) * dCoef;
                if (sus <= 0.0f && level < 1.0e-4f) { level = 0.0f; stage = kIdle; }
                break;
            case kRelease:
                level *= rCoef;
                if (level < 1.0e-4f) { level = 0.0f; stage = kIdle; }
                break;
            default: break;
        }
        return level;
    }
};

/** Cytomic / Simper state variable filter. */
struct Svf
{
    float ic1 = 0.0f, ic2 = 0.0f;
    float g = 0.0f, k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    void reset() { ic1 = ic2 = 0.0f; }
    void set (float freq, float damping, float sr)
    {
        freq = clampv (freq, 16.0f, sr * 0.45f);
        g = std::tan (kPi * freq / sr);
        k = damping;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    inline void tick (float v0, float& lp, float& bp, float& hp)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
    inline float lowpass (float v0) { float lp, bp, hp; tick (v0, lp, bp, hp); return lp; }
};

struct RenderCtx
{
    float sr = 48000.0f;
    float bend = 0.0f;       // semitones
    float modWheel = 0.0f;   // 0..1
};

struct Voice
{
    static constexpr int kMaxUni = 5;

    static constexpr int kMaxChunk = 64;
    bool  active = false, held = false, sustained = false, dying = false, usePrev = false;
    int   note = -1, tag = 0;
    float vel = 0.0f;
    uint64_t age = 0;
    float dieGain = 1.0f, dieStep = 0.0f;
    float panL = 0.7071f, panR = 0.7071f;
    float lfoPhase = 0.0f, lfoTime = 0.0f, drift = 0.0f;
    float glideOffset = 0.0f, glideCoef = 0.0f;   // semitones still to travel
    Rng   rng;

    // virtual analogue
    float phA[kMaxUni] {}, phB[kMaxUni] {}, uniRatio[kMaxUni] {}, uniL[kMaxUni] {}, uniR[kMaxUni] {};
    float subPhase = 0.0f, pitchEnvLevel = 0.0f;
    Svf   f1L, f2L, f1R, f2R;
    Adsr  aenv, fenv;

    // FM
    float fph[4] {}, opLevel[4] {}, fbz1 = 0.0f, fbz2 = 0.0f;
    Adsr  oenv[4];

    // reed
    float rph = 0.0f, rph2 = 0.0f, rTime = 0.0f, rRel = 1.0f, rLp = 0.0f, rDc = 0.0f, rDcIn = 0.0f;
    float rE1 = 0.0f, rE2 = 0.0f, rE3 = 0.0f;
    float knockEnv = 0.0f, thunkEnv = 0.0f, nz1 = 0.0f, nz2 = 0.0f;
    bool  rReleased = false;

    void start (const Sound& s, int midiNote, float velocity, int sourceTag, float sr, uint64_t ageStamp, float glideFromSemis);
    void release (const Sound& s);
    void kill (float sr);
    void render (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx);

private:
    void renderVa (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx);
    void renderFm (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx);
    void renderReed (const Sound& s, float* L, float* R, int n, const RenderCtx& ctx);
};

/** Polyphonic (or mono) player for one Sound. */
class PolySynth
{
public:
    static constexpr int kMaxVoices = 32;

    void prepare (float sampleRate, int voiceLimit, bool monophonic);
    void setSound (const Sound& s);
    const Sound& getSound() const { return sound; }

    void noteOn (int note, float velocity, int tag);
    void noteOff (int note, int tag);
    void allNotesOff (int tag, bool immediately);   // tag < 0: every voice
    void setSustain (bool down);
    void setBend (float semitones)   { ctx.bend = semitones; }
    void setModWheel (float amount)  { ctx.modWheel = amount; }

    /** Adds this synth's output to L/R. */
    void render (float* L, float* R, int n);

    int  activeVoices() const;
    void collectNotes (uint32_t mask[4]) const;     // bit per sounding MIDI note

private:
    Sound sound, prevSound;
    Voice voices[kMaxVoices];
    RenderCtx ctx;
    int   limit = 16;
    bool  mono = false, sustain = false;
    uint64_t counter = 0;
    int   lastNote = -1;
};
} // namespace chd
