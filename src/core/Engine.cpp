#include "Engine.h"

#include <cstdio>

namespace chd
{
//------------------------------------------------------------------------------
static const ParamInfo kParams[kNumParams] =
{
    { "master",       "Master volume",       0.0f, 1.0f, 0.80f, false, false },
    { "treble",       "Treble volume",       0.0f, 1.0f, 0.80f, false, false },
    { "bassVol",      "Bass volume",         0.0f, 1.0f, 0.75f, false, false },
    { "beatsVol",     "Beats volume",        0.0f, 1.0f, 0.70f, false, false },
    { "sound",        "Sound",               0.0f, 119.0f, 6.0f, true, false },
    { "bassSound",    "Bass sound",          0.0f, 21.0f, 1.0f, true, false },
    { "bassOn",       "Bass",                0.0f, 1.0f, 1.0f, true, false },
    { "bassMode",     "Bass mode",           0.0f, 3.0f, 0.0f, true, false },
    { "keyOn",        "Key mode",            0.0f, 1.0f, 0.0f, true, false },
    { "keyTonic",     "Key",                 0.0f, 11.0f, 0.0f, true, false },
    { "keyMinor",     "Minor key",           0.0f, 1.0f, 0.0f, true, false },
    { "transpose",    "Transpose",         -12.0f, 12.0f, 0.0f, true, false },
    { "voicing",      "Voicing",            29.0f, 77.0f, 53.0f, true, false },
    { "bassVoicing",  "Bass voicing",       16.0f, 40.0f, 28.0f, true, false },
    { "perfMode",     "Perform",             0.0f, 7.0f, 0.0f, true, true },
    { "perfStrum",    "Strum speed",         0.0f, 1.0f, 0.60f, false, true },
    { "perfSlop",     "Slop amount",         0.0f, 1.0f, 0.40f, false, true },
    { "perfArp",      "Arp sequence",        0.0f, 7.0f, 0.0f, true, true },
    { "perfPattern",  "Pattern",             0.0f, 10.0f, 0.0f, true, true },
    { "perfHarp",     "Harp speed",          0.0f, 1.0f, 0.60f, false, true },
    { "arpRate",      "Rate",                0.0f, 5.0f, 3.0f, true, true },
    { "fxReverb",     "Reverb",              0.0f, 1.0f, 0.0f, false, true },
    { "fxDelay",      "Delay",               0.0f, 1.0f, 0.0f, false, true },
    { "fxChorus",     "Chorus",              0.0f, 1.0f, 0.0f, false, true },
    { "fxPhaser",     "Phaser",              0.0f, 1.0f, 0.0f, false, true },
    { "fxFlanger",    "Flanger",             0.0f, 1.0f, 0.0f, false, true },
    { "fxDrive",      "Drive",               0.0f, 1.0f, 0.0f, false, true },
    { "fxTremolo",    "Tremolo",             0.0f, 1.0f, 0.0f, false, true },
    { "fxEnsemble",   "Ensemble",            0.0f, 1.0f, 0.0f, false, true },
    { "fxMain",       "FX",                  0.0f, 7.0f, 0.0f, true, true },
    { "filter",       "Filter",              0.0f, 1.0f, 1.0f, false, true },
    { "drumFx",       "Drum reverb",         0.0f, 1.0f, 0.10f, false, false },
    { "bpm",          "Tempo",              40.0f, 240.0f, 110.0f, false, false },
    { "beat",         "Beat",                0.0f, 38.0f, 0.0f, true, false },
    { "metro",        "Metronome",           0.0f, 1.0f, 0.0f, true, false },
    { "loopLen",      "Loop length",         0.0f, 5.0f, 3.0f, true, false },
    { "drumMode",     "Drum mode",           0.0f, 1.0f, 0.0f, true, false },
    { "drumKit",      "Drum kit",            0.0f, 1.0f, 0.0f, true, false },
    { "playStyle",    "Play style",          0.0f, 2.0f, 0.0f, true, false },
    { "secret",       "Combo chords",        0.0f, 2.0f, 2.0f, true, false },
    { "singleNotes",  "Single notes",        0.0f, 1.0f, 1.0f, true, false },
    { "extAdd",       "Extension addition",  0.0f, 1.0f, 0.0f, true, false },
    { "quant",        "Loop quantise",       0.0f, 6.0f, 0.0f, true, false },
    { "velSense",     "Velocity sense",      0.0f, 1.0f, 1.0f, true, false },
    { "outOfKey",     "Keys outside the key", 0.0f, 1.0f, 0.0f, true, false },
    { "voicingStyle", "Voicing style",       0.0f, 2.0f, 0.0f, true, false },
    { "clockSrc",     "Clock source",        0.0f, 1.0f, 1.0f, true, false },
    { "chPerf",       "MIDI out: performance", 0.0f, 16.0f, 1.0f, true, false },
    { "chBass",       "MIDI out: bass",      0.0f, 16.0f, 2.0f, true, false },
    { "chChord",      "MIDI out: chords",    0.0f, 16.0f, 3.0f, true, false },
    { "chDrums",      "MIDI out: drums",     0.0f, 16.0f, 4.0f, true, false },
    { "metroClick",   "Metronome click",     0.0f, 1.0f, 0.0f, true, false },
    { "latch",        "Latch pads",          0.0f, 1.0f, 0.0f, true, false },
    { "zoneLow",      "Chord zone start",    0.0f, 115.0f, 48.0f, true, false },
    { "zoneMode",     "Chord zone",          0.0f, 1.0f, 0.0f, true, false },
    { "fxPin",        "Pin FX",              0.0f, 1.0f, 0.0f, true, false },
    { "perfPin",      "Pin perform",         0.0f, 1.0f, 0.0f, true, false },
    { "view",         "Display",             0.0f, 4.0f, 4.0f, true, false },
};

const ParamInfo& paramInfo (int id) { return kParams[clampv (id, 0, (int) kNumParams - 1)]; }

// The tempo dial covers 60-187 BPM, so that each of a MIDI knob's 127 steps is exactly one BPM.
// (Tap tempo, the +/- nudge and host sync still reach the whole 40-240 range.)
static constexpr float kKnobBpmMin = 60.0f;

static const char* pick (const char* const* names, int count, int index)
{
    return (index >= 0 && index < count) ? names[index] : "";
}

const char* perfModeName (int m)
{
    static const char* n[] = { "Off", "Strum", "Strum 2 Oct", "Slop", "Arp", "Arp 2 Oct", "Pattern", "Harp" };
    return pick (n, 8, m);
}
const char* arpSeqName (int i)
{
    static const char* n[] = { "Up", "Down", "Up-Down", "Down-Up", "Random", "Outside-In", "Inside-Out", "Thumb" };
    return pick (n, 8, i);
}
const char* patternName (int i)
{
    static const char* n[] = { "Quarters", "Eighths", "Offbeat", "Pop Piano", "Tresillo", "Bounce", "Clave", "Broken",
                               "Gallop", "Stabs", "Ballad" };
    return pick (n, 11, i);
}
const char* rateName (int i)
{
    static const char* n[] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
    return pick (n, 6, i);
}
const char* quantName (int i)
{
    static const char* n[] = { "Off", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
    return pick (n, 7, i);
}
const char* loopLenName (int i)
{
    static const char* n[] = { "Free", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" };
    return pick (n, 6, i);
}
const char* playStyleName (int i)
{
    static const char* n[] = { "Simple", "Advanced", "Free" };
    return pick (n, 3, i);
}
const char* bassModeName (int i)
{
    static const char* n[] = { "With chords", "Unison", "Bass single notes", "Solo" };
    return pick (n, 4, i);
}
const char* loopStateName (int s)
{
    static const char* n[] = { "Empty", "Armed", "Count-in", "Recording", "Playing", "Overdub", "Stopped" };
    return pick (n, 7, s);
}
float rateBeats (int i)
{
    static const float b[] = { 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };
    return b[clampv (i, 0, 5)];
}
int loopLenBars (int i)
{
    static const int b[] = { 0, 1, 2, 4, 8, 16 };
    return b[clampv (i, 0, 5)];
}
const char* targetName (int t)
{
    static const char* n[kNumTargets] = { "Sound", "Perform", "FX", "Key", "Bass", "Loop", "BPM", "Voicing",
                                          "Volume", "Perf Param", "FX Type", "Transpose", "Bass Voicing", "Beat", "Filter", "Bass Volume",
                                          "Treble Volume", "Beats Volume", "Drum Reverb", "Arp Rate" };
    return pick (n, kNumTargets, t);
}
const char* actionName (int a)
{
    static const char* n[kNumActions] = { "Loop record", "Play / pause", "Stop", "Undo layer", "Clear loop",
                                          "Metronome", "Bass on/off", "Key mode on/off", "Drum mode", "Latch pads",
                                          "Next sound", "Previous sound", "Next bass", "Previous bass", "Next beat", "Previous beat",
                                          "Tap tempo", "All notes off", "Pin FX", "Pin perform", "Voicing up", "Voicing down",
                                          "Single notes: split / octave" };
    return pick (n, kNumActions, a);
}

//------------------------------------------------------------------------------
Engine::Engine()
{
    for (int i = 0; i < kNumParams; ++i) params[(size_t) i].store (kParams[i].def);
    for (auto& d : directBass) d = -1;
    (void) factorySounds();
    (void) bassSounds();
    (void) sineTable();
    prepare (48000.0);
    loadSound (ip (P_SOUND));           // start with the default sound's own effects
    loadBassSound (ip (P_BASS_SOUND));
}

void Engine::prepare (double sampleRate)
{
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    const float fs = (float) sr;
    treble.prepare (fs, 28, false);
    bass.prepare (fs, 2, true);
    drums.prepare (fs);
    fx.prepare (fs);
    busL.reset(); busR.reset(); bassHpL.reset();
    gMaster.setTime (0.02f, fs); gTreble.setTime (0.02f, fs); gBass.setTime (0.02f, fs); gBeats.setTime (0.02f, fs);
    gMaster.reset (getParam (P_MASTER)); gTreble.reset (getParam (P_TREBLE));
    gBass.reset (getParam (P_BASS_VOL)); gBeats.reset (getParam (P_BEATS_VOL));
    for (auto& s : sched) s.used = false;
    arp.on = false; pat.on = false;
    for (auto& l : liveOn) l = false;
    for (auto& l : loopNotes) l = false;
    for (auto& s : singles) s.on = false;
    chord.active = false;
    liveBass = -1; loopBassNote = -1;
    refreshAfterRestore();
}

void Engine::setParamDirect (int id, float value)
{
    if (id < 0 || id >= kNumParams) return;
    const ParamInfo& pi = kParams[id];
    value = clampv (value, pi.min, pi.max);
    if (pi.integer) value = std::round (value);
    setP (id, value);
}

void Engine::refreshAfterRestore()
{
    const auto& fac = factorySounds();
    int idx = clampv (ip (P_SOUND), 0, numSoundSlots() - 1);
    if (! soundSlotUsed (idx)) { idx = 0; setP (P_SOUND, 0.0f); }
    const int base = idx < numFactory() ? idx : clampv (users[(size_t) (idx - numFactory())].base, 0, numFactory() - 1);
    treble.setSound (fac[(size_t) base]);
    const auto& bs = bassSounds();
    bass.setSound (bs[(size_t) clampv (ip (P_BASS_SOUND), 0, (int) bs.size() - 1)]);
    for (int f = 0; f < kNumFx; ++f) fx.setAmount (f, getParam (P_FX_REVERB + f));
    drums.setKit (ip (P_DRUM_KIT));
    bpm = getParam (P_BPM);
    fx.setTempo (bpm);
    setBeatsPerBar();
    status.zoneLow.store (ip (P_ZONE_LOW));
}

bool Engine::soundSlotUsed (int index) const
{
    if (index < 0 || index >= numSoundSlots()) return false;
    if (index < numFactory()) return true;
    return users[(size_t) (index - numFactory())].used;
}

std::string Engine::soundName (int index) const
{
    if (index < 0 || index >= numSoundSlots()) return {};
    if (index < numFactory()) return factorySounds()[(size_t) index].name;
    const UserSound& u = users[(size_t) (index - numFactory())];
    return u.used ? std::string (u.name) : std::string ("(empty)");
}

std::string Engine::bassName (int index) const
{
    const auto& bs = bassSounds();
    if (index < 0 || index >= (int) bs.size()) return {};
    return bs[(size_t) index].name;
}

KeySig Engine::currentKey() const
{
    KeySig k;
    k.on = getParam (P_KEY_ON) > 0.5f;
    k.tonic = (int) std::lround (getParam (P_KEY_TONIC));
    k.minor = getParam (P_KEY_MINOR) > 0.5f;
    return k;
}

std::string Engine::currentChordName() const
{
    if (! status.chordActive.load()) return {};
    ChordSpec c;
    c.root = status.chordRoot.load();
    c.quality = (Quality) status.chordQuality.load();
    c.ext = (uint8_t) status.chordExt.load();
    const KeySig k = currentKey();
    return chordName (c, &k);
}

int Engine::nextUsedSound (int from, int dir) const
{
    const int total = numSoundSlots();
    int i = from;
    for (int n = 0; n < total; ++n)
    {
        i += dir;
        if (i < 0) i = total - 1;
        if (i >= total) i = 0;
        if (soundSlotUsed (i)) return i;
    }
    return from;
}

//------------------------------------------------------------------------------
float Engine::getTargetNorm (int target) const
{
    auto norm = [this] (int id) { const ParamInfo& pi = kParams[id]; return (getParam (id) - pi.min) / (pi.max - pi.min); };

    switch (target)
    {
        case T_SOUND:
        {
            int count = 0, pos = 0;
            const int cur = (int) std::lround (getParam (P_SOUND));
            for (int i = 0; i < numSoundSlots(); ++i)
                if (soundSlotUsed (i)) { if (i == cur) pos = count; ++count; }
            return count > 1 ? (float) pos / (float) (count - 1) : 0.0f;
        }
        case T_PERFORM:      return norm (P_PERF_MODE);
        case T_FX:           return getParam (P_FX_REVERB + clampv ((int) std::lround (getParam (P_FX_MAIN)), 0, kNumFx - 1));
        case T_KEY:
            if (getParam (P_KEY_ON) < 0.5f) return 0.0f;
            return (1.0f + std::round (getParam (P_KEY_TONIC)) * 2.0f + (getParam (P_KEY_MINOR) > 0.5f ? 1.0f : 0.0f)) / 24.0f;
        case T_BASS:
            if (getParam (P_BASS_ON) < 0.5f) return 0.0f;
            return (1.0f + std::round (getParam (P_BASS_SOUND))) / (float) bassSounds().size();
        case T_LOOP:         return norm (P_LOOP_LEN);
        case T_BPM:          return clampv ((getParam (P_BPM) - kKnobBpmMin) / 127.0f, 0.0f, 1.0f);
        case T_VOICING:      return norm (P_VOICING);
        case T_VOLUME:       return norm (P_MASTER);
        case T_PERF_PARAM:
            switch ((int) std::lround (getParam (P_PERF_MODE)))
            {
                case kPerfStrum: case kPerfStrum2: return getParam (P_PERF_STRUM);
                case kPerfSlop:                    return getParam (P_PERF_SLOP);
                case kPerfArp: case kPerfArp2:     return norm (P_PERF_ARP);
                case kPerfPattern:                 return norm (P_PERF_PATTERN);
                case kPerfHarp:                    return getParam (P_PERF_HARP);
                default:                           return 0.0f;
            }
        case T_FX_TYPE:       return norm (P_FX_MAIN);
        case T_TRANSPOSE:     return norm (P_TRANSPOSE);
        case T_BASS_VOICING:  return norm (P_BASS_VOICING);
        case T_BEAT:          return getParam (P_BEAT) / (float) numBeats();
        case T_FILTER:        return norm (P_FILTER);
        case T_BASS_VOLUME:   return norm (P_BASS_VOL);
        case T_TREBLE_VOLUME: return norm (P_TREBLE);
        case T_BEATS_VOLUME:  return norm (P_BEATS_VOL);
        case T_DRUM_FX:       return norm (P_DRUM_FX);
        case T_ARP_RATE:      return norm (P_ARP_RATE);
        default: break;
    }
    return 0.0f;
}

std::string Engine::describeParam (int id) const
{
    char buf[64];
    const float v = getParam (id);
    const int i = (int) std::lround (v);
    auto onOff = [&] { return std::string (i != 0 ? "On" : "Off"); };

    switch (id)
    {
        case P_SOUND:
            std::snprintf (buf, sizeof (buf), "%02d %s", i + 1, soundName (i).c_str());
            return buf;
        case P_BASS_SOUND:   return bassName (i);
        case P_BASS_MODE:    return bassModeName (i);
        case P_KEY_TONIC: case P_KEY_MINOR: { return keyName (currentKey()); }
        case P_TRANSPOSE:    std::snprintf (buf, sizeof (buf), "%+d", i); return buf;
        case P_VOICING: case P_BASS_VOICING: return noteNameWithOctave (i, nullptr);
        case P_PERF_MODE:    return perfModeName (i);
        case P_PERF_ARP:     return arpSeqName (i);
        case P_PERF_PATTERN: return patternName (i);
        case P_ARP_RATE:     return rateName (i);
        case P_FX_MAIN:      return fxName (i);
        case P_BPM:          std::snprintf (buf, sizeof (buf), "%d", i); return buf;
        case P_BEAT:
            if (i <= 0) return "Off";
            std::snprintf (buf, sizeof (buf), "%02d %s", i, beat (i - 1).name);
            return buf;
        case P_LOOP_LEN:     return loopLenName (i);
        case P_DRUM_KIT:     return kit (i).name;
        case P_PLAY_STYLE:   return playStyleName (i);
        case P_SECRET:       return i == 0 ? "Off" : (i == 1 ? "Simple style only" : "All styles");
        case P_SINGLE_NOTES: return i == 0 ? "One octave" : "Split";
        case P_EXT_ADD:      return i == 0 ? "Add note" : "Play chord";
        case P_QUANT:        return quantName (i);
        case P_OUT_OF_KEY:   return i == 0 ? "Snap to key" : "Passing chords";
        case P_VOICING_STYLE: return i == 0 ? "Close" : (i == 1 ? "Open" : "Wide");
        case P_CLOCK_SRC:    return i == 0 ? "Internal" : "External (host / MIDI clock)";
        case P_CH_PERF: case P_CH_BASS: case P_CH_CHORD: case P_CH_DRUMS:
            if (i == 0) return "Off";
            std::snprintf (buf, sizeof (buf), "Ch %d", i);
            return buf;
        case P_METRO_CLICK:  return i == 0 ? "Beep" : "Hi-hat";
        case P_ZONE_LOW:     return noteNameWithOctave (i, nullptr);
        case P_ZONE_MODE:    return i == 0 ? "One octave" : "Whole keyboard";
        case P_VIEW:
        {
            static const char* n[] = { "Chord", "Notes", "Scope", "Keyboard", "Everything" };
            return n[clampv (i, 0, 4)];
        }
        case P_BASS_ON: case P_KEY_ON: case P_METRO: case P_DRUM_MODE: case P_VEL_SENSE: case P_LATCH:
        case P_FX_PIN: case P_PERF_PIN:
            return onOff();
        default: break;
    }
    if (kParams[id].integer) { std::snprintf (buf, sizeof (buf), "%d", i); return buf; }
    std::snprintf (buf, sizeof (buf), "%d", (int) std::lround (v * 99.0f));
    return buf;
}

std::string Engine::describeTarget (int target) const
{
    char buf[64];
    switch (target)
    {
        case T_SOUND:        return describeParam (P_SOUND);
        case T_PERFORM:      return describeParam (P_PERF_MODE);
        case T_FX:
        {
            const int m = clampv ((int) std::lround (getParam (P_FX_MAIN)), 0, kNumFx - 1);
            std::snprintf (buf, sizeof (buf), "%s %d", fxName (m), (int) std::lround (getParam (P_FX_REVERB + m) * 99.0f));
            return buf;
        }
        case T_KEY:          return getParam (P_KEY_ON) > 0.5f ? keyName (currentKey()) : std::string ("Off");
        case T_BASS:         return getParam (P_BASS_ON) > 0.5f ? describeParam (P_BASS_SOUND) : std::string ("Off");
        case T_LOOP:         return describeParam (P_LOOP_LEN);
        case T_BPM:          return describeParam (P_BPM);
        case T_VOICING:      return describeParam (P_VOICING);
        case T_VOLUME:       return describeParam (P_MASTER);
        case T_PERF_PARAM:
            switch ((int) std::lround (getParam (P_PERF_MODE)))
            {
                case kPerfStrum: case kPerfStrum2: return "Speed " + describeParam (P_PERF_STRUM);
                case kPerfSlop:                    return "Slop " + describeParam (P_PERF_SLOP);
                case kPerfArp: case kPerfArp2:     return describeParam (P_PERF_ARP);
                case kPerfPattern:                 return describeParam (P_PERF_PATTERN);
                case kPerfHarp:                    return "Speed " + describeParam (P_PERF_HARP);
                default:                           return "-";
            }
        case T_FX_TYPE:       return describeParam (P_FX_MAIN);
        case T_TRANSPOSE:     return describeParam (P_TRANSPOSE);
        case T_BASS_VOICING:  return describeParam (P_BASS_VOICING);
        case T_BEAT:          return describeParam (P_BEAT);
        case T_FILTER:        return describeParam (P_FILTER);
        case T_BASS_VOLUME:   return describeParam (P_BASS_VOL);
        case T_TREBLE_VOLUME: return describeParam (P_TREBLE);
        case T_BEATS_VOLUME:  return describeParam (P_BEATS_VOL);
        case T_DRUM_FX:       return describeParam (P_DRUM_FX);
        case T_ARP_RATE:      return describeParam (P_ARP_RATE);
        default: break;
    }
    return {};
}

void Engine::setTarget (int target, float norm)
{
    norm = clampv (norm, 0.0f, 1.0f);
    auto scaled = [&] (int id) { const ParamInfo& pi = kParams[id]; applyParam (id, pi.min + norm * (pi.max - pi.min)); };

    switch (target)
    {
        case T_SOUND:
        {
            int count = 0;
            for (int i = 0; i < numSoundSlots(); ++i) if (soundSlotUsed (i)) ++count;
            int want = (int) std::lround (norm * (float) (count - 1));
            for (int i = 0; i < numSoundSlots(); ++i)
                if (soundSlotUsed (i) && want-- == 0) { if (i != ip (P_SOUND)) applyParam (P_SOUND, (float) i); break; }
            break;
        }
        case T_PERFORM:      scaled (P_PERF_MODE); break;
        case T_FX:           applyParam (P_FX_REVERB + clampv (ip (P_FX_MAIN), 0, kNumFx - 1), norm); break;
        case T_KEY:
        {
            const int i = (int) std::lround (norm * 24.0f);
            if (i == 0) applyParam (P_KEY_ON, 0.0f);
            else
            {
                applyParam (P_KEY_TONIC, (float) ((i - 1) / 2));
                applyParam (P_KEY_MINOR, (float) ((i - 1) & 1));
                applyParam (P_KEY_ON, 1.0f);
            }
            break;
        }
        case T_BASS:
        {
            const int count = (int) bassSounds().size();
            const int i = (int) std::lround (norm * (float) count);
            if (i == 0) applyParam (P_BASS_ON, 0.0f);
            else
            {
                if (i - 1 != ip (P_BASS_SOUND)) applyParam (P_BASS_SOUND, (float) (i - 1));
                applyParam (P_BASS_ON, 1.0f);
            }
            break;
        }
        case T_LOOP:         scaled (P_LOOP_LEN); break;
        case T_BPM:          applyParam (P_BPM, std::round (kKnobBpmMin + norm * 127.0f)); break;
        case T_VOICING:      scaled (P_VOICING); break;
        case T_VOLUME:       scaled (P_MASTER); break;
        case T_PERF_PARAM:
            switch (ip (P_PERF_MODE))
            {
                case kPerfStrum: case kPerfStrum2: applyParam (P_PERF_STRUM, norm); break;
                case kPerfSlop:                    applyParam (P_PERF_SLOP, norm); break;
                case kPerfArp: case kPerfArp2:     scaled (P_PERF_ARP); break;
                case kPerfPattern:                 scaled (P_PERF_PATTERN); break;
                case kPerfHarp:                    applyParam (P_PERF_HARP, norm); break;
                default: break;
            }
            break;
        case T_FX_TYPE:       scaled (P_FX_MAIN); break;
        case T_TRANSPOSE:     scaled (P_TRANSPOSE); break;
        case T_BASS_VOICING:  scaled (P_BASS_VOICING); break;
        case T_BEAT:
        {
            const int i = (int) std::lround (norm * (float) numBeats());
            if (i != ip (P_BEAT)) applyParam (P_BEAT, (float) i);
            break;
        }
        case T_FILTER:        scaled (P_FILTER); break;
        case T_BASS_VOLUME:   scaled (P_BASS_VOL); break;
        case T_TREBLE_VOLUME: scaled (P_TREBLE); break;
        case T_BEATS_VOLUME:  scaled (P_BEATS_VOL); break;
        case T_DRUM_FX:       scaled (P_DRUM_FX); break;
        case T_ARP_RATE:      scaled (P_ARP_RATE); break;
        default: break;
    }
}

void Engine::nudge (int target, int steps)
{
    if (steps == 0) return;
    auto stepInt = [&] (int id) { applyParam (id, getParam (id) + (float) steps); };
    auto stepFloat = [&] (int id) { applyParam (id, getParam (id) + (float) steps * 0.02f); };

    switch (target)
    {
        case T_SOUND:
        {
            int idx = ip (P_SOUND);
            for (int i = 0; i < std::abs (steps); ++i) idx = nextUsedSound (idx, steps > 0 ? 1 : -1);
            applyParam (P_SOUND, (float) idx);
            break;
        }
        case T_PERFORM:      stepInt (P_PERF_MODE); break;
        case T_FX:           stepFloat (P_FX_REVERB + clampv (ip (P_FX_MAIN), 0, kNumFx - 1)); break;
        case T_KEY:
        {
            int i = ip (P_KEY_ON) != 0 ? 1 + ip (P_KEY_TONIC) * 2 + ip (P_KEY_MINOR) : 0;
            i = clampv (i + steps, 0, 24);
            setTarget (T_KEY, (float) i / 24.0f);
            break;
        }
        case T_BASS:
        {
            const int count = (int) bassSounds().size();
            int i = ip (P_BASS_ON) != 0 ? 1 + ip (P_BASS_SOUND) : 0;
            i = clampv (i + steps, 0, count);
            setTarget (T_BASS, (float) i / (float) count);
            break;
        }
        case T_LOOP:         stepInt (P_LOOP_LEN); break;
        case T_BPM:          applyParam (P_BPM, std::round (getParam (P_BPM)) + (float) steps); break;
        case T_VOICING:
            if (chord.active)
            {
                int w = ip (P_VOICING);
                for (int i = 0; i < std::abs (steps); ++i)
                    w = steps > 0 ? windowStepUp (chord.notes, chord.n, w) : windowStepDown (chord.notes, chord.n, w);
                applyParam (P_VOICING, (float) w);
            }
            else stepInt (P_VOICING);
            break;
        case T_VOLUME:       stepFloat (P_MASTER); break;
        case T_PERF_PARAM:
            switch (ip (P_PERF_MODE))
            {
                case kPerfStrum: case kPerfStrum2: stepFloat (P_PERF_STRUM); break;
                case kPerfSlop:                    stepFloat (P_PERF_SLOP); break;
                case kPerfArp: case kPerfArp2:     stepInt (P_PERF_ARP); break;
                case kPerfPattern:                 stepInt (P_PERF_PATTERN); break;
                case kPerfHarp:                    stepFloat (P_PERF_HARP); break;
                default: break;
            }
            break;
        case T_FX_TYPE:       stepInt (P_FX_MAIN); break;
        case T_TRANSPOSE:     stepInt (P_TRANSPOSE); break;
        case T_BASS_VOICING:  stepInt (P_BASS_VOICING); break;
        case T_BEAT:          stepInt (P_BEAT); break;
        case T_FILTER:        stepFloat (P_FILTER); break;
        case T_BASS_VOLUME:   stepFloat (P_BASS_VOL); break;
        case T_TREBLE_VOLUME: stepFloat (P_TREBLE); break;
        case T_BEATS_VOLUME:  stepFloat (P_BEATS_VOL); break;
        case T_DRUM_FX:       stepFloat (P_DRUM_FX); break;
        case T_ARP_RATE:      stepInt (P_ARP_RATE); break;
        default: break;
    }
}

//------------------------------------------------------------------------------
void Engine::loadSound (int index)
{
    index = clampv (index, 0, numSoundSlots() - 1);
    if (! soundSlotUsed (index)) index = 0;

    const auto& fac = factorySounds();
    const UserSound* u = index >= numFactory() ? &users[(size_t) (index - numFactory())] : nullptr;
    const Sound& base = fac[(size_t) (u != nullptr ? clampv (u->base, 0, numFactory() - 1) : index)];

    treble.setSound (base);
    setP (P_SOUND, (float) index);

    if (ip (P_FX_PIN) == 0)
    {
        for (int f = 0; f < kNumFx; ++f)
            applyParam (P_FX_REVERB + f, u != nullptr ? u->fx[f] : base.fx[f], true);
        setP (P_FX_MAIN, (float) (u != nullptr ? u->fxMain : base.fxMain));
    }
    if (ip (P_PERF_PIN) == 0)
    {
        setP (P_PERF_MODE, (float) (u != nullptr ? u->perfMode : 0));
        if (u != nullptr)
        {
            setP (P_PERF_STRUM, u->perfStrum); setP (P_PERF_SLOP, u->perfSlop); setP (P_PERF_HARP, u->perfHarp);
            setP (P_PERF_ARP, (float) u->perfArp); setP (P_PERF_PATTERN, (float) u->perfPattern);
            setP (P_ARP_RATE, (float) u->arpRate);
        }
    }
    applyParam (P_FILTER, u != nullptr ? u->filter : 1.0f, true);

    for (auto& l : liveOn) l = false;       // the previous sound's voices are fading out
    if (chord.active && ip (P_BASS_MODE) != kBassSolo) restartPerformance();
}

void Engine::loadBassSound (int index)
{
    const auto& bs = bassSounds();
    index = clampv (index, 0, (int) bs.size() - 1);
    bass.setSound (bs[(size_t) index]);
    setP (P_BASS_SOUND, (float) index);
    if (liveBass >= 0) bass.noteOn (liveBass, chord.vel, 0);
}

void Engine::saveUser (int slot)
{
    slot = clampv (slot, 0, kNumUserSounds - 1);
    UserSound& u = users[(size_t) slot];
    const int cur = ip (P_SOUND);
    u.base = cur < numFactory() ? cur : clampv (users[(size_t) (cur - numFactory())].base, 0, numFactory() - 1);
    for (int f = 0; f < kNumFx; ++f) u.fx[f] = getParam (P_FX_REVERB + f);
    u.fxMain = ip (P_FX_MAIN);
    u.filter = getParam (P_FILTER);
    u.perfMode = ip (P_PERF_MODE);
    u.perfStrum = getParam (P_PERF_STRUM); u.perfSlop = getParam (P_PERF_SLOP); u.perfHarp = getParam (P_PERF_HARP);
    u.perfArp = ip (P_PERF_ARP); u.perfPattern = ip (P_PERF_PATTERN); u.arpRate = ip (P_ARP_RATE);
    if (u.name[0] == 0) std::snprintf (u.name, sizeof (u.name), "User %02d", slot + 1);
    u.used = true;
    setP (P_SOUND, (float) (numFactory() + slot));
    storageVersion.fetch_add (1);
}

void Engine::setBeatsPerBar()
{
    const int b = ip (P_BEAT);
    beatsPerBar = b > 0 ? beat (b - 1).beatsPerBar : 4.0f;
    status.beatsPerBar.store (beatsPerBar);
}

void Engine::applyParam (int id, float value, bool fromSoundLoad)
{
    if (id < 0 || id >= kNumParams) return;
    const ParamInfo& pi = kParams[id];
    value = clampv (value, pi.min, pi.max);
    if (pi.integer) value = std::round (value);
    const float old = getParam (id);

    switch (id)
    {
        case P_SOUND:       loadSound ((int) value); return;
        case P_BASS_SOUND:  loadBassSound ((int) value); return;
        default: break;
    }

    setP (id, value);
    if (id >= P_FX_REVERB && id <= P_FX_ENSEMBLE) { fx.setAmount (id - P_FX_REVERB, value); return; }
    if (fromSoundLoad) return;

    switch (id)
    {
        case P_BASS_ON:
            if (value < 0.5f)
            {
                if (liveBass >= 0) bassOff (liveBass);
                chord.bassNote = -1;
            }
            break;
        case P_VOICING: case P_VOICING_STYLE: case P_BASS_VOICING:
            if (value != old) revoiceChord();
            break;
        case P_PERF_MODE: case P_PERF_ARP: case P_PERF_PATTERN: case P_ARP_RATE:
            if (value != old && chord.active && ip (P_BASS_MODE) != kBassSolo) restartPerformance();
            break;
        case P_BPM:
            bpm = value;
            break;
        case P_BEAT:
            setBeatsPerBar();
            if (value > 0.5f)
            {
                const Beat& b = beat ((int) value - 1);
                setP (P_DRUM_KIT, (float) b.kit);
                drums.setKit (b.kit);
                if (! running) startTransport (0.0);
            }
            else if (running && ip (P_METRO) == 0 && loopState != kLoopPlaying && loopState != kLoopOverdub
                     && loopState != kLoopRecording && loopState != kLoopCountIn)
                stopTransport();
            break;
        case P_DRUM_MODE:
            padsHeld = 0;
            status.pads.store (padMask());
            break;
        case P_DRUM_KIT:  drums.setKit ((int) value); break;
        case P_LATCH:
            if (value < 0.5f) { padsLatched = 0; status.pads.store (padMask()); }
            break;
        case P_ZONE_LOW:  status.zoneLow.store ((int) value); break;
        default: break;
    }
}

//------------------------------------------------------------------------------
void Engine::addEvent (const Command& c, int sampleOffset)
{
    if (pendingCount < (int) (sizeof (pending) / sizeof (pending[0])))
    {
        pending[pendingCount].c = c;
        pending[pendingCount].offset = sampleOffset;
        ++pendingCount;
    }
}

void Engine::drainQueue()
{
    Command c;
    while (queue.pop (c)) handle (c);
}

void Engine::flushWhenIdle()
{
    const uint32_t now = processCounter.load();
    if (now != lastSeenCounter) { lastSeenCounter = now; idleTicks = 0; return; }
    if (++idleTicks < 4) return;                    // audio callback is alive
    if (busy.test_and_set (std::memory_order_acquire)) return;
    midiCount = 0; blockOffset = 0;
    drainQueue();
    busy.clear (std::memory_order_release);
}

void Engine::handle (const Command& c)
{
    switch (c.type)
    {
        case Command::KeyDown:   keyDown (c.a, c.f); break;
        case Command::KeyUp:     keyUp (c.a); break;
        case Command::BassDown:
            if (ip (P_BASS_ON) != 0)
            {
                const int n = clampv (c.a + ip (P_TRANSPOSE), 0, 127);
                for (auto& d : directBass) if (d < 0) { d = c.a; break; }
                bassOn (n, velocityOf (c.f));
            }
            break;
        case Command::BassUp:
            for (auto& d : directBass)
                if (d == c.a) { d = -1; bassOff (clampv (c.a + ip (P_TRANSPOSE), 0, 127)); }
            break;
        case Command::PadDown:   padDown (c.a, c.f); break;
        case Command::PadUp:     padUp (c.a); break;
        case Command::DrumHit:   drum (c.a, c.f, true); break;
        case Command::SetParam:  applyParam (c.a, c.f); break;
        case Command::SetTarget: setTarget (c.a, c.f); break;
        case Command::Nudge:     nudge (c.a, c.b); break;
        case Command::Action:    doAction (c.a); break;
        case Command::Sustain:
            sustainDown = c.a != 0;
            treble.setSustain (sustainDown);
            if (! sustainDown && chord.active && chord.pedalHeld) stopChord (false);
            break;
        case Command::Bend:      treble.setBend (c.f); bass.setBend (c.f); break;
        case Command::ModWheel:  treble.setModWheel (c.f); break;
        case Command::SaveUser:  saveUser (c.a); break;
        case Command::DeleteUser:
        {
            const int slot = clampv (c.a, 0, kNumUserSounds - 1);
            users[(size_t) slot].used = false;
            users[(size_t) slot].name[0] = 0;
            if (ip (P_SOUND) == numFactory() + slot) loadSound (users[(size_t) slot].base);
            storageVersion.fetch_add (1);
            break;
        }
        case Command::SaveLoop:
            if (loop.count > 0 && loop.lengthBeats > 0.0f)
            {
                LoopData& s = slots[(size_t) clampv (c.a, 0, kNumLoopSlots - 1)];
                s = loop;
                s.used = true;
                s.bpm = bpm;
                for (int i = 0; i < s.count; ++i) s.ev[i].fresh = 0;
                storageVersion.fetch_add (1);
            }
            break;
        case Command::LoadLoop:
        {
            const LoopData& s = slots[(size_t) clampv (c.a, 0, kNumLoopSlots - 1)];
            if (s.used && s.count > 0)
            {
                loopAllNotesOff();
                loop = s;
                loopState = kLoopStopped;
                loopStart = 0.0;
                applyParam (P_BPM, s.bpm);
                startTransport (0.0);
                loopState = kLoopPlaying;
            }
            break;
        }
        case Command::Restore:      setParamDirect (c.a, c.f); break;
        case Command::RestoreDone:
            allLiveOff();
            padsLatched = 0; padsHeld = 0;
            status.pads.store (0);
            refreshAfterRestore();
            break;
        case Command::DeleteLoop:
            slots[(size_t) clampv (c.a, 0, kNumLoopSlots - 1)].used = false;
            slots[(size_t) clampv (c.a, 0, kNumLoopSlots - 1)].count = 0;
            storageVersion.fetch_add (1);
            break;
    }
}

void Engine::doAction (int action)
{
    auto toggle = [&] (int id) { applyParam (id, getParam (id) > 0.5f ? 0.0f : 1.0f); };

    switch (action)
    {
        case A_LOOP_REC:     loopRecPressed(); break;
        case A_PLAY:
            if (running) stopTransport();
            else
            {
                startTransport (0.0);
                if (loopState == kLoopStopped) loopState = kLoopPlaying;
            }
            break;
        case A_STOP:
            if (running) stopTransport();
            else if (loopState == kLoopArmed) loopState = kLoopEmpty;
            else loopUndo();
            break;
        case A_UNDO:         loopUndo(); break;
        case A_CLEAR:        loopClear(); break;
        case A_METRONOME:
            toggle (P_METRO);
            if (ip (P_METRO) != 0) { if (! running) startTransport (0.0); }
            else if (running && ip (P_BEAT) == 0 && loopState == kLoopEmpty) stopTransport();
            break;
        case A_BASS_TOGGLE:  toggle (P_BASS_ON); break;
        case A_KEY_TOGGLE:   toggle (P_KEY_ON); break;
        case A_DRUM_TOGGLE:  toggle (P_DRUM_MODE); break;
        case A_LATCH_TOGGLE: toggle (P_LATCH); break;
        case A_SOUND_NEXT:   nudge (T_SOUND, 1); break;
        case A_SOUND_PREV:   nudge (T_SOUND, -1); break;
        case A_BASS_NEXT:    applyParam (P_BASS_SOUND, getParam (P_BASS_SOUND) + 1.0f); break;
        case A_BASS_PREV:    applyParam (P_BASS_SOUND, getParam (P_BASS_SOUND) - 1.0f); break;
        case A_BEAT_NEXT:    applyParam (P_BEAT, getParam (P_BEAT) + 1.0f); break;
        case A_BEAT_PREV:    applyParam (P_BEAT, getParam (P_BEAT) - 1.0f); break;
        case A_TAP_TEMPO:
        {
            const double now = sampleClock / sr;
            if (lastTap >= 0.0 && now - lastTap > 0.2 && now - lastTap < 2.0)
                applyParam (P_BPM, (float) std::round (60.0 / (now - lastTap)));
            lastTap = now;
            break;
        }
        case A_PANIC:
            allLiveOff();
            loopAllNotesOff();
            treble.allNotesOff (-1, true);
            bass.allNotesOff (-1, true);
            padsHeld = 0; padsLatched = 0;
            status.pads.store (0);
            break;
        case A_FX_PIN:        toggle (P_FX_PIN); break;
        case A_PERF_PIN:      toggle (P_PERF_PIN); break;
        case A_VOICE_UP:      nudge (T_VOICING, 1); break;
        case A_VOICE_DOWN:    nudge (T_VOICING, -1); break;
        case A_SINGLE_TOGGLE: toggle (P_SINGLE_NOTES); break;
        default: break;
    }
}

//------------------------------------------------------------------------------
void Engine::midi (int channelParam, uint8_t statusNibble, int d1, int d2)
{
    const int ch = ip (channelParam);
    if (ch <= 0 || midiCount >= (int) (sizeof (midiEvents) / sizeof (midiEvents[0]))) return;
    MidiOutEvent& e = midiEvents[midiCount++];
    e.offset = blockOffset;
    e.status = (uint8_t) (statusNibble | (uint8_t) ((ch - 1) & 15));
    e.d1 = (uint8_t) clampv (d1, 0, 127);
    e.d2 = (uint8_t) clampv (d2, 0, 127);
}

void Engine::syncHost (const HostTime& host)
{
    const bool external = ip (P_CLOCK_SRC) != 0 && host.valid;
    status.externalClock.store (external && host.playing);
    if (! external)
    {
        bpm = getParam (P_BPM);
        hostWasPlaying = false;
        return;
    }

    bpm = (float) clampv (host.bpm, 30.0, 300.0);
    if (host.playing)
    {
        const double pos = clock - transportStart;
        if (! hostWasPlaying || ! running || std::fabs (pos - host.ppq) > 0.08)
        {
            transportStart = clock - host.ppq;
            if (! running)
            {
                running = true;
                beatStep = -1;
                if (loopState == kLoopStopped) loopState = kLoopPlaying;
            }
        }
        hostWasPlaying = true;
    }
    else
    {
        if (hostWasPlaying) stopTransport();
        hostWasPlaying = false;
    }
}

void Engine::process (float* L, float* R, int numSamples, const HostTime& host)
{
    while (busy.test_and_set (std::memory_order_acquire)) {}
    processCounter.fetch_add (1);

    midiCount = 0;
    blockOffset = 0;
    drainQueue();
    syncHost (host);
    fx.setTempo (bpm);

    int done = 0;
    pendingRead = 0;
    while (done < numSamples)
    {
        const int m = std::min (16, numSamples - done);
        blockOffset = done;
        while (pendingRead < pendingCount && pending[pendingRead].offset < done + m)
            handle (pending[pendingRead++].c);
        advance (m);
        renderBlock (L + done, R + done, m);
        done += m;
    }
    while (pendingRead < pendingCount) handle (pending[pendingRead++].c);
    pendingCount = 0;

    // ---- status for the interface
    uint32_t mask[4] = { 0, 0, 0, 0 };
    treble.collectNotes (mask);
    for (int i = 0; i < 4; ++i) status.notes[i].store (mask[i], std::memory_order_relaxed);
    status.bassNote.store (liveBass >= 0 ? liveBass : loopBassNote, std::memory_order_relaxed);
    status.voices.store (treble.activeVoices(), std::memory_order_relaxed);
    status.running.store (running, std::memory_order_relaxed);
    status.bpm.store (bpm, std::memory_order_relaxed);
    status.loopState.store (loopState, std::memory_order_relaxed);
    status.loopLayers.store (loop.layers, std::memory_order_relaxed);
    status.loopBeats.store (loop.lengthBeats, std::memory_order_relaxed);
    if (loop.lengthBeats > 0.0f && (loopState == kLoopPlaying || loopState == kLoopOverdub || loopState == kLoopRecording))
        status.loopPos.store ((float) (loopPosition() / loop.lengthBeats), std::memory_order_relaxed);
    else if (loopState == kLoopRecording)
        status.loopPos.store (0.0f, std::memory_order_relaxed);
    if (running)
    {
        const double pos = clock - transportStart;
        const double bar = std::floor (pos / beatsPerBar);
        status.beatPos.store ((float) (pos - bar * beatsPerBar), std::memory_order_relaxed);
    }
    status.peak.store (peakHold, std::memory_order_relaxed);
    peakHold *= 0.9f;

    busy.clear (std::memory_order_release);
}

void Engine::renderBlock (float* L, float* R, int n)
{
    for (int i = 0; i < n; ++i) { bufL[i] = bufR[i] = bassBuf[i] = drumL[i] = drumR[i] = 0.0f; }

    treble.render (bufL, bufR, n);

    for (int i = 0; i < n; ++i)            // remove any DC the FM sounds produce
    {
        const float l = bufL[i] - dcInL + 0.9975f * dcOutL;
        dcInL = bufL[i]; dcOutL = l; bufL[i] = l;
        const float r = bufR[i] - dcInR + 0.9975f * dcOutR;
        dcInR = bufR[i]; dcOutR = r; bufR[i] = r;
    }

    const float flt = getParam (P_FILTER);
    if (flt < 0.995f)
    {
        const float cut = 140.0f * std::exp2 (flt * 7.2f);
        busL.set (cut, 1.1f, (float) sr);
        busR.g = busL.g; busR.k = busL.k; busR.a1 = busL.a1; busR.a2 = busL.a2; busR.a3 = busL.a3;
        for (int i = 0; i < n; ++i) { bufL[i] = busL.lowpass (bufL[i]); bufR[i] = busR.lowpass (bufR[i]); }
    }

    const float tMaster = getParam (P_MASTER), tTreble = getParam (P_TREBLE);
    const float tBass = getParam (P_BASS_VOL), tBeats = getParam (P_BEATS_VOL);
    float trebleGain[64], bassGain[64], beatsGain[64], masterGain[64];
    for (int i = 0; i < n; ++i)
    {
        const float a = gTreble.tick (tTreble), b = gBass.tick (tBass), c = gBeats.tick (tBeats), d = gMaster.tick (tMaster);
        trebleGain[i] = a * a * 1.00f;
        bassGain[i] = b * b * 0.90f;
        beatsGain[i] = c * c * 1.00f;
        masterGain[i] = d * d * 1.56f;
    }

    drums.render (drumL, drumR, n);
    const float drumSend = getParam (P_DRUM_FX) * 0.35f;
    for (int i = 0; i < n; ++i)
    {
        bufL[i] *= trebleGain[i];
        bufR[i] *= trebleGain[i];
        drumL[i] *= beatsGain[i];
        drumR[i] *= beatsGain[i];
        sendL[i] = drumL[i] * drumSend;
        sendR[i] = drumR[i] * drumSend;
    }

    fx.process (bufL, bufR, sendL, sendR, n);

    float bassR[64];
    for (int i = 0; i < n; ++i) bassR[i] = 0.0f;
    bass.render (bassBuf, bassR, n);
    const float drive = bass.getSound().drive;
    const float dGain = 1.0f + drive * 7.0f;
    const float dNorm = std::pow (dGain, -0.6f);       // unity gain with no drive, gentle level boost as it rises

    int sp = scopePos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        float b = (bassBuf[i] + bassR[i]) * 0.7071f;
        if (drive > 0.001f) b = std::tanh (b * dGain) * dNorm;
        const float bd = b - dcInB + 0.9975f * dcOutB;
        dcInB = b; dcOutB = bd; b = bd;
        b *= bassGain[i];

        const float l = softClip ((bufL[i] + b + drumL[i]) * masterGain[i]);
        const float r = softClip ((bufR[i] + b + drumR[i]) * masterGain[i]);
        L[i] = l;
        R[i] = r;

        const float a = std::max (std::fabs (l), std::fabs (r));
        if (a > peakHold) peakHold = a;
        if (((int) sampleClock + i) % 3 == 0)
        {
            scope[sp] = (l + r) * 0.5f;
            sp = (sp + 1) % kScopeSize;
        }
    }
    scopePos.store (sp, std::memory_order_relaxed);
    sampleClock += (double) n;
}
} // namespace chd
