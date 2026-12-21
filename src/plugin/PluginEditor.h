#pragma once

#include "PluginProcessor.h"
#include "ui/Look.h"

class ChordiliusEditor;

/** Things every widget needs. */
struct Ui
{
    ChordiliusProcessor& proc;
    chd::Engine& engine;
    MidiMap& map;
    ChordiliusEditor& editor;
    bool  mapMode = false;
    float pulse = 0.0f;         // 0..1 breathing value for blinking elements
};

//==============================================================================
class Knob final : public juce::Component
{
public:
    Knob (Ui& ui, int slot);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void refresh();
    int target() const { return targetId; }
private:
    Ui& ui;
    int slot, targetId;
    float norm = -1.0f, startNorm = 0.0f, wheelAcc = 0.0f;
    juce::String valueText;
    bool dragging = false, moved = false;
};

class PadButton final : public juce::Component
{
public:
    PadButton (Ui& ui, int pad);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh();
private:
    Ui& ui;
    int pad;
    bool down = false, drumMode = false, active = false;
    float glow = 0.0f;
    int lastFlash = 0;
};

class Pill final : public juce::Component
{
public:
    Pill (Ui& ui, const juce::String& text, juce::Colour litColour, int mapAction,
          std::function<void()> onClick, std::function<bool()> isLit);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh();
    std::function<bool()> blink;
    std::function<juce::String()> dynamicText;
private:
    Ui& ui;
    juce::String text;
    juce::Colour colour;
    int action;
    std::function<void()> click;
    std::function<bool()> lit;
    bool down = false, lastLit = false, lastBlink = false;
};

class DisplayPanel final : public juce::Component
{
public:
    explicit DisplayPanel (Ui& ui);
    void paint (juce::Graphics&) override;
    void showMessage (const juce::String& title, const juce::String& value);
    void clearMessage() { msgTicks = 0; }
    void tick();
private:
    void paintHeader (juce::Graphics&, juce::Rectangle<float>);
    void paintScope (juce::Graphics&, juce::Rectangle<float>);
    void paintRange (juce::Graphics&, juce::Rectangle<float>);
    void paintStatus (juce::Graphics&, juce::Rectangle<float>);
    Ui& ui;
    juce::String msgTitle, msgValue;
    int msgTicks = 0;
    juce::String heldChord;
    int heldTicks = 0, lastSerial = 0;
};

class KeyboardStrip final : public juce::Component
{
public:
    explicit KeyboardStrip (Ui& ui);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh();
private:
    int noteAt (juce::Point<float> p) const;
    juce::Rectangle<float> keyRect (int note) const;
    Ui& ui;
    static constexpr int low = 36, high = 96;
    uint32_t lit[4] {};
    int bassNote = -1, mouseNote = -1, zoneLow = 48, zoneMode = 0;
    bool draggingZone = false;
    int numWhite = 36;
};

class SettingsPanel;
class SetupPanel;

//==============================================================================
class ChordiliusEditor final : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    explicit ChordiliusEditor (ChordiliusProcessor&);
    ~ChordiliusEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;

    void showTargetMenu (int target, juce::Component& anchor);
    void showSoundMenu (juce::Component& anchor);
    void showLoopMenu (bool save, juce::Component& anchor);
    void toast (const juce::String& title, const juce::String& value);
    void closeOverlay();
    void openSetup();
    void openSettings();
    /** Used by the self-test / screenshot tool. */
    void applyScenario (const juce::String& name);

    static constexpr int baseW = 1180, baseH = 720;

private:
    class Canvas;
    void timerCallback() override;
    void layout();
    void promptSaveUserSound();

    ChordiliusProcessor& proc;
    look::Style style;
    Ui ui;
    std::unique_ptr<Canvas> canvas;
    std::unique_ptr<DisplayPanel> display;
    std::unique_ptr<KeyboardStrip> keyboard;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<PadButton> pads;
    juce::OwnedArray<Pill> pills;
    std::vector<juce::Rectangle<int>> pillAreas;
    std::unique_ptr<Pill> soundPrev, soundNext, soundName, mapButton, setupButton, settingsButton, bluetoothButton;
    std::unique_ptr<juce::Component> overlay;
    juce::Component::SafePointer<juce::AlertWindow> alert;

    int lastActivity = 0;
    juce::uint32 lastActivityMs = 0;
    juce::String targetCache[chd::kNumTargets];
    int lastSound = -1, lastProfile = -1;
    float phase = 0.0f;

    // computer keyboard
    struct QwertyKey { int value = 0; int altCode = 0; };   // note or -(pad + 1); second key code to poll
    std::map<int, QwertyKey> qwertyDown;                    // key code -> what it is holding
    int qwertyOctave = 0;
    bool hebrewLayout = false;                              // the last letter typed came from a Hebrew layout

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordiliusEditor)
};
