// Synthesised drum kits, the beat library and the metronome click.
#pragma once

#include "Common.h"
#include "Synth.h"

namespace chd
{
enum Drum { kKick = 0, kSnare, kRim, kClosedHat, kOpenHat, kLowTom, kMidTom, kHighTom, kNumDrums };

const char* drumName (int drum);        // short label (KCK, SNR ...)
int  drumMidiNote (int drum);           // General MIDI note
int  drumFromMidiNote (int note);       // -1 if the note is not one of the eight voices
int  drumForPad (int pad);              // drum-mode pad layout (top row HT MT LT OH, bottom row CH RIM SNR KCK)

struct KitP
{
    const char* name;
    float kFreq, kSweep, kSweepT, kDecay, kClick, kDrive;
    float sTone, sToneDecay, sNoiseDecay, sHp, sSnap; bool sClap;
    float rFreq, rDecay;
    float hTune, hClosed, hOpen, hHp;
    float tFreq[3], tDecay, tSweep;
    float level[kNumDrums];
};

int numKits();
const KitP& kit (int index);

class DrumSynth
{
public:
    void prepare (float sampleRate);
    void setKit (int index) { kitIndex = clampv (index, 0, numKits() - 1); }
    void trigger (int drum, float velocity);
    void click (bool accent, bool hatStyle);     // metronome
    void render (float* L, float* R, int n);     // adds
private:
    struct V { bool on = false; float t = 0.0f, vel = 0.0f, ph1 = 0.0f, ph2 = 0.0f, lp = 0.0f, hp = 0.0f, env = 0.0f; };
    float sr = 48000.0f;
    int kitIndex = 0;
    V v[kNumDrums];
    float hatPh[6] {};
    Svf hatF, hatF2, snF;
    float choke = 1.0f;
    float clickT = -1.0f, clickFreq = 1000.0f, clickGain = 0.0f;
    bool clickHat = false;
    Rng rng;
};

//------------------------------------------------------------------------------
struct Beat
{
    const char* name;
    int   stepsPerBar;      // 16 = sixteenths, 12 = triplet eighths (or sixteenths in 3/4)
    float beatsPerBar;      // quarter notes per bar
    int   bars;
    float swing;            // 0..0.33 delay of every second step, as a fraction of a step pair
    int   kit;
    const char* rows[kNumDrums];   // one string per drum: '.' rest, 'o' soft, 'x' normal, 'X' accent
};

int numBeats();
const Beat& beat (int index);
float beatStepVelocity (char c);
} // namespace chd
