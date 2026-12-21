#include "PluginEditor.h"
#include "ui/Overlays.h"

using chd::Command;

namespace
{
const juce::Colour kPadInk { 0xff17302a };

juce::Colour padColour (int pad, bool drumMode)
{
    if (drumMode) return look::coral;
    return pad < 4 ? look::teal : look::amber;
}

bool isListTarget (int t)
{
    switch (t)
    {
        case chd::T_SOUND: case chd::T_PERFORM: case chd::T_FX_TYPE: case chd::T_KEY: case chd::T_BASS:
        case chd::T_LOOP: case chd::T_BEAT: case chd::T_PERF_PARAM: case chd::T_ARP_RATE:
            return true;
        default: return false;
    }
}
} // namespace

//==============================================================================
Knob::Knob (Ui& u, int s) : ui (u), slot (s), targetId (knobTargetForSlot (s))
{
    setRepaintsOnMouseActivity (true);
}

void Knob::refresh()
{
    const float n = ui.engine.getTargetNorm (targetId);
    const juce::String t (ui.engine.describeTarget (targetId));
    if (n != norm || t != valueText || ui.mapMode) { norm = n; valueText = t; repaint(); }
}

void Knob::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const juce::Point<float> c (b.getCentreX(), 50.0f);

    g.setColour (look::ivory.withAlpha (0.92f));
    g.setFont (look::label (14.5f, true));
    g.drawText (juce::String (chd::targetName (targetId)).toUpperCase(), b.withHeight (18.0f), juce::Justification::centred);

    look::drawKnob (g, c, 21.0f, juce::jmax (0.0f, norm), dragging || isMouseOver());

    g.setColour (look::muted);
    g.setFont (look::mono (10.5f));
    g.drawText ("K" + juce::String ((slot % 8) + 1), juce::Rectangle<float> (c.x - 62.0f, 40.0f, 26.0f, 14.0f), juce::Justification::centredRight);

    if (ui.mapMode)
    {
        const bool learning = ui.map.isLearning() && ui.map.learningDst() == cmap::Dst::Target && ui.map.learningIndex() == targetId;
        look::drawMapTag (g, juce::Rectangle<float> (b.getCentreX() - 56.0f, 74.0f, 112.0f, 18.0f),
                          ui.map.describeBindings (cmap::Dst::Target, targetId), learning, ui.pulse);
        return;
    }

    g.setColour (isListTarget (targetId) ? look::mint : look::ivoryDim);
    g.setFont (look::text (14.0f));
    g.drawFittedText (valueText, juce::Rectangle<int> (4, 75, getWidth() - 8, 18), juce::Justification::centred, 1, 0.75f);
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    moved = false;
    if (ui.mapMode)
    {
        if (e.mods.isPopupMenu()) ui.map.clearBinding (cmap::Dst::Target, targetId);
        else ui.map.beginLearn (cmap::Dst::Target, targetId);
        repaint();
        return;
    }
    if (e.mods.isPopupMenu() || (e.y > 72 && isListTarget (targetId)))
    {
        ui.editor.showTargetMenu (targetId, *this);
        return;
    }
    dragging = true;
    startNorm = ui.engine.getTargetNorm (targetId);
}

void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    if (std::abs (e.getDistanceFromDragStartY()) > 2) moved = true;
    const float range = e.mods.isShiftDown() ? 640.0f : 170.0f;
    ui.proc.setTarget (targetId, juce::jlimit (0.0f, 1.0f, startNorm - (float) e.getDistanceFromDragStartY() / range));
}

void Knob::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    repaint();
}

void Knob::mouseDoubleClick (const juce::MouseEvent&)
{
    if (ui.mapMode) return;
    switch (targetId)
    {
        case chd::T_VOICING:      ui.proc.setParam (chd::P_VOICING, chd::paramInfo (chd::P_VOICING).def); break;
        case chd::T_BASS_VOICING: ui.proc.setParam (chd::P_BASS_VOICING, chd::paramInfo (chd::P_BASS_VOICING).def); break;
        case chd::T_TRANSPOSE:    ui.proc.setParam (chd::P_TRANSPOSE, 0.0f); break;
        case chd::T_FILTER:       ui.proc.setParam (chd::P_FILTER, 1.0f); break;
        case chd::T_BPM:          ui.proc.setParam (chd::P_BPM, 110.0f); break;
        case chd::T_VOLUME:       ui.proc.setParam (chd::P_MASTER, 0.8f); break;
        case chd::T_BASS_VOLUME:  ui.proc.setParam (chd::P_BASS_VOL, 0.75f); break;
        default: break;
    }
}

void Knob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (ui.mapMode) return;
    wheelAcc += w.deltaY * (w.isReversed ? -1.0f : 1.0f) * 6.0f;
    const int steps = (int) wheelAcc;
    if (steps != 0)
    {
        wheelAcc -= (float) steps;
        ui.proc.nudge (targetId, steps);
    }
}

//==============================================================================
PadButton::PadButton (Ui& u, int p) : ui (u), pad (p) {}

void PadButton::refresh()
{
    const bool dm = ui.engine.getParam (chd::P_DRUM_MODE) > 0.5f;
    bool act = down;
    float target = 0.0f;
    if (dm)
    {
        const int f = ui.engine.status.drumFlash[chd::drumForPad (pad)].load (std::memory_order_relaxed);
        if (f != lastFlash) { lastFlash = f; glow = 1.0f; }
        target = down ? 1.0f : 0.0f;
    }
    else
    {
        act = act || ((ui.engine.status.pads.load (std::memory_order_relaxed) >> pad) & 1) != 0;
        target = act ? 1.0f : 0.0f;
    }
    const float g = target > glow ? target : juce::jmax (target, glow * 0.72f - 0.01f);
    if (g != glow || dm != drumMode || act != active || ui.mapMode)
    {
        glow = juce::jmax (0.0f, g); drumMode = dm; active = act;
        repaint();
    }
}

void PadButton::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced (6.0f);
    look::drawPad (g, area, padColour (pad, drumMode), glow, down);
    auto face = area.translated (0.0f, down ? 1.5f : 0.0f);

    const juce::String name = drumMode ? chd::drumName (chd::drumForPad (pad)) : chd::padName (pad);
    g.setColour (kPadInk.withAlpha (0.92f));
    g.setFont (look::text (drumMode ? 25.0f : 31.0f, true));
    g.drawText (name, face.withTrimmedBottom (8.0f), juce::Justification::centred);

    g.setFont (look::label (11.5f, true));
    g.setColour (kPadInk.withAlpha (0.55f));
    static const char* sub[8] = { "DIMINISHED", "MINOR", "MAJOR", "SUSPENDED", "SIXTH", "MINOR 7TH", "MAJOR 7TH", "NINTH" };
    static const char* drumSub[8] = { "HIGH TOM", "MID TOM", "LOW TOM", "OPEN HAT", "CLOSED HAT", "RIM SHOT", "SNARE", "KICK" };
    g.drawText (drumMode ? drumSub[pad] : sub[pad], face.removeFromBottom (26.0f), juce::Justification::centred);

    g.setFont (look::mono (10.0f));
    g.setColour (kPadInk.withAlpha (0.45f));
    g.drawText ("PAD " + juce::String (pad + 1), area.reduced (9.0f, 7.0f).translated (0.0f, down ? 1.5f : 0.0f), juce::Justification::topLeft);

    if (ui.mapMode)
    {
        const auto dst = drumMode ? cmap::Dst::Drum : cmap::Dst::Pad;
        const int idx = drumMode ? chd::drumForPad (pad) : pad;
        const bool learning = ui.map.isLearning() && ui.map.learningDst() == dst && ui.map.learningIndex() == idx;
        look::drawMapTag (g, juce::Rectangle<float> (area.getCentreX() - 50.0f, area.getY() + 22.0f, 100.0f, 18.0f),
                          ui.map.describeBindings (dst, idx), learning, ui.pulse);
    }
}

void PadButton::mouseDown (const juce::MouseEvent& e)
{
    if (ui.mapMode)
    {
        const bool dm = ui.engine.getParam (chd::P_DRUM_MODE) > 0.5f;
        const auto dst = dm ? cmap::Dst::Drum : cmap::Dst::Pad;
        const int idx = dm ? chd::drumForPad (pad) : pad;
        if (e.mods.isPopupMenu()) ui.map.clearBinding (dst, idx);
        else ui.map.beginLearn (dst, idx);
        repaint();
        return;
    }
    down = true;
    ui.proc.post (Command::PadDown, pad, 0, 0.9f);
    repaint();
}

