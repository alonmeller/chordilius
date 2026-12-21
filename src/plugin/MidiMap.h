// Controller mapping: built-in profiles (M-VAVE SMK-25 ...), a user-editable custom
// profile, MIDI learn and a realtime-safe lookup table.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "core/Engine.h"

namespace cmap
{
enum class Src : uint8_t { None = 0, Note, CC, MmcPlay, MmcStop, MmcRec };
enum class Dst : uint8_t { None = 0, Pad, Drum, Target, Action };

struct Binding
{
    Src     src = Src::None;
    uint8_t channel = 0;       // 0 = any channel, 1..16
    uint8_t number = 0;
    Dst     dst = Dst::None;
    uint8_t index = 0;
    uint8_t ccMode = 0;        // 0 absolute, 1 relative (two's complement), 2 relative (offset 64)

    bool sameDestination (const Binding& o) const { return dst == o.dst && index == o.index; }
};

struct Profile
{
    juce::String name;
    juce::StringArray match;           // lower-case fragments of MIDI device names
    juce::String hint;
    std::vector<Binding> bindings;
};

/** Immutable lookup used on the audio thread. */
struct Lookup
{
    int16_t note[17][128];
    int16_t cc[17][128];
    int16_t mmc[3];
    Binding list[512];
    int count = 0;
    Lookup();
};
} // namespace cmap

/** Dial destination shown in knob slot 0..15 (bank A then bank B). */
int knobTargetForSlot (int slot);

class MidiMap
{
public:
    MidiMap();
    ~MidiMap();

    // ---- profiles (message thread)
    int  numProfiles() const                 { return (int) profiles.size(); }
    const cmap::Profile& profile (int i) const { return profiles[(size_t) juce::jlimit (0, numProfiles() - 1, i)]; }
    int  currentProfile() const              { return current; }
    void setProfile (int index);
    int  customIndex() const                 { return numProfiles() - 1; }
    bool padsAnyChannel() const              { return anyChannelPads; }
    void setPadsAnyChannel (bool b)          { anyChannelPads = b; rebuild(); }

    /** Recognise the eight chord pads on any MIDI channel. Used inside a DAW, because many hosts (Ableton Live,
        GarageBand...) merge all channels into one before the plugin, and while an M-VAVE keyboard is connected,
        whose keys never reach the pad notes. Not saved with the settings. */
    void setChordPadsAnyChannel (bool b)     { if (chordPadsAnyChannel != b) { chordPadsAnyChannel = b; rebuild(); } }

    /** Index of the built-in profile whose name fragments match one of the devices, or -1. */
    int  matchDevices (const juce::StringArray& deviceNames) const;

    /** Makes the custom profile a copy of the current one (if it isn't already) and selects it. */
    void beginCustom();
    void setBinding (cmap::Binding b);             // replaces any binding with the same destination
    void clearBinding (cmap::Dst dst, int index);
    const cmap::Binding* findBinding (cmap::Dst dst, int index, int skip = 0) const;
    juce::String describeSource (const cmap::Binding& b) const;
    juce::String describeBindings (cmap::Dst dst, int index) const;

    /** Builds a whole layout from three gestures: top-left pad, bottom-left pad and the first knob. */
    void applyQuickLayout (int padChannel, int topLeftNote, int bottomLeftNote, int knobChannel, int firstKnobCC);

    // ---- learn
    void beginLearn (cmap::Dst dst, int index);
    void cancelLearn()                       { learnArmed.store (false); learnDst = cmap::Dst::None; }
    bool isLearning() const                  { return learnDst != cmap::Dst::None; }
    cmap::Dst learningDst() const            { return learnDst; }
    int  learningIndex() const               { return learnIndex; }
    /** Audio thread: returns true if the message was consumed by a pending learn or capture. */
    bool capture (const juce::MidiMessage& m);
    /** Message thread: finishes a pending learn. Returns true when a binding was created. */
    bool pollLearn();

    /** Raw capture for the set-up wizard: next note-on or CC, without creating a binding. */
    void beginRawCapture (bool wantNote)     { rawWantNote = wantNote; rawReady.store (false); rawArmed.store (true); }
    void cancelRawCapture()                  { rawArmed.store (false); rawReady.store (false); }
    bool pollRawCapture (int& channel, int& number);

    // ---- audio thread
    const cmap::Lookup* lookup() const       { return table.load (std::memory_order_acquire); }

    // ---- persistence
    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree& t);

    std::function<void()> onChange;

private:
    void buildProfiles();
    void rebuild();

    std::vector<cmap::Profile> profiles;
    int  current = 0;
    bool anyChannelPads = false;
    bool chordPadsAnyChannel = false;

    std::atomic<cmap::Lookup*> table { nullptr };
    std::vector<std::unique_ptr<cmap::Lookup>> retired;

    cmap::Dst learnDst = cmap::Dst::None;
    int  learnIndex = 0;
    std::atomic<bool> learnArmed { false }, learnReady { false };
    std::atomic<int>  learnedKind { 0 }, learnedChannel { 0 }, learnedNumber { 0 }, learnedValue { 0 };

    bool rawWantNote = true;
    std::atomic<bool> rawArmed { false }, rawReady { false };
    std::atomic<int>  rawChannel { 0 }, rawNumber { 0 };
};
