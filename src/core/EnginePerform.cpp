// Engine part 2: keys, pads, chords, performance modes, transport, beats and the looper.
#include "Engine.h"

namespace chd
{
// 16 steps per bar. X = whole chord, L = lowest note, U = upper notes, T = top note, - = hold, . = rest
static const char* const kPatterns[kNumPatterns] =
{
    "X--.X--.X--.X--.",   // Quarters
    "X.X.X.X.X.X.X.X.",   // Eighths
    "..X...X...X...X.",   // Offbeat
    "L.U.L.U.L.U.L.U.",   // Pop Piano
    "X--X--X.X--X--X.",   // Tresillo
    "X.X..X.X.X..X.X.",   // Bounce
    "X--X--X---X-X---",   // Clave
    "L-U-T-U-L-U-T-U-",   // Broken
    "X-XXX-XXX-XXX-XX",   // Gallop
    "X.....X..X....X.",   // Stabs
    "L---U---L-U-U---",   // Ballad
};

//------------------------------------------------------------------------------
bool Engine::inChordZone (int note) const
{
    if (ip (P_ZONE_MODE) != 0) return true;
    const int low = ip (P_ZONE_LOW);
    return note >= low && note < low + 12;
}

int Engine::singlePitch (int key) const
{
    const int t = ip (P_TRANSPOSE);
    if (ip (P_ZONE_MODE) != 0) return clampv (key + t, 0, 127);
    const int w = ip (P_VOICING);
    const int pc = mod12 (key + t);
    if (ip (P_SINGLE_NOTES) != 0) return placeInWindow (pc, w);
    return clampv ((w / 12) * 12 + pc, 0, 127);
}

ChordSpec Engine::chordFor (int rootPc, uint8_t mask) const
{
    ChordSpec c;
    const uint8_t types = (uint8_t) (mask & kTypeBits);
    const uint8_t ext = (uint8_t) ((mask >> 4) & 0x0F);
    const int secret = ip (P_SECRET);
    const bool combos = secret == 2 || (secret == 1 && ip (P_PLAY_STYLE) == kStyleSimple);
    int root = mod12 (rootPc);

    if (types != 0)
    {
        c.quality = qualityFromPads (types, lastType, combos);
    }
    else
    {
        const KeySig key = currentKey();
        if (! key.on) return c;
        c.quality = diatonicQuality (key, root, ip (P_OUT_OF_KEY) != 0);
    }
    c.root = mod12 (root + ip (P_TRANSPOSE));
    c.ext = ext;
    return c;
}

//------------------------------------------------------------------------------
void Engine::trebleOn (int note, float vel)
{
    note = clampv (note, 0, 127);
    treble.noteOn (note, vel, 0);
    liveOn[note] = true;
    midi (P_CH_PERF, 0x90, note, (int) (vel * 127.0f));
    loopRecord (0, note, vel);
}

void Engine::trebleOff (int note)
{
    if (note < 0 || note > 127 || ! liveOn[note]) return;
    treble.noteOff (note, 0);
    liveOn[note] = false;
    midi (P_CH_PERF, 0x80, note, 0);
    loopRecord (1, note, 0.0f);
}

void Engine::singleOn (int note, float vel)
{
    note = clampv (note, 0, 127);
    treble.noteOn (note, vel, 2);
    midi (P_CH_PERF, 0x90, note, (int) (vel * 127.0f));
    loopRecord (0, note, vel);
}

void Engine::singleOff (int note)
{
    if (note < 0 || note > 127) return;
    treble.noteOff (note, 2);
    midi (P_CH_PERF, 0x80, note, 0);
    loopRecord (1, note, 0.0f);
}

void Engine::bassOn (int note, float vel)
{
    note = clampv (note, 0, 127);
    if (liveBass >= 0 && liveBass != note)
    {
        midi (P_CH_BASS, 0x80, liveBass, 0);
        loopRecord (3, liveBass, 0.0f);
    }
    bass.noteOn (note, vel, 0);
    liveBass = note;
    midi (P_CH_BASS, 0x90, note, (int) (vel * 127.0f));
    loopRecord (2, note, vel);
}

void Engine::bassOff (int note)
{
    if (note < 0 || liveBass != note) return;
    bass.noteOff (note, 0);
    liveBass = -1;
    midi (P_CH_BASS, 0x80, note, 0);
    loopRecord (3, note, 0.0f);
}

void Engine::drum (int voice, float vel, bool live)
{
    if (voice < 0 || voice >= kNumDrums) return;
    vel = clampv (vel, 0.05f, 1.0f);
    drums.trigger (voice, vel);
    status.drumFlash[voice].fetch_add (1, std::memory_order_relaxed);
    midi (P_CH_DRUMS, 0x90, drumMidiNote (voice), (int) (vel * 127.0f));
    drumOffPending[voice] = true;
    if (live) loopRecord (4, voice, vel);
}

void Engine::allLiveOff()
{
    stopChord (false);
    for (auto& s : singles)
    {
        if (! s.on) continue;
        if (s.treble >= 0) singleOff (s.treble);
        if (s.bassN >= 0) bassOff (s.bassN);
        s.on = false;
    }
    for (auto& d : directBass) d = -1;
    if (liveBass >= 0) bassOff (liveBass);
    treble.allNotesOff (0, false);
    treble.allNotesOff (2, false);
}

//------------------------------------------------------------------------------
void Engine::keyDown (int note, float velIn)
{
    note = clampv (note, 0, 127);
    status.lastKey.store (note, std::memory_order_relaxed);
    const float vel = velocityOf (velIn);
    const bool zone = inChordZone (note);
    const int bassMode = ip (P_BASS_MODE);
    const bool bassEnabled = ip (P_BASS_ON) != 0;

    if (zone)
    {
        const ChordSpec spec = chordFor (mod12 (note), padMask());
        if (spec.valid()) { startChord (note, spec, vel); return; }
    }

    Single* s = nullptr;
    for (auto& x : singles)
        if (x.on && x.key == note) { s = &x; break; }
    if (s == nullptr)
        for (auto& x : singles)
            if (! x.on) { s = &x; break; }
    if (s == nullptr) s = &singles[0];
    if (s->on)
    {
        if (s->treble >= 0) singleOff (s->treble);
        if (s->bassN >= 0) bassOff (s->bassN);
    }

    s->on = true; s->key = note; s->zone = zone; s->vel = vel; s->treble = -1; s->bassN = -1;
    s->stamp = ++singleStamp;

    const int pitch = zone ? singlePitch (note) : clampv (note + ip (P_TRANSPOSE), 0, 127);
    bool toTreble, toBass;
    if (zone)
    {
        toTreble = ! (bassEnabled && (bassMode == kBassSingle || bassMode == kBassSolo));
        toBass = bassEnabled && bassMode != kBassChords;
    }
    else
    {
        toTreble = ! (bassEnabled && bassMode == kBassSolo);
        toBass = bassEnabled && bassMode == kBassSolo;
    }

    if (toTreble) { singleOn (pitch, vel); s->treble = pitch; }
    if (toBass)
    {
        const int bn = zone ? placeInWindow (pitch, ip (P_BASS_VOICING)) : clampv (pitch - 24, 12, 96);
        bassOn (bn, vel);
        s->bassN = bn;
    }
}

void Engine::keyUp (int note)
{
    if (chord.active && chord.key == note) stopChord (true);

    for (auto& s : singles)
    {
        if (! s.on || s.key != note) continue;
        if (s.treble >= 0) singleOff (s.treble);
        if (s.bassN >= 0) bassOff (s.bassN);
        s.on = false;
    }
}

void Engine::padDown (int pad, float vel)
{
    if (pad < 0 || pad >= kNumPads) return;
    if (ip (P_DRUM_MODE) != 0) { drum (drumForPad (pad), velocityOf (vel), true); return; }

    const uint8_t bit = (uint8_t) (1 << pad);
    const uint8_t before = padMask();

    if (ip (P_LATCH) != 0)
    {
        if (pad < 4)
        {
            if (padsLatched & bit) padsLatched = (uint8_t) (padsLatched & ~bit);
            else { padsLatched = (uint8_t) ((padsLatched & kExtBits) | bit); lastType = pad; }
        }
        else padsLatched ^= bit;
    }
    else
    {
        padsHeld |= bit;
        if (pad < 4) lastType = pad;
    }

    const uint8_t after = padMask();
    status.pads.store (after, std::memory_order_relaxed);
    const uint8_t added = (uint8_t) (after & ~before), removed = (uint8_t) (before & ~after);
    updateChordFromPads (pad < 4 && (added & kTypeBits) != 0, (uint8_t) (added & kExtBits), (uint8_t) (removed & kExtBits));
}

void Engine::padUp (int pad)
{
    if (pad < 0 || pad >= kNumPads) return;
    if (ip (P_DRUM_MODE) != 0 || ip (P_LATCH) != 0) return;
    const uint8_t bit = (uint8_t) (1 << pad);
    const uint8_t before = padMask();
    padsHeld = (uint8_t) (padsHeld & ~bit);
    const uint8_t after = padMask();
    status.pads.store (after, std::memory_order_relaxed);
    const uint8_t removed = (uint8_t) (before & ~after);
    if ((removed & kExtBits) != 0) updateChordFromPads (false, 0, (uint8_t) (removed & kExtBits));
}

void Engine::updateChordFromPads (bool typeChanged, uint8_t addedExt, uint8_t removedExt)
{
    const int style = ip (P_PLAY_STYLE);
    if (style == kStyleSimple) return;

    if (typeChanged)
    {
        if (chord.active && chord.key >= 0)
        {
            if (style == kStyleFree)
            {
                const ChordSpec spec = chordFor (mod12 (chord.key), padMask());
                if (spec.valid()) startChord (chord.key, spec, chord.vel);
            }
        }
        else
        {
            Single* s = nullptr;
            for (auto& x : singles)
                if (x.on && x.zone && (s == nullptr || x.stamp > s->stamp)) s = &x;
            if (s != nullptr)
            {
                const int key = s->key;
                const float vel = s->vel;
                const ChordSpec spec = chordFor (mod12 (key), padMask());
                if (spec.valid())
                {
                    if (s->treble >= 0) singleOff (s->treble);
                    if (s->bassN >= 0) bassOff (s->bassN);
                    s->on = false;
                    startChord (key, spec, vel);
                    chord.converted = true;
                }
            }
        }
        return;
    }

    if ((addedExt != 0 || removedExt != 0) && chord.active && chord.key >= 0)
    {
        ChordSpec ns = chord.spec;
        ns.ext = (uint8_t) ((padMask() >> 4) & 0x0F);
        if (ns == chord.spec) return;
        if (ip (P_EXT_ADD) == 0)
        {
            chord.spec = ns;
            publishChord();
            revoiceChord();
        }
        else if (addedExt != 0)
        {
            startChord (chord.key, ns, chord.vel);
        }
    }
}

//------------------------------------------------------------------------------
void Engine::publishChord()
{
    status.chordRoot.store (chord.spec.root, std::memory_order_relaxed);
    status.chordQuality.store ((int) chord.spec.quality, std::memory_order_relaxed);
    status.chordExt.store (chord.spec.ext, std::memory_order_relaxed);
    status.chordActive.store (chord.active, std::memory_order_relaxed);
    status.chordSerial.fetch_add (1, std::memory_order_relaxed);
}

void Engine::startChord (int key, const ChordSpec& spec, float vel)
{
    stopChord (false);

    chord.active = true; chord.pedalHeld = false; chord.converted = false;
    chord.key = key; chord.spec = spec; chord.vel = vel;
    ++chord.serial;
    chord.n = voiceChord (spec, ip (P_VOICING), ip (P_VOICING_STYLE), chord.notes);
    chord.bassNote = -1;

    const bool bassEnabled = ip (P_BASS_ON) != 0;
    if (bassEnabled)
    {
        const int bn = placeInWindow (spec.root, ip (P_BASS_VOICING));
        bassOn (bn, vel);
        chord.bassNote = bn;
    }

    for (int i = 0; i < chord.n; ++i) midi (P_CH_CHORD, 0x90, chord.notes[i], (int) (vel * 127.0f));

    if (! (bassEnabled && ip (P_BASS_MODE) == kBassSolo))
        startPerformance (vel);

    publishChord();
}

void Engine::stopChord (bool keepForSustain)
{
    if (! chord.active) return;
    if (keepForSustain && sustainDown) { chord.pedalHeld = true; chord.key = -1; return; }

    stopPerformance();
    for (int i = 0; i < 128; ++i)
        if (liveOn[i]) trebleOff (i);
    for (int i = 0; i < chord.n; ++i) midi (P_CH_CHORD, 0x80, chord.notes[i], 0);
    if (chord.bassNote >= 0) bassOff (chord.bassNote);
    chord.bassNote = -1;
    chord.active = false; chord.pedalHeld = false; chord.key = -1;
    publishChord();
}

void Engine::restartPerformance()
{
    if (! chord.active) return;
    stopPerformance();
    for (int i = 0; i < 128; ++i)
        if (liveOn[i]) trebleOff (i);
    startPerformance (chord.vel);
}

void Engine::revoiceChord()
{
    if (! chord.active) return;

    if (chord.bassNote >= 0)
    {
        const int bn = placeInWindow (chord.spec.root, ip (P_BASS_VOICING));
        if (bn != chord.bassNote)
        {
            bassOff (chord.bassNote);
            bassOn (bn, chord.vel);
            chord.bassNote = bn;
        }
    }

    int nn[8];
    const int m = voiceChord (chord.spec, ip (P_VOICING), ip (P_VOICING_STYLE), nn);
    bool same = (m == chord.n);
    for (int i = 0; same && i < m; ++i) same = (nn[i] == chord.notes[i]);
    if (same) return;

    for (int i = 0; i < chord.n; ++i) midi (P_CH_CHORD, 0x80, chord.notes[i], 0);
    for (int i = 0; i < m; ++i) midi (P_CH_CHORD, 0x90, nn[i], (int) (chord.vel * 127.0f));

    const bool solo = ip (P_BASS_ON) != 0 && ip (P_BASS_MODE) == kBassSolo;
    const bool plain = ip (P_PERF_MODE) == kPerfOff;

    if (! solo && plain)
    {
        for (int i = 0; i < chord.n; ++i)
        {
            bool keep = false;
            for (int j = 0; j < m; ++j) if (nn[j] == chord.notes[i]) keep = true;
            if (! keep) trebleOff (chord.notes[i]);
        }
        for (int j = 0; j < m; ++j)
        {
            bool had = false;
            for (int i = 0; i < chord.n; ++i) if (nn[j] == chord.notes[i]) had = true;
            if (! had) trebleOn (nn[j], chord.vel);
        }
    }

    for (int i = 0; i < m; ++i) chord.notes[i] = nn[i];
    chord.n = m;

    if (! solo && ! plain) restartPerformance();
}

//------------------------------------------------------------------------------
void Engine::schedule (int samples, int note, float vel)
{
    if (samples <= 0) { trebleOn (note, vel); return; }
    for (auto& s : sched)
    {
        if (s.used) continue;
        s.used = true; s.samples = samples; s.note = (uint8_t) clampv (note, 0, 127); s.vel = vel; s.serial = chord.serial;
        return;
    }
    trebleOn (note, vel);
}

void Engine::runScheduler (int n)
{
    for (auto& s : sched)
    {
        if (! s.used) continue;
        s.samples -= n;
        if (s.samples <= 0)
        {
            s.used = false;
            if (chord.active && s.serial == chord.serial) trebleOn (s.note, s.vel);
        }
    }
}

void Engine::stopPerformance()
{
    for (auto& s : sched) s.used = false;
    arp.on = false; arp.last = -1;
    pat.on = false; pat.nSounding = 0;
}

void Engine::startPerformance (float vel)
{
    stopPerformance();
    const int mode = ip (P_PERF_MODE);
    const int n = chord.n;
    if (n <= 0) return;

    int wide[20]; int wn = 0;                       // chord plus the octave above
    for (int i = 0; i < n; ++i) wide[wn++] = chord.notes[i];
    for (int i = 0; i < n && wn < 20; ++i) if (chord.notes[i] + 12 <= 120) wide[wn++] = chord.notes[i] + 12;
    std::sort (wide, wide + wn);

    switch (mode)
    {
        case kPerfStrum: case kPerfStrum2:
        {
            const int* list = mode == kPerfStrum ? chord.notes : wide;
            const int count = mode == kPerfStrum ? n : wn;
            const int delay = (int) ((0.090f - 0.082f * getParam (P_PERF_STRUM)) * (float) sr);
            for (int i = 0; i < count; ++i)
                schedule (i * delay, list[i], vel * (0.86f + 0.14f * (float) i / (float) std::max (1, count - 1)));
            break;
        }
        case kPerfSlop:
        {
            const float amount = getParam (P_PERF_SLOP);
            const float maxDelay = (0.004f + 0.075f * amount) * (float) sr;
            for (int i = 0; i < n; ++i)
                schedule ((int) (rng.uni() * maxDelay), chord.notes[i], clampv (vel * (1.0f + rng.bip() * 0.35f * amount), 0.05f, 1.0f));
            break;
        }
        case kPerfArp: case kPerfArp2:
        {
            const int* list = mode == kPerfArp ? chord.notes : wide;
            arp.n = mode == kPerfArp ? n : wn;
            for (int i = 0; i < arp.n; ++i) arp.notes[i] = list[i];
            arp.step = 0; arp.last = -1; arp.lastRand = -1; arp.vel = vel; arp.on = true;
            const double stepLen = rateBeats (ip (P_ARP_RATE));
            arp.next = clock;
            if (running)
            {
                const double pos = clock - transportStart;
                const double ph = pos - std::floor (pos / stepLen) * stepLen;
                if (ph >= stepLen * 0.25) arp.next = clock + (stepLen - ph);
            }
            break;
        }
        case kPerfPattern:
        {
            pat.on = true; pat.vel = vel; pat.nSounding = 0; pat.step = 0; pat.next = clock;
            if (running)
            {
                const double pos = clock - transportStart;
                const double idx = std::floor (pos / 0.25);
                const double ph = pos - idx * 0.25;
                int step = (int) std::fmod (idx, 16.0);
                if (step < 0) step += 16;
                if (ph < 0.0625) pat.step = step;
                else { pat.step = (step + 1) % 16; pat.next = clock + (0.25 - ph); }
            }
            break;
        }
        case kPerfHarp:
        {
            int list[40]; int m = 0;
            for (int oct = -1; oct <= 2; ++oct)
                for (int i = 0; i < n && m < 40; ++i)
                {
                    const int v = chord.notes[i] + 12 * oct;
                    if (v >= 24 && v <= 108) list[m++] = v;
                }
            std::sort (list, list + m);
            const int delay = (int) ((0.070f - 0.052f * getParam (P_PERF_HARP)) * (float) sr);
            for (int i = 0; i < m; ++i)
                schedule (i * delay, list[i], vel * (0.72f + 0.28f * (float) i / (float) std::max (1, m - 1)));
            break;
        }
        default:
            for (int i = 0; i < n; ++i) trebleOn (chord.notes[i], vel);
            break;
    }
}

void Engine::arpStep()
{
    const int n = arp.n;
    if (n <= 0) return;
    if (arp.last >= 0) { trebleOff (arp.last); arp.last = -1; }

    int idx = 0;
    const int s = arp.step;
    switch (ip (P_PERF_ARP))
    {
        case 0: idx = s % n; break;
        case 1: idx = n - 1 - (s % n); break;
        case 2: case 3:
        {
            const int period = std::max (1, 2 * n - 2);
            int k = s % period;
            if (k >= n) k = period - k;
            idx = ip (P_PERF_ARP) == 2 ? k : n - 1 - k;
            break;
        }
        case 4:
            idx = (int) (rng.next() % (uint32_t) n);
            if (n > 1 && idx == arp.lastRand) idx = (idx + 1) % n;
            arp.lastRand = idx;
            break;
        case 5: case 6:
        {
            const int k = s % n;
            int pos = (k & 1) ? n - 1 - k / 2 : k / 2;       // 0, n-1, 1, n-2 ...
            if (ip (P_PERF_ARP) == 6) { const int r = n - 1 - k; pos = (r & 1) ? n - 1 - r / 2 : r / 2; }
            idx = pos;
            break;
        }
        default:
            idx = (n == 1 || (s & 1) == 0) ? 0 : 1 + ((s / 2) % (n - 1));
            break;
    }
    idx = clampv (idx, 0, n - 1);

    const int note = arp.notes[idx];
    const float accent = (s % 4 == 0) ? 1.0f : 0.86f;
    trebleOn (note, clampv (arp.vel * accent, 0.05f, 1.0f));
    arp.last = note;
    const double stepLen = rateBeats (ip (P_ARP_RATE));
    arp.off = arp.next + stepLen * 0.82;
    arp.next += stepLen;
    ++arp.step;
}

void Engine::patternStep()
{
    const char c = kPatterns[clampv (ip (P_PERF_PATTERN), 0, kNumPatterns - 1)][pat.step & 15];
    if (c != '-')
    {
        for (int i = 0; i < pat.nSounding; ++i) trebleOff (pat.sounding[i]);
        pat.nSounding = 0;
    }
    const int n = chord.n;
    if (n > 0 && (c == 'X' || c == 'L' || c == 'U' || c == 'T'))
    {
        int from = 0, to = n;
        if (c == 'L') to = 1;
        else if (c == 'U') from = n > 1 ? 1 : 0;
        else if (c == 'T') from = n - 1;
        const float accent = (pat.step % 4 == 0) ? 1.0f : 0.84f;
        for (int i = from; i < to; ++i)
        {
            trebleOn (chord.notes[i], clampv (pat.vel * accent, 0.05f, 1.0f));
            pat.sounding[pat.nSounding++] = chord.notes[i];
        }
    }
    pat.step = (pat.step + 1) & 15;
    pat.next += 0.25;
}

//------------------------------------------------------------------------------
void Engine::startTransport (double atBeat)
{
    transportStart = clock - atBeat;
    running = true;
    beatStep = -1;
}

void Engine::stopTransport()
{
    running = false;
    loopAllNotesOff();
    switch (loopState)
    {
        case kLoopCountIn: case kLoopArmed:
            loopState = kLoopEmpty; loop.count = 0; loop.layers = 0; loop.lengthBeats = 0.0f;
            break;
        case kLoopRecording:
            if (loop.layers == 0) { loopState = kLoopEmpty; loop.count = 0; loop.lengthBeats = 0.0f; }
            else loopState = kLoopStopped;
            break;
        case kLoopOverdub:
            loopCloseHeld (loopPosition());
            loopState = kLoopStopped;
            break;
        case kLoopPlaying:
            loopState = kLoopStopped;
            break;
        default: break;
    }
}

void Engine::advance (int n)
{
    for (int d = 0; d < kNumDrums; ++d)
        if (drumOffPending[d]) { drumOffPending[d] = false; midi (P_CH_DRUMS, 0x80, drumMidiNote (d), 0); }

    runScheduler (n);

    const double dBeats = (double) n * (double) bpm / (60.0 * sr);
    const double from = clock, to = clock + dBeats;

    if (arp.on)
    {
        if (arp.last >= 0 && to >= arp.off) { trebleOff (arp.last); arp.last = -1; }
        int guard = 0;
        while (arp.on && arp.next <= to && guard++ < 8) arpStep();
    }
    if (pat.on)
    {
        int guard = 0;
        while (pat.on && pat.next <= to && guard++ < 8) patternStep();
    }

    if (running)
    {
        const double tf = from - transportStart, tt = to - transportStart;

        if (loopState == kLoopCountIn && tt >= loopStart)
            loopState = kLoopRecording;

        runBeat (tf, tt);

        if (loopState == kLoopRecording && loop.lengthBeats > 0.0f && loop.layers == 0
            && tt >= loopStart + (double) loop.lengthBeats)
        {
            clock = to;
            loopCloseHeld ((double) loop.lengthBeats - 0.01);
            loop.layers = 1;
            for (int i = 0; i < loop.count; ++i) loop.ev[i].fresh = 0;
            loopState = kLoopPlaying;
        }
        else if (loopState == kLoopPlaying || loopState == kLoopOverdub)
        {
            runLoop (tf, tt);
        }
    }
    clock = to;
}

void Engine::runBeat (double tf, double tt)
{
    const float bpb = beatsPerBar;
    const bool firstPass = loopState == kLoopRecording && loop.layers == 0 && loop.lengthBeats > 0.0f && ip (P_BEAT) == 0;
    const bool clicks = ip (P_METRO) != 0 || loopState == kLoopCountIn || firstPass;

    for (double k = std::ceil (tf - 1.0e-9); k < tt; k += 1.0)
    {
        if (! clicks) break;
        double m = std::fmod (k, (double) bpb);
        if (m < 0.0) m += bpb;
        drums.click (m < 0.001 || m > bpb - 0.001, ip (P_METRO_CLICK) != 0);
    }

    const int b = ip (P_BEAT);
    if (b <= 0 || tt <= 0.0) return;
    const Beat& bt = beat (b - 1);
    const double stepLen = (double) bt.beatsPerBar / (double) bt.stepsPerBar;
    const int total = bt.stepsPerBar * bt.bars;
    const long first = std::max (0L, (long) std::floor (tf / stepLen) - 1);
    const long last = (long) std::floor (tt / stepLen) + 1;
    for (long s = first; s <= last; ++s)
    {
        const double ts = (double) s * stepLen + ((s & 1) ? (double) bt.swing * stepLen : 0.0);
        if (ts < tf || ts >= tt) continue;
        const int idx = (int) (s % total);
        for (int d = 0; d < kNumDrums; ++d)
        {
            const float v = beatStepVelocity (bt.rows[d][idx]);
            if (v > 0.0f) drum (d, v, false);
        }
    }
}

//------------------------------------------------------------------------------
bool Engine::tempoReference() const
{
    return ip (P_BEAT) != 0 || ip (P_METRO) != 0 || status.externalClock.load (std::memory_order_relaxed);
}

double Engine::loopPosition() const
{
    const double p = (clock - transportStart) - loopStart;
    const double len = (double) loop.lengthBeats;
    if (len <= 0.0) return std::max (0.0, p);
    double m = std::fmod (p, len);
    if (m < 0.0) m += len;
    return m;
}

void Engine::loopInsert (const LoopEvent& e)
{
    if (loop.count >= LoopData::kMaxEvents) return;
    int lo = 0, hi = loop.count;
    while (lo < hi)
    {
        const int mid = (lo + hi) / 2;
        if (loop.ev[mid].ppq <= e.ppq) lo = mid + 1; else hi = mid;
    }
    if (lo < loop.count)
        std::memmove (&loop.ev[lo + 1], &loop.ev[lo], (size_t) (loop.count - lo) * sizeof (LoopEvent));
    loop.ev[lo] = e;
    ++loop.count;
}

void Engine::loopCloseHeld (double pos)
{
    const float p = (float) std::max (0.0, pos);
    for (int i = 0; i < 128; ++i)
    {
        if (! recHeld[i]) continue;
        recHeld[i] = false;
        LoopEvent e {};
        e.ppq = p; e.kind = 1; e.note = (uint8_t) i; e.layer = (uint8_t) recLayer; e.fresh = 1;
        loopInsert (e);
    }
    if (recBassHeld >= 0)
    {
        LoopEvent e {};
        e.ppq = p; e.kind = 3; e.note = (uint8_t) recBassHeld; e.layer = (uint8_t) recLayer; e.fresh = 1;
        loopInsert (e);
        recBassHeld = -1;
    }
}

void Engine::loopBeginRecording()
{
    if (! running || ! tempoReference()) startTransport (0.0);
    loopStart = clock - transportStart;
    loop.count = 0; loop.layers = 0; loop.lengthBeats = 0.0f;
    recLayer = 0;
    loopState = kLoopRecording;
}

void Engine::loopRecord (uint8_t kind, int note, float vel)
{
    const bool isOn = (kind == 0 || kind == 2 || kind == 4);
    if (loopState == kLoopArmed && isOn) loopBeginRecording();

    double pos = 0.0;
    if (loopState == kLoopCountIn)
    {
        const double tpos = clock - transportStart;
        if (! isOn || loopStart - tpos > 0.2) return;        // only notes played just ahead of the downbeat
    }
    else if (loopState == kLoopRecording || loopState == kLoopOverdub)
    {
        pos = (clock - transportStart) - loopStart;
    }
    else return;

    const double len = (double) loop.lengthBeats;
    if (len > 0.0)
    {
        pos = std::fmod (pos, len);
        if (pos < 0.0) pos += len;
    }
    if (pos < 0.0) pos = 0.0;

    const int q = ip (P_QUANT);
    const double grid = q > 0 ? (double) rateBeats (q - 1) : 0.0;
    if (grid > 0.0 && isOn)
    {
        pos = std::round (pos / grid) * grid;
        if (len > 0.0 && pos >= len) pos -= len;
    }

    if (kind == 0) { recHeld[note & 127] = true; recOnPos[note & 127] = (float) pos; }
    else if (kind == 1)
    {
        if (! recHeld[note & 127]) return;
        recHeld[note & 127] = false;
        if (grid > 0.0)
        {
            double dur = pos - (double) recOnPos[note & 127];
            if (len > 0.0 && dur < 0.0) dur += len;
            if (dur < grid * 0.5) { pos = (double) recOnPos[note & 127] + grid * 0.5; if (len > 0.0 && pos >= len) pos -= len; }
        }
    }
    else if (kind == 2) { recBassHeld = note; recBassOnPos = (float) pos; }
    else if (kind == 3)
    {
        if (recBassHeld != note) return;
        recBassHeld = -1;
        if (grid > 0.0)
        {
            double dur = pos - (double) recBassOnPos;
            if (len > 0.0 && dur < 0.0) dur += len;
            if (dur < grid * 0.5) { pos = (double) recBassOnPos + grid * 0.5; if (len > 0.0 && pos >= len) pos -= len; }
        }
    }

    LoopEvent e {};
    e.ppq = (float) pos;
    e.kind = kind;
    e.note = (uint8_t) clampv (note, 0, 127);
    e.vel = (uint8_t) clampv ((int) (vel * 127.0f), 0, 127);
    e.layer = (uint8_t) clampv (recLayer, 0, 255);
    e.fresh = 1;
    loopInsert (e);
}

void Engine::loopFire (const LoopEvent& e)
{
    const float v = (float) e.vel / 127.0f;
    switch (e.kind)
    {
        case 0:
            treble.noteOn (e.note, v, 1);
            loopNotes[e.note & 127] = true;
            midi (P_CH_PERF, 0x90, e.note, e.vel);
            break;
        case 1:
            treble.noteOff (e.note, 1);
            loopNotes[e.note & 127] = false;
            midi (P_CH_PERF, 0x80, e.note, 0);
            break;
        case 2:
            if (liveBass < 0) bass.noteOn (e.note, v, 1);
            loopBassNote = e.note;
            midi (P_CH_BASS, 0x90, e.note, e.vel);
            break;
        case 3:
            bass.noteOff (e.note, 1);
            if (loopBassNote == e.note) loopBassNote = -1;
            midi (P_CH_BASS, 0x80, e.note, 0);
            break;
        default:
            drums.trigger (e.note, v);
            status.drumFlash[e.note & 7].fetch_add (1, std::memory_order_relaxed);
            midi (P_CH_DRUMS, 0x90, drumMidiNote (e.note), e.vel);
            drumOffPending[e.note & 7] = true;
            break;
    }
}

void Engine::loopPlayRange (double a, double b)
{
    int lo = 0, hi = loop.count;
    const float fa = (float) a, fb = (float) b;
    while (lo < hi)
    {
        const int mid = (lo + hi) / 2;
        if (loop.ev[mid].ppq < fa) lo = mid + 1; else hi = mid;
    }
    for (int i = lo; i < loop.count && loop.ev[i].ppq < fb; ++i)
        if (! loop.ev[i].fresh) loopFire (loop.ev[i]);
}

void Engine::runLoop (double tf, double tt)
{
    const double len = (double) loop.lengthBeats;
    if (len <= 0.0 || tt <= loopStart) return;

    double p0 = std::fmod (std::max (tf, loopStart) - loopStart, len);
    if (p0 < 0.0) p0 += len;
    const double p1 = p0 + (tt - std::max (tf, loopStart));

    if (p1 < len) { loopPlayRange (p0, p1); return; }

    loopPlayRange (p0, len);
    for (int i = 0; i < loop.count; ++i) loop.ev[i].fresh = 0;       // loop wrapped
    loopPlayRange (0.0, p1 - len);
}

void Engine::loopAllNotesOff()
{
    for (int i = 0; i < 128; ++i)
        if (loopNotes[i]) { loopNotes[i] = false; midi (P_CH_PERF, 0x80, i, 0); }
    treble.allNotesOff (1, false);
    if (loopBassNote >= 0) { midi (P_CH_BASS, 0x80, loopBassNote, 0); loopBassNote = -1; }
    bass.allNotesOff (1, false);
}

void Engine::loopFinishFree()
{
    const double raw = (clock - transportStart) - loopStart;
    if (raw < 0.5 || loop.count == 0) { loopClear(); return; }
    loopCloseHeld (raw - 0.01);

    if (! tempoReference())
    {
        // Work out a tempo: the recording becomes 1, 2, 4, 8 or 16 bars.
        static const int options[] = { 1, 2, 4, 8, 16 };
        int bestBars = 1; double bestScore = 1.0e9, bestBpm = bpm;
        for (int bars : options)
        {
            const double cand = (double) bpm * (double) (bars * 4) / raw;
            const double score = (cand >= 80.0 && cand < 160.0) ? std::fabs (std::log2 (cand / 112.0)) * 0.1
                                                                : std::fabs (std::log2 (cand / 112.0)) + 1.0;
            if (score < bestScore) { bestScore = score; bestBars = bars; bestBpm = cand; }
        }
        const double newLen = (double) (bestBars * 4);
        const float factor = (float) (newLen / raw);
        for (int i = 0; i < loop.count; ++i) loop.ev[i].ppq = std::min ((float) newLen - 0.005f, loop.ev[i].ppq * factor);
        loop.lengthBeats = (float) newLen;
        applyParam (P_BPM, (float) clampv (bestBpm, 40.0, 240.0));
        bpm = getParam (P_BPM);
        transportStart = clock;
        loopStart = 0.0;
    }
    else
    {
        const double bpb = (double) beatsPerBar;
        const double len = std::max (bpb, std::round (raw / bpb) * bpb);
        if (len < raw)
        {
            int w = 0;
            for (int i = 0; i < loop.count; ++i)
                if (loop.ev[i].ppq < (float) len) loop.ev[w++] = loop.ev[i];
            loop.count = w;
        }
        loop.lengthBeats = (float) len;
    }

    loop.layers = 1;
    for (int i = 0; i < loop.count; ++i) loop.ev[i].fresh = 0;
    loopState = kLoopPlaying;
}

void Engine::loopRecPressed()
{
    switch (loopState)
    {
        case kLoopEmpty:
        {
            const int bars = loopLenBars (ip (P_LOOP_LEN));
            loop.count = 0; loop.layers = 0; recLayer = 0;
            for (auto& h : recHeld) h = false;
            recBassHeld = -1;
            if (bars == 0)
            {
                loop.lengthBeats = 0.0f;
                loopState = kLoopArmed;
            }
            else
            {
                loop.lengthBeats = (float) bars * beatsPerBar;
                if (! running || ! tempoReference())
                {
                    startTransport (-(double) beatsPerBar);
                    loopStart = 0.0;
                }
                else
                {
                    const double pos = clock - transportStart;
                    loopStart = std::ceil (pos / (double) beatsPerBar - 1.0e-9) * (double) beatsPerBar;
                }
                loopState = kLoopCountIn;
            }
            break;
        }
        case kLoopArmed:
            loopState = kLoopEmpty;
            break;
        case kLoopCountIn:
            loopState = kLoopEmpty;
            loop.lengthBeats = 0.0f;
            if (! tempoReference()) running = false;
            break;
        case kLoopRecording:
            if (loop.layers == 0 && loopLenBars (ip (P_LOOP_LEN)) == 0) loopFinishFree();
            else if (loop.layers == 0 && loop.lengthBeats <= 0.0f) loopFinishFree();
            break;
        case kLoopPlaying:
            recLayer = loop.layers;
            ++loop.layers;
            for (auto& h : recHeld) h = false;
            recBassHeld = -1;
            loopState = kLoopOverdub;
            break;
        case kLoopOverdub:
        {
            loopCloseHeld (loopPosition());
            bool any = false;
            for (int i = 0; i < loop.count; ++i) if (loop.ev[i].layer == recLayer) { any = true; break; }
            if (! any && loop.layers > 1) --loop.layers;
            loopState = kLoopPlaying;
            break;
        }
        case kLoopStopped:
            startTransport (0.0);
            loopStart = 0.0;
            recLayer = loop.layers;
            ++loop.layers;
            for (auto& h : recHeld) h = false;
            recBassHeld = -1;
            loopState = kLoopOverdub;
            break;
        default: break;
    }
}

void Engine::loopUndo()
{
    if (loopState == kLoopEmpty || loopState == kLoopArmed || loopState == kLoopCountIn) return;
    if (loop.layers <= 1) { loopClear(); return; }
    loopAllNotesOff();
    const int top = loop.layers - 1;
    int w = 0;
    for (int i = 0; i < loop.count; ++i)
        if (loop.ev[i].layer != top) loop.ev[w++] = loop.ev[i];
    loop.count = w;
    --loop.layers;
    for (auto& h : recHeld) h = false;
    recBassHeld = -1;
    if (loopState == kLoopOverdub) loopState = kLoopPlaying;
}

void Engine::loopClear()
{
    loopAllNotesOff();
    loop.count = 0; loop.layers = 0; loop.lengthBeats = 0.0f; loop.used = false;
    loopState = kLoopEmpty;
    for (auto& h : recHeld) h = false;
    recBassHeld = -1;
    if (running && ! tempoReference()) running = false;
}
} // namespace chd
