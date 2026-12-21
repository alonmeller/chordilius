#include "PluginProcessor.h"
#include "PluginEditor.h"

using chd::Command;

//==============================================================================
ChordiliusProcessor::ChordiliusProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // A small set of host-automatable controls. Everything else lives in the plugin state.
    for (int id : { (int) chd::P_MASTER, (int) chd::P_TREBLE, (int) chd::P_BASS_VOL, (int) chd::P_BEATS_VOL, (int) chd::P_FILTER,
                    (int) chd::P_FX_REVERB, (int) chd::P_FX_DELAY, (int) chd::P_FX_CHORUS, (int) chd::P_FX_PHASER,
                    (int) chd::P_FX_FLANGER, (int) chd::P_FX_DRIVE, (int) chd::P_FX_TREMOLO, (int) chd::P_FX_ENSEMBLE,
                    (int) chd::P_VOICING, (int) chd::P_BASS_VOICING, (int) chd::P_TRANSPOSE })
        addHostParam (id);

    midiMap.onChange = [this] { globalDirty = true; };
    loadGlobal();

    midiMap.setChordPadsAnyChannel (! isStandalone());      // many hosts merge all MIDI channels before the plugin

    startTimerHz (20);
}

ChordiliusProcessor::~ChordiliusProcessor()
{
    stopTimer();
    port.store (nullptr);
    portOwner.reset();
    if (globalDirty) saveGlobal();
}

void ChordiliusProcessor::addHostParam (int engineId)
{
    const auto& pi = chd::paramInfo (engineId);
    auto hp = std::make_unique<HostParam>();
    hp->id = engineId;
    const juce::ParameterID pid (pi.id, 1);
    if (pi.integer)
    {
        auto* p = new juce::AudioParameterInt (pid, pi.name, (int) pi.min, (int) pi.max, (int) pi.def);
        addParameter (p);
        hp->param = p;
    }
    else
    {
        auto* p = new juce::AudioParameterFloat (pid, pi.name, juce::NormalisableRange<float> (pi.min, pi.max), pi.def);
        addParameter (p);
        hp->param = p;
    }
    hp->lastSeen.store (hp->param->getValue());
    hostParams.push_back (std::move (hp));
}

//==============================================================================
void ChordiliusProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate);
}

bool ChordiliusProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ChordiliusProcessor::post (Command::Type type, int a, int b, float f)
{
    Command c;
    c.type = type; c.a = a; c.b = b; c.f = f;
    engine.post (c);
}

static Command makeCmd (Command::Type type, int a = 0, int b = 0, float f = 0.0f)
{
    Command c;
    c.type = type; c.a = a; c.b = b; c.f = f;
    return c;
}

