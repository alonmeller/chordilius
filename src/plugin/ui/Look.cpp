#include "Look.h"
#include "ChordiliusData.h"

namespace look
{
namespace
{
struct Faces
{
    juce::Typeface::Ptr logo, labelMed, labelBold, textMed, textBold, mono;
    Faces()
    {
        auto load = [] (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); };
        logo      = load (ChordiliusData::DMSerifDisplayItalic_ttf, ChordiliusData::DMSerifDisplayItalic_ttfSize);
        labelMed  = load (ChordiliusData::BarlowSemiCondensedMedium_ttf, ChordiliusData::BarlowSemiCondensedMedium_ttfSize);
        labelBold = load (ChordiliusData::BarlowSemiCondensedSemiBold_ttf, ChordiliusData::BarlowSemiCondensedSemiBold_ttfSize);
        textMed   = load (ChordiliusData::BarlowMedium_ttf, ChordiliusData::BarlowMedium_ttfSize);
        textBold  = load (ChordiliusData::BarlowSemiBold_ttf, ChordiliusData::BarlowSemiBold_ttfSize);
        mono      = load (ChordiliusData::ShareTechMonoRegular_ttf, ChordiliusData::ShareTechMonoRegular_ttfSize);
    }
};

Faces& faces()
{
    static Faces f;
    return f;
}

juce::Font make (const juce::Typeface::Ptr& face, float height)
{
    return juce::Font (juce::FontOptions (face).withHeight (height));
}
} // namespace

juce::Font logo (float h)             { return make (faces().logo, h); }
juce::Font label (float h, bool bold) { return make (bold ? faces().labelBold : faces().labelMed, h); }
juce::Font text (float h, bool bold)  { return make (bold ? faces().textBold : faces().textMed, h); }
juce::Font mono (float h)             { return make (faces().mono, h); }

//------------------------------------------------------------------------------
void drawPanel (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setGradientFill (juce::ColourGradient (panelTop, area.getCentreX(), area.getY(), panelBottom, area.getCentreX(), area.getBottom(), false));
    g.fillRect (area);

    // soft vignette and a hint of enamel sheen
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.055f), area.getX() + area.getWidth() * 0.25f, area.getY(),
                                juce::Colours::transparentWhite, area.getX() + area.getWidth() * 0.55f, area.getY() + area.getHeight() * 0.6f, true);
    g.setGradientFill (sheen);
    g.fillRect (area);
    juce::ColourGradient shade (juce::Colours::transparentBlack, area.getCentreX(), area.getCentreY(),
                                juce::Colours::black.withAlpha (0.30f), area.getX(), area.getBottom(), true);
    g.setGradientFill (shade);
    g.fillRect (area);
}

void drawWood (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setGradientFill (juce::ColourGradient (woodLight, area.getX(), area.getY(), woodDark, area.getRight(), area.getBottom(), false));
    g.fillRect (area);
    juce::Random rnd (int (area.getX()) * 131 + 7);
    for (int i = 0; i < 26; ++i)                       // grain
    {
        const float x = area.getX() + rnd.nextFloat() * area.getWidth();
        const float w = 0.6f + rnd.nextFloat() * 1.4f;
        g.setColour ((rnd.nextBool() ? juce::Colours::black : woodLight.brighter (0.4f)).withAlpha (0.05f + rnd.nextFloat() * 0.10f));
        juce::Path p;
        p.startNewSubPath (x, area.getY());
        p.cubicTo (x + rnd.nextFloat() * 5.0f - 2.5f, area.getY() + area.getHeight() * 0.33f,
                   x + rnd.nextFloat() * 5.0f - 2.5f, area.getY() + area.getHeight() * 0.66f,
                   x + rnd.nextFloat() * 3.0f - 1.5f, area.getBottom());
        g.strokePath (p, juce::PathStrokeType (w));
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.10f), area.getX(), 0.0f,
                                             juce::Colours::black.withAlpha (0.25f), area.getRight(), 0.0f, false));
    g.fillRect (area);
}

