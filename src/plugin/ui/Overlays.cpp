#include "Overlays.h"

namespace
{
juce::String optionText (int id, int v)
{
    switch (id)
    {
        case chd::P_PLAY_STYLE:    return chd::playStyleName (v);
        case chd::P_SECRET:        return v == 0 ? "Off" : (v == 1 ? "Simple style only" : "All styles");
        case chd::P_EXT_ADD:       return v == 0 ? "Add just the new note" : "Play the whole chord again";
        case chd::P_SINGLE_NOTES:  return v == 0 ? "One octave" : "Split at the voicing point";
        case chd::P_ZONE_MODE:     return v == 0 ? "One octave (rest = melody)" : "Whole keyboard";
        case chd::P_OUT_OF_KEY:    return v == 0 ? "Snap to the key" : "Passing chords";
        case chd::P_VOICING_STYLE: return v == 0 ? "Close" : (v == 1 ? "Open" : "Wide");
        case chd::P_VEL_SENSE:     return v == 0 ? "Off (fixed)" : "On";
        case chd::P_BASS_MODE:     return chd::bassModeName (v);
        case chd::P_QUANT:         return chd::quantName (v);
        case chd::P_METRO_CLICK:   return v == 0 ? "Beep" : "Hi-hat";
        case chd::P_DRUM_KIT:      return chd::kit (v).name;
        case chd::P_CLOCK_SRC:     return v == 0 ? "Internal" : "External (host / MIDI clock)";
        case chd::P_VIEW:
        {
            static const char* n[] = { "Chord", "Notes", "Scope", "Voicing", "Everything" };
            return n[juce::jlimit (0, 4, v)];
        }
        case chd::P_CH_PERF: case chd::P_CH_BASS: case chd::P_CH_CHORD: case chd::P_CH_DRUMS:
            return v == 0 ? juce::String ("Off") : "Channel " + juce::String (v);
        default: break;
    }
    return juce::String (v);
}

juce::String optionLabel (int id)
{
    switch (id)
    {
        case chd::P_SECRET:    return "Two-pad chords";
        case chd::P_CH_PERF:   return "MIDI out - performance";
        case chd::P_CH_BASS:   return "MIDI out - bass";
        case chd::P_CH_CHORD:  return "MIDI out - block chords";
        case chd::P_CH_DRUMS:  return "MIDI out - drums";
        case chd::P_VIEW:      return "Display shows";
        case chd::P_ZONE_MODE: return "Chord zone";
        default: break;
    }
    return chd::paramInfo (id).name;
}
} // namespace

//==============================================================================
OverlayBase::OverlayBase (Ui& u, const juce::String& t, int w, int h) : ui (u), title (t), pw (w), ph (h)
{
    addAndMakeVisible (closeButton);
    closeButton.onClick = [this] { ui.editor.closeOverlay(); };
}

void OverlayBase::resized()
{
    panel = juce::Rectangle<int> (0, 0, pw, ph).withCentre (getLocalBounds().getCentre());
    closeButton.setBounds (panel.getRight() - 112, panel.getBottom() - 54, 92, 36);
    layoutPanel (panel);
}

void OverlayBase::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.62f));
    const auto r = panel.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 6.0f), 16.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff16372f), r.getX(), r.getY(), juce::Colour (0xff0c211c), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 16.0f);
    g.setColour (look::brass.withAlpha (0.8f));
    g.drawRoundedRectangle (r.reduced (0.6f), 16.0f, 1.3f);

    g.setFont (look::logo (32.0f));
    g.setColour (look::brassLight);
    g.drawText (title, panel.withHeight (62).reduced (26, 0), juce::Justification::centredLeft);
    g.setColour (look::panelLine);
    g.fillRect (panel.getX() + 24, panel.getY() + 62, panel.getWidth() - 48, 1);
    paintPanel (g, panel);
}

void OverlayBase::mouseDown (const juce::MouseEvent& e)
{
    if (! panel.contains (e.getPosition())) ui.editor.closeOverlay();
}