void PadButton::mouseUp (const juce::MouseEvent&)
{
    if (! down) return;
    down = false;
    ui.proc.post (Command::PadUp, pad);
    repaint();
}

//==============================================================================
Pill::Pill (Ui& u, const juce::String& t, juce::Colour c, int mapAction, std::function<void()> onClick, std::function<bool()> isLit)
    : ui (u), text (t), colour (c), action (mapAction), click (std::move (onClick)), lit (std::move (isLit))
{
}

void Pill::refresh()
{
    const bool l = lit ? lit() : false;
    const bool bl = blink ? blink() : false;
    if (l != lastLit || bl != lastBlink || bl || (ui.mapMode && action >= 0)) { lastLit = l; lastBlink = bl; repaint(); }
}

void Pill::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat().reduced (1.5f, 3.0f);
    const bool on = lastLit || (lastBlink && ui.pulse > 0.5f);
    look::drawPill (g, area, on, colour, down);
    g.setColour (on ? juce::Colours::white : look::ivory.withAlpha (0.9f));
    if (dynamicText)
    {
        g.setFont (look::text (18.0f, true));
        g.drawFittedText (dynamicText(), area.toNearestInt().reduced (14, 0).translated (0, down ? 1 : 0), juce::Justification::centredLeft, 1, 0.7f);
        juce::Path arrow;
        const float cx = area.getRight() - 18.0f, cy = area.getCentreY() + (down ? 1.0f : 0.0f);
        arrow.addTriangle (cx - 5.0f, cy - 3.0f, cx + 5.0f, cy - 3.0f, cx, cy + 4.0f);
        g.setColour (look::brass);
        g.fillPath (arrow);
    }
    else
    {
        g.setFont (look::label (juce::jmin (15.5f, area.getHeight() * 0.48f), true));
        g.drawFittedText (text, area.toNearestInt().reduced (4, 0).translated (0, down ? 1 : 0), juce::Justification::centred, 1, 0.7f);
    }

    if (ui.mapMode && action >= 0)
    {
        const bool learning = ui.map.isLearning() && ui.map.learningDst() == cmap::Dst::Action && ui.map.learningIndex() == action;
        const auto b = ui.map.describeBindings (cmap::Dst::Action, action);
        if (learning || b.isNotEmpty())
            look::drawMapTag (g, area.withHeight (15.0f).translated (0.0f, -2.0f), b, learning, ui.pulse);
    }
}

void Pill::mouseDown (const juce::MouseEvent& e)
{
    if (ui.mapMode && action >= 0)
    {
        if (e.mods.isPopupMenu()) ui.map.clearBinding (cmap::Dst::Action, action);
        else ui.map.beginLearn (cmap::Dst::Action, action);
        repaint();
        return;
    }
    down = true;
    repaint();
    if (click) click();
}

void Pill::mouseUp (const juce::MouseEvent&)
{
    down = false;
    repaint();
}

//==============================================================================
DisplayPanel::DisplayPanel (Ui& u) : ui (u) { setInterceptsMouseClicks (false, false); }

void DisplayPanel::showMessage (const juce::String& title, const juce::String& value)
{
    msgTitle = title; msgValue = value; msgTicks = 45;
}

void DisplayPanel::tick()
{
    if (msgTicks > 0) --msgTicks;
    if (heldTicks > 0) --heldTicks;
    repaint();
}

void DisplayPanel::paintHeader (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& e = ui.engine;
    auto cell = [&] (float x, const juce::String& label, const juce::String& value, juce::Colour c)
    {
        g.setFont (look::label (12.0f, true));
        g.setColour (look::muted);
        g.drawText (label, juce::Rectangle<float> (r.getX() + x, r.getY(), 90.0f, 12.0f), juce::Justification::topLeft);
        g.setFont (look::text (17.0f, true));
        g.setColour (c);
        g.drawText (value, juce::Rectangle<float> (r.getX() + x, r.getY() + 12.0f, 120.0f, 20.0f), juce::Justification::topLeft);
    };

    const auto key = e.currentKey();
    cell (0.0f, "KEY", key.on ? juce::String (chd::keyName (key)) + (key.minor ? "" : " major") : juce::String ("Off"), key.on ? look::mint : look::ivoryDim);
    const int tr = (int) std::lround (e.getParam (chd::P_TRANSPOSE));
    cell (112.0f, "TRANSPOSE", (tr > 0 ? "+" : "") + juce::String (tr), tr != 0 ? look::amber : look::ivoryDim);
    cell (212.0f, "STYLE", chd::playStyleName ((int) std::lround (e.getParam (chd::P_PLAY_STYLE))), look::ivoryDim);

    // tempo with beat lamps
    const bool running = e.status.running.load();
    const float bpb = e.status.beatsPerBar.load();
    const int beats = juce::jlimit (1, 8, (int) std::lround (bpb));
    const int cur = running ? (int) std::floor (e.status.beatPos.load()) : -1;
    float x = r.getRight() - 96.0f - (float) beats * 13.0f;
    for (int i = 0; i < beats; ++i)
        look::drawLed (g, { x + (float) i * 13.0f, r.getY() + 20.0f }, 3.6f, i == 0 ? look::amber : look::teal, i == cur);
    g.setFont (look::label (12.0f, true));
    g.setColour (look::muted);
    g.drawText (e.status.externalClock.load() ? "BPM  EXT" : "BPM", juce::Rectangle<float> (r.getRight() - 90.0f, r.getY(), 90.0f, 12.0f), juce::Justification::topRight);
    g.setFont (look::mono (24.0f));
    g.setColour (look::amber);
    g.drawText (juce::String ((int) std::lround (e.status.bpm.load())), juce::Rectangle<float> (r.getRight() - 90.0f, r.getY() + 10.0f, 90.0f, 24.0f), juce::Justification::topRight);
}

void DisplayPanel::paintScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (look::teal.withAlpha (0.10f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / 4.0f), r.getX() + 4.0f, r.getRight() - 4.0f);

    const int size = chd::Engine::kScopeSize;
    const int pos = ui.engine.scopePos.load (std::memory_order_relaxed);
    juce::Path p;
    const int points = (int) r.getWidth() - 8;
    for (int i = 0; i < points; ++i)
    {
        const int idx = (pos + i * (size - 1) / juce::jmax (1, points - 1)) % size;
        const float v = juce::jlimit (-1.0f, 1.0f, ui.engine.scope[idx] * 2.6f);
        const float x = r.getX() + 4.0f + (float) i, y = r.getCentreY() - v * (r.getHeight() * 0.44f);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (look::mint.withAlpha (0.25f));
    g.strokePath (p, juce::PathStrokeType (3.5f));
    g.setColour (look::mint);
    g.strokePath (p, juce::PathStrokeType (1.4f));
}

