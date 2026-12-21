// Full-window panels: options and controller set-up.
#pragma once

#include "../PluginEditor.h"

class OverlayBase : public juce::Component
{
public:
    OverlayBase (Ui& u, const juce::String& titleText, int panelW, int panelH);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void resized() override;
    virtual void tick() {}
protected:
    virtual void layoutPanel (juce::Rectangle<int>) {}
    virtual void paintPanel (juce::Graphics&, juce::Rectangle<int>) {}
    Ui& ui;
    juce::String title;
    int pw, ph;
    juce::Rectangle<int> panel;
    juce::TextButton closeButton { "CLOSE" };
};

class SettingsPanel final : public OverlayBase
{
public:
    explicit SettingsPanel (Ui& u);
    void tick() override;
private:
    void layoutPanel (juce::Rectangle<int>) override;
    void paintPanel (juce::Graphics&, juce::Rectangle<int>) override;
    struct Row { int param = 0; int column = 0; std::unique_ptr<juce::Label> label; std::unique_ptr<juce::ComboBox> box; };
    struct Fader { int param = 0; std::unique_ptr<juce::Label> label; std::unique_ptr<juce::Slider> slider; };
    std::vector<Row> rows;
    std::vector<Fader> faders;
    void addRow (int column, int param);
};

class SetupPanel final : public OverlayBase
{
public:
    explicit SetupPanel (Ui& u);
    ~SetupPanel() override;
    void tick() override;
private:
    void layoutPanel (juce::Rectangle<int>) override;
    void paintPanel (juce::Graphics&, juce::Rectangle<int>) override;
    void startStep (int s);
    void finish();
    juce::ComboBox profileBox;
    juce::ToggleButton anyChannel { "All pads, drum pads too, listen on every MIDI channel" };
    juce::ToggleButton midiPort { "Send what I play to other music apps as MIDI" };
    juce::TextButton startButton { "QUICK SET-UP" }, skipButton { "SKIP STEP" }, resetButton { "BUILT-IN MAPPING" };
    int step = 0;                 // 0 idle, 1..4 running, 5 done
    int padCh = 10, padTop = -1, padBottom = -1, knobCh = 0, knobCC = -1, lowKey = -1;
    juce::String message;
    juce::Rectangle<int> diagram, textArea;
};