void drawGlass (juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (area.expanded (2.0f).translated (0.0f, 1.5f), radius + 2.0f);
    g.setGradientFill (juce::ColourGradient (glass, area.getX(), area.getY(), glassEdge, area.getX(), area.getBottom(), false));
    g.fillRoundedRectangle (area, radius);
    juce::ColourGradient glow (teal.withAlpha (0.07f), area.getCentreX(), area.getCentreY(),
                               juce::Colours::transparentBlack, area.getX(), area.getY(), true);
    g.setGradientFill (glow);
    g.fillRoundedRectangle (area, radius);
    g.setGradientFill (juce::ColourGradient (brassDark.withAlpha (0.9f), area.getX(), area.getY(),
                                             brassLight.withAlpha (0.55f), area.getRight(), area.getBottom(), false));
    g.drawRoundedRectangle (area.reduced (0.6f), radius, 1.3f);
    juce::Path shine;                                   // a faint reflection across the top
    shine.addRoundedRectangle (area.getX() + 3.0f, area.getY() + 3.0f, area.getWidth() - 6.0f, area.getHeight() * 0.42f, radius - 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.045f), 0.0f, area.getY(),
                                             juce::Colours::transparentWhite, 0.0f, area.getY() + area.getHeight() * 0.42f, false));
    g.fillPath (shine);
}

void drawKnob (juce::Graphics& g, juce::Point<float> c, float r, float norm, bool highlighted)
{
    const float start = juce::MathConstants<float>::pi * 1.22f, end = juce::MathConstants<float>::pi * 2.78f;
    const float angle = start + juce::jlimit (0.0f, 1.0f, norm) * (end - start);

    // value arc
    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r + 6.5f, r + 6.5f, 0.0f, start, end, true);
    value.addCentredArc (c.x, c.y, r + 6.5f, r + 6.5f, 0.0f, start, angle, true);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.strokePath (track, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (highlighted ? amber : mint.withAlpha (0.9f));
    g.strokePath (value, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // shadow, brass rim, dark cap
    g.setColour (juce::Colours::black.withAlpha (0.40f));
    g.fillEllipse (c.x - r - 1.0f, c.y - r + 2.5f, 2.0f * r + 2.0f, 2.0f * r + 2.0f);
    g.setGradientFill (juce::ColourGradient (brassLight, c.x - r * 0.6f, c.y - r, brassDark, c.x + r * 0.6f, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
    const float ir = r * 0.80f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1e463c), c.x - ir * 0.5f, c.y - ir, juce::Colour (0xff0a1a16), c.x + ir * 0.4f, c.y + ir, false));
    g.fillEllipse (c.x - ir, c.y - ir, 2.0f * ir, 2.0f * ir);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (c.x - ir + 0.8f, c.y - ir + 0.8f, 2.0f * ir - 1.6f, 2.0f * ir - 1.6f, 1.0f);

    // pointer
    const juce::Point<float> a (c.x + std::sin (angle) * ir * 0.30f, c.y - std::cos (angle) * ir * 0.30f);
    const juce::Point<float> b (c.x + std::sin (angle) * ir * 0.88f, c.y - std::cos (angle) * ir * 0.88f);
    g.setColour (ivory);
    g.drawLine ({ a, b }, 2.6f);
}