//==============================================================================
SettingsPanel::SettingsPanel (Ui& u) : OverlayBase (u, "Options", 900, 580)
{
    for (int id : { (int) chd::P_PLAY_STYLE, (int) chd::P_SECRET, (int) chd::P_EXT_ADD, (int) chd::P_SINGLE_NOTES, (int) chd::P_ZONE_MODE,
                    (int) chd::P_OUT_OF_KEY, (int) chd::P_VOICING_STYLE, (int) chd::P_VEL_SENSE, (int) chd::P_BASS_MODE })
        addRow (0, id);
    for (int id : { (int) chd::P_QUANT, (int) chd::P_METRO_CLICK, (int) chd::P_DRUM_KIT, (int) chd::P_CLOCK_SRC, (int) chd::P_VIEW,
                    (int) chd::P_CH_PERF, (int) chd::P_CH_BASS, (int) chd::P_CH_CHORD, (int) chd::P_CH_DRUMS })
        addRow (1, id);

    for (int id : { (int) chd::P_MASTER, (int) chd::P_TREBLE, (int) chd::P_BASS_VOL, (int) chd::P_BEATS_VOL, (int) chd::P_DRUM_FX })
    {
        Fader f;
        f.param = id;
        f.label = std::make_unique<juce::Label> (juce::String(), id == chd::P_MASTER ? "Master" : (id == chd::P_TREBLE ? "Treble" : (id == chd::P_BASS_VOL ? "Bass" : (id == chd::P_BEATS_VOL ? "Beats" : "Drum reverb"))));
        f.label->setJustificationType (juce::Justification::centred);
        f.slider = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
        f.slider->setRange (0.0, 1.0);
        f.slider->setValue (ui.engine.getParam (id), juce::dontSendNotification);
        auto* sl = f.slider.get();
        f.slider->onValueChange = [this, id, sl] { ui.proc.setParam (id, (float) sl->getValue()); };
        addAndMakeVisible (*f.label);
        addAndMakeVisible (*f.slider);
        faders.push_back (std::move (f));
    }
}

void SettingsPanel::addRow (int column, int id)
{
    Row r;
    r.param = id; r.column = column;
    r.label = std::make_unique<juce::Label> (juce::String(), optionLabel (id));
    r.box = std::make_unique<juce::ComboBox>();
    const auto& pi = chd::paramInfo (id);
    for (int v = (int) pi.min; v <= (int) pi.max; ++v)
        r.box->addItem (optionText (id, v), v - (int) pi.min + 1);
    r.box->setSelectedId ((int) std::lround (ui.engine.getParam (id)) - (int) pi.min + 1, juce::dontSendNotification);
    auto* box = r.box.get();
    const int minV = (int) pi.min;
    r.box->onChange = [this, id, box, minV] { ui.proc.setParam (id, (float) (box->getSelectedId() - 1 + minV)); };
    addAndMakeVisible (*r.label);
    addAndMakeVisible (*r.box);
    rows.push_back (std::move (r));
}

void SettingsPanel::layoutPanel (juce::Rectangle<int> p)
{
    int count[2] = { 0, 0 };
    const int colW = (p.getWidth() - 72) / 2;
    for (auto& r : rows)
    {
        const int x = p.getX() + 28 + r.column * (colW + 16);
        const int y = p.getY() + 104 + count[r.column]++ * 38;
        r.label->setBounds (x, y, colW - 216, 30);
        r.box->setBounds (x + colW - 212, y, 208, 30);
    }
    const int fw = (p.getWidth() - 56 - 130) / (int) faders.size();
    int i = 0;
    for (auto& f : faders)
    {
        const int x = p.getX() + 28 + i++ * fw;
        f.label->setBounds (x, p.getBottom() - 86, fw - 12, 20);
        f.slider->setBounds (x, p.getBottom() - 62, fw - 12, 26);
    }
}

