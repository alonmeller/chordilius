#include "Chords.h"

namespace chd
{
const SineTable& sineTable()
{
    static const SineTable table;
    return table;
}

const char* padName (int pad)
{
    static const char* names[kNumPads] = { "Dim", "Min", "Maj", "Sus", "6", "m7", "M7", "9" };
    return (pad >= 0 && pad < kNumPads) ? names[pad] : "";
}

const char* qualityLabel (Quality q)
{
    switch (q)
    {
        case Quality::Maj:       return "Major";
        case Quality::Min:       return "Minor";
        case Quality::Dim:       return "Diminished";
        case Quality::Sus4:      return "Suspended 4th";
        case Quality::Five:      return "Power (5th)";
        case Quality::Sus2:      return "Suspended 2nd";
        case Quality::Aug:       return "Augmented";
        case Quality::Quartal:   return "Stacked 4ths";
        case Quality::SusFlat2:  return "Sus flat 2";
        case Quality::SusSharp4: return "Sus sharp 4";
        default:                 return "";
    }
}

Quality qualityFromPads (uint8_t typeBits, int lastPressedType, bool combosEnabled)
{
    typeBits &= kTypeBits;
    if (typeBits == 0) return Quality::None;

    const bool dim = (typeBits & 1) != 0, mn = (typeBits & 2) != 0, mj = (typeBits & 4) != 0, sus = (typeBits & 8) != 0;
    const int count = (int) dim + (int) mn + (int) mj + (int) sus;

    if (count == 2 && combosEnabled)
    {
        if (mj && mn)  return Quality::Five;
        if (mj && sus) return Quality::Sus2;
        if (mj && dim) return Quality::Aug;
        if (mn && sus) return Quality::Quartal;
        if (mn && dim) return Quality::SusFlat2;
        if (sus && dim) return Quality::SusSharp4;
    }

    // One pad (or an unsupported combination): the most recently pressed type wins.
    int pick = -1;
    if (lastPressedType >= 0 && lastPressedType < 4 && (typeBits & (1 << lastPressedType)) != 0)
        pick = lastPressedType;
    else
    {
        static const int order[4] = { kPadMaj, kPadMin, kPadSus, kPadDim };
        for (int o : order)
            if ((typeBits & (1 << o)) != 0) { pick = o; break; }
    }

    switch (pick)
    {
        case kPadDim: return Quality::Dim;
        case kPadMin: return Quality::Min;
        case kPadMaj: return Quality::Maj;
        case kPadSus: return Quality::Sus4;
        default:      return Quality::None;
    }
}

//------------------------------------------------------------------------------
static const int kMajorScale[7] = { 0, 2, 4, 5, 7, 9, 11 };
static const int kMinorScale[7] = { 0, 2, 3, 5, 7, 8, 10 };
static const Quality kMajorQual[7] = { Quality::Maj, Quality::Min, Quality::Min, Quality::Maj, Quality::Maj, Quality::Min, Quality::Dim };
static const Quality kMinorQual[7] = { Quality::Min, Quality::Dim, Quality::Maj, Quality::Min, Quality::Min, Quality::Maj, Quality::Maj };

static int scaleDegree (const KeySig& key, int pc)
{
    const int rel = mod12 (pc - key.tonic);
    const int* scale = key.minor ? kMinorScale : kMajorScale;
    for (int i = 0; i < 7; ++i)
        if (scale[i] == rel) return i;
    return -1;
}

bool inScale (const KeySig& key, int pitchClass) { return scaleDegree (key, pitchClass) >= 0; }

Quality diatonicQuality (const KeySig& key, int& rootPc, bool borrowedOutsideKey)
{
    rootPc = mod12 (rootPc);
    const Quality* quals = key.minor ? kMinorQual : kMajorQual;
    int degree = scaleDegree (key, rootPc);
    if (degree >= 0) return quals[degree];

    const int rel = mod12 (rootPc - key.tonic);

    if (borrowedOutsideKey)
    {
        // Common chromatic chords: passing diminished and borrowed majors.
        if (! key.minor)
        {
            switch (rel)
            {
                case 1:  return Quality::Dim;   // #i dim (passing)
                case 3:  return Quality::Maj;   // bIII
                case 6:  return Quality::Dim;   // #iv dim
                case 8:  return Quality::Maj;   // bVI
                case 10: return Quality::Maj;   // bVII
                default: break;
            }
        }
        else
        {
            switch (rel)
            {
                case 1:  return Quality::Maj;   // bII (Neapolitan)
                case 4:  return Quality::Maj;   // III of the parallel major
                case 6:  return Quality::Dim;   // #iv dim
                case 9:  return Quality::Dim;   // vi dim (melodic minor)
                case 11: return Quality::Dim;   // vii dim (leading tone)
                default: break;
            }
        }
        return Quality::Maj;
    }

    // Default: pull the root down onto the scale so everything stays in key.
    rootPc = mod12 (rootPc - 1);
    degree = scaleDegree (key, rootPc);
    return degree >= 0 ? quals[degree] : Quality::Maj;
}

//------------------------------------------------------------------------------
int chordIntervals (const ChordSpec& chord, int out[8])
{
    int tmp[8];
    int n = 0;
    auto add = [&] (int iv) { if (n < 8) tmp[n++] = iv; };

    switch (chord.quality)
    {
        case Quality::Maj:       add (0); add (4); add (7);  break;
        case Quality::Min:       add (0); add (3); add (7);  break;
        case Quality::Dim:       add (0); add (3); add (6);  break;
        case Quality::Sus4:      add (0); add (5); add (7);  break;
        case Quality::Five:      add (0); add (7);           break;
        case Quality::Sus2:      add (0); add (2); add (7);  break;
        case Quality::Aug:       add (0); add (4); add (8);  break;
        case Quality::Quartal:   add (0); add (5); add (10); break;
        case Quality::SusFlat2:  add (0); add (1); add (7);  break;
        case Quality::SusSharp4: add (0); add (6); add (7);  break;
        default: return 0;
    }
    if (chord.ext & kExt6)  add (9);
    if (chord.ext & kExtm7) add (10);
    if (chord.ext & kExtM7) add (11);
    if (chord.ext & kExt9)  add (14);

    // unique pitch classes, ascending
    std::sort (tmp, tmp + n);
    int m = 0;
    for (int i = 0; i < n; ++i)
    {
        bool dup = false;
        for (int j = 0; j < m; ++j)
            if (mod12 (out[j]) == mod12 (tmp[i])) { dup = true; break; }
        if (! dup) out[m++] = tmp[i];
    }
    return m;
}

int placeInWindow (int pitchClass, int windowStart)
{
    return windowStart + mod12 (pitchClass - windowStart);
}

int voiceChord (const ChordSpec& chord, int windowStart, int style, int out[8])
{
    int iv[8];
    const int n = chordIntervals (chord, iv);
    for (int i = 0; i < n; ++i)
        out[i] = placeInWindow (chord.root + iv[i], windowStart);
    std::sort (out, out + n);

    if (style >= 1 && n >= 4)
    {
        out[n - 2] -= 12;                       // drop 2
        if (style >= 2 && n >= 5) out[n - 4] -= 12;   // drop 2 + 4
        std::sort (out, out + n);
    }
    else if (style >= 1 && n == 3)
    {
        out[1] -= 12;                           // open triad: middle voice down an octave
        std::sort (out, out + n);
    }

    for (int i = 0; i < n; ++i)
    {
        while (out[i] < 12)  out[i] += 12;
        while (out[i] > 120) out[i] -= 12;
    }
    std::sort (out, out + n);
    return n;
}

int windowStepUp (const int* notes, int count, int windowStart)
{
    if (count <= 0) return windowStart + 1;
    int lowestInWindow = windowStart + 12;
    for (int i = 0; i < count; ++i)
    {
        const int p = placeInWindow (notes[i], windowStart);
        lowestInWindow = std::min (lowestInWindow, p);
    }
    return lowestInWindow + 1;
}

int windowStepDown (const int* notes, int count, int windowStart)
{
    if (count <= 0) return windowStart - 1;
    int highestInWindow = windowStart - 1;
    for (int i = 0; i < count; ++i)
    {
        const int p = placeInWindow (notes[i], windowStart);
        highestInWindow = std::max (highestInWindow, p);
    }
    return highestInWindow - 12;
}

//------------------------------------------------------------------------------
static bool prefersFlats (const KeySig& key)
{
    const int relMajor = key.minor ? mod12 (key.tonic + 3) : key.tonic;
    return relMajor == 5 || relMajor == 10 || relMajor == 3 || relMajor == 8 || relMajor == 1;
}

std::string noteName (int pitchClass, const KeySig* key)
{
    static const char* sharps[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flats[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    static const char* mixed[12]  = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    const int pc = mod12 (pitchClass);
    if (key != nullptr && key->on)
        return prefersFlats (*key) ? flats[pc] : sharps[pc];
    return mixed[pc];
}

std::string noteNameWithOctave (int midiNote, const KeySig* key)
{
    return noteName (midiNote, key) + std::to_string (midiNote / 12 - 2);     // middle C (60) is C3, as in most DAWs
}

std::string keyName (const KeySig& key)
{
    static const char* majors[12] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    static const char* minors[12] = { "Cm", "C#m", "Dm", "Ebm", "Em", "Fm", "F#m", "Gm", "G#m", "Am", "Bbm", "Bm" };
    const int pc = mod12 (key.tonic);
    return key.minor ? minors[pc] : majors[pc];
}

std::string chordSuffix (const ChordSpec& c)
{
    const bool s6 = (c.ext & kExt6) != 0, b7 = (c.ext & kExtm7) != 0, M7 = (c.ext & kExtM7) != 0, n9 = (c.ext & kExt9) != 0;

    auto generic = [&] (const std::string& base)
    {
        std::string list;
        auto add = [&] (const char* t) { if (! list.empty()) list += ","; list += t; };
        if (s6) add ("6");
        if (b7) add ("b7");
        if (M7) add ("maj7");
        if (n9) add ("9");
        return list.empty() ? base : base + "(" + list + ")";
    };

    const bool clash = b7 && M7;

    switch (c.quality)
    {
        case Quality::Maj:
            if (clash) return generic ("");
            if (M7)    return n9 ? (s6 ? "maj13" : "maj9") : (s6 ? "maj7(13)" : "maj7");
            if (b7)    return n9 ? (s6 ? "13" : "9")       : (s6 ? "7(13)" : "7");
            if (s6)    return n9 ? "6/9" : "6";
            return n9 ? "add9" : "";

        case Quality::Min:
            if (clash) return generic ("m");
            if (M7)    return n9 ? (s6 ? "m(maj13)" : "m(maj9)") : (s6 ? "m(maj7,13)" : "m(maj7)");
            if (b7)    return n9 ? (s6 ? "m13" : "m9")           : (s6 ? "m7(13)" : "m7");
            if (s6)    return n9 ? "m6/9" : "m6";
            return n9 ? "m(add9)" : "m";

        case Quality::Dim:
            if (c.ext == 0)               return "dim";
            if (c.ext == kExt6)           return "dim7";
            if (c.ext == kExtm7)          return "m7b5";
            if (c.ext == kExtM7)          return "dim(maj7)";
            if (c.ext == kExt9)           return "dim(add9)";
            if (c.ext == (kExt6 | kExt9)) return "dim7(add9)";
            if (c.ext == (kExtm7 | kExt9)) return "m9b5";
            return generic ("dim");

        case Quality::Sus4:
            if (c.ext == 0)                return "sus4";
            if (c.ext == kExtm7)           return "7sus4";
            if (c.ext == (kExtm7 | kExt9)) return "9sus4";
            if (c.ext == (kExtm7 | kExt6)) return "13sus4";
            if (c.ext == kExtM7)           return "maj7sus4";
            if (c.ext == kExt6)            return "6sus4";
            if (c.ext == kExt9)            return "sus4(add9)";
            return generic ("sus4");

        case Quality::Aug:
            if (c.ext == 0)                return "aug";
            if (c.ext == kExtm7)           return "7#5";
            if (c.ext == kExtM7)           return "maj7#5";
            if (c.ext == (kExtm7 | kExt9)) return "9#5";
            return generic ("aug");

        case Quality::Five:
            if (c.ext == 0)      return "5";
            if (c.ext == kExtm7) return "7(no3)";
            if (c.ext == kExtM7) return "maj7(no3)";
            if (c.ext == kExt9)  return "5(add9)";
            if (c.ext == kExt6)  return "6(no3)";
            return generic ("5");

        case Quality::Sus2:
            if (c.ext == 0 || c.ext == kExt9) return "sus2";
            if (c.ext == kExtm7) return "7sus2";
            if (c.ext == kExtM7) return "maj7sus2";
            if (c.ext == kExt6)  return "6sus2";
            return generic ("sus2");

        case Quality::Quartal:
            if (c.ext == 0 || c.ext == kExtm7) return "7sus4(no5)";
            return generic ("7sus4(no5)");

        case Quality::SusFlat2:  return generic ("sus(b2)");
        case Quality::SusSharp4: return generic ("sus(#4)");
        default: break;
    }
    return {};
}

std::string chordName (const ChordSpec& chord, const KeySig* key)
{
    if (! chord.valid()) return {};
    return noteName (chord.root, key) + chordSuffix (chord);
}
} // namespace chd