void DisplayPanel::paintRange (juce::Graphics& g, juce::Rectangle<float> r)
{
    // pitch ruler from C1 to C7 with the voicing window and the notes that are sounding
    const int lo = 24, hi = 96;
    auto xFor = [&] (float note) { return r.getX() + (note - (float) lo) / (float) (hi - lo) * r.getWidth(); };
    const float y = r.getY() + 14.0f, h = r.getHeight() - 26.0f;

    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRoundedRectangle (r.getX(), y, r.getWidth(), h, 4.0f);

    const float w = ui.engine.getParam (chd::P_VOICING), bw = ui.engine.getParam (chd::P_BASS_VOICING);
    g.setColour (look::brass.withAlpha (0.30f));
    g.fillRoundedRectangle (xFor (w), y, xFor (w + 12.0f) - xFor (w), h, 3.0f);
    g.setColour (look::brass);
    g.drawRoundedRectangle (xFor (w), y, xFor (w + 12.0f) - xFor (w), h, 3.0f, 1.0f);
    if (ui.engine.getParam (chd::P_BASS_ON) > 0.5f)
    {
        g.setColour (look::amber.withAlpha (0.16f));
        g.fillRoundedRectangle (xFor (bw), y, xFor (bw + 12.0f) - xFor (bw), h, 3.0f);
    }

    g.setFont (look::mono (9.5f));
    for (int c = lo; c <= hi; c += 12)
    {
        g.setColour (look::muted.withAlpha (0.8f));
        g.drawVerticalLine ((int) xFor ((float) c), y + h, y + h + 4.0f);
        g.drawText ("C" + juce::String (c / 12 - 2), juce::Rectangle<float> (xFor ((float) c) - 12.0f, y + h + 3.0f, 24.0f, 10.0f), juce::Justification::centred);
    }

    for (int n = lo; n < hi; ++n)
        if (ui.engine.status.notes[n >> 5].load (std::memory_order_relaxed) & (1u << (n & 31)))
        {
            g.setColour (look::mint);
            g.fillRoundedRectangle (xFor ((float) n) + 0.5f, y + 3.0f, juce::jmax (2.0f, r.getWidth() / (float) (hi - lo) - 1.0f), h - 6.0f, 1.5f);
        }
    const int bn = ui.engine.status.bassNote.load();
    if (bn >= lo && bn < hi)
    {
        g.setColour (look::amber);
        g.fillRoundedRectangle (xFor ((float) bn) + 0.5f, y + 3.0f, juce::jmax (2.0f, r.getWidth() / (float) (hi - lo) - 1.0f), h - 6.0f, 1.5f);
    }
    g.setFont (look::label (11.0f, true));
    g.setColour (look::muted);
    g.drawText ("VOICING", r.withHeight (12.0f), juce::Justification::topLeft);
    g.drawText (ui.engine.getParam (chd::P_SINGLE_NOTES) > 0.5f ? "SPLIT" : "OCTAVE", r.withHeight (12.0f), juce::Justification::topRight);
}

void DisplayPanel::paintStatus (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& e = ui.engine;
    const float cw = r.getWidth() / 4.0f;
    auto cell = [&] (int i, const juce::String& label, const juce::String& value, juce::Colour c)
    {
        const juce::Rectangle<float> a (r.getX() + cw * (float) i, r.getY(), cw - 8.0f, r.getHeight());
        g.setFont (look::label (11.5f, true));
        g.setColour (look::muted);
        g.drawText (label, a.withHeight (12.0f), juce::Justification::topLeft);
        g.setFont (look::text (14.5f));
        g.setColour (c);
        g.drawFittedText (value, a.withTrimmedTop (13.0f).toNearestInt(), juce::Justification::topLeft, 1, 0.75f);
    };

    const int mode = (int) std::lround (e.getParam (chd::P_PERF_MODE));
    juce::String perf (chd::perfModeName (mode));
    if (mode == chd::kPerfArp || mode == chd::kPerfArp2)
        perf << " " << chd::arpSeqName ((int) std::lround (e.getParam (chd::P_PERF_ARP))) << " " << chd::rateName ((int) std::lround (e.getParam (chd::P_ARP_RATE)));
    else if (mode == chd::kPerfPattern)
        perf << " " << chd::patternName ((int) std::lround (e.getParam (chd::P_PERF_PATTERN)));
    if (e.getParam (chd::P_PERF_PIN) > 0.5f) perf << "  [pin]";
    cell (0, "PERFORM", perf, mode != 0 ? look::mint : look::ivoryDim);

    juce::String fx (e.describeTarget (chd::T_FX));
    if (e.getParam (chd::P_FX_PIN) > 0.5f) fx << "  [pin]";
    cell (1, "FX", fx, look::ivory);

    const bool bassOn = e.getParam (chd::P_BASS_ON) > 0.5f;
    cell (2, "BASS", bassOn ? juce::String (e.describeParam (chd::P_BASS_SOUND)) : juce::String ("Off"), bassOn ? look::amber : look::ivoryDim);

    // loop
    const int ls = e.status.loopState.load();
    const juce::Rectangle<float> a (r.getX() + cw * 3.0f, r.getY(), cw - 4.0f, r.getHeight());
    g.setFont (look::label (11.5f, true));
    g.setColour (look::muted);
    g.drawText ("LOOP", a.withHeight (12.0f), juce::Justification::topLeft);
    juce::Colour lc = look::ivoryDim;
    juce::String lt (chd::loopStateName (ls));
    if (ls == chd::kLoopRecording || ls == chd::kLoopOverdub) lc = look::red;
    else if (ls == chd::kLoopArmed || ls == chd::kLoopCountIn) lc = look::amber;
    else if (ls == chd::kLoopPlaying) lc = look::mint;
    const int layers = e.status.loopLayers.load();
    if (layers > 0) lt << "  x" << layers;
    else if (ls == chd::kLoopEmpty) lt = e.describeParam (chd::P_LOOP_LEN);
    g.setFont (look::text (14.5f));
    g.setColour (lc);
    g.drawText (lt, a.withTrimmedTop (13.0f).withHeight (17.0f), juce::Justification::topLeft);
    const juce::Rectangle<float> bar (a.getX(), a.getBottom() - 5.0f, a.getWidth() - 6.0f, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (bar, 2.0f);
    if (e.status.loopBeats.load() > 0.0f && ls >= chd::kLoopRecording && ls != chd::kLoopStopped)
    {
        g.setColour (lc);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, e.status.loopPos.load())), 2.0f);
    }
}

