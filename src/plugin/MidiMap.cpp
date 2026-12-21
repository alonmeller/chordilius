#include "MidiMap.h"

using namespace cmap;

Lookup::Lookup()
{
    for (auto& row : note) for (auto& v : row) v = -1;
    for (auto& row : cc)   for (auto& v : row) v = -1;
    for (auto& v : mmc) v = -1;
}

namespace
{
Binding note (int channel, int number, Dst dst, int index)
{
    Binding b; b.src = Src::Note; b.channel = (uint8_t) channel; b.number = (uint8_t) number; b.dst = dst; b.index = (uint8_t) index;
    return b;
}
Binding ctrl (int channel, int number, int target)
{
    Binding b; b.src = Src::CC; b.channel = (uint8_t) channel; b.number = (uint8_t) number; b.dst = Dst::Target; b.index = (uint8_t) target;
    return b;
}
Binding mmc (Src src, int action)
{
    Binding b; b.src = src; b.dst = Dst::Action; b.index = (uint8_t) action;
    return b;
}

// The sixteen dial destinations in knob order: bank A (knobs 1-8) then bank B.
const int kKnobTargets[16] =
{
    chd::T_SOUND, chd::T_PERFORM, chd::T_FX, chd::T_KEY, chd::T_BASS, chd::T_LOOP, chd::T_BPM, chd::T_VOICING,
    chd::T_VOLUME, chd::T_PERF_PARAM, chd::T_FX_TYPE, chd::T_TRANSPOSE, chd::T_BASS_VOICING, chd::T_BEAT, chd::T_FILTER, chd::T_BASS_VOLUME
};

void addTransport (Profile& p)
{
    p.bindings.push_back (mmc (Src::MmcPlay, chd::A_PLAY));
    p.bindings.push_back (mmc (Src::MmcStop, chd::A_STOP));
    p.bindings.push_back (mmc (Src::MmcRec, chd::A_LOOP_REC));
}

/** A 4x2 pad block: top row = chord types, bottom row = extensions (or the drum layout). */
void addPadBlock (Profile& p, int channel, int topLeft, int bottomLeft, Dst dst)
{
    for (int i = 0; i < 4; ++i)
    {
        p.bindings.push_back (note (channel, topLeft + i, dst, dst == Dst::Drum ? chd::drumForPad (i) : i));
        p.bindings.push_back (note (channel, bottomLeft + i, dst, dst == Dst::Drum ? chd::drumForPad (4 + i) : 4 + i));
    }
}

void addKnobs (Profile& p, int channel, int firstCC, int firstTarget, int count)
{
    for (int i = 0; i < count; ++i)
        p.bindings.push_back (ctrl (channel, firstCC + i, kKnobTargets[firstTarget + i]));
}
} // namespace

int knobTargetForSlot (int slot) { return kKnobTargets[juce::jlimit (0, 15, slot)]; }

MidiMap::MidiMap()
{
    buildProfiles();
    rebuild();
}

MidiMap::~MidiMap()
{
    delete table.exchange (nullptr);
}

void MidiMap::buildProfiles()
{
    profiles.clear();

    {   // M-VAVE SMK-25 (first generation): 8 pads, 8 endless knobs, each with a second bank.
        Profile p;
        p.name = "M-VAVE SMK-25";
        p.match = { "smk-25", "smk25", "m-vave", "mvave", "sinco" };
        p.hint = "Pads = chord buttons, PAD-B = drums, knobs = dials (KNOB-B = second row), PLAY / STOP / REC = looper.";
        addPadBlock (p, 10, 40, 36, Dst::Pad);       // bank A
        addPadBlock (p, 10, 48, 44, Dst::Drum);      // bank B (PAD-B)
        addKnobs (p, 0, 30, 0, 8);                   // bank A: CC 30-37
        addKnobs (p, 0, 38, 8, 8);                   // bank B (KNOB-B): CC 38-45
        addTransport (p);
        profiles.push_back (p);
    }
    {   // M-VAVE SMK-25 II: sixteen pads in two rows of eight, eight knobs.
        Profile p;
        p.name = "M-VAVE SMK-25 II";
        p.match = { "smk25ii", "smk-25 ii", "smk-25ii", "smk25 ii" };
        p.hint = "Left eight pads = chord buttons, right eight pads = drums, knobs = dials.";
        addPadBlock (p, 10, 40, 36, Dst::Pad);
        addPadBlock (p, 10, 48, 44, Dst::Drum);
        addKnobs (p, 0, 30, 0, 8);
        addTransport (p);
        profiles.push_back (p);
    }
    {   // A sensible starting point for other pad controllers.
        Profile p;
        p.name = "Generic pad controller";
        p.hint = "Pads on channel 10 from note 36 (bottom row first), knobs on CC 70-77 or 21-28.";
        addPadBlock (p, 10, 40, 36, Dst::Pad);
        addPadBlock (p, 10, 48, 44, Dst::Drum);
        addKnobs (p, 0, 70, 0, 8);
        addKnobs (p, 0, 21, 0, 8);
        addTransport (p);
        profiles.push_back (p);
    }
    {
        Profile p;
        p.name = "Custom";
        p.hint = "Your own mapping, made with MIDI Learn or the quick set-up.";
        addTransport (p);
        profiles.push_back (p);
    }
}

