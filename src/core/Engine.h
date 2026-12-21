// Chordilius engine: chord performer, bass, drums, beats, looper, effects and mixing.
// Everything here is independent of any plugin framework.
#pragma once

#include "Chords.h"
#include "Drums.h"
#include "Fx.h"
#include "Presets.h"
#include "Synth.h"

namespace chd
{
//------------------------------------------------------------------------------
enum ParamId
{
    P_MASTER = 0, P_TREBLE, P_BASS_VOL, P_BEATS_VOL,
    P_SOUND, P_BASS_SOUND, P_BASS_ON, P_BASS_MODE,
    P_KEY_ON, P_KEY_TONIC, P_KEY_MINOR, P_TRANSPOSE,
    P_VOICING, P_BASS_VOICING,
    P_PERF_MODE, P_PERF_STRUM, P_PERF_SLOP, P_PERF_ARP, P_PERF_PATTERN, P_PERF_HARP, P_ARP_RATE,
    P_FX_REVERB, P_FX_DELAY, P_FX_CHORUS, P_FX_PHASER, P_FX_FLANGER, P_FX_DRIVE, P_FX_TREMOLO, P_FX_ENSEMBLE,
    P_FX_MAIN, P_FILTER, P_DRUM_FX,
    P_BPM, P_BEAT, P_METRO, P_LOOP_LEN,
    P_DRUM_MODE, P_DRUM_KIT,
    P_PLAY_STYLE, P_SECRET, P_SINGLE_NOTES, P_EXT_ADD, P_QUANT, P_VEL_SENSE, P_OUT_OF_KEY, P_VOICING_STYLE,
    P_CLOCK_SRC, P_CH_PERF, P_CH_BASS, P_CH_CHORD, P_CH_DRUMS, P_METRO_CLICK,
    P_LATCH, P_ZONE_LOW, P_ZONE_MODE, P_FX_PIN, P_PERF_PIN, P_VIEW,
    kNumParams
};

struct ParamInfo
{
    const char* id;
    const char* name;
    float min, max, def;
    bool  integer;
    bool  perSound;      // reset when another sound is chosen (unless pinned)
};
const ParamInfo& paramInfo (int id);

enum PerfMode  { kPerfOff = 0, kPerfStrum, kPerfStrum2, kPerfSlop, kPerfArp, kPerfArp2, kPerfPattern, kPerfHarp, kNumPerfModes };
enum PlayStyle { kStyleSimple = 0, kStyleAdvanced, kStyleFree };
enum BassMode  { kBassChords = 0, kBassUnison, kBassSingle, kBassSolo };
enum LoopState { kLoopEmpty = 0, kLoopArmed, kLoopCountIn, kLoopRecording, kLoopPlaying, kLoopOverdub, kLoopStopped };

constexpr int kNumArpSeqs = 8;
constexpr int kNumPatterns = 11;
constexpr int kNumRates = 6;
constexpr int kNumLoopLens = 6;
constexpr int kNumUserSounds = 30;
constexpr int kNumLoopSlots = 10;

const char* perfModeName (int mode);
const char* arpSeqName (int index);
const char* patternName (int index);
const char* rateName (int index);          // also used for loop quantisation (index 0 = off there)
const char* quantName (int index);
const char* loopLenName (int index);
const char* playStyleName (int index);
const char* bassModeName (int index);
const char* loopStateName (int state);
float rateBeats (int index);
int   loopLenBars (int index);             // 0 = free

/** Things a knob can be pointed at. */
enum TargetId
{
    T_SOUND = 0, T_PERFORM, T_FX, T_KEY, T_BASS, T_LOOP, T_BPM, T_VOICING,
    T_VOLUME, T_PERF_PARAM, T_FX_TYPE, T_TRANSPOSE, T_BASS_VOICING, T_BEAT, T_FILTER, T_BASS_VOLUME,
    T_TREBLE_VOLUME, T_BEATS_VOLUME, T_DRUM_FX, T_ARP_RATE,
    kNumTargets
};
const char* targetName (int target);

/** One-shot commands (buttons). */
enum ActionId
{
    A_LOOP_REC = 0, A_PLAY, A_STOP, A_UNDO, A_CLEAR,
    A_METRONOME, A_BASS_TOGGLE, A_KEY_TOGGLE, A_DRUM_TOGGLE, A_LATCH_TOGGLE,
    A_SOUND_NEXT, A_SOUND_PREV, A_BASS_NEXT, A_BASS_PREV, A_BEAT_NEXT, A_BEAT_PREV,
    A_TAP_TEMPO, A_PANIC, A_FX_PIN, A_PERF_PIN, A_VOICE_UP, A_VOICE_DOWN, A_SINGLE_TOGGLE,
    kNumActions
};
const char* actionName (int action);

struct MidiOutEvent { int offset; uint8_t status, d1, d2; };

struct HostTime
{
    bool   valid = false, playing = false;
    double bpm = 120.0, ppq = 0.0;
};

/** A user sound: a factory sound plus the effect, performance and filter settings saved with it. */
struct UserSound
{
    bool  used = false;
    char  name[32] {};
    int   base = 0;
    float fx[kNumFx] {};
    int   fxMain = 0;
    float filter = 1.0f;
    int   perfMode = 0;
    float perfStrum = 0.6f, perfSlop = 0.4f, perfHarp = 0.6f;
    int   perfArp = 0, perfPattern = 0, arpRate = 3;
};

struct LoopEvent
{
    float   ppq;
    uint8_t kind;      // 0 treble on, 1 treble off, 2 bass on, 3 bass off, 4 drum
    uint8_t note, vel, layer;
    uint8_t fresh;     // recorded during the current pass - not played back until the loop wraps
    uint8_t pad[3];
};

struct LoopData
{
    static constexpr int kMaxEvents = 8192;
    bool   used = false;
    int    count = 0, layers = 0;
    float  lengthBeats = 0.0f, bpm = 110.0f;
    LoopEvent ev[kMaxEvents];
};

/** Message from another thread to the engine. */
struct Command
{
    enum Type : uint8_t { KeyDown, KeyUp, BassDown, BassUp, PadDown, PadUp, DrumHit, SetParam, SetTarget, Nudge, Action,
                          Sustain, SaveLoop, LoadLoop, DeleteLoop, SaveUser, DeleteUser, Bend, ModWheel,
                          Restore, RestoreDone };
    Type  type = KeyDown;
    int   a = 0, b = 0;
    float f = 0.0f;
};

//------------------------------------------------------------------------------
class Engine
{
public:
    Engine();