void ChordiliusProcessor::handleMidi (const juce::MidiMessage& m, int offset)
{
    using namespace cmap;

    // ---- realtime clock
    if (m.isMidiClock())
    {
        const double now = sampleCounter + offset;
        if (lastTickTime >= 0.0)
        {
            const double dt = (now - lastTickTime) / currentSampleRate;
            if (dt > 0.002 && dt < 0.2)
            {
                const double inst = 60.0 / (dt * 24.0);
                clockBpm += (inst - clockBpm) * 0.12;
            }
        }
        lastTickTime = now;
        lastClockSeen = now;
        if (clockRunning) clockPpq += 1.0 / 24.0;
        return;
    }
    if (m.isMidiStart())    { clockRunning = true; clockStarted = true; clockPpq = 0.0; return; }
    if (m.isMidiContinue()) { clockRunning = true; clockStarted = true; return; }
    if (m.isMidiStop())     { clockRunning = false; return; }
    if (m.isActiveSense())  return;

    if (m.getRawDataSize() >= 3 && ! m.isSysEx())
    {
        lastMidi.store (((uint32_t) m.getRawData()[0] << 16) | ((uint32_t) m.getRawData()[1] << 8) | (uint32_t) m.getRawData()[2]);
        midiCounter.fetch_add (1);
    }

    if (midiMap.capture (m)) return;

    const Lookup* lk = midiMap.lookup();

    // ---- transport buttons (MMC)
    if (m.isSysEx())
    {
        const auto* d = m.getSysExData();
        const int n = m.getSysExDataSize();
        if (n >= 4 && d[0] == 0x7f && d[2] == 0x06 && lk != nullptr)
        {
            int slot = -1;
            switch (d[3])
            {
                case 0x02: case 0x03: slot = 0; break;       // play / deferred play
                case 0x01: case 0x09: slot = 1; break;       // stop / pause
                case 0x06: case 0x07: slot = 2; break;       // record strobe / exit
                default: break;
            }
            if (slot >= 0 && lk->mmc[slot] >= 0)
            {
                const auto& b = lk->list[lk->mmc[slot]];
                if (b.dst == Dst::Action) engine.addEvent (makeCmd (Command::Action, b.index), offset);
                midiCounter.fetch_add (1);
                lastMidi.store (0xF00000u | (uint32_t) d[3]);
            }
        }
        return;
    }

    const int ch = m.getChannel();

    if (m.isNoteOnOrOff())
    {
        const int note = m.getNoteNumber();
        const bool on = m.isNoteOn();
        const float vel = m.getFloatVelocity();
        if (on) ++noteOnBurst;

        int idx = -1;
        if (lk != nullptr)
        {
            idx = lk->note[ch][note];
            if (idx < 0) idx = lk->note[0][note];
        }
        if (idx >= 0)
        {
            const auto& b = lk->list[idx];
            switch (b.dst)
            {
                case Dst::Pad:    engine.addEvent (makeCmd (on ? Command::PadDown : Command::PadUp, b.index, 0, vel), offset); break;
                case Dst::Drum:   if (on) engine.addEvent (makeCmd (Command::DrumHit, b.index, 0, vel), offset); break;
                case Dst::Action: if (on) engine.addEvent (makeCmd (Command::Action, b.index), offset); break;
                default: break;
            }
            return;
        }

        // unmapped notes: channel 2 plays the bass directly, the drum channel plays the kit, the rest are keys
        const int drumCh = (int) engine.getParam (chd::P_CH_DRUMS);
        if (ch == 2)
            engine.addEvent (makeCmd (on ? Command::BassDown : Command::BassUp, note, 0, vel), offset);
        else if (ch == drumCh && ch != 1 && chd::drumFromMidiNote (note) >= 0)
        {
            if (on) engine.addEvent (makeCmd (Command::DrumHit, chd::drumFromMidiNote (note), 0, vel), offset);
        }
        else
            engine.addEvent (makeCmd (on ? Command::KeyDown : Command::KeyUp, note, 0, vel), offset);
        return;
    }

    if (m.isController())
    {
        const int num = m.getControllerNumber();
        const int val = m.getControllerValue();
        int idx = -1;
        if (lk != nullptr)
        {
            idx = lk->cc[ch][num];
            if (idx < 0) idx = lk->cc[0][num];
        }
        if (idx >= 0)
        {
            const auto& b = lk->list[idx];
            const int prev = ccLast[ch][num];
            ccLast[ch][num] = (uint8_t) val;
            switch (b.dst)
            {
                case Dst::Target:
                    if (b.ccMode == 0) engine.addEvent (makeCmd (Command::SetTarget, b.index, 0, (float) val / 127.0f), offset);
                    else
                    {
                        int delta = b.ccMode == 1 ? (val < 64 ? val : val - 128) : val - 64;
                        if (delta != 0) engine.addEvent (makeCmd (Command::Nudge, b.index, juce::jlimit (-8, 8, delta)), offset);
                    }
                    break;
                case Dst::Action: if (val >= 64 && prev < 64) engine.addEvent (makeCmd (Command::Action, b.index), offset); break;
                case Dst::Pad:
                    if (val >= 64 && prev < 64) engine.addEvent (makeCmd (Command::PadDown, b.index, 0, 0.9f), offset);
                    else if (val < 64 && prev >= 64) engine.addEvent (makeCmd (Command::PadUp, b.index), offset);
                    break;
                case Dst::Drum:   if (val > 0 && prev == 0) engine.addEvent (makeCmd (Command::DrumHit, b.index, 0, (float) val / 127.0f), offset); break;
                default: break;
            }
            return;
        }

        if (num == 64)                    engine.addEvent (makeCmd (Command::Sustain, val >= 64 ? 1 : 0), offset);
        else if (num == 1)                engine.addEvent (makeCmd (Command::ModWheel, 0, 0, (float) val / 127.0f), offset);
        else if (num == 120 || num == 123) engine.addEvent (makeCmd (Command::Action, chd::A_PANIC), offset);
        return;
    }

    if (m.isPitchWheel())
    {
        engine.addEvent (makeCmd (Command::Bend, 0, 0, ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f * 2.0f), offset);
        return;
    }

    if (m.isProgramChange())
        engine.addEvent (makeCmd (Command::SetParam, chd::P_SOUND, 0, (float) m.getProgramChangeNumber()), offset);
}

void ChordiliusProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // host parameters that changed since the last block
    for (auto& hp : hostParams)
    {
        const float v = hp->param->getValue();
        if (v != hp->lastSeen.load (std::memory_order_relaxed))
        {
            hp->lastSeen.store (v, std::memory_order_relaxed);
            engine.addEvent (makeCmd (Command::SetParam, hp->id, 0, hp->param->convertFrom0to1 (v)), 0);
        }
    }

    // Nobody plays hundreds of notes a second: if that many arrive, our own MIDI output is being fed back in.
    if (sampleCounter - burstWindowStart > currentSampleRate) { burstWindowStart = sampleCounter; noteOnBurst = 0; }

    for (const auto meta : midi)
        handleMidi (meta.getMessage(), juce::jlimit (0, juce::jmax (0, n - 1), meta.samplePosition));
    midi.clear();

    if (noteOnBurst > 300 && ! feedbackTripped.load (std::memory_order_relaxed))
    {
        feedbackTripped.store (true);
        engine.addEvent (makeCmd (Command::Action, chd::A_PANIC), 0);
    }

    // tempo and transport: the host if there is one, otherwise incoming MIDI clock
    chd::HostTime host;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
            {
                host.valid = true;
                host.bpm = *bpm;
                host.playing = pos->getIsPlaying();
                if (auto ppq = pos->getPpqPosition()) host.ppq = *ppq;
                else host.playing = false;
            }
        }
    }
    // MIDI clock counts only once a Start has been received: a keyboard that merely idles its clock must not take over the tempo
    if ((sampleCounter - lastClockSeen) >= currentSampleRate * 0.5) clockStarted = false;
    if (! host.valid && clockStarted)
    {
        host.valid = true;
        host.bpm = clockBpm;
        host.playing = clockRunning;
        host.ppq = clockPpq;
    }

    if (buffer.getNumChannels() >= 2)
    {
        engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, host);
        for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    }
    else if (buffer.getNumChannels() == 1)
    {
        juce::HeapBlock<float> tmp ((size_t) juce::jmax (1, n));
        engine.process (buffer.getWritePointer (0), tmp.get(), n, host);
    }

    if (! feedbackTripped.load (std::memory_order_relaxed))
    {
        const auto* out = engine.midiOut();
        for (int i = 0; i < engine.midiOutCount(); ++i)
            midi.addEvent (juce::MidiMessage (out[i].status, out[i].d1, out[i].d2), juce::jlimit (0, juce::jmax (0, n - 1), out[i].offset));

        if (auto* p = port.load (std::memory_order_acquire))
            if (! midi.isEmpty())
                p->sendBlockOfMessages (midi, juce::Time::getMillisecondCounterHiRes(), currentSampleRate);
    }

    sampleCounter += n;
}