void SettingsPanel::paintPanel (juce::Graphics& g, juce::Rectangle<int> p)
{
    g.setFont (look::label (13.0f, true));
    g.setColour (look::brass);
    const int colW = (p.getWidth() - 72) / 2;
    g.drawText ("PLAYING", p.getX() + 30, p.getY() + 76, 300, 16, juce::Justification::centredLeft);
    g.drawText ("LOOPS, BEATS, DISPLAY AND MIDI", p.getX() + 30 + colW + 16, p.getY() + 76, 300, 16, juce::Justification::centredLeft);
    g.drawText ("LEVELS", p.getX() + 30, p.getBottom() - 112, 300, 16, juce::Justification::centredLeft);
    g.setFont (look::mono (11.5f));
    g.setColour (look::muted);
    g.drawText (juce::String ("Chordilius ") + CHORDILIUS_VERSION + "   -   " + juce::String (ui.engine.numFactory()) + " sounds, "
                    + juce::String ((int) chd::bassSounds().size()) + " basses, " + juce::String (chd::numBeats()) + " beats",
                p.getX() + 30, p.getY() + 30, p.getWidth() - 60, 14, juce::Justification::centredRight);
}

void SettingsPanel::tick()
{
    for (auto& r : rows)
    {
        const int want = (int) std::lround (ui.engine.getParam (r.param)) - (int) chd::paramInfo (r.param).min + 1;
        if (r.box->getSelectedId() != want && ! r.box->isPopupActive()) r.box->setSelectedId (want, juce::dontSendNotification);
    }
    for (auto& f : faders)
        if (! f.slider->isMouseButtonDown() && std::abs ((float) f.slider->getValue() - ui.engine.getParam (f.param)) > 0.004f)
            f.slider->setValue (ui.engine.getParam (f.param), juce::dontSendNotification);
}

//==============================================================================
SetupPanel::SetupPanel (Ui& u) : OverlayBase (u, "Controller set-up", 900, 580)
{
    for (int i = 0; i < ui.map.numProfiles(); ++i) profileBox.addItem (ui.map.profile (i).name, i + 1);
    profileBox.setSelectedId (ui.map.currentProfile() + 1, juce::dontSendNotification);
    profileBox.onChange = [this] { ui.map.setProfile (profileBox.getSelectedId() - 1); step = 0; message.clear(); repaint(); };
    anyChannel.setToggleState (ui.map.padsAnyChannel(), juce::dontSendNotification);
    anyChannel.onClick = [this] { ui.map.setPadsAnyChannel (anyChannel.getToggleState()); ui.proc.saveGlobalSoon(); };
    startButton.onClick = [this] { padTop = padBottom = knobCC = lowKey = -1; startStep (1); };
    skipButton.onClick = [this] { if (step >= 1 && step <= 4) startStep (step + 1); };
    resetButton.onClick = [this]
    {
        ui.map.cancelRawCapture();
        ui.map.setProfile (0);
        profileBox.setSelectedId (1, juce::dontSendNotification);
        step = 0;
        message = "Back to the built-in M-VAVE SMK-25 mapping.";
        repaint();
    };
    midiPort.setToggleState (ui.proc.midiPortEnabled(), juce::dontSendNotification);
    midiPort.onClick = [this] { ui.proc.setMidiPortEnabled (midiPort.getToggleState()); };
    for (auto* c : std::initializer_list<juce::Component*> { &profileBox, &anyChannel, &startButton, &skipButton, &resetButton })
        addAndMakeVisible (c);
    addChildComponent (midiPort);
    midiPort.setVisible (ui.proc.canHaveMidiPort());
    skipButton.setVisible (false);
}

SetupPanel::~SetupPanel() { ui.map.cancelRawCapture(); }