void DisplayPanel::paint (juce::Graphics& g)
{
    auto& e = ui.engine;
    const auto full = getLocalBounds().toFloat();
    look::drawGlass (g, full.reduced (1.0f), 14.0f);

    auto inner = full.reduced (20.0f, 14.0f);
    paintHeader (g, inner.removeFromTop (36.0f));
    auto status = inner.removeFromBottom (36.0f);
    paintStatus (g, status);
    inner.removeFromBottom (8.0f);
    inner.removeFromTop (6.0f);

    const int view = (int) std::lround (e.getParam (chd::P_VIEW));
    auto right = inner.removeFromRight (view == 0 || view == 1 ? 0.0f : (view == 4 ? 200.0f : 300.0f));
    if (right.getWidth() > 0.0f)
    {
        inner.removeFromRight (14.0f);
        if (view == 2) paintScope (g, right.reduced (0.0f, 6.0f));
        else if (view == 3) paintRange (g, right.reduced (0.0f, 30.0f));
        else
        {
            paintScope (g, right.removeFromTop (right.getHeight() * 0.52f).reduced (0.0f, 2.0f));
            right.removeFromTop (6.0f);
            paintRange (g, right);
        }
    }

    // ---- main read-out
    const juce::String chord (e.currentChordName());
    if (chord.isNotEmpty()) { heldChord = chord; heldTicks = 50; }
    const int serial = e.status.chordSerial.load();
    if (serial != lastSerial) { lastSerial = serial; if (chord.isNotEmpty()) msgTicks = 0; }
    const auto key = e.currentKey();

    juce::StringArray notes;
    for (int n = 0; n < 128; ++n)
        if (e.status.notes[n >> 5].load (std::memory_order_relaxed) & (1u << (n & 31)))
            notes.add (chd::noteNameWithOctave (n, &key));
    const int bn = e.status.bassNote.load();

    if (msgTicks > 0)
    {
        g.setFont (look::label (14.0f, true));
        g.setColour (look::brass);
        g.drawText (msgTitle.toUpperCase(), inner.withHeight (16.0f), juce::Justification::topLeft);
        g.setFont (look::text (46.0f, true));
        g.setColour (look::ivory.withAlpha (juce::jmin (1.0f, (float) msgTicks / 8.0f)));
        g.drawFittedText (msgValue, inner.withTrimmedTop (20.0f).withHeight (64.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.5f);
    }
    else if (chord.isNotEmpty() || heldTicks > 0)
    {
        const bool live = chord.isNotEmpty();
        g.setFont (look::text (view == 1 ? 56.0f : 86.0f, true));
        g.setColour ((live ? look::ivory : look::ivoryDim).withAlpha (live ? 1.0f : juce::jmin (0.6f, (float) heldTicks / 40.0f)));
        g.drawFittedText (live ? chord : heldChord, inner.withHeight (view == 1 ? 64.0f : 96.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.45f);
    }
    else
    {
        const int s = (int) std::lround (e.getParam (chd::P_SOUND));
        g.setFont (look::label (14.0f, true));
        g.setColour (look::brass);
        g.drawText (juce::String (chd::soundCategory (s)).toUpperCase() + "  " + juce::String (s + 1).paddedLeft ('0', 2), inner.withHeight (16.0f), juce::Justification::topLeft);
        g.setFont (look::text (44.0f, true));
        g.setColour (look::ivory.withAlpha (0.92f));
        g.drawFittedText (e.soundName (s), inner.withTrimmedTop (20.0f).withHeight (60.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.5f);
        g.setFont (look::text (14.0f));
        g.setColour (look::muted);
        g.drawFittedText ("Hold a chord pad and press a key in the chord zone", inner.withTrimmedTop (84.0f).withHeight (18.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1, 0.7f);
    }

    // notes line
    juce::String line = notes.joinIntoString ("  ");
    if (bn >= 0) line << (line.isEmpty() ? "" : "    ") << "bass " << chd::noteNameWithOctave (bn, &key);
    g.setFont (look::mono (view == 1 ? 22.0f : 15.5f));
    g.setColour (look::mint.withAlpha (0.9f));
    g.drawFittedText (line, inner.withTrimmedTop (view == 1 ? 70.0f : 104.0f).withHeight (26.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
}

//==============================================================================
KeyboardStrip::KeyboardStrip (Ui& u) : ui (u)
{
    numWhite = 0;
    for (int n = low; n <= high; ++n)
        if (! juce::MidiMessage::isMidiNoteBlack (n)) ++numWhite;
}

juce::Rectangle<float> KeyboardStrip::keyRect (int note) const
{
    const float top = 16.0f, h = (float) getHeight() - top, ww = (float) getWidth() / (float) numWhite;
    int whites = 0;
    for (int n = low; n < note; ++n)
        if (! juce::MidiMessage::isMidiNoteBlack (n)) ++whites;
    if (juce::MidiMessage::isMidiNoteBlack (note))
        return { (float) whites * ww - ww * 0.30f, top, ww * 0.60f, h * 0.62f };
    return { (float) whites * ww, top, ww, h };
}

int KeyboardStrip::noteAt (juce::Point<float> p) const
{
    for (int n = low; n <= high; ++n)
        if (juce::MidiMessage::isMidiNoteBlack (n) && keyRect (n).contains (p)) return n;
    for (int n = low; n <= high; ++n)
        if (! juce::MidiMessage::isMidiNoteBlack (n) && keyRect (n).contains (p)) return n;
    return -1;
}

void KeyboardStrip::refresh()
{
    bool changed = false;
    for (int i = 0; i < 4; ++i)
    {
        const uint32_t v = ui.engine.status.notes[i].load (std::memory_order_relaxed);
        if (v != lit[i]) { lit[i] = v; changed = true; }
    }
    const int bn = ui.engine.status.bassNote.load();
    const int zl = (int) std::lround (ui.engine.getParam (chd::P_ZONE_LOW));
    const int zm = (int) std::lround (ui.engine.getParam (chd::P_ZONE_MODE));
    if (bn != bassNote || zl != zoneLow || zm != zoneMode) { bassNote = bn; zoneLow = zl; zoneMode = zm; changed = true; }
    if (changed) repaint();
}

void KeyboardStrip::paint (juce::Graphics& g)
{
    // chord zone bracket with its legend above
    const int zHi = zoneMode != 0 ? high : juce::jmin (high, zoneLow + 11);
    const int zLo = zoneMode != 0 ? low : juce::jlimit (low, high, zoneLow);
    const float x0 = keyRect (zLo).getX(), x1 = keyRect (zHi).getRight();
    g.setColour (look::brass);
    g.fillRoundedRectangle (x0, 11.0f, x1 - x0, 3.0f, 1.5f);
    g.fillRect (x0, 11.0f, 2.0f, 5.0f);
    g.fillRect (x1 - 2.0f, 11.0f, 2.0f, 5.0f);
    g.setFont (look::label (11.5f, true));
    g.setColour (look::brassLight);
    g.drawText (zoneMode != 0 ? "CHORD ZONE - whole keyboard" : "CHORD ZONE - chord roots (drag to move)",
                juce::Rectangle<float> (x0, -1.0f, 260.0f, 12.0f), juce::Justification::centredLeft);
    if (zoneMode == 0)
    {
        g.setColour (look::muted);
        g.drawText ("MELODY - single notes", juce::Rectangle<float> (x1 + 12.0f, -1.0f, 200.0f, 12.0f), juce::Justification::centredLeft);
    }

    auto isLit = [&] (int n) { return (lit[n >> 5] & (1u << (n & 31))) != 0; };

    for (int n = low; n <= high; ++n)
    {
        if (juce::MidiMessage::isMidiNoteBlack (n)) continue;
        const auto r = keyRect (n).reduced (0.8f, 0.0f);
        const bool inZone = n >= zLo && n <= zHi;
        juce::Colour top (0xfff6f1e2), bottom (0xffd8d0ba);
        if (! inZone) { top = top.darker (0.10f); bottom = bottom.darker (0.12f); }
        if (isLit (n))            { top = look::mint; bottom = look::teal; }
        else if (n == bassNote)   { top = look::amber.brighter (0.3f); bottom = look::amber; }
        else if (n == mouseNote)  { top = top.darker (0.12f); bottom = bottom.darker (0.12f); }
        g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
        if (n % 12 == 0)
        {
            g.setColour (juce::Colour (0xff24403a).withAlpha (0.75f));
            g.setFont (look::mono (10.5f));
            g.drawText ("C" + juce::String (n / 12 - 2), r.withTrimmedTop (r.getHeight() - 16.0f), juce::Justification::centred);
        }
    }
    for (int n = low; n <= high; ++n)
    {
        if (! juce::MidiMessage::isMidiNoteBlack (n)) continue;
        const auto r = keyRect (n);
        juce::Colour top (0xff2a2a2a), bottom (0xff0a0a0a);
        if (isLit (n))          { top = look::mint; bottom = look::teal.darker (0.2f); }
        else if (n == bassNote) { top = look::amber; bottom = look::amber.darker (0.3f); }
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 2.5f);
        g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 2.5f);
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.35f), 0.0f, 16.0f, juce::Colours::transparentBlack, 0.0f, 26.0f, false));
    g.fillRect (0.0f, 16.0f, (float) getWidth(), 10.0f);
}

void KeyboardStrip::mouseDown (const juce::MouseEvent& e)
{
    if (e.position.y < 16.0f)
    {
        draggingZone = zoneMode == 0;
        mouseDrag (e);
        return;
    }
    mouseNote = noteAt (e.position);
    if (mouseNote >= 0)
        ui.proc.post (Command::KeyDown, mouseNote, 0, juce::jlimit (0.3f, 1.0f, (e.position.y - 16.0f) / ((float) getHeight() - 16.0f) + 0.25f));
    repaint();
}

void KeyboardStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingZone)
    {
        const int n = noteAt ({ e.position.x, 30.0f });
        if (n >= 0)
        {
            const int start = juce::jlimit (low, high - 11, n - 5);
            if (start != zoneLow) ui.proc.setParam (chd::P_ZONE_LOW, (float) start);
        }
        return;
    }
    if (mouseNote < 0) return;
    const int n = noteAt (e.position);
    if (n >= 0 && n != mouseNote)
    {
        ui.proc.post (Command::KeyUp, mouseNote);
        mouseNote = n;
        ui.proc.post (Command::KeyDown, mouseNote, 0, 0.8f);
        repaint();
    }
}

void KeyboardStrip::mouseUp (const juce::MouseEvent&)
{
    draggingZone = false;
    if (mouseNote >= 0) ui.proc.post (Command::KeyUp, mouseNote);
    mouseNote = -1;
    repaint();
}

//==============================================================================
class ChordiliusEditor::Canvas final : public juce::Component
{
public:
    explicit Canvas (ChordiliusEditor& ed) : owner (ed) { setOpaque (true); }

