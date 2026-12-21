// Unit tests for the Chordilius core (no framework needed).
#include "core/Engine.h"

#include <cstdio>
#include <set>
#include <string>

using namespace chd;

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECK_EQ(a, b) do { ++checks; if (! ((a) == (b))) { ++failures; std::printf ("FAIL %s:%d  %s == %s\n", __FILE__, __LINE__, #a, #b); } } while (0)

static std::set<int> pcs (const ChordSpec& c)
{
    int iv[8];
    const int n = chordIntervals (c, iv);
    std::set<int> s;
    for (int i = 0; i < n; ++i) s.insert (mod12 (c.root + iv[i]));
    return s;
}

static ChordSpec spec (int root, Quality q, int ext = 0) { ChordSpec c; c.root = root; c.quality = q; c.ext = (uint8_t) ext; return c; }

static void testChords()
{
    CHECK (pcs (spec (0, Quality::Maj)) == (std::set<int> { 0, 4, 7 }));
    CHECK (pcs (spec (0, Quality::Min)) == (std::set<int> { 0, 3, 7 }));
    CHECK (pcs (spec (0, Quality::Dim)) == (std::set<int> { 0, 3, 6 }));
    CHECK (pcs (spec (0, Quality::Sus4)) == (std::set<int> { 0, 5, 7 }));
    CHECK (pcs (spec (0, Quality::Maj, kExtM7)) == (std::set<int> { 0, 4, 7, 11 }));
    CHECK (pcs (spec (0, Quality::Maj, kExtm7)) == (std::set<int> { 0, 4, 7, 10 }));
    CHECK (pcs (spec (0, Quality::Min, kExtm7 | kExt9)) == (std::set<int> { 0, 3, 7, 10, 2 }));
    CHECK (pcs (spec (9, Quality::Min, kExt6)) == (std::set<int> { 9, 0, 4, 6 }));
    CHECK (pcs (spec (0, Quality::Five)) == (std::set<int> { 0, 7 }));
    CHECK (pcs (spec (0, Quality::Aug)) == (std::set<int> { 0, 4, 8 }));

    CHECK_EQ (chordName (spec (0, Quality::Maj), nullptr), std::string ("C"));
    CHECK_EQ (chordName (spec (0, Quality::Maj, kExtM7), nullptr), std::string ("Cmaj7"));
    CHECK_EQ (chordName (spec (0, Quality::Maj, kExtm7), nullptr), std::string ("C7"));
    CHECK_EQ (chordName (spec (2, Quality::Min, kExtm7), nullptr), std::string ("Dm7"));
    CHECK_EQ (chordName (spec (2, Quality::Min, kExtM7), nullptr), std::string ("Dm(maj7)"));
    CHECK_EQ (chordName (spec (7, Quality::Sus4, kExtm7), nullptr), std::string ("G7sus4"));
    CHECK_EQ (chordName (spec (11, Quality::Dim, kExtm7), nullptr), std::string ("Bm7b5"));
    CHECK_EQ (chordName (spec (11, Quality::Dim, kExt6), nullptr), std::string ("Bdim7"));
    CHECK_EQ (chordName (spec (5, Quality::Maj, kExt6 | kExt9), nullptr), std::string ("F6/9"));
    CHECK_EQ (chordName (spec (0, Quality::Maj, kExtm7 | kExt9), nullptr), std::string ("C9"));
    CHECK_EQ (chordName (spec (10, Quality::Maj), nullptr), std::string ("Bb"));

    // pad combinations
    CHECK (qualityFromPads (1 << kPadMaj, kPadMaj, true) == Quality::Maj);
    CHECK (qualityFromPads (1 << kPadMin, kPadMin, true) == Quality::Min);
    CHECK (qualityFromPads ((1 << kPadMaj) | (1 << kPadMin), kPadMin, true) == Quality::Five);
    CHECK (qualityFromPads ((1 << kPadMaj) | (1 << kPadSus), kPadSus, true) == Quality::Sus2);
    CHECK (qualityFromPads ((1 << kPadMaj) | (1 << kPadDim), kPadDim, true) == Quality::Aug);
    CHECK (qualityFromPads ((1 << kPadMaj) | (1 << kPadMin), kPadMin, false) == Quality::Min);
    CHECK (qualityFromPads (0, -1, true) == Quality::None);

    // key mode: C major
    KeySig c; c.on = true; c.tonic = 0; c.minor = false;
    const Quality expectMajor[7] = { Quality::Maj, Quality::Min, Quality::Min, Quality::Maj, Quality::Maj, Quality::Min, Quality::Dim };
    const int scale[7] = { 0, 2, 4, 5, 7, 9, 11 };
    for (int d = 0; d < 7; ++d) { int r = scale[d]; CHECK (diatonicQuality (c, r, false) == expectMajor[d]); CHECK_EQ (r, scale[d]); }
    { int r = 1; CHECK (diatonicQuality (c, r, false) == Quality::Maj); CHECK_EQ (r, 0); }      // C# snaps to C
    { int r = 10; CHECK (diatonicQuality (c, r, true) == Quality::Maj); CHECK_EQ (r, 10); }     // bVII when passing chords are on
    KeySig am; am.on = true; am.tonic = 9; am.minor = true;
    { int r = 9; CHECK (diatonicQuality (am, r, false) == Quality::Min); }
    { int r = 0; CHECK (diatonicQuality (am, r, false) == Quality::Maj); }
    { int r = 11; CHECK (diatonicQuality (am, r, false) == Quality::Dim); }
    CHECK_EQ (keyName (am), std::string ("Am"));
}

static void testVoicing()
{
    for (int w = 30; w <= 76; ++w)
        for (int root = 0; root < 12; ++root)
            for (int ext = 0; ext < 16; ++ext)
            {
                const ChordSpec c = spec (root, Quality::Maj, ext);
                int n1[8];
                const int n = voiceChord (c, w, 0, n1);
                CHECK (n >= 3 && n <= 7);
                std::set<int> have;
                for (int i = 0; i < n; ++i)
                {
                    CHECK (n1[i] >= w && n1[i] < w + 12);
                    if (i > 0) CHECK (n1[i] > n1[i - 1]);
                    have.insert (mod12 (n1[i]));
                }
                CHECK (have == pcs (c));
            }

    // one dial click up lifts exactly the lowest note by an octave
    const ChordSpec c = spec (0, Quality::Maj, kExtM7);
    int a[8], b[8];
    int w = 53;
    const int n = voiceChord (c, w, 0, a);
    const int up = windowStepUp (a, n, w);
    voiceChord (c, up, 0, b);
    CHECK_EQ (b[n - 1], a[0] + 12);
    for (int i = 0; i + 1 < n; ++i) CHECK_EQ (b[i], a[i + 1]);
    const int down = windowStepDown (a, n, w);
    voiceChord (c, down, 0, b);
    CHECK_EQ (b[0], a[n - 1] - 12);
    for (int i = 1; i < n; ++i) CHECK_EQ (b[i], a[i - 1]);

    // open voicings spread beyond an octave
    int o[8];
    const int m = voiceChord (c, 53, 1, o);
    CHECK (o[m - 1] - o[0] > 12);
}

static void testLibrary()
{
    CHECK_EQ ((int) factorySounds().size(), 90);
    CHECK_EQ ((int) bassSounds().size(), 22);
    CHECK_EQ (numBeats(), 38);
    CHECK_EQ (numKits(), 2);
    std::set<std::string> names;
    for (auto& s : factorySounds()) { CHECK (s.name[0] != 0); names.insert (s.name); CHECK (s.gain > 0.01f && s.gain < 20.0f); }
    CHECK_EQ ((int) names.size(), 90);
    names.clear();
    for (auto& s : bassSounds()) names.insert (s.name);
    CHECK_EQ ((int) names.size(), 22);
    names.clear();
    for (int i = 0; i < numBeats(); ++i) names.insert (beat (i).name);
    CHECK_EQ ((int) names.size(), 38);
    CHECK_EQ ((int) paramInfo (P_SOUND).max, 90 + kNumUserSounds - 1);
    CHECK_EQ ((int) paramInfo (P_BEAT).max, numBeats());
    CHECK_EQ ((int) paramInfo (P_BASS_SOUND).max, (int) bassSounds().size() - 1);
    for (int i = 0; i < kNumParams; ++i) CHECK (paramInfo (i).id != nullptr && paramInfo (i).max > paramInfo (i).min);
    for (int i = 0; i < kNumTargets; ++i) CHECK (targetName (i)[0] != 0);
    for (int i = 0; i < kNumActions; ++i) CHECK (actionName (i)[0] != 0);
    for (int d = 0; d < kNumDrums; ++d) CHECK_EQ (drumFromMidiNote (drumMidiNote (d)), d);
}

//------------------------------------------------------------------------------
struct Rig
{
    Engine e;
    std::vector<float> L, R;
    std::vector<MidiOutEvent> midi;
    float peak = 0.0f; double energy = 0.0; long frames = 0; bool finite = true;
    HostTime host;

    Rig() { e.prepare (48000.0); L.resize (512); R.resize (512); }

    static Command cmd (Command::Type t, int a = 0, int b = 0, float f = 0.0f) { Command c; c.type = t; c.a = a; c.b = b; c.f = f; return c; }
    void set (int param, float v)  { e.addEvent (cmd (Command::SetParam, param, 0, v), 0); run (1); }
    void act (int action)          { e.addEvent (cmd (Command::Action, action), 0); run (1); }
    void key (int note, bool down) { e.addEvent (cmd (down ? Command::KeyDown : Command::KeyUp, note, 0, 0.8f), 0); }
    void pad (int p, bool down)    { e.addEvent (cmd (down ? Command::PadDown : Command::PadUp, p, 0, 0.9f), 0); }

    void run (int blocks, int size = 256)
    {
        for (int b = 0; b < blocks; ++b)
        {
            e.process (L.data(), R.data(), size, host);
            for (int i = 0; i < e.midiOutCount(); ++i) midi.push_back (e.midiOut()[i]);
            for (int i = 0; i < size; ++i)
            {
                const float a = std::max (std::fabs (L[(size_t) i]), std::fabs (R[(size_t) i]));
                if (! std::isfinite (L[(size_t) i]) || ! std::isfinite (R[(size_t) i])) finite = false;
                peak = std::max (peak, a);
                energy += (double) L[(size_t) i] * L[(size_t) i];
            }
            frames += size;
        }
    }
    void seconds (double s) { run ((int) (s * 48000.0 / 256.0) + 1); }
    void resetMeters() { peak = 0.0f; energy = 0.0; frames = 0; midi.clear(); }

    std::set<int> sounding() const
    {
        std::set<int> s;
        for (int w = 0; w < 4; ++w)
        {
            const uint32_t m = e.status.notes[w].load();
            for (int b = 0; b < 32; ++b) if (m & (1u << b)) s.insert (w * 32 + b);
        }
        return s;
    }
    int countMidi (int status) const { int c = 0; for (auto& m : midi) if (m.status == status) ++c; return c; }
};

static void testEngineChords()
{
    Rig r;
    r.pad (kPadMaj, true); r.key (48, true); r.run (4);
    CHECK (r.e.status.chordActive.load());
    CHECK_EQ (r.e.currentChordName(), std::string ("C"));
    auto s = r.sounding();
    CHECK_EQ ((int) s.size(), 3);
    std::set<int> classes; for (int n : s) classes.insert (n % 12);
    CHECK (classes == (std::set<int> { 0, 4, 7 }));
    CHECK_EQ (r.countMidi (0x90), 3);          // performance channel 1
    CHECK_EQ (r.countMidi (0x91), 1);          // bass channel 2
    CHECK_EQ (r.countMidi (0x92), 3);          // chord channel 3
    CHECK_EQ (r.e.status.bassNote.load() % 12, 0);
    r.seconds (0.3);
    CHECK (r.peak > 0.02f);
    CHECK (r.finite);

    // releasing the pad keeps the chord (Simple style), releasing the key stops it
    r.pad (kPadMaj, false); r.run (2);
    CHECK (r.e.status.chordActive.load());
    r.key (48, false); r.run (2);
    CHECK (! r.e.status.chordActive.load());
    CHECK (r.sounding().empty());
    CHECK_EQ (r.countMidi (0x80), 3);
    CHECK_EQ (r.countMidi (0x81), 1);
    CHECK_EQ (r.countMidi (0x82), 3);

    // extensions and naming
    r.pad (kPadMin, true); r.pad (kPadm7, true); r.pad (kPad9, true); r.key (50, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Dm9"));
    CHECK_EQ ((int) r.sounding().size(), 5);
    r.key (50, false); r.pad (kPadMin, false); r.pad (kPadm7, false); r.pad (kPad9, false); r.run (2);

    // a key on its own is a single note; keys above the chord zone play their true pitch
    r.key (48, true); r.run (2);
    CHECK (! r.e.status.chordActive.load());
    CHECK_EQ ((int) r.sounding().size(), 1);
    r.key (48, false); r.key (67, true); r.run (2);
    CHECK (r.sounding() == (std::set<int> { 67 }));
    r.key (67, false); r.run (2);

    // key mode
    r.set (P_KEY_ON, 1.0f);
    r.key (50, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Dm"));
    r.key (50, false); r.key (59, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Bdim"));
    r.pad (kPadMaj, true); r.key (59, false); r.key (57, true); r.run (2);        // type pad overrides the key
    CHECK_EQ (r.e.currentChordName(), std::string ("A"));
    r.key (57, false); r.pad (kPadMaj, false); r.run (2);
    r.set (P_KEY_ON, 0.0f);

    // transpose
    r.set (P_TRANSPOSE, 2.0f);
    r.pad (kPadMaj, true); r.key (48, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("D"));
    r.key (48, false); r.pad (kPadMaj, false); r.run (2);
    r.set (P_TRANSPOSE, 0.0f);

    // combination chords
    r.pad (kPadMaj, true); r.pad (kPadSus, true); r.key (48, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Csus2"));
    r.key (48, false); r.pad (kPadMaj, false); r.pad (kPadSus, false); r.run (2);
    CHECK (r.finite);
}

static void testPlayStyles()
{
    Rig r;
    // Simple: pads pressed after the key do nothing
    r.key (48, true); r.run (2); r.pad (kPadMaj, true); r.run (2);
    CHECK (! r.e.status.chordActive.load());
    r.key (48, false); r.pad (kPadMaj, false); r.run (2);

    // Advanced: key first, then the pad turns the note into a chord
    r.set (P_PLAY_STYLE, (float) kStyleAdvanced);
    r.key (48, true); r.run (2);
    CHECK_EQ ((int) r.sounding().size(), 1);
    r.pad (kPadMin, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Cm"));
    CHECK_EQ ((int) r.sounding().size(), 3);
    // extension addition: add just the new note
    r.resetMeters();
    r.pad (kPadm7, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Cm7"));
    CHECK_EQ ((int) r.sounding().size(), 4);
    CHECK_EQ (r.countMidi (0x90), 1);
    r.pad (kPadm7, false); r.run (2);
    CHECK_EQ ((int) r.sounding().size(), 3);
    // a second type pad is ignored in Advanced...
    r.pad (kPadMin, false); r.pad (kPadMaj, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Cm"));
    r.pad (kPadMaj, false); r.run (1);
    // ...but re-triggers in Free
    r.set (P_PLAY_STYLE, (float) kStyleFree);
    r.pad (kPadMaj, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("C"));
    r.pad (kPadMaj, false); r.pad (kPadSus, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Csus4"));
    r.key (48, false); r.pad (kPadSus, false); r.run (2);
    CHECK (r.sounding().empty());

    // latch
    r.set (P_PLAY_STYLE, (float) kStyleSimple);
    r.set (P_LATCH, 1.0f);
    r.pad (kPadMin, true); r.pad (kPadMin, false); r.run (1);
    r.key (52, true); r.run (2);
    CHECK_EQ (r.e.currentChordName(), std::string ("Em"));
    r.key (52, false); r.run (2);
    r.set (P_LATCH, 0.0f);
    r.key (52, true); r.run (2);
    CHECK (! r.e.status.chordActive.load());
    r.key (52, false); r.run (2);
}

static void testVoicingDial()
{
    Rig r;
    r.pad (kPadMaj, true); r.key (48, true); r.run (2);
    auto a = r.sounding();
    r.e.addEvent (Rig::cmd (Command::Nudge, T_VOICING, 1), 0); r.run (2);
    auto b = r.sounding();
    CHECK (a != b);
    CHECK_EQ (*b.rbegin(), *a.begin() + 12);
    r.e.addEvent (Rig::cmd (Command::Nudge, T_VOICING, -1), 0); r.run (2);
    CHECK (r.sounding() == a);
    const int bass0 = r.e.status.bassNote.load();
    r.set (P_BASS_VOICING, r.e.getParam (P_BASS_VOICING) + 12.0f);
    CHECK_EQ (r.e.status.bassNote.load(), bass0 + 12);
    r.key (48, false); r.pad (kPadMaj, false); r.run (2);
}

static void testPerformance()
{
    Rig r;
    r.set (P_PERF_MODE, (float) kPerfStrum);
    r.set (P_PERF_STRUM, 0.0f);                          // slowest: 90 ms per note
    r.pad (kPadMaj, true); r.pad (kPadM7, true); r.key (48, true); r.run (1);
    CHECK_EQ ((int) r.sounding().size(), 1);
    r.seconds (0.5);
    CHECK_EQ ((int) r.sounding().size(), 4);
    r.key (48, false); r.run (2);
    CHECK (r.sounding().empty());

    // arpeggiator: one note at a time, cycling upwards
    r.set (P_PERF_MODE, (float) kPerfArp);
    r.set (P_PERF_ARP, 0.0f);
    r.set (P_ARP_RATE, 3.0f);
    r.set (P_BPM, 120.0f);
    r.resetMeters();
    r.key (48, true);
    r.seconds (1.0);                                      // 8 sixteenth steps
    std::vector<int> ons;
    for (auto& m : r.midi) if (m.status == 0x90) ons.push_back (m.d1);
    CHECK (ons.size() >= 8 && ons.size() <= 9);
    if (ons.size() >= 5)
    {
        CHECK (ons[1] > ons[0] && ons[2] > ons[1] && ons[3] > ons[2]);
        CHECK_EQ (ons[4], ons[0]);
    }
    CHECK ((int) r.sounding().size() <= 1);
    r.key (48, false); r.run (2);
    CHECK (r.sounding().empty());

    // pattern and harp simply have to produce notes and stop cleanly
    for (int mode : { (int) kPerfPattern, (int) kPerfHarp, (int) kPerfSlop, (int) kPerfStrum2, (int) kPerfArp2 })
    {
        r.set (P_PERF_MODE, (float) mode);
        r.resetMeters();
        r.key (48, true); r.seconds (0.6);
        CHECK (r.countMidi (0x90) >= 3);
        r.key (48, false); r.run (3);
        CHECK (r.sounding().empty());
        CHECK_EQ (r.countMidi (0x90), r.countMidi (0x80));
    }
    CHECK (r.finite);
}

static void testBassModes()
{
    Rig r;
    // single notes in the chord zone: default mode leaves the bass alone
    r.key (48, true); r.run (2);
    CHECK_EQ (r.e.status.bassNote.load(), -1);
    r.key (48, false); r.run (2);
    r.set (P_BASS_MODE, (float) kBassUnison);
    r.key (48, true); r.run (2);
    CHECK (r.e.status.bassNote.load() >= 0);
    CHECK_EQ ((int) r.sounding().size(), 1);
    r.key (48, false); r.run (2);
    r.set (P_BASS_MODE, (float) kBassSingle);
    r.key (48, true); r.run (2);
    CHECK (r.e.status.bassNote.load() >= 0);
    CHECK (r.sounding().empty());
    r.key (48, false); r.run (2);
    r.set (P_BASS_MODE, (float) kBassSolo);
    r.pad (kPadMaj, true); r.key (48, true); r.run (2);
    CHECK (r.sounding().empty());                 // treble muted, bass plays the root
    CHECK (r.e.status.bassNote.load() >= 0);
    r.key (48, false); r.pad (kPadMaj, false); r.run (2);
    r.set (P_BASS_MODE, 0.0f);
    r.set (P_BASS_ON, 0.0f);
    r.pad (kPadMaj, true); r.key (48, true); r.run (2);
    CHECK_EQ (r.e.status.bassNote.load(), -1);
    r.key (48, false); r.pad (kPadMaj, false); r.run (2);
}

static void testDrumsAndBeats()
{
    Rig r;
    r.set (P_DRUM_MODE, 1.0f);
    r.resetMeters();
    r.pad (7, true); r.run (2);                   // bottom-right pad = kick
    CHECK_EQ (r.countMidi (0x93), 1);
    bool kick = false; for (auto& m : r.midi) if (m.status == 0x93 && m.d1 == 36) kick = true;
    CHECK (kick);
    CHECK (r.peak > 0.05f);
    r.set (P_DRUM_MODE, 0.0f);

    // a beat starts the transport and plays drums on the drum channel
    r.resetMeters();
    r.set (P_BPM, 120.0f);
    r.set (P_BEAT, 2.0f);                         // Four on the Floor
    CHECK (r.e.status.running.load());
    r.seconds (2.05);                             // one bar at 120 bpm
    int kicks = 0; for (auto& m : r.midi) if (m.status == 0x93 && m.d1 == 36) ++kicks;
    CHECK (kicks >= 4 && kicks <= 5);
    r.act (A_PLAY);
    CHECK (! r.e.status.running.load());
    r.set (P_BEAT, 0.0f);
    CHECK (r.finite);
}

static void testLooper()
{
    Rig r;
    r.set (P_BPM, 120.0f);
    r.set (P_LOOP_LEN, 1.0f);                     // one bar = 2 s
    r.act (A_LOOP_REC);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopCountIn);
    r.seconds (2.0);                              // count-in bar
    r.run (2);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopRecording);
    r.pad (kPadMaj, true); r.key (48, true); r.seconds (0.5);
    r.key (48, false); r.pad (kPadMaj, false); r.seconds (1.6);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopPlaying);
    CHECK_EQ (r.e.status.loopLayers.load(), 1);
    CHECK (r.sounding().size() == 3 || r.sounding().empty());

    // the loop plays the chord again on the next pass
    r.resetMeters();
    r.seconds (2.0);
    CHECK_EQ (r.countMidi (0x90), 3);
    CHECK_EQ (r.countMidi (0x91), 1);
    CHECK (r.peak > 0.02f);

    // overdub a second layer, then undo it
    r.act (A_LOOP_REC);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopOverdub);
    r.key (64, true); r.seconds (0.2); r.key (64, false); r.seconds (0.2);
    r.act (A_LOOP_REC);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopPlaying);
    CHECK_EQ (r.e.status.loopLayers.load(), 2);
    r.resetMeters();
    r.seconds (2.0);
    CHECK_EQ (r.countMidi (0x90), 4);
    r.act (A_UNDO);
    CHECK_EQ (r.e.status.loopLayers.load(), 1);
    r.resetMeters();
    r.seconds (2.0);
    CHECK_EQ (r.countMidi (0x90), 3);

    // save, clear, load
    r.e.addEvent (Rig::cmd (Command::SaveLoop, 0), 0); r.run (1);
    CHECK (r.e.loopSlot (0).used);
    r.act (A_CLEAR);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopEmpty);
    r.seconds (0.5);
    r.e.addEvent (Rig::cmd (Command::LoadLoop, 0), 0); r.run (1);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopPlaying);
    r.resetMeters();
    r.seconds (2.0);
    CHECK_EQ (r.countMidi (0x90), 3);
    r.act (A_CLEAR);

    // free-length loop: tempo is worked out from the recording
    r.seconds (0.3);
    r.set (P_BPM, 100.0f);
    r.set (P_LOOP_LEN, 0.0f);
    r.act (A_LOOP_REC);
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopArmed);
    r.seconds (0.4);
    r.key (60, true);  r.seconds (0.9); r.key (60, false);
    r.key (62, true);  r.seconds (0.9); r.key (62, false);
    r.seconds (0.2);
    r.act (A_LOOP_REC);                            // about 2 s -> one bar at about 120 bpm
    CHECK_EQ (r.e.status.loopState.load(), (int) kLoopPlaying);
    CHECK (std::fabs (r.e.getParam (P_BPM) - 120.0f) < 8.0f);
    CHECK (std::fabs (r.e.status.loopBeats.load() - 4.0f) < 0.01f);
    r.resetMeters();
    r.seconds (2.0);
    CHECK_EQ (r.countMidi (0x90), 2);
    r.act (A_CLEAR);
    CHECK (r.finite);
}

static void testTargets()
{
    Rig r;
    for (int t = 0; t < kNumTargets; ++t)
        for (float v : { 0.0f, 0.37f, 1.0f })
        {
            r.e.addEvent (Rig::cmd (Command::SetTarget, t, 0, v), 0);
            r.run (1);
            if (t != T_PERF_PARAM && t != T_FX)
                CHECK (std::fabs (r.e.getTargetNorm (t) - v) < 0.06f);
            CHECK (! r.e.describeTarget (t).empty());
        }
    // key knob: fully left turns key mode off
    r.e.addEvent (Rig::cmd (Command::SetTarget, T_KEY, 0, 0.0f), 0); r.run (1);
    CHECK (r.e.getParam (P_KEY_ON) < 0.5f);
    r.e.addEvent (Rig::cmd (Command::SetTarget, T_KEY, 0, 1.0f / 24.0f), 0); r.run (1);
    CHECK (r.e.getParam (P_KEY_ON) > 0.5f);
    CHECK_EQ (r.e.describeTarget (T_KEY), std::string ("C"));
    r.e.addEvent (Rig::cmd (Command::SetTarget, T_BEAT, 0, 0.0f), 0); r.run (1);
    r.act (A_PANIC);
    CHECK (r.finite);
}

static void testEverySoundRenders()
{
    Rig r;
    r.set (P_MASTER, 0.8f);
    for (int s = 0; s < r.e.numFactory(); ++s)
    {
        r.set (P_SOUND, (float) s);
        r.resetMeters();
        r.pad (kPadMaj, true); r.pad (kPadM7, true); r.key (48, true);
        r.seconds (0.4);
        const float p = r.peak;
        if (! (p > 0.01f && p <= 1.0f)) std::printf ("  sound %d (%s) peak %f\n", s, r.e.soundName (s).c_str(), p);
        CHECK (p > 0.01f);
        CHECK (p <= 1.0f);
        r.key (48, false); r.pad (kPadMaj, false); r.pad (kPadM7, false);
        r.seconds (0.15);
    }
    for (int b = 0; b < (int) bassSounds().size(); ++b)
    {
        r.set (P_BASS_SOUND, (float) b);
        r.set (P_BASS_MODE, (float) kBassSolo);
        r.resetMeters();
        r.pad (kPadMaj, true); r.key (48, true); r.seconds (0.3);
        if (! (r.peak > 0.01f)) std::printf ("  bass %d (%s) peak %f\n", b, r.e.bassName (b).c_str(), r.peak);
        CHECK (r.peak > 0.01f);
        r.key (48, false); r.pad (kPadMaj, false); r.seconds (0.1);
    }
    CHECK (r.finite);

    // user sound round trip
    r.set (P_BASS_MODE, 0.0f);
    r.set (P_SOUND, 3.0f);
    r.set (P_FX_DELAY, 0.77f);
    r.e.addEvent (Rig::cmd (Command::SaveUser, 4), 0); r.run (1);
    CHECK (r.e.userSound (4).used);
    CHECK_EQ ((int) r.e.getParam (P_SOUND), 90 + 4);
    r.set (P_SOUND, 0.0f);
    CHECK (std::fabs (r.e.getParam (P_FX_DELAY) - 0.77f) > 0.1f);
    r.set (P_SOUND, 94.0f);
    CHECK (std::fabs (r.e.getParam (P_FX_DELAY) - 0.77f) < 0.001f);
    // pinning keeps the effects when the sound changes
    r.set (P_FX_PIN, 1.0f);
    r.set (P_SOUND, 10.0f);
    CHECK (std::fabs (r.e.getParam (P_FX_DELAY) - 0.77f) < 0.001f);
}

int main()
{
    testChords();
    testVoicing();
    testLibrary();
    testEngineChords();
    testPlayStyles();
    testVoicingDial();
    testPerformance();
    testBassModes();
    testDrumsAndBeats();
    testLooper();
    testTargets();
    testEverySoundRenders();
    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
