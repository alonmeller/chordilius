// Chord logic: pad combinations -> chord, key mode, voicing window and naming.
#pragma once

#include "Common.h"

namespace chd
{
/** The eight chord pads. Indices 0-3 are chord types (top row), 4-7 are extensions (bottom row). */
enum Pad { kPadDim = 0, kPadMin, kPadMaj, kPadSus, kPad6, kPadm7, kPadM7, kPad9, kNumPads };

constexpr uint8_t kTypeBits = 0x0F;
constexpr uint8_t kExtBits  = 0xF0;

const char* padName (int pad);

enum class Quality : uint8_t
{
    None = 0,
    Maj, Min, Dim, Sus4,                       // the four type pads
    Five, Sus2, Aug, Quartal, SusFlat2, SusSharp4   // two type pads together
};

enum ExtBit : uint8_t { kExt6 = 1, kExtm7 = 2, kExtM7 = 4, kExt9 = 8 };

struct ChordSpec
{
    int     root    = 0;               // pitch class 0..11
    Quality quality = Quality::None;
    uint8_t ext     = 0;               // ExtBit flags
    bool valid() const                         { return quality != Quality::None; }
    bool operator== (const ChordSpec& o) const { return root == o.root && quality == o.quality && ext == o.ext; }
    bool operator!= (const ChordSpec& o) const { return ! (*this == o); }
};

/** Chord quality for the type pads that are down (low four bits of the pad mask). */
Quality qualityFromPads (uint8_t typeBits, int lastPressedType, bool combosEnabled);

struct KeySig
{
    bool on    = false;
    int  tonic = 0;        // pitch class
    bool minor = false;
};

bool inScale (const KeySig& key, int pitchClass);

/** Chord that a root key plays in key mode. rootPc may be moved onto the scale. */
Quality diatonicQuality (const KeySig& key, int& rootPc, bool borrowedOutsideKey);

/** Semitone offsets from the root, ascending, one per pitch class. Returns the count (max 8). */
int chordIntervals (const ChordSpec& chord, int out[8]);

/** The one pitch of the given class inside the 12-semitone window starting at windowStart. */
int placeInWindow (int pitchClass, int windowStart);

/** Voices a chord inside the window. style: 0 close, 1 open (drop 2), 2 wide. Sorted ascending. */
int voiceChord (const ChordSpec& chord, int windowStart, int style, int out[8]);

/** Window start that lifts the lowest sounding note by an octave / drops the highest one. */
int windowStepUp (const int* notes, int count, int windowStart);
int windowStepDown (const int* notes, int count, int windowStart);

std::string noteName (int pitchClass, const KeySig* key);
std::string noteNameWithOctave (int midiNote, const KeySig* key);
std::string chordSuffix (const ChordSpec& chord);
std::string chordName (const ChordSpec& chord, const KeySig* key);
std::string keyName (const KeySig& key);
const char* qualityLabel (Quality q);
} // namespace chd