    void prepare (double sampleRate);
    double getSampleRate() const { return sr; }

    // ---- input with sample offsets, audio thread only (call before process())
    void addEvent (const Command& c, int sampleOffset);

    // ---- input from any other thread
    bool post (const Command& c) { return queue.push (c); }

    /** Renders audio (replacing L/R) and fills the MIDI output list. */
    void process (float* L, float* R, int numSamples, const HostTime& host);

    /** Applies queued commands when the audio callback is not running (interface thread). */
    void flushWhenIdle();

    const MidiOutEvent* midiOut() const { return midiEvents; }
    int midiOutCount() const            { return midiCount; }

    // ---- parameters (readable from any thread)
    float getParam (int id) const { return params[(size_t) id].load (std::memory_order_relaxed); }
    float getTargetNorm (int target) const;
    std::string describeTarget (int target) const;      // value text for the display
    std::string describeParam (int id) const;

    // ---- sounds
    int  numFactory() const { return (int) factorySounds().size(); }
    int  numSoundSlots() const { return numFactory() + kNumUserSounds; }
    bool soundSlotUsed (int index) const;
    std::string soundName (int index) const;
    std::string bassName (int index) const;
    UserSound& userSound (int slot) { return users[(size_t) clampv (slot, 0, kNumUserSounds - 1)]; }
    LoopData&  loopSlot (int slot)  { return slots[(size_t) clampv (slot, 0, kNumLoopSlots - 1)]; }
    std::atomic<int> storageVersion { 0 };          // bumps whenever a user sound or loop slot changes

