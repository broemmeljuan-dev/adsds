#pragma once

#include <JuceHeader.h>

//==============================================================================
// Capa de mugre: manchas, goteras, motas de polvo, rayones y viñeta. Se genera
// una sola vez (al cambiar el tamaño) y se dibuja encima de todo con poca
// opacidad, sin interceptar el mouse.
//==============================================================================
class GrimeOverlay : public juce::Component
{
public:
    GrimeOverlay()
    {
        setInterceptsMouseClicks (false, false);
        setOpaque (false);
    }

    void resized() override { rebuild(); }

    void paint (juce::Graphics& g) override
    {
        g.drawImageAt (image, 0, 0);
    }

private:
    void rebuild()
    {
        using namespace juce;

        const int w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0)
            return;

        image = Image (Image::ARGB, w, h, true);
        Graphics g (image);
        Random r (1234);

        const float fw = (float) w, fh = (float) h;

        // tinte sepia general
        g.setColour (Colour (0xff3a2a10).withAlpha (0.05f));
        g.fillAll();

        // manchas grandes y blandas
        for (int i = 0; i < 30; ++i)
        {
            const float cx = r.nextFloat() * fw, cy = r.nextFloat() * fh;
            const float rad = 30.0f + r.nextFloat() * 140.0f;
            const Colour c = (i % 3 == 0) ? Colour (0xff4a3a20) : Colour (0xff0d0a12);
            const float a = 0.05f + r.nextFloat() * 0.08f;
            g.setGradientFill (ColourGradient (c.withAlpha (a), cx, cy, c.withAlpha (0.0f), cx + rad, cy, true));
            g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
        }

        // chorreaduras que bajan desde arriba
        for (int i = 0; i < 16; ++i)
        {
            const float x = r.nextFloat() * fw;
            const float len = 40.0f + r.nextFloat() * 130.0f;
            const float wd = 2.0f + r.nextFloat() * 3.5f;
            g.setGradientFill (ColourGradient (Colour (0xff1a1008).withAlpha (0.2f), x, 56.0f,
                                               Colour (0xff1a1008).withAlpha (0.0f), x, 56.0f + len, false));
            g.fillRoundedRectangle (x, 56.0f, wd, len, wd * 0.5f);
        }

        // mugre acumulada abajo
        g.setGradientFill (ColourGradient (Colour (0xff1a1008).withAlpha (0.0f), 0.0f, fh - 140.0f,
                                           Colour (0xff1a1008).withAlpha (0.28f), 0.0f, fh, false));
        g.fillRect (0.0f, fh - 140.0f, fw, 140.0f);

        // polvo y motas
        for (int i = 0; i < 2600; ++i)
        {
            const float x = r.nextFloat() * fw, y = r.nextFloat() * fh;
            const float d = 0.8f + r.nextFloat() * 2.0f;
            const int kind = r.nextInt (3);
            const Colour c = kind == 0 ? Colours::black : (kind == 1 ? Colours::white : Colour (0xff6a4a28));
            g.setColour (c.withAlpha (0.03f + r.nextFloat() * 0.09f));
            g.fillEllipse (x, y, d, d * (0.6f + r.nextFloat() * 0.8f));
        }

        // rayones finitos
        for (int i = 0; i < 70; ++i)
        {
            const float x = r.nextFloat() * fw, y = r.nextFloat() * fh;
            const float a = r.nextFloat() * MathConstants<float>::twoPi;
            const float len = 14.0f + r.nextFloat() * 70.0f;
            g.setColour ((i % 2 == 0 ? Colours::white : Colours::black).withAlpha (0.05f + r.nextFloat() * 0.05f));
            g.drawLine (x, y, x + std::cos (a) * len, y + std::sin (a) * len, 1.0f);
        }

        // viñeta
        g.setGradientFill (ColourGradient (Colours::transparentBlack, fw * 0.5f, fh * 0.5f,
                                           Colours::black.withAlpha (0.42f), 0.0f, 0.0f, true));
        g.fillAll();
    }

    juce::Image image;
};