    void paint (juce::Graphics& g) override
    {
        const auto full = getLocalBounds().toFloat();
        look::drawPanel (g, full);
        look::drawWood (g, full.withWidth (24.0f));
        look::drawWood (g, full.withLeft (full.getRight() - 24.0f));
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (24.0f, 0.0f, 2.0f, full.getHeight());
        g.fillRect (full.getRight() - 26.0f, 0.0f, 2.0f, full.getHeight());

        // logo
        g.setFont (look::logo (40.0f));
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawText ("Chordilius", juce::Rectangle<float> (45.0f, 13.0f, 240.0f, 46.0f), juce::Justification::centredLeft);
        g.setGradientFill (juce::ColourGradient (look::brassLight, 0.0f, 14.0f, look::brass, 0.0f, 54.0f, false));
        g.drawText ("Chordilius", juce::Rectangle<float> (44.0f, 11.0f, 240.0f, 46.0f), juce::Justification::centredLeft);

        // controller lamp
        auto& p = owner.proc;
        const bool activity = (juce::Time::getMillisecondCounter() - owner.lastActivityMs) < 140;
        look::drawLed (g, { 702.0f, 34.0f }, 4.5f, activity ? look::amber : look::teal, activity || p.controllerConnected() || ! p.isStandalone());
        g.setFont (look::label (11.5f, true));
        g.setColour (look::muted);
        const int nameWidth = owner.bluetoothButton != nullptr ? 104 : 200;        // the Bluetooth button (Mac app) sits to its right
        g.drawText ("CONTROLLER", juce::Rectangle<float> (714.0f, 17.0f, 100.0f, 13.0f), juce::Justification::centredLeft);
        g.setFont (look::text (14.0f));
        g.setColour (look::ivory);
        g.drawFittedText (p.midiMap.profile (p.midiMap.currentProfile()).name, juce::Rectangle<int> (714, 30, nameWidth, 18), juce::Justification::centredLeft, 1, 0.75f);

        // section rules and bank tags
        g.setColour (look::panelLine);
        g.fillRect (46.0f, 393.0f, 1088.0f, 1.0f);
        g.fillRect (46.0f, 597.0f, 1088.0f, 1.0f);
        g.setFont (look::mono (10.5f));
        g.setColour (look::muted);
        g.drawText ("A", juce::Rectangle<float> (28.0f, 438.0f, 16.0f, 14.0f), juce::Justification::centred);
        g.drawText ("B", juce::Rectangle<float> (28.0f, 536.0f, 16.0f, 14.0f), juce::Justification::centred);

        if (owner.ui.mapMode)
        {
            g.setColour (look::amber.withAlpha (0.92f));
            g.setFont (look::text (14.0f, true));
            g.drawText ("MIDI MAP:  click a pad, knob or button here, then move a control on your keyboard.  Right-click removes a mapping.",
                        juce::Rectangle<float> (46.0f, 58.0f, 1088.0f, 14.0f), juce::Justification::centred);
        }
    }

private:
    ChordiliusEditor& owner;
};

//==============================================================================
ChordiliusEditor::ChordiliusEditor (ChordiliusProcessor& p)
    : AudioProcessorEditor (&p), proc (p), ui { p, p.engine, p.midiMap, *this }
{
    setLookAndFeel (&style);

    canvas = std::make_unique<Canvas> (*this);
    addAndMakeVisible (*canvas);

    display = std::make_unique<DisplayPanel> (ui);
    canvas->addAndMakeVisible (*display);
    keyboard = std::make_unique<KeyboardStrip> (ui);
    canvas->addAndMakeVisible (*keyboard);

    for (int i = 0; i < 16; ++i) canvas->addAndMakeVisible (knobs.add (new Knob (ui, i)));
    for (int i = 0; i < 8; ++i)  canvas->addAndMakeVisible (pads.add (new PadButton (ui, i)));

    auto& e = proc.engine;
    auto addPill = [&] (juce::Rectangle<int> area, const juce::String& text, juce::Colour c, int action,
                        std::function<void()> click, std::function<bool()> lit) -> Pill*
    {
        auto* pill = pills.add (new Pill (ui, text, c, action, std::move (click), std::move (lit)));
        canvas->addAndMakeVisible (pill);
        pill->setBounds (area);
        return pill;
    };
    auto act = [this] (int a) { return [this, a] { proc.action (a); }; };
    auto on = [&e] (int id) { return [&e, id] { return e.getParam (id) > 0.5f; }; };

    // ---- looper / transport strip under the display
    {
        const int y = 334, h = 50;
        int x = 46;
        auto next = [&] (int w) { juce::Rectangle<int> r (x, y, w, h); x += w + 6; return r; };
        auto* rec = addPill (next (60), "REC", look::red, chd::A_LOOP_REC, act (chd::A_LOOP_REC),
                             [&e] { const int s = e.status.loopState.load(); return s == chd::kLoopRecording || s == chd::kLoopOverdub; });
        rec->blink = [&e] { const int s = e.status.loopState.load(); return s == chd::kLoopArmed || s == chd::kLoopCountIn; };
        addPill (next (60), "PLAY", look::teal, chd::A_PLAY, act (chd::A_PLAY), [&e] { return e.status.running.load(); });
        addPill (next (56), "STOP", look::brass, chd::A_STOP, act (chd::A_STOP), nullptr);
        addPill (next (56), "UNDO", look::brass, chd::A_UNDO, act (chd::A_UNDO), nullptr);
        addPill (next (58), "CLEAR", look::brass, chd::A_CLEAR, act (chd::A_CLEAR), nullptr);
        Pill* save = nullptr; Pill* load = nullptr;
        save = addPill (next (54), "SAVE", look::brass, -1, [this] { showLoopMenu (true, *pills[5]); }, nullptr);
        load = addPill (next (54), "LOAD", look::brass, -1, [this] { showLoopMenu (false, *pills[6]); }, nullptr);
        juce::ignoreUnused (save, load);
        addPill (next (60), "METRO", look::amber, chd::A_METRONOME, act (chd::A_METRONOME), on (chd::P_METRO));
        addPill (next (0) .withWidth (600 - (x - 6)), "TAP", look::brass, chd::A_TAP_TEMPO, act (chd::A_TAP_TEMPO), nullptr);
    }
    // ---- toggles under the pads
    {
        const int y = 334, h = 50, w = 66;
        int x = 624;
        auto next = [&] { juce::Rectangle<int> r (x, y, w, h); x += w + 8; return r; };
        addPill (next(), "LATCH", look::teal, chd::A_LATCH_TOGGLE, act (chd::A_LATCH_TOGGLE), on (chd::P_LATCH));
        addPill (next(), "DRUMS", look::coral, chd::A_DRUM_TOGGLE, act (chd::A_DRUM_TOGGLE), on (chd::P_DRUM_MODE));
        addPill (next(), "KEY", look::teal, chd::A_KEY_TOGGLE, act (chd::A_KEY_TOGGLE), on (chd::P_KEY_ON));
        addPill (next(), "BASS", look::amber, chd::A_BASS_TOGGLE, act (chd::A_BASS_TOGGLE), on (chd::P_BASS_ON));
        addPill (next(), "PIN FX", look::amber, chd::A_FX_PIN, act (chd::A_FX_PIN), on (chd::P_FX_PIN));
        addPill (next(), "PIN PERF", look::amber, chd::A_PERF_PIN, act (chd::A_PERF_PIN), on (chd::P_PERF_PIN));
        addPill (next(), "SPLIT", look::teal, chd::A_SINGLE_TOGGLE, act (chd::A_SINGLE_TOGGLE), on (chd::P_SINGLE_NOTES));
    }

    // ---- top bar
    auto top = [&] (std::unique_ptr<Pill>& slot, juce::Rectangle<int> area, const juce::String& text, juce::Colour c, int action,
                    std::function<void()> click, std::function<bool()> lit)
    {
        slot = std::make_unique<Pill> (ui, text, c, action, std::move (click), std::move (lit));
        canvas->addAndMakeVisible (*slot);
        slot->setBounds (area);
    };
    top (soundPrev, { 300, 14, 36, 40 }, "<", look::brass, chd::A_SOUND_PREV, act (chd::A_SOUND_PREV), nullptr);
    top (soundName, { 340, 14, 300, 40 }, "", look::brass, -1, [this] { showSoundMenu (*soundName); }, nullptr);
    top (soundNext, { 644, 14, 36, 40 }, ">", look::brass, chd::A_SOUND_NEXT, act (chd::A_SOUND_NEXT), nullptr);
    soundName->dynamicText = [this]
    {
        auto& en = proc.engine;
        const int s = (int) std::lround (en.getParam (chd::P_SOUND));
        const juce::String number = s < en.numFactory() ? juce::String (s + 1).paddedLeft ('0', 2)
                                                        : "U" + juce::String (s - en.numFactory() + 1).paddedLeft ('0', 2);
        return number + "   " + juce::String (en.soundName (s)) + "   -   " + chd::soundCategory (s);
    };
    top (mapButton, { 922, 14, 62, 40 }, "MAP", look::amber, -1,
         [this] { ui.mapMode = ! ui.mapMode; if (! ui.mapMode) proc.midiMap.cancelLearn(); canvas->repaint(); },
         [this] { return ui.mapMode; });
    top (setupButton, { 988, 14, 68, 40 }, "SETUP", look::brass, -1, [this] { openSetup(); }, nullptr);
    top (settingsButton, { 1060, 14, 74, 40 }, "OPTIONS", look::brass, -1, [this] { openSettings(); }, nullptr);
   #if JUCE_MAC
    if (proc.isStandalone() && juce::BluetoothMidiDevicePairingDialogue::isAvailable())
        top (bluetoothButton, { 824, 14, 94, 40 }, "BLUETOOTH", look::teal, -1,
             [] { juce::BluetoothMidiDevicePairingDialogue::open(); }, nullptr);
   #endif

    proc.onToast = [safe = juce::Component::SafePointer<ChordiliusEditor> (this)] (const juce::String& t)
    {
        if (safe != nullptr) safe->toast ("Controller", t);
    };

    setWantsKeyboardFocus (true);
    setResizable (true, true);
    if (auto* c = getConstrainer())
    {
        c->setFixedAspectRatio ((double) baseW / (double) baseH);
        c->setMinimumSize (baseW * 7 / 10, baseH * 7 / 10);
        c->setMaximumSize (baseW * 2, baseH * 2);
    }
    double scale = juce::jlimit (0.7, 2.0, (double) proc.prefs().getProperty ("uiScale", 1.0));
    if (const auto* screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        // never open larger than the screen (small laptops): leave room for the title bar and the task bar
        const auto area = screen->userBounds;
        const double fit = juce::jmin ((area.getWidth() - 24.0) / (double) baseW, (area.getHeight() - 72.0) / (double) baseH);
        if (fit > 0.3) scale = juce::jlimit (0.7, 2.0, juce::jmin (scale, fit));
    }
    setSize ((int) std::lround (baseW * scale), (int) std::lround (baseH * scale));
    layout();
    startTimerHz (30);
}