    // ---- live status for the interface (any thread)
    struct Status
    {
        std::atomic<uint32_t> notes[4] {};          // sounding treble notes
        std::atomic<int>  bassNote { -1 };
        std::atomic<int>  pads { 0 };               // chord pads held or latched
        std::atomic<int>  drumFlash[kNumDrums] {};  // counters that bump on each hit
        std::atomic<int>  chordRoot { 0 }, chordQuality { 0 }, chordExt { 0 };
        std::atomic<bool> chordActive { false };
        std::atomic<int>  chordSerial { 0 };
        std::atomic<int>  loopState { 0 }, loopLayers { 0 };
        std::atomic<float> loopPos { 0.0f }, loopBeats { 0.0f };
        std::atomic<bool> running { false };
        std::atomic<float> beatPos { 0.0f };        // position inside the bar in beats
        std::atomic<float> beatsPerBar { 4.0f };
        std::atomic<float> bpm { 110.0f };
        std::atomic<bool> externalClock { false };
        std::atomic<float> peak { 0.0f };
        std::atomic<int>  voices { 0 };
        std::atomic<int>  lastKey { -1 };           // last raw key received (for controller set-up)
        std::atomic<int>  zoneLow { 48 };
    } status;

    static constexpr int kScopeSize = 512;
    float scope[kScopeSize] {};
    std::atomic<int> scopePos { 0 };

    /** Current chord as text, e.g. "Cmaj7" (interface thread). */
    std::string currentChordName() const;
    KeySig currentKey() const;

    // ---- state helpers (not realtime; call while audio is stopped or from the message thread)
    void setParamDirect (int id, float value);     // sets without side effects, used when restoring state
    void refreshAfterRestore();

private:
    //==========================================================================
    void drainQueue();
    void handle (const Command& c);
    void applyParam (int id, float value, bool fromSoundLoad = false);
    void setP (int id, float v) { params[(size_t) id].store (v, std::memory_order_relaxed); }
    int  ip (int id) const { return (int) std::lround (getParam (id)); }
    void setTarget (int target, float norm);
    void nudge (int target, int steps);
    void doAction (int action);
    void loadSound (int index);
    void loadBassSound (int index);
    void saveUser (int slot);
    int  nextUsedSound (int from, int dir) const;

    // ---- keys and pads
    void keyDown (int note, float vel);
    void keyUp (int note);
    void padDown (int pad, float vel);
    void padUp (int pad);
    bool inChordZone (int note) const;
    uint8_t padMask() const { return (uint8_t) (padsHeld | padsLatched); }
    ChordSpec chordFor (int rootPc, uint8_t mask) const;
    void startChord (int key, const ChordSpec& spec, float vel);
    void stopChord (bool keepForSustain);
    void revoiceChord();
    void updateChordFromPads (bool typeChanged, uint8_t addedExt, uint8_t removedExt);
    void startPerformance (float vel);
    void stopPerformance();
    void publishChord();
    int  singlePitch (int key) const;

    // ---- note plumbing
    void trebleOn (int note, float vel);
    void trebleOff (int note);
    void singleOn (int note, float vel);
    void singleOff (int note);
    void schedule (int samples, int note, float vel);
    void renderBlock (float* L, float* R, int n);
    void syncHost (const HostTime& host);
    void restartPerformance();
    void setBeatsPerBar();
    void bassOn (int note, float vel);
    void bassOff (int note);
    void drum (int voice, float vel, bool live);
    void midi (int channelParam, uint8_t statusNibble, int d1, int d2);
    void allLiveOff();

    // ---- time
    void advance (int n);
    void runScheduler (int n);
    void runArp();
    void runPattern();
    void runBeat (double from, double to);
    void runLoop (double from, double to);
    void startTransport (double atBeat);
    void stopTransport();
    float velocityOf (float v) const { return ip (P_VEL_SENSE) != 0 ? clampv (v, 0.05f, 1.0f) : 0.8f; }