void drawPad (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour glow, float amount, bool pressed)
{
    const float radius = 13.0f;
    if (amount > 0.01f)                                 // halo
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (glow.withAlpha (0.05f * amount * (float) (5 - i)));
            g.fillRoundedRectangle (area.expanded ((float) i * 3.0f), radius + (float) i * 3.0f);
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (area.translated (0.0f, pressed ? 1.0f : 3.0f), radius);

    auto face = area.translated (0.0f, pressed ? 1.5f : 0.0f);
    const auto top = juce::Colour (0xfff4eedd), bottom = juce::Colour (0xffcfc6ae);
    g.setGradientFill (juce::ColourGradient (top.interpolatedWith (glow.brighter (0.6f), amount * 0.55f), face.getX(), face.getY(),
                                             bottom.interpolatedWith (glow, amount * 0.75f), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, radius);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawRoundedRectangle (face.reduced (1.2f), radius - 1.0f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.drawRoundedRectangle (face.reduced (0.4f), radius, 0.9f);
}

void drawPill (juce::Graphics& g, juce::Rectangle<float> area, bool lit, juce::Colour litColour, bool down)
{
    const float r = juce::jmin (9.0f, area.getHeight() * 0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (area.translated (0.0f, down ? 0.5f : 2.0f), r);
    auto face = area.translated (0.0f, down ? 1.0f : 0.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d463c), face.getX(), face.getY(), juce::Colour (0xff0f2a24), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, r);
    if (lit)
    {
        g.setColour (litColour.withAlpha (0.20f));
        g.fillRoundedRectangle (face, r);
    }
    g.setColour (lit ? litColour : brass.withAlpha (0.55f));
    g.drawRoundedRectangle (face.reduced (0.7f), r, lit ? 1.6f : 1.1f);
}

void drawLed (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool on)
{
    if (on)
    {
        g.setColour (colour.withAlpha (0.25f));
        g.fillEllipse (c.x - r * 2.2f, c.y - r * 2.2f, r * 4.4f, r * 4.4f);
    }
    g.setColour (on ? colour : juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.5f : 0.08f));
    g.fillEllipse (c.x - r * 0.45f, c.y - r * 0.6f, r * 0.7f, r * 0.55f);
}

void drawMapTag (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& t, bool learning, float pulse)
{
    const auto fill = learning ? amber.withAlpha (0.55f + 0.4f * pulse) : juce::Colour (0xe0101f1b);
    g.setColour (fill);
    g.fillRoundedRectangle (area, 5.0f);
    g.setColour (learning ? juce::Colours::black : brassLight);
    g.drawRoundedRectangle (area.reduced (0.5f), 5.0f, 1.0f);
    g.setFont (mono (11.5f));
    g.drawFittedText (learning ? juce::String ("move a control") : (t.isEmpty() ? juce::String ("click to map") : t),
                      area.toNearestInt().reduced (3, 0), juce::Justification::centred, 1, 0.8f);
}

//------------------------------------------------------------------------------
Style::Style()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d231e));
    setColour (juce::PopupMenu::textColourId, ivory);
    setColour (juce::PopupMenu::headerTextColourId, brass);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff1f5145));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0d231e));
    setColour (juce::ComboBox::textColourId, ivory);
    setColour (juce::ComboBox::outlineColourId, brass.withAlpha (0.5f));
    setColour (juce::ComboBox::arrowColourId, brass);
    setColour (juce::Label::textColourId, ivory);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff17392f));
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff23604f));
    setColour (juce::TextButton::textColourOffId, ivory);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, ivory);
    setColour (juce::ToggleButton::tickColourId, teal);
    setColour (juce::ToggleButton::tickDisabledColourId, muted);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff10261f));
    setColour (juce::AlertWindow::textColourId, ivory);
    setColour (juce::AlertWindow::outlineColourId, brass);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff081612));
    setColour (juce::TextEditor::textColourId, ivory);
    setColour (juce::TextEditor::outlineColourId, brass.withAlpha (0.5f));
    setColour (juce::TextEditor::focusedOutlineColourId, brass);
    setColour (juce::TextEditor::highlightColourId, teal.withAlpha (0.35f));
    setColour (juce::ScrollBar::thumbColourId, brass.withAlpha (0.6f));
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff10261f));
    setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0d231e));
    setColour (juce::ListBox::textColourId, ivory);
    setColour (juce::Slider::thumbColourId, brass);
    setColour (juce::Slider::trackColourId, teal.withAlpha (0.6f));
    setColour (juce::Slider::backgroundColourId, juce::Colour (0xff081612));
}

void Style::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (area, 6.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (area, 6.0f, 1.0f);
    juce::Path arrow;
    const float cx = (float) width - 14.0f, cy = (float) height * 0.5f;
    arrow.addTriangle (cx - 4.5f, cy - 2.5f, cx + 4.5f, cy - 2.5f, cx, cy + 3.5f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

void Style::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    const auto area = b.getLocalBounds().toFloat().reduced (1.0f);
    drawPill (g, area, b.getToggleState() || highlighted, b.getToggleState() ? teal : brass, down);
}

void Style::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const float h = (float) b.getHeight();
    const juce::Rectangle<float> box (2.0f, h * 0.5f - 9.0f, 34.0f, 18.0f);
    g.setColour (b.getToggleState() ? teal.withAlpha (0.35f) : juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (box, 9.0f);
    g.setColour (b.getToggleState() ? teal : brass.withAlpha (0.5f));
    g.drawRoundedRectangle (box, 9.0f, 1.1f);
    g.setColour (b.getToggleState() ? juce::Colours::white : ivoryDim);
    g.fillEllipse (b.getToggleState() ? box.getRight() - 16.0f : box.getX() + 2.0f, box.getY() + 2.0f, 14.0f, 14.0f);
    g.setColour (ivory);
    g.setFont (text (15.0f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft (44), juce::Justification::centredLeft, 1);
}
} // namespace look
