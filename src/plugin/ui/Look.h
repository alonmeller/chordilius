// Colours, fonts and drawing helpers shared by the whole interface.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace look
{
// ---- palette
const juce::Colour panelTop     { 0xff123029 };
const juce::Colour panelBottom  { 0xff0b1d19 };
const juce::Colour panelLine    { 0xff1d4038 };
const juce::Colour woodLight    { 0xff6b4425 };
const juce::Colour woodDark     { 0xff3a2212 };
const juce::Colour brass        { 0xffd4a54a };
const juce::Colour brassLight   { 0xfff3d58a };
const juce::Colour brassDark    { 0xff8c6a27 };
const juce::Colour ivory        { 0xffede6d3 };
const juce::Colour ivoryDim     { 0xffa9b8ad };
const juce::Colour muted        { 0xff6f8c80 };
const juce::Colour glass        { 0xff06120f };
const juce::Colour glassEdge    { 0xff0e2620 };
const juce::Colour mint         { 0xff9ff0cf };
const juce::Colour teal         { 0xff3ee6b5 };
const juce::Colour amber        { 0xffffc857 };
const juce::Colour coral        { 0xffff7a66 };
const juce::Colour red          { 0xffff5a4d };

// ---- fonts (embedded, so the interface looks the same everywhere)
juce::Font logo (float height);
juce::Font label (float height, bool bold = false);     // condensed caps for legends
juce::Font text (float height, bool bold = false);      // chord names and values
juce::Font mono (float height);

// ---- drawing helpers
void drawPanel (juce::Graphics& g, juce::Rectangle<float> area);
void drawWood (juce::Graphics& g, juce::Rectangle<float> area);
void drawGlass (juce::Graphics& g, juce::Rectangle<float> area, float radius);
void drawKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float norm, bool highlighted);
void drawPad (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour glow, float amount, bool pressed);
void drawPill (juce::Graphics& g, juce::Rectangle<float> area, bool lit, juce::Colour litColour, bool down);
void drawLed (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour, bool on);
void drawMapTag (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& text, bool learning, float pulse);

/** Menus, combo boxes and alert windows in the house style. */
class Style : public juce::LookAndFeel_V4
{
public:
    Style();
    juce::Font getPopupMenuFont() override                             { return text (16.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override              { return text (15.0f); }
    juce::Font getLabelFont (juce::Label&) override                    { return text (15.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override     { return label (15.0f, true); }
    juce::Font getAlertWindowTitleFont() override                      { return text (19.0f, true); }
    juce::Font getAlertWindowMessageFont() override                    { return text (15.0f); }
    juce::Font getAlertWindowFont() override                           { return text (15.0f); }
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};
} // namespace look