ChordiliusEditor::~ChordiliusEditor()
{
    stopTimer();
    proc.onToast = nullptr;
    proc.midiMap.cancelLearn();
    proc.midiMap.cancelRawCapture();
    for (auto& kv : qwertyDown)
    {
        if (kv.second.value >= 0) proc.post (Command::KeyUp, kv.second.value);
        else proc.post (Command::PadUp, -kv.second.value - 1);
    }
    overlay.reset();
    if (alert != nullptr)
    {
        alert->setLookAndFeel (nullptr);
        alert->exitModalState (0);
    }
    setLookAndFeel (nullptr);
}

void ChordiliusEditor::layout()
{
    display->setBounds (46, 72, 554, 252);
    const int pw = 126, ph = 126;
    for (int i = 0; i < 8; ++i)
        pads[i]->setBounds (624 + (i % 4) * 128 - 1, 72 + (i / 4) * 126, pw, ph);
    for (int i = 0; i < 16; ++i)
        knobs[i]->setBounds (46 + (i % 8) * 136, 400 + (i / 8) * 98, 136, 96);
    keyboard->setBounds (46, 604, 1088, 104);
}

void ChordiliusEditor::paint (juce::Graphics& g) { g.fillAll (look::panelBottom); }

void ChordiliusEditor::resized()
{
    if (canvas == nullptr) return;
    const float scale = (float) getWidth() / (float) baseW;
    canvas->setTransform (juce::AffineTransform::scale (scale));
    canvas->setBounds (0, 0, baseW, baseH);
    if (overlay != nullptr) overlay->setBounds (0, 0, baseW, baseH);
    if (std::abs (scale - (float) (double) proc.prefs().getProperty ("uiScale", 1.0)) > 0.01f)
    {
        proc.prefs().setProperty ("uiScale", (double) scale, nullptr);
        proc.saveGlobalSoon();
    }
}

//------------------------------------------------------------------------------
void ChordiliusEditor::toast (const juce::String& title, const juce::String& value)
{
    if (display != nullptr) display->showMessage (title, value);
}

void ChordiliusEditor::timerCallback()
{
    phase += 0.07f;
    if (phase > 1.0f) phase -= 1.0f;
    ui.pulse = 0.5f + 0.5f * std::sin (phase * juce::MathConstants<float>::twoPi);

    const int activity = proc.midiActivityCounter();
    if (activity != lastActivity) { lastActivity = activity; lastActivityMs = juce::Time::getMillisecondCounter(); canvas->repaint (688, 10, 30, 50); }
    else if (juce::Time::getMillisecondCounter() - lastActivityMs < 400) canvas->repaint (724, 10, 30, 50);

    if (proc.midiMap.pollLearn()) { toast ("MIDI map", "Mapped"); canvas->repaint(); }

    // show what just changed on the display, the way a hardware screen would
    auto& e = proc.engine;
    const int sound = (int) std::lround (e.getParam (chd::P_SOUND));
    bool first = targetCache[0].isEmpty();
    bool soundChanged = sound != lastSound;
    bool toasted = false;
    lastSound = sound;
    for (int t = 0; t < chd::kNumTargets; ++t)
    {
        const juce::String s (e.describeTarget (t));
        if (s != targetCache[t])
        {
            if (! first && ! toasted && ! (soundChanged && t != chd::T_SOUND))
            {
                toast (chd::targetName (t), s);
                toasted = true;
            }
            targetCache[t] = s;
        }
    }
    if (soundChanged && soundName != nullptr) soundName->repaint();

    const int prof = proc.midiMap.currentProfile();
    if (prof != lastProfile) { lastProfile = prof; canvas->repaint(); }

    for (auto* k : knobs) k->refresh();
    for (auto* p : pads) p->refresh();
    for (auto* p : pills) p->refresh();
    for (auto* p : { soundPrev.get(), soundNext.get(), mapButton.get(), setupButton.get(), settingsButton.get(), bluetoothButton.get() })
        if (p != nullptr) p->refresh();
    keyboard->refresh();
    display->tick();
    if (auto* o = dynamic_cast<OverlayBase*> (overlay.get())) o->tick();
}

//------------------------------------------------------------------------------
void ChordiliusEditor::showSoundMenu (juce::Component& anchor)
{
    auto& e = proc.engine;
    juce::PopupMenu menu;
    const int current = (int) std::lround (e.getParam (chd::P_SOUND));

    juce::String lastCat;
    juce::PopupMenu sub;
    auto flush = [&]
    {
        if (lastCat.isNotEmpty()) menu.addSubMenu (lastCat, sub);
        sub = juce::PopupMenu();
    };
    for (int i = 0; i < e.numFactory(); ++i)
    {
        const juce::String cat (i >= 67 && i < 70 ? "Keys 2" : chd::soundCategory (i));
        if (cat != lastCat) { flush(); lastCat = cat; }
        sub.addItem (1 + i, juce::String (i + 1).paddedLeft ('0', 2) + "  " + e.soundName (i), true, i == current);
    }
    flush();

    juce::PopupMenu user;
    bool any = false;
    for (int s = 0; s < chd::kNumUserSounds; ++s)
        if (e.userSound (s).used)
        {
            user.addItem (1 + e.numFactory() + s, "U" + juce::String (s + 1).paddedLeft ('0', 2) + "  " + juce::String (e.userSound (s).name),
                          true, e.numFactory() + s == current);
            any = true;
        }
    if (! any) user.addItem (9999, "(none yet)", false);
    menu.addSeparator();
    menu.addSubMenu ("User sounds", user);
    menu.addItem (2000, "Save as a user sound...");
    if (current >= e.numFactory()) menu.addItem (2001, "Delete this user sound");

    menu.setLookAndFeel (&style);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&anchor),
                        [safe = juce::Component::SafePointer<ChordiliusEditor> (this), current] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& pr = safe->proc;
        if (r == 2000) safe->promptSaveUserSound();
        else if (r == 2001) pr.post (Command::DeleteUser, current - pr.engine.numFactory());
        else if (r < 2000) pr.setParam (chd::P_SOUND, (float) (r - 1));
    });
}