void SetupPanel::layoutPanel (juce::Rectangle<int> p)
{
    profileBox.setBounds (p.getX() + 28, p.getY() + 104, 300, 32);
    anyChannel.setBounds (p.getX() + 28, p.getY() + 214, 420, 28);
    textArea = { p.getX() + 28, p.getY() + 262, 420, 236 };
    startButton.setBounds (p.getX() + 28, p.getBottom() - 54, 150, 36);
    skipButton.setBounds (p.getX() + 186, p.getBottom() - 54, 110, 36);
    resetButton.setBounds (p.getX() + 304, p.getBottom() - 54, 176, 36);
    diagram = { p.getX() + 470, p.getY() + 84, p.getWidth() - 498, 330 };
    midiPort.setBounds (diagram.getX(), diagram.getBottom() + 12, diagram.getWidth(), 28);
}

void SetupPanel::startStep (int s)
{
    step = s;
    ui.map.cancelRawCapture();
    switch (step)
    {
        case 1: ui.map.beginRawCapture (true); break;
        case 2: ui.map.beginRawCapture (true); break;
        case 3: ui.map.beginRawCapture (false); break;
        case 4: ui.engine.status.lastKey.store (-1); break;
        default: finish(); break;
    }
    skipButton.setVisible (step >= 1 && step <= 4);
    repaint();
}

void SetupPanel::finish()
{
    step = 5;
    skipButton.setVisible (false);
    if (padTop >= 0 && padBottom < 0) padBottom = padTop - 4 >= 0 ? padTop - 4 : padTop + 4;
    if (padTop >= 0 || knobCC >= 0)
    {
        if (padTop < 0)
        {
            // keep the pads of the profile that was active
            const auto* a = ui.map.findBinding (cmap::Dst::Pad, 0);
            const auto* b = ui.map.findBinding (cmap::Dst::Pad, 4);
            if (a != nullptr && b != nullptr) { padTop = a->number; padBottom = b->number; padCh = a->channel; }
        }
        if (knobCC < 0)
            if (const auto* k = ui.map.findBinding (cmap::Dst::Target, knobTargetForSlot (0))) { knobCC = k->number; knobCh = k->channel; }
        ui.map.applyQuickLayout (padCh, padTop, padBottom, knobCh, knobCC);
        profileBox.setSelectedId (ui.map.currentProfile() + 1, juce::dontSendNotification);
    }
    if (lowKey >= 0) ui.proc.setParam (chd::P_ZONE_LOW, (float) lowKey);
    ui.proc.saveGlobalSoon();

    message = "Done.";
    if (padTop >= 0)  message << "  Pads start at note " << padTop << " / " << padBottom << " on channel " << padCh << ".";
    if (knobCC >= 0)  message << "  Knobs start at CC " << knobCC << ".";
    if (lowKey >= 0)  message << "  The chord zone starts at " << juce::String (chd::noteNameWithOctave (lowKey, nullptr)) << ".";
    repaint();
}

void SetupPanel::tick()
{
    int ch = 0, num = 0;
    if ((step == 1 || step == 2 || step == 3) && ui.map.pollRawCapture (ch, num))
    {
        if (step == 1)      { padCh = ch; padTop = num; }
        else if (step == 2) { padBottom = num; }
        else                { knobCh = 0; knobCC = num; }
        startStep (step + 1);
    }
    else if (step == 4)
    {
        const int k = ui.engine.status.lastKey.load();
        if (k >= 0) { lowKey = k; startStep (5); }
    }
    if (midiPort.getToggleState() != ui.proc.midiPortEnabled())
        midiPort.setToggleState (ui.proc.midiPortEnabled(), juce::dontSendNotification);
    repaint (panel);
}