    // ---- looper
    void loopRecPressed();
    void loopFinishFree();
    void loopCloseHeld (double pos);
    void loopPlayRange (double a, double b);
    void loopFire (const LoopEvent& e);
    void arpStep();
    void patternStep();
    void loopBeginRecording();
    void loopUndo();
    void loopClear();
    void loopAllNotesOff();
    void loopRecord (uint8_t kind, int note, float vel);
    void loopInsert (const LoopEvent& e);
    double loopPosition() const;
    bool tempoReference() const;

    //==========================================================================
    double sr = 48000.0;
    std::atomic<float> params[kNumParams];
    SpscQueue<Command, 1024> queue;

    struct Pending { Command c; int offset; };
    Pending pending[512];
    int pendingCount = 0, pendingRead = 0;

    MidiOutEvent midiEvents[1024];
    int midiCount = 0, blockOffset = 0;

    PolySynth treble, bass;
    DrumSynth drums;
    FxChain fx;
    Svf busL, busR;
    float busCut = 20000.0f;
    Smooth gMaster, gTreble, gBass, gBeats;
    Svf bassHpL;
    Rng rng;

    UserSound users[kNumUserSounds];
    LoopData  slots[kNumLoopSlots];
    LoopData  loop;

    // pads / keys
    uint8_t padsHeld = 0, padsLatched = 0;
    int lastType = -1;
    bool sustainDown = false;

    struct Chord
    {
        bool active = false, pedalHeld = false, converted = false;
        int key = -1;
        ChordSpec spec;
        float vel = 0.8f;
        int notes[8] {}; int n = 0;            // block chord
        int bassNote = -1;
        int serial = 0;
    } chord;

    struct Single { bool on = false, zone = false; int key = -1, treble = -1, bassN = -1; float vel = 0.8f; unsigned stamp = 0; };
    unsigned singleStamp = 0;
    bool drumOffPending[kNumDrums] {};
    Single singles[24];
    bool liveOn[128] {};          // treble notes started by the live performer
    int  liveBass = -1;
    int  directBass[8];

    // performance
    struct Sched { bool used = false; int samples = 0; uint8_t note = 0; float vel = 0.0f; int serial = 0; };
    Sched sched[96];
    struct Arp
    {
        bool on = false; int notes[20] {}; int n = 0, step = 0, last = -1, lastRand = -1;
        double next = 0.0, off = 0.0; float vel = 0.8f;
    } arp;
    struct Pattern
    {
        bool on = false; int step = 0; double next = 0.0;
        int sounding[8] {}; int nSounding = 0; float vel = 0.8f;
    } pat;

    // clock
    double clock = 0.0;               // beats, always running
    double transportStart = 0.0;      // clock value of transport beat zero
    bool   running = false, hostWasPlaying = false;
    float  bpm = 110.0f;
    int    beatStep = -1;
    float  beatsPerBar = 4.0f;
    double lastTap = -1.0, tapClock = 0.0;
    double sampleClock = 0.0;

    // looper
    int    loopState = kLoopEmpty;
    double loopStart = 0.0;           // transport beat where the loop starts
    double recStart = 0.0;
    int    loopCursor = 0;
    double loopLastPos = 0.0;
    bool   loopNotes[128] {};
    int    loopBassNote = -1;
    int    recLayer = 0;
    bool   recHeld[128] {};           // notes whose note-on was recorded and are still down
    int    recBassHeld = -1;

    std::atomic_flag busy = ATOMIC_FLAG_INIT;
    std::atomic<uint32_t> processCounter { 0 };
    uint32_t lastSeenCounter = 0;
    int idleTicks = 0;
    float recOnPos[128] {};
    float recBassOnPos = 0.0f;
    float  dcInL = 0.0f, dcOutL = 0.0f, dcInR = 0.0f, dcOutR = 0.0f, dcInB = 0.0f, dcOutB = 0.0f;
    float  peakHold = 0.0f;
    float  bufL[64], bufR[64], sendL[64], sendR[64], bassBuf[64], drumL[64], drumR[64];
};
} // namespace chd