void ChordiliusEditor::promptSaveUserSound()
{
    auto& e = proc.engine;
    int slot = -1;
    const int current = (int) std::lround (e.getParam (chd::P_SOUND));
    if (current >= e.numFactory()) slot = current - e.numFactory();
    for (int s = 0; slot < 0 && s < chd::kNumUserSounds; ++s)
        if (! e.userSound (s).used) slot = s;
    if (slot < 0) slot = chd::kNumUserSounds - 1;

    auto* w = new juce::AlertWindow ("Save as a user sound",
                                     "The sound, its effects, the perform setting and the filter are stored in slot " + juce::String (slot + 1) + " of 30.",
                                     juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&style);
    alert = w;
    w->addTextEditor ("name", e.userSound (slot).used ? juce::String (e.userSound (slot).name) : juce::String (e.soundName (current)) + " *", "Name");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<ChordiliusEditor> (this), w, slot] (int result)
        {
            if (safe != nullptr && result == 1)
            {
                const auto name = w->getTextEditorContents ("name").trim().substring (0, 28);
                auto& u = safe->proc.engine.userSound (slot);
                (name.isEmpty() ? juce::String ("User " + juce::String (slot + 1)) : name).copyToUTF8 (u.name, sizeof (u.name));
                safe->proc.post (Command::SaveUser, slot);
            }
        }), true);
}

void ChordiliusEditor::showLoopMenu (bool save, juce::Component& anchor)
{
    auto& e = proc.engine;
    juce::PopupMenu menu;
    menu.addSectionHeader (save ? "Save the loop to a slot" : "Load a saved loop");
    for (int s = 0; s < chd::kNumLoopSlots; ++s)
    {
        const auto& d = e.loopSlot (s);
        juce::String text = "Slot " + juce::String (s + 1);
        if (d.used) text << "   -   " << juce::String ((int) std::lround (d.lengthBeats / 4.0f)) << " bars, " << juce::String ((int) std::lround (d.bpm)) << " bpm, " << d.layers << (d.layers == 1 ? " layer" : " layers");
        else text << "   -   empty";
        menu.addItem (1 + s, text, save || d.used);
    }
    if (! save)
    {
        juce::PopupMenu del;
        for (int s = 0; s < chd::kNumLoopSlots; ++s)
            if (e.loopSlot (s).used) del.addItem (100 + s, "Slot " + juce::String (s + 1));
        menu.addSeparator();
        menu.addSubMenu ("Delete a saved loop", del);
    }
    menu.setLookAndFeel (&style);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&anchor),
                        [safe = juce::Component::SafePointer<ChordiliusEditor> (this), save] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r >= 100) safe->proc.post (Command::DeleteLoop, r - 100);
        else
        {
            safe->proc.post (save ? Command::SaveLoop : Command::LoadLoop, r - 1);
            safe->toast ("Loop", (save ? "Saved to slot " : "Loaded slot ") + juce::String (r));
        }
    });
}

void ChordiliusEditor::showTargetMenu (int target, juce::Component& anchor)
{
    auto& e = proc.engine;
    if (target == chd::T_SOUND) { showSoundMenu (anchor); return; }

    juce::PopupMenu menu;
    std::function<void (int)> apply;

    auto paramList = [&] (int id, int count, std::function<juce::String (int)> name, int base = 0)
    {
        const int cur = (int) std::lround (e.getParam (id));
        for (int i = 0; i < count; ++i) menu.addItem (1 + i, name (i), true, i + base == cur);
        apply = [this, id, base] (int r) { proc.setParam (id, (float) (r - 1 + base)); };
    };

    switch (target)
    {
        case chd::T_PERFORM:   paramList (chd::P_PERF_MODE, chd::kNumPerfModes, [] (int i) { return juce::String (chd::perfModeName (i)); }); break;
        case chd::T_FX_TYPE:   paramList (chd::P_FX_MAIN, chd::kNumFx, [] (int i) { return juce::String (chd::fxName (i)); }); break;
        case chd::T_LOOP:      paramList (chd::P_LOOP_LEN, chd::kNumLoopLens, [] (int i) { return juce::String (chd::loopLenName (i)); }); break;
        case chd::T_ARP_RATE:  paramList (chd::P_ARP_RATE, chd::kNumRates, [] (int i) { return juce::String (chd::rateName (i)); }); break;
        case chd::T_PERF_PARAM:
        {
            const int mode = (int) std::lround (e.getParam (chd::P_PERF_MODE));
            if (mode == chd::kPerfArp || mode == chd::kPerfArp2)
            {
                const int seq = (int) std::lround (e.getParam (chd::P_PERF_ARP)), rate = (int) std::lround (e.getParam (chd::P_ARP_RATE));
                menu.addSectionHeader ("Sequence");
                for (int i = 0; i < chd::kNumArpSeqs; ++i) menu.addItem (1 + i, chd::arpSeqName (i), true, i == seq);
                menu.addSectionHeader ("Rate");
                for (int i = 0; i < chd::kNumRates; ++i) menu.addItem (101 + i, chd::rateName (i), true, i == rate);
                apply = [this] (int r) { if (r > 100) proc.setParam (chd::P_ARP_RATE, (float) (r - 101)); else proc.setParam (chd::P_PERF_ARP, (float) (r - 1)); };
            }
            else if (mode == chd::kPerfPattern)
                paramList (chd::P_PERF_PATTERN, chd::kNumPatterns, [] (int i) { return juce::String (i + 1) + "  " + chd::patternName (i); });
            else return;
            break;
        }
        case chd::T_KEY:
        {
            const auto key = e.currentKey();
            menu.addItem (1, "Off", true, ! key.on);
            juce::PopupMenu maj, min;
            for (int t = 0; t < 12; ++t)
            {
                chd::KeySig k; k.on = true; k.tonic = t; k.minor = false;
                maj.addItem (10 + t, juce::String (chd::keyName (k)) + " major", true, key.on && ! key.minor && key.tonic == t);
                k.minor = true;
                min.addItem (30 + t, juce::String (chd::keyName (k)).dropLastCharacters (1) + " minor", true, key.on && key.minor && key.tonic == t);
            }
            menu.addSubMenu ("Major keys", maj);
            menu.addSubMenu ("Minor keys", min);
            apply = [this] (int r)
            {
                if (r == 1) { proc.setParam (chd::P_KEY_ON, 0.0f); return; }
                const bool minor = r >= 30;
                proc.setParam (chd::P_KEY_TONIC, (float) (minor ? r - 30 : r - 10));
                proc.setParam (chd::P_KEY_MINOR, minor ? 1.0f : 0.0f);
                proc.setParam (chd::P_KEY_ON, 1.0f);
            };
            break;
        }
        case chd::T_BASS:
        {
            const bool onNow = e.getParam (chd::P_BASS_ON) > 0.5f;
            const int cur = (int) std::lround (e.getParam (chd::P_BASS_SOUND));
            menu.addItem (1, "Off", true, ! onNow);
            juce::PopupMenu core, night, mode;
            const int total = (int) chd::bassSounds().size();
            for (int i = 0; i < total; ++i)
                (i < chd::numCoreBassSounds() ? core : night).addItem (10 + i, e.bassName (i), true, onNow && i == cur);
            menu.addSubMenu ("Bass sounds", core);
            menu.addSubMenu ("Night bass sounds", night);
            const int bm = (int) std::lround (e.getParam (chd::P_BASS_MODE));
            for (int i = 0; i < 4; ++i) mode.addItem (100 + i, chd::bassModeName (i), true, i == bm);
            menu.addSeparator();
            menu.addSubMenu ("Bass mode", mode);
            apply = [this] (int r)
            {
                if (r == 1) proc.setParam (chd::P_BASS_ON, 0.0f);
                else if (r >= 100) proc.setParam (chd::P_BASS_MODE, (float) (r - 100));
                else { proc.setParam (chd::P_BASS_SOUND, (float) (r - 10)); proc.setParam (chd::P_BASS_ON, 1.0f); }
            };
            break;
        }
        case chd::T_BEAT:
        {
            const int cur = (int) std::lround (e.getParam (chd::P_BEAT));
            menu.addItem (1, "Off", true, cur == 0);
            juce::PopupMenu core, night, kits;
            for (int i = 0; i < chd::numBeats(); ++i)
                (i < 20 ? core : night).addItem (2 + i, juce::String (i + 1).paddedLeft ('0', 2) + "  " + chd::beat (i).name, true, cur == i + 1);
            menu.addSubMenu ("Beats", core);
            menu.addSubMenu ("Night beats", night);
            const int kitNow = (int) std::lround (e.getParam (chd::P_DRUM_KIT));
            for (int i = 0; i < chd::numKits(); ++i) kits.addItem (200 + i, chd::kit (i).name, true, i == kitNow);
            menu.addSeparator();
            menu.addSubMenu ("Drum kit", kits);
            apply = [this] (int r)
            {
                if (r >= 200) proc.setParam (chd::P_DRUM_KIT, (float) (r - 200));
                else proc.setParam (chd::P_BEAT, (float) (r - 1));
            };
            break;
        }
        default: return;
    }

    menu.setLookAndFeel (&style);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&anchor),
                        [safe = juce::Component::SafePointer<ChordiliusEditor> (this), apply] (int r)
    {
        if (safe != nullptr && r != 0 && apply) apply (r);
    });
}

