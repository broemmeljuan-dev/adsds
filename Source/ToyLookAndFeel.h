#pragma once

#include <JuceHeader.h>

//==============================================================================
// Paleta: juguetería de noche, colores apagados y polvorientos
//==============================================================================
namespace toy
{
    // fondos y textos
    inline const juce::Colour bgTop    { 0xff1b1727 };
    inline const juce::Colour bgBottom { 0xff2c2438 };
    inline const juce::Colour panel    { 0xff241f31 };
    inline const juce::Colour ink      { 0xff15111d };   // casi negro violáceo (contornos, íconos)
    inline const juce::Colour text     { 0xffe3dccf };   // marfil (textos)
    inline const juce::Colour dim      { 0xff948da1 };   // textos secundarios
    inline const juce::Colour cream    { 0xffcdc4b3 };   // teclas blancas

    // acentos apagados
    inline const juce::Colour red      { 0xffb5646f };   // rosa viejo
    inline const juce::Colour orange   { 0xffc08a5a };   // arcilla
    inline const juce::Colour yellow   { 0xffc9b26a };   // mostaza
    inline const juce::Colour green    { 0xff7a9f84 };   // salvia
    inline const juce::Colour teal     { 0xff5b9a9a };   // verde agua
    inline const juce::Colour blue     { 0xff6a86b0 };   // azul pizarra
    inline const juce::Colour purple   { 0xff8a74a8 };   // malva
    inline const juce::Colour pink     { 0xffb0708f };   // ciruela

    inline juce::Font font (float size)
    {
        return juce::Font (juce::FontOptions (size, juce::Font::bold));
    }

    inline juce::Colour rainbow (int i)
    {
        static const juce::Colour c[] = { red, orange, yellow, green, blue, purple, pink };
        return c[(size_t) (i % 7)];
    }
}

