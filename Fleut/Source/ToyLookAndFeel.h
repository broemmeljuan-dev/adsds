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
    inline const juce::Colour panel    { 0xff2a2438 };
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

    //--------------------------------------------------------------------------
    // Bloque en relieve: sombra proyectada, lateral extruido, cara con degradé
    // y bisel (luz arriba-izquierda, sombra abajo-derecha).
    //--------------------------------------------------------------------------
    inline void drawRaised (juce::Graphics& g, juce::Rectangle<float> r, float corner,
                            juce::Colour base, float depth = 6.0f)
    {
        using namespace juce;

        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, depth + 4.0f).expanded (1.5f, 0.0f), corner + 2.0f);

        g.setColour (base.darker (0.7f));
        g.fillRoundedRectangle (r.translated (0.0f, depth), corner);

        g.setGradientFill (ColourGradient (base.brighter (0.18f), r.getX(), r.getY(),
                                           base.darker (0.2f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, corner);

        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.38f), r.getX(), r.getY(),
                                           Colours::black.withAlpha (0.5f), r.getRight(), r.getBottom(), false));
        g.drawRoundedRectangle (r.reduced (1.2f), juce::jmax (1.0f, corner - 1.0f), 2.2f);
    }

    //--------------------------------------------------------------------------
    // Hueco hundido (lienzo, vidrio de la vitrina): sombra interior arriba e
    // izquierda, luz tenue abajo y borde invertido.
    //--------------------------------------------------------------------------
    inline void drawInset (juce::Graphics& g, juce::Rectangle<float> r, float corner, juce::Colour base)
    {
        using namespace juce;

        g.setColour (base);
        g.fillRoundedRectangle (r, corner);

        {
            Graphics::ScopedSaveState ss (g);
            Path clip;
            clip.addRoundedRectangle (r, corner);
            g.reduceClipRegion (clip);

            g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.6f), r.getX(), r.getY(),
                                               Colours::transparentBlack, r.getX(), r.getY() + 18.0f, false));
            g.fillRect (r);
            g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.45f), r.getX(), r.getY(),
                                               Colours::transparentBlack, r.getX() + 16.0f, r.getY(), false));
            g.fillRect (r);
            g.setGradientFill (ColourGradient (Colours::transparentBlack, r.getX(), r.getBottom() - 10.0f,
                                               Colours::white.withAlpha (0.08f), r.getX(), r.getBottom(), false));
            g.fillRect (r);
        }

        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.55f), r.getX(), r.getY(),
                                           Colours::white.withAlpha (0.22f), r.getRight(), r.getBottom(), false));
        g.drawRoundedRectangle (r.reduced (1.2f), juce::jmax (1.0f, corner - 1.0f), 2.4f);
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

    // --- Perillas: botones gordos de plástico mate con ruedita estriada ---------
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const auto colour = s.findColour (juce::Slider::rotarySliderFillColourId);
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float r  = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto  c  = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);

        // base hundida
        g.setColour (juce::Colours::black.withAlpha (0.4f));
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
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.strokePath (val, juce::PathStrokeType (ringW * 0.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float br = r * 0.68f;
        auto body = juce::Rectangle<float> (br * 2.0f, br * 2.0f).withCentre (c);

        // lateral (el cilindro de la perilla)
        g.setColour (colour.darker (0.8f));
        g.fillEllipse (body.translated (0.0f, 5.0f));
        g.setColour (colour.darker (0.55f));
        g.fillEllipse (body.translated (0.0f, 3.0f));

        // cara superior con volumen
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.45f), c.x - br * 0.45f, c.y - br * 0.55f,
                                                 colour.darker (0.45f), c.x + br * 0.7f, c.y + br * 0.9f, true));
        g.fillEllipse (body);

        // estrías
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        for (int i = 0; i < 24; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 24.0f;
            const float sa = std::sin (a), ca = -std::cos (a);
            g.drawLine (c.x + sa * br * 0.9f, c.y + ca * br * 0.9f, c.x + sa * br, c.y + ca * br, 1.4f);
        }

        g.setColour (colour.darker (0.7f));
        g.drawEllipse (body, 2.0f);

        // meseta superior
        auto top = body.reduced (br * 0.22f);
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.3f), top.getX(), top.getY(),
                                                 colour.darker (0.25f), top.getRight(), top.getBottom(), false));
        g.fillEllipse (top);
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.drawEllipse (top, 1.2f);

        // brillo especular
        g.setColour (juce::Colours::white.withAlpha (0.38f));
        g.fillEllipse (juce::Rectangle<float> (br * 0.5f, br * 0.28f).withCentre ({ c.x - br * 0.3f, c.y - br * 0.52f }));

        // marcador
        const float s0 = std::sin (angle), c0 = -std::cos (angle);
        const juce::Point<float> p1 (c.x + s0 * br * 0.22f, c.y + c0 * br * 0.22f);
        const juce::Point<float> p2 (c.x + s0 * br * 0.82f, c.y + c0 * br * 0.82f);
        g.setColour (toy::ink.withAlpha (0.75f));
        g.drawLine ({ p1, p2 }, 6.0f);
        g.setColour (toy::text);
        g.drawLine ({ p1, p2 }, 3.5f);
    }

    // --- Botones: bloques con relieve ------------------------------------------
    static juce::Rectangle<float> faceFor (juce::Button& b)
    {
        auto r = b.getLocalBounds().toFloat().reduced (2.0f);
        r.removeFromBottom (8.0f);
        const bool pressed = b.getToggleState() || b.isDown();
        return pressed ? r.translated (0.0f, 5.0f) : r;
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool) override
    {
        auto face = faceFor (b);
        auto base = b.findColour (juce::TextButton::buttonColourId);
        if (over && ! b.getToggleState())
            base = base.brighter (0.12f);

        const bool pressed = b.getToggleState() || b.isDown();
        toy::drawRaised (g, face, 12.0f, base, pressed ? 2.0f : 7.0f);

        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.fillRoundedRectangle (face.reduced (9.0f, 4.0f).removeFromTop (face.getHeight() * 0.24f), 5.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        auto face = faceFor (b);
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (juce::Colours::black.withAlpha (0.4f));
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
// Teclado: teclas de piano de juguete envejecido, con frente en 3D;
// cada nota se ilumina
//==============================================================================
class ToyKeyboard : public juce::MidiKeyboardComponent
{
public:
    using juce::MidiKeyboardComponent::MidiKeyboardComponent;

protected:
    void drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour lineColour, juce::Colour) override
    {
        auto key = area.reduced (1.0f, 0.0f).withTrimmedTop (-8.0f);
        if (isDown)
            key = key.translated (0.0f, 2.0f);

        const auto hue = juce::Colour::fromHSV ((float) (note % 12) / 12.0f, 0.38f, 0.85f, 1.0f);

        auto face = toy::cream;
        if (isDown)      face = hue;
        else if (isOver) face = toy::cream.interpolatedWith (hue, 0.35f);

        // sombra entre teclas
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (key.translated (1.5f, 2.0f), 8.0f);

        g.setGradientFill (juce::ColourGradient (face.brighter (0.12f), key.getX(), key.getY(),
                                                 face.darker (0.18f), key.getX(), key.getBottom(), false));
        g.fillRoundedRectangle (key, 8.0f);

        // frente de la tecla (el canto que se ve en 3D)
        auto lip = juce::Rectangle<float> (key.getX(), key.getBottom() - 15.0f, key.getWidth(), 15.0f);
        g.setGradientFill (juce::ColourGradient (face.darker (0.2f), lip.getX(), lip.getY(),
                                                 face.darker (0.55f), lip.getX(), lip.getBottom(), false));
        g.fillRoundedRectangle (lip, 6.0f);

        // luz a la izquierda, sombra a la derecha
        g.setColour (juce::Colours::white.withAlpha (0.4f));
        g.fillRect (key.getX() + 1.5f, key.getY() + 10.0f, 1.6f, key.getHeight() - 30.0f);
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.fillRect (key.getRight() - 3.5f, key.getY() + 10.0f, 2.2f, key.getHeight() - 30.0f);

        g.setColour (lineColour.withAlpha (0.5f));
        g.drawRoundedRectangle (key, 8.0f, 1.4f);

        g.setColour (hue.darker (0.1f));
        g.fillEllipse (juce::Rectangle<float> (11.0f, 11.0f).withCentre ({ key.getCentreX(), key.getBottom() - 24.0f }));
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (4.0f, 3.0f).withCentre ({ key.getCentreX() - 2.0f, key.getBottom() - 26.5f }));

        if (note % 12 == 0)
        {
            g.setColour (toy::ink.withAlpha (0.6f));
            g.setFont (toy::font (11.0f));
            g.drawText ("C" + juce::String (note / 12 - 2), key.withTop (key.getBottom() - 50.0f).withHeight (14.0f),
                        juce::Justification::centred);
        }
    }

    void drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour) override
    {
        auto key = area.withTrimmedTop (-8.0f);
        if (isDown)
            key = key.translated (0.0f, 2.0f);

        const auto hue = juce::Colour::fromHSV ((float) (note % 12) / 12.0f, 0.55f, 0.75f, 1.0f);

        auto face = toy::ink.brighter (0.1f);
        if (isDown)      face = hue;
        else if (isOver) face = face.interpolatedWith (hue, 0.4f);

        // sombra proyectada sobre las blancas
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (key.translated (3.0f, 4.0f), 6.0f);

        g.setGradientFill (juce::ColourGradient (face.brighter (0.35f), key.getX(), key.getY(),
                                                 face.darker (0.2f), key.getX(), key.getBottom(), false));
        g.fillRoundedRectangle (key, 6.0f);

        // cara superior más clara y canto frontal oscuro (efecto de volumen)
        auto topFace = key.reduced (3.0f, 0.0f).withTrimmedBottom (key.getHeight() * 0.22f).withTrimmedTop (1.5f);
        g.setGradientFill (juce::ColourGradient (face.brighter (0.55f), topFace.getX(), topFace.getY(),
                                                 face.brighter (0.1f), topFace.getX(), topFace.getBottom(), false));
        g.fillRoundedRectangle (topFace, 4.0f);

        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.fillRoundedRectangle (topFace.reduced (3.0f, 0.0f).withHeight (topFace.getHeight() * 0.4f), 3.0f);

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (key, 6.0f, 1.2f);
    }
};