//==============================================================================
juce::String ChordiliusProcessor::lastMidiText() const
{
    const uint32_t v = lastMidi.load();
    if (v == 0) return "-";
    const int status = (int) (v >> 16) & 0xff, d1 = (int) (v >> 8) & 0x7f, d2 = (int) v & 0x7f;
    if (status == 0xF0) return d2 == 2 ? "PLAY button" : (d2 == 1 ? "STOP button" : (d2 == 6 ? "REC button" : "Transport button"));
    const int ch = (status & 15) + 1;
    switch (status & 0xf0)
    {
        case 0x90: return "Note " + juce::String (chd::noteNameWithOctave (d1, nullptr)) + " (" + juce::String (d1) + ")  ch " + juce::String (ch) + "  vel " + juce::String (d2);
        case 0x80: return "Note off " + juce::String (chd::noteNameWithOctave (d1, nullptr)) + " (" + juce::String (d1) + ")  ch " + juce::String (ch);
        case 0xB0: return "CC " + juce::String (d1) + " = " + juce::String (d2) + "  ch " + juce::String (ch);
        case 0xE0: return "Pitch bend  ch " + juce::String (ch);
        case 0xC0: return "Program " + juce::String (d1) + "  ch " + juce::String (ch);
        case 0xA0: case 0xD0: return "Aftertouch  ch " + juce::String (ch);
        default: break;
    }
    return "MIDI";
}

void ChordiliusProcessor::scanDevices()
{
    juce::StringArray names;
    for (const auto& d : juce::MidiInput::getAvailableDevices())
        if (! d.name.trim().equalsIgnoreCase ("Chordilius"))          // (our own MIDI output port is not a keyboard)
            names.add (d.name);

    juce::StringArray fresh;
    for (const auto& nme : names)
        if (! knownDevices.contains (nme)) fresh.add (nme);
    const bool changed = names != knownDevices;
    knownDevices = names;
    if (! changed) return;

    const int match = midiMap.matchDevices (names);
    controllerSeen = match >= 0;
    midiMap.setChordPadsAnyChannel (controllerSeen);        // an M-VAVE is connected: its keys never reach the pad notes
    if (match >= 0)
    {
        juce::String found;
        for (const auto& nme : names)
        {
            juce::StringArray one { nme };
            if (midiMap.matchDevices (one) >= 0) { found = nme; break; }
        }
        controllerText = midiMap.profile (match).name + "  (" + found + ")";
        // a newly connected known keyboard selects its profile, unless a custom mapping is in use
        if (midiMap.matchDevices (fresh) >= 0 && midiMap.currentProfile() != midiMap.customIndex()
            && midiMap.currentProfile() != match)
            midiMap.setProfile (match);
        if (midiMap.matchDevices (fresh) >= 0 && onToast)
            onToast (midiMap.profile (match).name + " connected");
    }
    else if (names.isEmpty())
        controllerText = "No MIDI device connected";
    else
        controllerText = names.joinIntoString (", ").substring (0, 60);
}

void ChordiliusProcessor::timerCallback()
{
    engine.flushWhenIdle();

    // values changed inside the engine (MIDI knobs, the interface) -> host parameters
    for (auto& hp : hostParams)
    {
        const float ev = engine.getParam (hp->id);
        if (ev == hp->lastPushed) continue;
        hp->lastPushed = ev;
        const float norm = hp->param->convertTo0to1 (ev);
        if (std::abs (norm - hp->param->getValue()) > 1.0e-5f)
        {
            hp->lastSeen.store (norm);
            hp->param->setValueNotifyingHost (norm);
            hp->lastSeen.store (hp->param->getValue());
        }
    }

    const int sv = engine.storageVersion.load();
    if (sv != lastStorageVersion) { lastStorageVersion = sv; globalDirty = true; }

    if (++timerTicks % 20 == 0)
    {
        if (isStandalone()) scanDevices();
        if (globalDirty) { globalDirty = false; saveGlobal(); }
    }

    // ---- the app's MIDI output port
    if (canHaveMidiPort())
    {
        const bool want = midiPortEnabled() && ! feedbackTripped.load();
        if (want && portOwner == nullptr && timerTicks > 10)
        {
           #if JUCE_MAC || JUCE_LINUX
            portOwner = juce::MidiOutput::createNewDevice ("Chordilius");
           #endif
            if (portOwner != nullptr)
            {
                portOwner->startBackgroundThread();
                port.store (portOwner.get());
            }
            else
            {
                setMidiPortEnabled (false);
                if (onToast) onToast ("The MIDI output port could not be created");
            }
        }
        else if (! want && portOwner != nullptr)
        {
            if (port.exchange (nullptr) != nullptr) portCloseTicks = 20;      // give the audio thread a second to let go of it
            else if (--portCloseTicks <= 0) portOwner.reset();
        }
    }

    if (feedbackTripped.load() && ! feedbackAnnounced)
    {
        feedbackAnnounced = true;
        if (onToast) onToast ("MIDI loop detected - MIDI output paused until restart");
    }
}