//==============================================================================
class ToyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ToyLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, toy::text);
        setColour (juce::Slider::textBoxBackgroundColourId, toy::ink.withAlpha (0.75f));
        setColour (juce::Slider::textBoxOutlineColourId, toy::dim.withAlpha (0.35f));
        setColour (juce::Slider::thumbColourId, toy::yellow);
        setColour (juce::Slider::trackColourId, toy::blue);
        setColour (juce::Slider::backgroundColourId, toy::ink);
        setColour (juce::Label::textColourId, toy::text);
    }

    // --- Perillas: botones gordos de plástico mate ----------------------------
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const auto colour = s.findColour (juce::Slider::rotarySliderFillColourId);
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float r  = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto  c  = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c.translated (0.0f, 4.0f)));

        const float ringW = juce::jmax (5.0f, r * 0.16f);
        const float ringR = r - ringW * 0.5f;

        juce::Path track;
        track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, endAngle, true);
        g.setColour (toy::ink);
        g.strokePath (track, juce::PathStrokeType (ringW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (pos > 0.001f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, startAngle, angle, true);
            g.setColour (colour);
            g.strokePath (val, juce::PathStrokeType (ringW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float br = r * 0.66f;
        auto body = juce::Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (c);

        g.setColour (colour.darker (0.7f));
        g.fillEllipse (body.translated (0.0f, 3.0f));

        g.setGradientFill (juce::ColourGradient (colour.brighter (0.25f), body.getX(), body.getY(),
                                                 colour.darker (0.3f), body.getRight(), body.getBottom(), false));
        g.fillEllipse (body);

        g.setColour (colour.darker (0.65f));
        g.drawEllipse (body, 2.0f);

        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.fillEllipse (juce::Rectangle<float> (br * 0.55f, br * 0.32f).withCentre ({ c.x - br * 0.32f, c.y - br * 0.5f }));

        const float s0 = std::sin (angle), c0 = -std::cos (angle);
        const juce::Point<float> p1 (c.x + s0 * br * 0.25f, c.y + c0 * br * 0.25f);
        const juce::Point<float> p2 (c.x + s0 * br * 0.82f, c.y + c0 * br * 0.82f);
        g.setColour (toy::ink.withAlpha (0.7f));
        g.drawLine ({ p1, p2 }, 6.0f);
        g.setColour (toy::text);
        g.drawLine ({ p1, p2 }, 3.5f);
    }

    // --- Botones: bloques con relieve ------------------------------------------
    juce::Rectangle<float> faceFor (juce::Button& b) const
    {
        auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        r.removeFromBottom (5.0f);
        const bool pressed = b.getToggleState() || b.isDown();
        return pressed ? r.translated (0.0f, 4.0f) : r;
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool) override
    {
        auto face = faceFor (b);
        auto base = b.findColour (juce::TextButton::buttonColourId);
        if (over && ! b.getToggleState())
            base = base.brighter (0.12f);

        const float corner = 12.0f;

        g.setColour (base.darker (0.7f));
        g.fillRoundedRectangle (b.getLocalBounds().toFloat().reduced (2.0f).withTrimmedTop (4.0f), corner);

        g.setGradientFill (juce::ColourGradient (base.brighter (0.2f), face.getX(), face.getY(),
                                                 base.darker (0.1f), face.getX(), face.getBottom(), false));
        g.fillRoundedRectangle (face, corner);

        g.setColour (base.darker (0.55f));
        g.drawRoundedRectangle (face, corner, 2.0f);

        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.fillRoundedRectangle (face.reduced (8.0f, 3.0f).removeFromTop (face.getHeight() * 0.25f), 5.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        auto face = faceFor (b);
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawFittedText (b.getButtonText(), face.translated (0.0f, 1.5f).toNearestInt(), juce::Justification::centred, 1);
        g.setColour (toy::text);
        g.drawFittedText (b.getButtonText(), face.toNearestInt(), juce::Justification::centred, 1);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return toy::font (juce::jmin (20.0f, (float) buttonHeight * 0.45f));
    }
};

//==============================================================================
// Teclado: teclas de piano de juguete envejecido; cada nota se ilumina
//==============================================================================
class ToyKeyboard : public juce::MidiKeyboardComponent
{
public:
    using juce::MidiKeyboardComponent::MidiKeyboardComponent;

protected:
    void drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour lineColour, juce::Colour) override
    {
        auto key = area.reduced (1.0f, 0.0f);
        const auto hue = juce::Colour::fromHSV ((float) (note % 12) / 12.0f, 0.38f, 0.85f, 1.0f);

        auto face = toy::cream;
        if (isDown)      face = hue;
        else if (isOver) face = toy::cream.interpolatedWith (hue, 0.35f);

        g.setGradientFill (juce::ColourGradient (face.brighter (0.1f), key.getX(), key.getY(),
                                                 face.darker (0.15f), key.getX(), key.getBottom(), false));
        g.fillRoundedRectangle (key.withTrimmedTop (-8.0f), 8.0f);

        g.setColour (lineColour.withAlpha (0.5f));
        g.drawRoundedRectangle (key.withTrimmedTop (-8.0f), 8.0f, 1.5f);

        g.setColour (hue.darker (0.1f));
        g.fillEllipse (juce::Rectangle<float> (11.0f, 11.0f).withCentre ({ key.getCentreX(), key.getBottom() - 16.0f }));

        if (note % 12 == 0)
        {
            g.setColour (toy::ink.withAlpha (0.6f));
            g.setFont (toy::font (11.0f));
            g.drawText ("C" + juce::String (note / 12 - 2), key.withTop (key.getBottom() - 38.0f).withHeight (14.0f),
                        juce::Justification::centred);
        }
    }

    void drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour) override
    {
        const auto hue = juce::Colour::fromHSV ((float) (note % 12) / 12.0f, 0.55f, 0.75f, 1.0f);

        auto face = toy::ink.brighter (0.1f);
        if (isDown)      face = hue;
        else if (isOver) face = face.interpolatedWith (hue, 0.4f);

        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (area.translated (2.0f, 2.0f).withTrimmedTop (-8.0f), 6.0f);

        g.setGradientFill (juce::ColourGradient (face.brighter (0.35f), area.getX(), area.getY(),
                                                 face, area.getX(), area.getBottom(), false));
        g.fillRoundedRectangle (area.withTrimmedTop (-8.0f), 6.0f);

        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillRoundedRectangle (area.reduced (4.0f, 0.0f).withHeight (area.getHeight() * 0.55f), 3.0f);
    }
};