//------------------------------------------------------------------------------
void ChordiliusEditor::closeOverlay()
{
    proc.midiMap.cancelRawCapture();
    overlay.reset();
    grabKeyboardFocus();
}

void ChordiliusEditor::openSetup()
{
    overlay = std::make_unique<SetupPanel> (ui);
    canvas->addAndMakeVisible (*overlay);
    overlay->setBounds (0, 0, baseW, baseH);
}

void ChordiliusEditor::openSettings()
{
    overlay = std::make_unique<SettingsPanel> (ui);
    canvas->addAndMakeVisible (*overlay);
    overlay->setBounds (0, 0, baseW, baseH);
}

//------------------------------------------------------------------------------
// Computer keyboard: the same layout most DAWs use. A W S E D F T G Y H U J = one octave,
// K O L P ; ' continue upwards, Z / X shift octaves, 1-4 chord types, 5-8 extensions.
/** The character printed on the key in a US layout, so the note keys also work while a Hebrew layout is active. */
static juce::juce_wchar qwertyCharFor (const juce::KeyPress& k, bool& hebrew)
{
    const int code = k.getKeyCode();
    if (code >= 'A' && code <= 'Z') { hebrew = false; return (juce::juce_wchar) (code + 32); }
    if (code >= 'a' && code <= 'z') { hebrew = false; return (juce::juce_wchar) code; }

    const juce::juce_wchar c = juce::CharacterFunctions::toLowerCase (k.getTextCharacter() != 0 ? k.getTextCharacter() : (juce::juce_wchar) code);

    // Hebrew letter -> the Latin character on the same key (standard SI-1452 layout)
    static const juce::juce_wchar he[] =
    {
        0x05E9, 'a', 0x05D3, 's', 0x05D2, 'd', 0x05DB, 'f', 0x05E2, 'g', 0x05D9, 'h', 0x05D7, 'j', 0x05DC, 'k', 0x05DA, 'l', 0x05E3, ';',
        0x05E7, 'e', 0x05E8, 'r', 0x05D0, 't', 0x05D8, 'y', 0x05D5, 'u', 0x05DF, 'i', 0x05DD, 'o', 0x05E4, 'p',
        0x05D6, 'z', 0x05E1, 'x', 0x05D1, 'c', 0x05D4, 'v', 0x05E0, 'b', 0x05DE, 'n', 0x05E6, 'm', 0x05EA, ',', 0x05E5, '.'
    };
    for (size_t i = 0; i + 1 < sizeof (he) / sizeof (he[0]); i += 2)
        if (c == he[i]) { hebrew = true; return he[i + 1]; }

    if (c >= 'a' && c <= 'z') { hebrew = false; return c; }
    if (hebrew)
    {
        if (c == '\'') return 'w';          // the W key types an apostrophe in the Hebrew layout
        if (c == ',')  return '\'';         // ... and the apostrophe key types a comma
    }
    return c;
}

bool ChordiliusEditor::keyPressed (const juce::KeyPress& k)
{
    if (overlay != nullptr)
    {
        if (k == juce::KeyPress::escapeKey) { closeOverlay(); return true; }
        return false;
    }
    if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown() || k.getModifiers().isAltDown()) return false;

    const int code = k.getKeyCode();
    if (code == juce::KeyPress::spaceKey)      { proc.action (chd::A_PLAY); return true; }
    if (code == juce::KeyPress::escapeKey)     { if (ui.mapMode) { ui.mapMode = false; proc.midiMap.cancelLearn(); canvas->repaint(); } else proc.action (chd::A_PANIC); return true; }
    if (code == juce::KeyPress::backspaceKey)  { proc.action (chd::A_UNDO); return true; }
    if (code == juce::KeyPress::returnKey)     { proc.action (chd::A_LOOP_REC); return true; }
    if (code == juce::KeyPress::upKey)         { proc.action (chd::A_VOICE_UP); return true; }
    if (code == juce::KeyPress::downKey)       { proc.action (chd::A_VOICE_DOWN); return true; }
    if (code == juce::KeyPress::rightKey)      { proc.action (chd::A_SOUND_NEXT); return true; }
    if (code == juce::KeyPress::leftKey)       { proc.action (chd::A_SOUND_PREV); return true; }

    const juce::juce_wchar ch = qwertyCharFor (k, hebrewLayout);
    const int altCode = (ch >= 'a' && ch <= 'z') ? (int) (ch - 32) : (int) ch;      // what the key is called on a Latin layout
    if (ch == 'z') { qwertyOctave = juce::jmax (-2, qwertyOctave - 1); toast ("Computer keyboard", "Octave " + juce::String (qwertyOctave)); return true; }
    if (ch == 'x') { qwertyOctave = juce::jmin (3, qwertyOctave + 1); toast ("Computer keyboard", "Octave " + juce::String (qwertyOctave)); return true; }

    if (qwertyDown.count (code) != 0) return true;         // auto-repeat

    static const juce::String noteKeys ("awsedftgyhujkolp;'");
    const int ni = noteKeys.indexOfChar (ch);
    if (ni >= 0)
    {
        const int note = juce::jlimit (0, 127, (int) std::lround (proc.engine.getParam (chd::P_ZONE_LOW)) + ni + 12 * qwertyOctave);
        qwertyDown[code] = { note, altCode };
        proc.post (Command::KeyDown, note, 0, 0.8f);
        return true;
    }
    if (ch >= '1' && ch <= '8')
    {
        const int pad = (int) (ch - '1');
        qwertyDown[code] = { -(pad + 1), altCode };
        proc.post (Command::PadDown, pad, 0, 0.9f);
        return true;
    }
    return false;
}

bool ChordiliusEditor::keyStateChanged (bool)
{
    bool any = false;
    for (auto it = qwertyDown.begin(); it != qwertyDown.end();)
    {
        // (a key typed on a non-Latin layout may be tracked by the system under either code)
        if (! juce::KeyPress::isKeyCurrentlyDown (it->first) && ! juce::KeyPress::isKeyCurrentlyDown (it->second.altCode))
        {
            if (it->second.value >= 0) proc.post (Command::KeyUp, it->second.value);
            else proc.post (Command::PadUp, -it->second.value - 1);
            it = qwertyDown.erase (it);
            any = true;
        }
        else ++it;
    }
    return any;
}

//------------------------------------------------------------------------------
void ChordiliusEditor::applyScenario (const juce::String& name)
{
    auto& p = proc;
    if (name == "chord" || name == "map" || name == "drums")
    {
        p.setParam (chd::P_KEY_ON, 1.0f);
        p.setParam (chd::P_PERF_MODE, (float) chd::kPerfStrum);
        p.post (Command::PadDown, chd::kPadMaj, 0, 0.9f);
        p.post (Command::PadDown, chd::kPadM7, 0, 0.9f);
        p.post (Command::PadDown, chd::kPad9, 0, 0.9f);
        p.post (Command::KeyDown, 48, 0, 0.85f);
    }
    if (name == "map") { ui.mapMode = true; }
    if (name == "bt" && bluetoothButton == nullptr)        // preview of the Mac layout on other systems
    {
        bluetoothButton = std::make_unique<Pill> (ui, "BLUETOOTH", look::teal, -1, [] {}, nullptr);
        canvas->addAndMakeVisible (*bluetoothButton);
        bluetoothButton->setBounds (824, 14, 94, 40);
    }
    if (name == "drums") { p.setParam (chd::P_DRUM_MODE, 1.0f); p.setParam (chd::P_BEAT, 4.0f); }
    if (name == "setup") openSetup();
    if (name == "options") openSettings();
    canvas->repaint();

    // let the picture show the chord rather than the "Perform: Strum" notice
    juce::Component::SafePointer<ChordiliusEditor> safe (this);
    juce::Timer::callAfterDelay (300, [safe] { if (safe != nullptr && safe->display != nullptr) safe->display->clearMessage(); });
}