bool ChordiliusProcessor::canHaveMidiPort() const
{
   #if JUCE_MAC || JUCE_LINUX
    return isStandalone();
   #else
    return false;         // Windows has no virtual MIDI ports; pick a loopMIDI port in Audio/MIDI Settings instead
   #endif
}

//==============================================================================
juce::File ChordiliusProcessor::globalFile()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    dir = dir.getChildFile ("Application Support");
   #endif
    return dir.getChildFile ("Chordilius").getChildFile ("Chordilius.xml");
}

void ChordiliusProcessor::loadGlobal()
{
    const auto file = globalFile();
    if (! file.existsAsFile()) return;
    auto xml = juce::parseXML (file);
    if (xml == nullptr) return;
    const auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("ChordiliusGlobal")) return;

    midiMap.fromTree (root.getChildWithName ("Map"));
    if (auto p = root.getChildWithName ("Prefs"); p.isValid()) prefsTree = p.createCopy();

    for (const auto& u : root.getChildWithName ("UserSounds"))
    {
        const int slot = (int) u.getProperty ("slot", -1);
        if (slot < 0 || slot >= chd::kNumUserSounds) continue;
        auto& d = engine.userSound (slot);
        d.used = true;
        u.getProperty ("name").toString().copyToUTF8 (d.name, sizeof (d.name));
        d.base = juce::jlimit (0, engine.numFactory() - 1, (int) u.getProperty ("base", 0));
        for (int f = 0; f < chd::kNumFx; ++f) d.fx[f] = juce::jlimit (0.0f, 1.0f, (float) u.getProperty ("fx" + juce::String (f), 0.0f));
        d.fxMain = juce::jlimit (0, chd::kNumFx - 1, (int) u.getProperty ("fxMain", 0));
        d.filter = juce::jlimit (0.0f, 1.0f, (float) u.getProperty ("filter", 1.0f));
        d.perfMode = juce::jlimit (0, chd::kNumPerfModes - 1, (int) u.getProperty ("perfMode", 0));
        d.perfStrum = (float) u.getProperty ("perfStrum", 0.6f);
        d.perfSlop = (float) u.getProperty ("perfSlop", 0.4f);
        d.perfHarp = (float) u.getProperty ("perfHarp", 0.6f);
        d.perfArp = juce::jlimit (0, chd::kNumArpSeqs - 1, (int) u.getProperty ("perfArp", 0));
        d.perfPattern = juce::jlimit (0, chd::kNumPatterns - 1, (int) u.getProperty ("perfPattern", 0));
        d.arpRate = juce::jlimit (0, chd::kNumRates - 1, (int) u.getProperty ("arpRate", 3));
    }

    for (const auto& l : root.getChildWithName ("Loops"))
    {
        const int slot = (int) l.getProperty ("slot", -1);
        if (slot < 0 || slot >= chd::kNumLoopSlots) continue;
        juce::MemoryBlock mb;
        if (! mb.fromBase64Encoding (l.getProperty ("events").toString())) continue;
        auto& d = engine.loopSlot (slot);
        const int count = juce::jlimit (0, (int) chd::LoopData::kMaxEvents, (int) (mb.getSize() / sizeof (chd::LoopEvent)));
        std::memcpy (d.ev, mb.getData(), (size_t) count * sizeof (chd::LoopEvent));
        d.count = count;
        d.layers = juce::jmax (1, (int) l.getProperty ("layers", 1));
        d.lengthBeats = (float) l.getProperty ("beats", 4.0f);
        d.bpm = (float) l.getProperty ("bpm", 110.0f);
        d.used = count > 0 && d.lengthBeats > 0.0f;
        float lastPos = 0.0f;                                  // keep the list sane if the file was edited
        for (int i = 0; i < count; ++i)
        {
            auto& e = d.ev[i];
            if (! (e.ppq >= lastPos && e.ppq < d.lengthBeats)) e.ppq = lastPos;
            lastPos = e.ppq;
            e.fresh = 0;
            if (e.kind > 4) e.kind = 1;
            e.note &= 127; e.vel &= 127;
        }
    }
    lastStorageVersion = engine.storageVersion.load();
}