void SetupPanel::paintPanel (juce::Graphics& g, juce::Rectangle<int> p)
{
    g.setFont (look::label (13.0f, true));
    g.setColour (look::brass);
    g.drawText ("KEYBOARD PROFILE", p.getX() + 30, p.getY() + 78, 300, 16, juce::Justification::centredLeft);

    g.setFont (look::text (14.0f));
    g.setColour (look::ivoryDim);
    g.drawFittedText (ui.map.profile (ui.map.currentProfile()).hint, p.getX() + 28, p.getY() + 142, 420, 40, juce::Justification::topLeft, 2);
    g.setColour (look::muted);
    g.drawFittedText (ui.proc.isStandalone() ? "Detected: " + ui.proc.controllerStatus()
                                             : juce::String ("Inside a DAW the keyboard reaches Chordilius through the track's MIDI input."),
                      p.getX() + 28, p.getY() + 182, 420, 22, juce::Justification::topLeft, 1);

    // ---- instructions
    juce::String head, body;
    switch (step)
    {
        case 1: head = "Step 1 of 4";  body = "Press PAD 1 - the top-left pad."; break;
        case 2: head = "Step 2 of 4";  body = "Press PAD 5 - the pad right below it."; break;
        case 3: head = "Step 3 of 4";  body = "Turn KNOB 1 - the top-left knob."; break;
        case 4: head = "Step 4 of 4";  body = "Press the LOWEST KEY of the keyboard."; break;
        case 5: head = "Finished";     body = message; break;
        default:
            head = "If something does not respond";
            body = message.isNotEmpty() ? message
                 : juce::String ("The built-in mapping assumes the keyboard's factory preset. If a pad or knob does nothing, run the quick set-up: "
                                 "four touches and Chordilius learns your keyboard. On the M-VAVE keep SC/CH (smart chord) and ARP switched off, "
                                 "so it sends plain notes.");
            break;
    }
    g.setFont (look::label (13.0f, true));
    g.setColour (step >= 1 && step <= 4 ? look::amber : look::brass);
    g.drawText (head.toUpperCase(), textArea.withHeight (16), juce::Justification::centredLeft);
    g.setFont (look::text (step >= 1 && step <= 4 ? 24.0f : 15.0f, step >= 1 && step <= 4));
    g.setColour (look::ivory);
    g.drawFittedText (body, textArea.withTrimmedTop (22).withHeight (120), juce::Justification::topLeft, 6);

    g.setFont (look::label (12.0f, true));
    g.setColour (look::muted);
    g.drawText ("LAST MIDI MESSAGE RECEIVED", textArea.getX(), textArea.getBottom() - 44, 300, 14, juce::Justification::centredLeft);
    g.setFont (look::mono (14.0f));
    g.setColour (look::mint);
    g.drawText (ui.proc.lastMidiText(), textArea.getX(), textArea.getBottom() - 28, textArea.getWidth(), 20, juce::Justification::centredLeft);

    if (midiPort.isVisible())
    {
        g.setFont (look::text (13.0f));
        g.setColour (ui.proc.midiOutPaused() ? look::amber : look::muted);
        g.drawFittedText (ui.proc.midiOutPaused() ? juce::String ("A MIDI loop was detected, so the MIDI output is paused until Chordilius is restarted.")
                                                  : juce::String ("They get a MIDI input named Chordilius: what you hear on channel 1, bass on 2, whole chords on 3, drums on 4."),
                          midiPort.getX() + 2, midiPort.getBottom() + 2, midiPort.getWidth() - 4, 34, juce::Justification::topLeft, 2);
    }

    // ---- schematic of a pad keyboard: what to touch, and what each control does
    const auto d = diagram.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRoundedRectangle (d, 12.0f);
    g.setColour (look::brass.withAlpha (0.4f));
    g.drawRoundedRectangle (d, 12.0f, 1.0f);

    const float kw = 40.0f, pwid = 46.0f;
    const juce::Point<float> knob0 (d.getX() + 34.0f, d.getY() + 66.0f), pad0 (d.getX() + 212.0f, d.getY() + 28.0f);
    static const char* knobLabel[8] = { "Sound", "Perform", "FX", "Key", "Bass", "Loop", "BPM", "Voicing" };
    g.setFont (look::label (10.5f, true));
    for (int i = 0; i < 8; ++i)
    {
        const juce::Point<float> c (knob0.x + (float) (i % 4) * kw, knob0.y + (float) (i / 4) * 66.0f);
        const bool hot = step == 3 && i == 0;
        look::drawKnob (g, c, 12.0f, 0.5f, hot);
        if (hot) { g.setColour (look::amber.withAlpha (0.35f + 0.5f * ui.pulse)); g.drawEllipse (c.x - 20.0f, c.y - 20.0f, 40.0f, 40.0f, 2.5f); }
        g.setColour (look::ivoryDim);
        g.drawText (knobLabel[i], juce::Rectangle<float> (c.x - 24.0f, c.y + 20.0f, 48.0f, 12.0f), juce::Justification::centred);
    }
    for (int i = 0; i < 8; ++i)
    {
        const juce::Rectangle<float> r (pad0.x + (float) (i % 4) * (pwid + 6.0f), pad0.y + (float) (i / 4) * (pwid + 6.0f), pwid, pwid);
        const bool hot = (step == 1 && i == 0) || (step == 2 && i == 4);
        look::drawPad (g, r, hot ? look::amber : (i < 4 ? look::teal : look::amber), hot ? 0.4f + 0.6f * ui.pulse : 0.0f, false);
        g.setColour (juce::Colour (0xff17302a));
        g.setFont (look::text (14.0f, true));
        g.drawText (chd::padName (i), r, juce::Justification::centred);
    }
    g.setFont (look::label (11.0f, true));
    g.setColour (look::muted);
    g.drawText ("KNOBS (KNOB-B = second row of dials)", juce::Rectangle<float> (d.getX() + 14.0f, d.getY() + 12.0f, 190.0f, 12.0f), juce::Justification::centredLeft);
    g.drawText ("PADS (PAD-B = drums)", juce::Rectangle<float> (pad0.x, d.getY() + 12.0f, 200.0f, 12.0f), juce::Justification::centredLeft);

    // keys
    const float ky = d.getY() + 208.0f, kh = 62.0f, wk = (d.getWidth() - 28.0f) / 15.0f;
    for (int i = 0; i < 15; ++i)
    {
        const juce::Rectangle<float> r (d.getX() + 14.0f + (float) i * wk, ky, wk - 1.5f, kh);
        const bool zone = i < 7;
        const bool hot = step == 4 && i == 0;
        g.setColour (hot ? look::amber.withAlpha (0.5f + 0.5f * ui.pulse) : (zone ? juce::Colour (0xfff4eedd) : juce::Colour (0xffcfc8b4)));
        g.fillRoundedRectangle (r, 2.5f);
    }
    for (int i = 0; i < 14; ++i)
    {
        const int m = i % 7;
        if (m == 2 || m == 6) continue;
        g.setColour (juce::Colour (0xff151515));
        g.fillRoundedRectangle (d.getX() + 14.0f + (float) (i + 1) * wk - wk * 0.3f, ky, wk * 0.6f, kh * 0.6f, 2.0f);
    }
    g.setColour (look::brass);
    g.fillRect (d.getX() + 14.0f, ky - 7.0f, wk * 7.0f - 1.5f, 3.0f);
    g.setFont (look::label (11.0f, true));
    g.setColour (look::brassLight);
    g.drawText ("CHORD ZONE: one key = chord root", juce::Rectangle<float> (d.getX() + 14.0f, ky + kh + 6.0f, 220.0f, 12.0f), juce::Justification::centredLeft);
    g.setColour (look::muted);
    g.drawText ("other keys = melody", juce::Rectangle<float> (d.getRight() - 150.0f, ky + kh + 6.0f, 136.0f, 12.0f), juce::Justification::centredRight);
    g.drawText ("PLAY / STOP / REC buttons = looper", juce::Rectangle<float> (d.getX() + 14.0f, d.getBottom() - 22.0f, d.getWidth() - 28.0f, 12.0f), juce::Justification::centredLeft);
}