void MidiMap::setProfile (int index)
{
    current = juce::jlimit (0, numProfiles() - 1, index);
    rebuild();
    if (onChange) onChange();
}

int MidiMap::matchDevices (const juce::StringArray& deviceNames) const
{
    int best = -1;
    for (const auto& dn : deviceNames)
    {
        const auto lower = dn.toLowerCase();
        for (int i = 0; i < numProfiles() - 1; ++i)
            for (const auto& frag : profiles[(size_t) i].match)
                if (lower.contains (frag))
                    best = juce::jmax (best, i);          // later profiles are more specific
    }
    // "smk-25 ii" also contains "smk-25": prefer the II profile when its fragments match
    return best;
}

void MidiMap::beginCustom()
{
    if (current == customIndex()) return;
    auto& c = profiles[(size_t) customIndex()];
    c.bindings = profiles[(size_t) current].bindings;
    current = customIndex();
    rebuild();
    if (onChange) onChange();
}

void MidiMap::setBinding (Binding b)
{
    beginCustom();
    auto& list = profiles[(size_t) customIndex()].bindings;
    // one source drives one destination
    list.erase (std::remove_if (list.begin(), list.end(), [&] (const Binding& x)
    {
        return x.src == b.src && x.number == b.number && (x.channel == b.channel || x.channel == 0 || b.channel == 0)
            && (b.src == Src::Note || b.src == Src::CC);
    }), list.end());
    list.erase (std::remove_if (list.begin(), list.end(), [&] (const Binding& x) { return x.sameDestination (b); }), list.end());
    list.push_back (b);
    rebuild();
    if (onChange) onChange();
}

void MidiMap::clearBinding (Dst dst, int index)
{
    beginCustom();
    auto& list = profiles[(size_t) customIndex()].bindings;
    list.erase (std::remove_if (list.begin(), list.end(), [&] (const Binding& x) { return x.dst == dst && x.index == index; }), list.end());
    rebuild();
    if (onChange) onChange();
}

const Binding* MidiMap::findBinding (Dst dst, int index, int skip) const
{
    for (const auto& b : profiles[(size_t) current].bindings)
        if (b.dst == dst && b.index == index && skip-- == 0)
            return &b;
    return nullptr;
}

juce::String MidiMap::describeSource (const Binding& b) const
{
    const juce::String ch = b.channel == 0 ? juce::String() : " ch" + juce::String ((int) b.channel);
    switch (b.src)
    {
        case Src::Note:    return "note " + juce::String ((int) b.number) + ch;
        case Src::CC:      return "CC" + juce::String ((int) b.number) + ch;
        case Src::MmcPlay: return "PLAY";
        case Src::MmcStop: return "STOP";
        case Src::MmcRec:  return "REC";
        default: break;
    }
    return {};
}

juce::String MidiMap::describeBindings (Dst dst, int index) const
{
    juce::StringArray parts;
    for (int k = 0; k < 3; ++k)
        if (auto* b = findBinding (dst, index, k))
            parts.add (describeSource (*b));
    return parts.joinIntoString (" / ");
}

void MidiMap::applyQuickLayout (int padChannel, int topLeftNote, int bottomLeftNote, int knobChannel, int firstKnobCC)
{
    auto& c = profiles[(size_t) customIndex()];
    c.bindings.clear();
    if (topLeftNote >= 0 && bottomLeftNote >= 0)
    {
        addPadBlock (c, padChannel, topLeftNote, bottomLeftNote, Dst::Pad);
        // the second pad bank is assumed to continue 8 notes higher
        if (topLeftNote + 11 <= 127 && bottomLeftNote + 11 <= 127)
            addPadBlock (c, padChannel, topLeftNote + 8, bottomLeftNote + 8, Dst::Drum);
    }
    if (firstKnobCC >= 0)
    {
        addKnobs (c, knobChannel, firstKnobCC, 0, 8);
        if (firstKnobCC + 15 <= 127) addKnobs (c, knobChannel, firstKnobCC + 8, 8, 8);
    }
    addTransport (c);
    current = customIndex();
    rebuild();
    if (onChange) onChange();
}

//------------------------------------------------------------------------------
void MidiMap::rebuild()
{
    auto next = std::make_unique<Lookup>();
    const auto& list = profiles[(size_t) current].bindings;
    for (const auto& b : list)
    {
        if (next->count >= (int) (sizeof (next->list) / sizeof (next->list[0]))) break;
        const int idx = next->count++;
        next->list[idx] = b;
        int ch = juce::jlimit (0, 16, (int) b.channel);
        if (b.src == Src::Note && (anyChannelPads || (chordPadsAnyChannel && b.dst == Dst::Pad))) ch = 0;
        switch (b.src)
        {
            case Src::Note:    next->note[ch][b.number & 127] = (int16_t) idx; break;
            case Src::CC:      next->cc[ch][b.number & 127] = (int16_t) idx; break;
            case Src::MmcPlay: next->mmc[0] = (int16_t) idx; break;
            case Src::MmcStop: next->mmc[1] = (int16_t) idx; break;
            case Src::MmcRec:  next->mmc[2] = (int16_t) idx; break;
            default: break;
        }
    }
    auto* old = table.exchange (next.release(), std::memory_order_acq_rel);
    if (old != nullptr)
    {
        retired.emplace_back (old);            // the audio thread may still be reading it for a moment
        if (retired.size() > 8) retired.erase (retired.begin());
    }
}