void ChordiliusProcessor::saveGlobal()
{
    juce::ValueTree root ("ChordiliusGlobal");
    root.setProperty ("version", 1, nullptr);
    root.addChild (midiMap.toTree(), -1, nullptr);
    root.addChild (prefsTree.createCopy(), -1, nullptr);

    juce::ValueTree us ("UserSounds");
    for (int i = 0; i < chd::kNumUserSounds; ++i)
    {
        const auto& d = engine.userSound (i);
        if (! d.used) continue;
        juce::ValueTree u ("U");
        u.setProperty ("slot", i, nullptr);
        u.setProperty ("name", juce::String::fromUTF8 (d.name), nullptr);
        u.setProperty ("base", d.base, nullptr);
        for (int f = 0; f < chd::kNumFx; ++f) u.setProperty ("fx" + juce::String (f), d.fx[f], nullptr);
        u.setProperty ("fxMain", d.fxMain, nullptr);
        u.setProperty ("filter", d.filter, nullptr);
        u.setProperty ("perfMode", d.perfMode, nullptr);
        u.setProperty ("perfStrum", d.perfStrum, nullptr);
        u.setProperty ("perfSlop", d.perfSlop, nullptr);
        u.setProperty ("perfHarp", d.perfHarp, nullptr);
        u.setProperty ("perfArp", d.perfArp, nullptr);
        u.setProperty ("perfPattern", d.perfPattern, nullptr);
        u.setProperty ("arpRate", d.arpRate, nullptr);
        us.addChild (u, -1, nullptr);
    }
    root.addChild (us, -1, nullptr);

    juce::ValueTree ls ("Loops");
    for (int i = 0; i < chd::kNumLoopSlots; ++i)
    {
        const auto& d = engine.loopSlot (i);
        if (! d.used || d.count <= 0) continue;
        juce::ValueTree l ("L");
        l.setProperty ("slot", i, nullptr);
        l.setProperty ("layers", d.layers, nullptr);
        l.setProperty ("beats", d.lengthBeats, nullptr);
        l.setProperty ("bpm", d.bpm, nullptr);
        juce::MemoryBlock mb (d.ev, (size_t) d.count * sizeof (chd::LoopEvent));
        l.setProperty ("events", mb.toBase64Encoding(), nullptr);
        ls.addChild (l, -1, nullptr);
    }
    root.addChild (ls, -1, nullptr);

    const auto file = globalFile();
    file.getParentDirectory().createDirectory();
    if (auto xml = root.createXml())
        xml->writeTo (file);
}

//==============================================================================
void ChordiliusProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("ChordiliusState");
    xml.setAttribute ("version", 1);
    auto* p = xml.createNewChildElement ("Params");
    for (int i = 0; i < chd::kNumParams; ++i)
        p->setAttribute (chd::paramInfo (i).id, (double) engine.getParam (i));
    copyXmlToBinary (xml, destData);
}

void ChordiliusProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName ("ChordiliusState")) return;
    if (auto* p = xml->getChildByName ("Params"))
    {
        for (int i = 0; i < chd::kNumParams; ++i)
        {
            const auto& pi = chd::paramInfo (i);
            if (! p->hasAttribute (pi.id)) continue;
            post (Command::Restore, i, 0, (float) p->getDoubleAttribute (pi.id, pi.def));   // restoring never starts the transport
        }
        post (Command::RestoreDone);
    }
}

juce::AudioProcessorEditor* ChordiliusProcessor::createEditor() { return new ChordiliusEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordiliusProcessor(); }