//------------------------------------------------------------------------------
void MidiMap::beginLearn (Dst dst, int index)
{
    learnDst = dst;
    learnIndex = index;
    learnReady.store (false);
    learnArmed.store (true);
}

bool MidiMap::capture (const juce::MidiMessage& m)
{
    const bool isNote = m.isNoteOn();
    const bool isCC = m.isController() && m.getControllerNumber() != 64 && m.getControllerNumber() < 120;

    if (rawArmed.load (std::memory_order_relaxed) && ((rawWantNote && isNote) || (! rawWantNote && isCC)))
    {
        rawChannel.store (m.getChannel());
        rawNumber.store (isNote ? m.getNoteNumber() : m.getControllerNumber());
        rawArmed.store (false);
        rawReady.store (true);
        return true;
    }
    if (rawReady.load (std::memory_order_relaxed) || rawArmed.load (std::memory_order_relaxed))
        return m.isNoteOnOrOff() || isCC;       // swallow the rest of the gesture

    if (! learnArmed.load (std::memory_order_relaxed)) return false;
    if (! isNote && ! isCC) return m.isNoteOff();

    learnedKind.store (isNote ? 1 : 2);
    learnedChannel.store (m.getChannel());
    learnedNumber.store (isNote ? m.getNoteNumber() : m.getControllerNumber());
    learnedValue.store (isNote ? m.getVelocity() : m.getControllerValue());
    learnArmed.store (false);
    learnReady.store (true);
    return true;
}

bool MidiMap::pollLearn()
{
    if (! learnReady.exchange (false)) return false;
    if (learnDst == Dst::None) return false;

    Binding b;
    b.src = learnedKind.load() == 1 ? Src::Note : Src::CC;
    b.channel = (uint8_t) learnedChannel.load();
    b.number = (uint8_t) learnedNumber.load();
    b.dst = learnDst;
    b.index = (uint8_t) learnIndex;
    if (b.src == Src::CC) b.channel = 0;        // knobs: follow any channel
    setBinding (b);
    learnDst = Dst::None;
    return true;
}

bool MidiMap::pollRawCapture (int& channel, int& number)
{
    if (! rawReady.exchange (false)) return false;
    channel = rawChannel.load();
    number = rawNumber.load();
    return true;
}

//------------------------------------------------------------------------------
juce::ValueTree MidiMap::toTree() const
{
    juce::ValueTree t ("Map");
    t.setProperty ("profile", profiles[(size_t) current].name, nullptr);
    t.setProperty ("anyChannelPads", anyChannelPads, nullptr);
    for (const auto& b : profiles[(size_t) customIndex()].bindings)
    {
        juce::ValueTree c ("B");
        c.setProperty ("s", (int) b.src, nullptr);
        c.setProperty ("c", (int) b.channel, nullptr);
        c.setProperty ("n", (int) b.number, nullptr);
        c.setProperty ("d", (int) b.dst, nullptr);
        c.setProperty ("i", (int) b.index, nullptr);
        c.setProperty ("m", (int) b.ccMode, nullptr);
        t.addChild (c, -1, nullptr);
    }
    return t;
}

void MidiMap::fromTree (const juce::ValueTree& t)
{
    if (! t.isValid()) return;
    auto& c = profiles[(size_t) customIndex()];
    if (t.getNumChildren() > 0)
    {
        c.bindings.clear();
        for (const auto& ch : t)
        {
            Binding b;
            b.src = (Src) juce::jlimit (0, 5, (int) ch.getProperty ("s", 0));
            b.channel = (uint8_t) juce::jlimit (0, 16, (int) ch.getProperty ("c", 0));
            b.number = (uint8_t) juce::jlimit (0, 127, (int) ch.getProperty ("n", 0));
            b.dst = (Dst) juce::jlimit (0, 4, (int) ch.getProperty ("d", 0));
            b.index = (uint8_t) juce::jlimit (0, 255, (int) ch.getProperty ("i", 0));
            b.ccMode = (uint8_t) juce::jlimit (0, 2, (int) ch.getProperty ("m", 0));
            if (b.src != Src::None && b.dst != Dst::None) c.bindings.push_back (b);
        }
    }
    anyChannelPads = (bool) t.getProperty ("anyChannelPads", false);
    const auto name = t.getProperty ("profile").toString();
    for (int i = 0; i < numProfiles(); ++i)
        if (profiles[(size_t) i].name == name) current = i;
    rebuild();
}
