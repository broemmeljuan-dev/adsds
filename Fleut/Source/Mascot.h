#pragma once

#include <JuceHeader.h>
#include "ToyLookAndFeel.h"

//==============================================================================
// La flor de Fleut, en su vitrina al costado del plugin.
//
// Cada nota que suena (teclado en pantalla, dibujo o MIDI de FL Studio) le
// dispara una acción distinta según la nota (pitch class):
//
//   Do  salta                 Fa#  se sacude (y suelta pétalos)
//   Do# gira los pétalos      Sol  chispas
//   Re  aletea las hojas      Sol# salta
//   Re# saca la lengua        La   gira los pétalos
//   Mi  guiña un ojo          La#  aletea las hojas
//   Fa  se estira hacia arriba Si  saca la lengua
//
// Además mira hacia el lado de la nota (graves a la izquierda, agudos a la
// derecha), abre la boca según la fuerza y larga notitas de colores.
// Si le hacés clic se ríe y hace una acción al azar.
//==============================================================================
class FlowerMascot : public juce::Component,
                     private juce::Timer,
                     private juce::MidiKeyboardStateListener
{
public:
    explicit FlowerMascot (juce::MidiKeyboardState& ks) : state (ks)
    {
        state.addListener (this);
        startTimerHz (30);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    ~FlowerMascot() override
    {
        state.removeListener (this);
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        poke = 1.0f;
        onNote (48 + random.nextInt (24), 0.9f);
    }

    void resized() override { renderBackdrop(); }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;

        g.drawImageAt (backdrop, 0, 0);

        const auto k = geo();
        {
            Graphics::ScopedSaveState ss (g);
            Path clip;
            clip.addRoundedRectangle (k.inner.reduced (2.0f), 12.0f);
            g.reduceClipRegion (clip);
            g.addTransform (AffineTransform::scale (k.s).translated (k.ox, k.oy));
            drawPlant (g);
            drawParticles (g);
        }

        drawGlass (g, k);
    }

private:
    //--------------------------------------------------------------------------
    static constexpr float kLW = 170.0f, kLH = 330.0f;        // lienzo lógico de la flor
    static constexpr float kPivotX = 85.0f, kPivotY = 262.0f; // borde superior de la maceta
    static constexpr int   kQ = 64;

    struct Evt { int note = 0; float vel = 0.0f; };

    struct Particle
    {
        juce::Point<float> pos, vel;
        float life = 0.0f, maxLife = 1.0f, rot = 0.0f, rotV = 0.0f;
        juce::Colour col;
        int type = 0;   // 0 nota, 1 chispa, 2 pétalo
    };

    struct Geo { juce::Rectangle<float> frame, inner; float s, ox, oy; };

    Geo geo() const
    {
        Geo r;
        r.frame = getLocalBounds().toFloat().withTrimmedBottom (10.0f);
        r.inner = r.frame.reduced (10.0f);
        r.s  = juce::jmin (r.inner.getWidth() / kLW, r.inner.getHeight() / kLH);
        r.ox = r.inner.getX() + (r.inner.getWidth()  - kLW * r.s) * 0.5f;
        r.oy = r.inner.getY() + (r.inner.getHeight() - kLH * r.s) * 0.5f;
        return r;
    }

    //--------------------------------------------------------------------------
    // Fondo estático de la vitrina (marco, pared, reflector, estante)
    //--------------------------------------------------------------------------
    void renderBackdrop()
    {
        using namespace juce;

        if (getWidth() <= 0 || getHeight() <= 0)
            return;

        backdrop = Image (Image::ARGB, getWidth(), getHeight(), true);
        Graphics g (backdrop);
        const auto k = geo();

        toy::drawRaised (g, k.frame, 20.0f, Colour (0xff4b3628), 8.0f);

        // tornillos del marco
        for (auto p : { k.frame.getTopLeft().translated (6.0f, 6.0f), k.frame.getTopRight().translated (-6.0f, 6.0f),
                        k.frame.getBottomLeft().translated (6.0f, -6.0f), k.frame.getBottomRight().translated (-6.0f, -6.0f) })
        {
            g.setColour (Colours::black.withAlpha (0.5f));
            g.fillEllipse (Rectangle<float> (7.0f, 7.0f).withCentre (p.translated (0.0f, 1.0f)));
            g.setColour (Colour (0xff8c8473));
            g.fillEllipse (Rectangle<float> (6.0f, 6.0f).withCentre (p));
            g.setColour (Colours::black.withAlpha (0.55f));
            g.drawLine (p.x - 2.0f, p.y - 1.0f, p.x + 2.0f, p.y + 1.0f, 1.0f);
        }

        toy::drawInset (g, k.inner, 14.0f, Colour (0xff201a2c));

        {
            Graphics::ScopedSaveState ss (g);
            Path clip;
            clip.addRoundedRectangle (k.inner, 14.0f);
            g.reduceClipRegion (clip);

            // papel tapiz a rayas
            for (float x = k.inner.getX(); x < k.inner.getRight(); x += 24.0f)
            {
                g.setColour (Colours::white.withAlpha (0.03f));
                g.fillRect (x, k.inner.getY(), 12.0f, k.inner.getHeight());
            }

            // reflector que ilumina la flor
            g.setGradientFill (ColourGradient (Colour (0xfff0e2b8).withAlpha (0.26f),
                                               k.inner.getCentreX(), k.inner.getY() + k.inner.getHeight() * 0.40f,
                                               Colour (0xfff0e2b8).withAlpha (0.0f),
                                               k.inner.getCentreX() + k.inner.getWidth() * 0.85f,
                                               k.inner.getY() + k.inner.getHeight() * 0.40f, true));
            g.fillRect (k.inner);

            // estante de madera
            const float shelfTop = k.oy + 296.0f * k.s;
            const auto shelf = Rectangle<float> (k.inner.getX(), shelfTop, k.inner.getWidth(), 20.0f * k.s);

            g.setColour (Colour (0xff120e17).withAlpha (0.7f));
            g.fillRect (k.inner.getX(), shelf.getBottom(), k.inner.getWidth(), k.inner.getBottom() - shelf.getBottom());

            g.setGradientFill (ColourGradient (Colour (0xff7a5a43), 0.0f, shelf.getY(),
                                               Colour (0xff4a3426), 0.0f, shelf.getBottom(), false));
            g.fillRect (shelf);
            g.setColour (Colours::white.withAlpha (0.2f));
            g.fillRect (shelf.getX(), shelf.getY(), shelf.getWidth(), 1.6f);
            g.setColour (Colours::black.withAlpha (0.5f));
            g.fillRect (shelf.getX(), shelf.getBottom() - 1.5f, shelf.getWidth(), 1.5f);

            Random rnd (21);
            for (int i = 0; i < 9; ++i)
            {
                const float y = shelf.getY() + 4.0f + rnd.nextFloat() * (shelf.getHeight() - 8.0f);
                g.setColour (Colours::black.withAlpha (0.12f + rnd.nextFloat() * 0.1f));
                g.drawLine (shelf.getX(), y, shelf.getRight(), y + (rnd.nextFloat() - 0.5f) * 2.0f, 0.9f);
            }
        }
    }

    // reflejos del vidrio por encima de todo
    void drawGlass (juce::Graphics& g, const Geo& k) const
    {
        using namespace juce;

        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addRoundedRectangle (k.inner, 14.0f);
        g.reduceClipRegion (clip);

        const auto r = k.inner;

        Path s1;
        s1.startNewSubPath (r.getX() + r.getWidth() * 0.55f, r.getY());
        s1.lineTo (r.getX() + r.getWidth() * 0.82f, r.getY());
        s1.lineTo (r.getX() + r.getWidth() * 0.20f, r.getBottom());
        s1.lineTo (r.getX() - r.getWidth() * 0.07f, r.getBottom());
        s1.closeSubPath();
        g.setColour (Colours::white.withAlpha (0.035f));
        g.fillPath (s1);

        Path s2;
        s2.startNewSubPath (r.getX() + r.getWidth() * 0.88f, r.getY());
        s2.lineTo (r.getX() + r.getWidth() * 0.96f, r.getY());
        s2.lineTo (r.getX() + r.getWidth() * 0.36f, r.getBottom());
        s2.lineTo (r.getX() + r.getWidth() * 0.28f, r.getBottom());
        s2.closeSubPath();
        g.setColour (Colours::white.withAlpha (0.05f));
        g.fillPath (s2);

        // huellas y manchas en el vidrio
        Random rnd (5);
        for (int i = 0; i < 5; ++i)
        {
            const float w = 16.0f + rnd.nextFloat() * 28.0f;
            g.setColour (Colours::white.withAlpha (0.025f + rnd.nextFloat() * 0.025f));
            g.fillEllipse (Rectangle<float> (w, w * 0.75f).withCentre ({ r.getX() + rnd.nextFloat() * r.getWidth(),
                                                                         r.getY() + rnd.nextFloat() * r.getHeight() }));
        }
    }

    //--------------------------------------------------------------------------
    // La flor
    //--------------------------------------------------------------------------
    void drawPlant (juce::Graphics& g) const
    {
        using namespace juce;

        const float t  = (float) time;
        const float pi = MathConstants<float>::pi;
        const bool singing = held.load() > 0;

        const float hopY  = 40.0f * std::sin (pi * (1.0f - hop));
        const float growY = 36.0f * std::sin (pi * (1.0f - grow));

        const Point<float> base (kPivotX, kPivotY - hopY);

        // sombra sobre el estante (se achica cuando salta)
        {
            const float k = 1.0f - jlimit (0.0f, 0.6f, hopY / 80.0f);
            g.setColour (Colours::black.withAlpha (0.4f * k));
            g.fillEllipse (Rectangle<float> (88.0f * k, 9.0f * k).withCentre ({ kPivotX, kPivotY + 35.0f }));
        }

        // --- maceta ---------------------------------------------------------------
        {
            Path pot;
            pot.startNewSubPath (base.x - 46.0f, base.y);
            pot.lineTo (base.x + 46.0f, base.y);
            pot.lineTo (base.x + 34.0f, base.y + 34.0f);
            pot.lineTo (base.x - 34.0f, base.y + 34.0f);
            pot.closeSubPath();

            const auto pr = pot.getBounds();
            ColourGradient grad (Colour (0xff4e2f2a), pr.getX(), 0.0f, Colour (0xff4e2f2a), pr.getRight(), 0.0f, false);
            grad.addColour (0.30, Colour (0xff9a6657));
            grad.addColour (0.55, Colour (0xff7d4d41));
            g.setGradientFill (grad);
            g.fillPath (pot);

            {
                Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (pot);

                Random rnd (7);
                for (int i = 0; i < 80; ++i)
                {
                    const float d = 0.8f + rnd.nextFloat() * 2.6f;
                    const bool dark = rnd.nextFloat() < 0.75f;
                    g.setColour ((dark ? Colour (0xff160d08) : Colour (0xffcfc4a8)).withAlpha (0.08f + rnd.nextFloat() * 0.2f));
                    g.fillEllipse (pr.getX() + rnd.nextFloat() * pr.getWidth(), pr.getY() + rnd.nextFloat() * pr.getHeight(), d, d);
                }

                for (int i = 0; i < 5; ++i)
                {
                    const float x = pr.getX() + 8.0f + (float) i * 16.0f + rnd.nextFloat() * 5.0f;
                    const float len = 10.0f + rnd.nextFloat() * 18.0f;
                    g.setGradientFill (ColourGradient (Colour (0xff1a1008).withAlpha (0.3f), x, base.y + 2.0f,
                                                       Colour (0xff1a1008).withAlpha (0.0f), x, base.y + 2.0f + len, false));
                    g.fillRect (x, base.y + 2.0f, 3.0f, len);
                }

                Path crack;
                crack.startNewSubPath (base.x + 14.0f, base.y + 4.0f);
                crack.lineTo (base.x + 10.0f, base.y + 14.0f);
                crack.lineTo (base.x + 16.0f, base.y + 20.0f);
                crack.lineTo (base.x + 11.0f, base.y + 31.0f);
                g.setColour (Colours::black.withAlpha (0.55f));
                g.strokePath (crack, PathStrokeType (1.3f));
            }

            const Rectangle<float> rim (base.x - 53.0f, base.y - 8.0f, 106.0f, 15.0f);
            g.setColour (Colour (0xff3d2420));
            g.fillRoundedRectangle (rim.translated (0.0f, 3.0f), 6.0f);
            g.setGradientFill (ColourGradient (Colour (0xffb07a68), 0.0f, rim.getY(),
                                               Colour (0xff6e4237), 0.0f, rim.getBottom(), false));
            g.fillRoundedRectangle (rim, 6.0f);
            g.setColour (Colours::white.withAlpha (0.18f));
            g.fillRoundedRectangle (rim.reduced (6.0f, 2.0f).withHeight (3.0f), 1.5f);

            g.setColour (Colour (0xff2b1b12));
            g.fillEllipse (Rectangle<float> (90.0f, 11.0f).withCentre ({ base.x, base.y - 6.0f }));
        }

        // --- todo lo que se mece ---------------------------------------------------
        const float sway = std::sin (t * 1.3f) * 0.05f
                         + (singing ? std::sin (t * 9.0f) * 0.04f : 0.0f)
                         + shake * std::sin (t * 38.0f) * 0.11f
                         + poke  * std::sin (t * 17.0f) * 0.05f;

        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::rotation (sway, base.x, base.y - 4.0f));

        const float stemLen = 150.0f + growY;
        const Point<float> head (base.x, base.y - 6.0f - stemLen);
        const Point<float> p0 (base.x, base.y - 5.0f);
        const Point<float> c1 (base.x + 16.0f + std::sin (t * 1.1f) * 3.0f, base.y - stemLen * 0.5f);
        const Point<float> p2 (head.x, head.y + 18.0f);

        auto stemAt = [&] (float u)
        {
            const float v = 1.0f - u;
            return Point<float> (v * v * p0.x + 2.0f * v * u * c1.x + u * u * p2.x,
                                 v * v * p0.y + 2.0f * v * u * c1.y + u * u * p2.y);
        };

        Path stem;
        stem.startNewSubPath (p0);
        stem.quadraticTo (c1, p2);
        g.setColour (Colour (0xff35503f));
        g.strokePath (stem, PathStrokeType (11.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colour (0xff5b7c66));
        g.strokePath (stem, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colours::white.withAlpha (0.22f));
        g.strokePath (stem, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded),
                      AffineTransform::translation (-1.8f, 0.0f));

        // hojas
        for (int side = -1; side <= 1; side += 2)
        {
            const float sd = (float) side;
            const auto at = stemAt (side < 0 ? 0.32f : 0.55f);

            Path leaf;
            leaf.startNewSubPath (0.0f, 0.0f);
            leaf.quadraticTo (24.0f * sd, -30.0f, 52.0f * sd, -12.0f);
            leaf.quadraticTo (26.0f * sd, 10.0f, 0.0f, 0.0f);

            const float flap = std::sin (t * 2.0f + sd) * 0.08f + bounce * 0.2f * sd
                             + leafAct * 0.7f * std::sin (t * 20.0f + sd);
            const auto tf = AffineTransform::rotation (-flap * sd).translated (at.x, at.y);

            g.setColour (Colour (0xff3f6150));
            g.fillPath (leaf, tf.translated (0.0f, 2.0f));
            g.setColour (Colour (0xff73a085));
            g.fillPath (leaf, tf);

            Path rib;
            rib.startNewSubPath (0.0f, 0.0f);
            rib.lineTo (44.0f * sd, -8.0f);
            g.setColour (Colour (0xff35503f).withAlpha (0.6f));
            g.strokePath (rib, PathStrokeType (1.4f), tf);

            Path spots;
            spots.addEllipse (30.0f * sd - 3.0f, -14.0f, 6.0f, 5.0f);
            spots.addEllipse (18.0f * sd - 2.0f, 0.0f, 4.0f, 4.0f);
            g.setColour (Colour (0xff4a3a1a).withAlpha (0.45f));
            g.fillPath (spots, tf);
        }

        // pétalos
        const int numPetals = 9;
        const float petalScale = 1.0f + 0.16f * bounce;
        for (int i = 0; i < numPetals; ++i)
        {
            const float ang = MathConstants<float>::twoPi * (float) i / (float) numPetals + petalAngle;
            const float orbit = 31.0f * (petalScale + 0.035f * std::sin (t * 3.0f + (float) i));
            const Point<float> c (head.x + std::sin (ang) * orbit, head.y - std::cos (ang) * orbit);

            Graphics::ScopedSaveState ps (g);
            g.addTransform (AffineTransform::rotation (ang).translated (c.x, c.y));

            g.setColour (Colour (0xff5a2433));
            g.fillEllipse (-12.5f, -17.5f, 25.0f, 38.0f);
            g.setGradientFill (ColourGradient ((i % 2 == 0) ? Colour (0xffd0808b) : Colour (0xffbf6f7f), 0.0f, -19.0f,
                                               Colour (0xff8a4357), 0.0f, 19.0f, false));
            g.fillEllipse (-11.0f, -19.0f, 22.0f, 36.0f);

            g.setColour (Colours::black.withAlpha (0.16f));
            g.drawLine (0.0f, -14.0f, 0.0f, 12.0f, 1.2f);
            g.setColour (Colours::white.withAlpha (0.14f));
            g.fillEllipse (-6.0f, -15.0f, 5.0f, 13.0f);
            if (i % 3 == 0)
            {
                g.setColour (Colour (0xff2a1a0c).withAlpha (0.2f));
                g.fillEllipse (2.0f, 2.0f, 6.0f, 5.0f);
            }
        }

        // cara
        const float faceR = 25.0f;
        g.setColour (Colour (0xff6e5a2c).withAlpha (0.5f));
        g.fillEllipse (Rectangle<float> (faceR * 2.0f + 4.0f, faceR * 2.0f + 4.0f).withCentre (head.translated (0.0f, 2.5f)));
        g.setGradientFill (ColourGradient (Colour (0xffe6d38f), head.x - 9.0f, head.y - 12.0f,
                                           Colour (0xff9f8a4b), head.x + 18.0f, head.y + 20.0f, true));
        g.fillEllipse (Rectangle<float> (faceR * 2.0f, faceR * 2.0f).withCentre (head));
        g.setColour (Colour (0xff5d4c24).withAlpha (0.55f));
        g.drawEllipse (Rectangle<float> (faceR * 2.0f, faceR * 2.0f).withCentre (head), 1.6f);
        g.setColour (Colours::white.withAlpha (0.22f));
        g.fillEllipse (Rectangle<float> (16.0f, 9.0f).withCentre ({ head.x - 9.0f, head.y - 15.0f }));

        g.setColour (Colour (0xff3a2a10).withAlpha (0.16f));
        g.fillEllipse (Rectangle<float> (9.0f, 6.0f).withCentre ({ head.x + 14.0f, head.y - 10.0f }));
        g.fillEllipse (Rectangle<float> (6.0f, 4.0f).withCentre ({ head.x - 16.0f, head.y + 12.0f }));
        g.fillEllipse (Rectangle<float> (4.0f, 4.0f).withCentre ({ head.x + 3.0f, head.y + 20.0f }));

        g.setColour (Colour (0xffc9707f).withAlpha (0.55f));
        g.fillEllipse (Rectangle<float> (11.0f, 7.0f).withCentre ({ head.x - 15.0f, head.y + 7.0f }));
        g.fillEllipse (Rectangle<float> (11.0f, 7.0f).withCentre ({ head.x + 15.0f, head.y + 7.0f }));

        // ojos
        const Colour eyeCol (0xff2a2030);
        const bool happy = poke > 0.05f;
        for (int side = -1; side <= 1; side += 2)
        {
            const Point<float> e (head.x + 11.0f * (float) side, head.y - 4.0f);
            const bool winking = wink > 0.05f && side == winkSide;
            const bool shut = (blinking && ! happy) || winking;

            g.setColour (eyeCol.withAlpha (0.8f));
            const float browLift = 11.0f + bounce * 4.0f;
            g.drawLine (e.x - 5.0f, e.y - browLift, e.x + 5.0f, e.y - browLift, 2.2f);

            if (happy)
            {
                Path caret;
                caret.startNewSubPath (e.x - 4.5f, e.y + 2.5f);
                caret.lineTo (e.x, e.y - 3.0f);
                caret.lineTo (e.x + 4.5f, e.y + 2.5f);
                g.setColour (eyeCol);
                g.strokePath (caret, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            else if (shut)
            {
                g.setColour (eyeCol);
                g.drawLine (e.x - 4.5f, e.y + 1.0f, e.x + 4.5f, e.y + 1.0f, 2.4f);
            }
            else
            {
                g.setColour (Colour (0xfff2ead8));
                g.fillEllipse (Rectangle<float> (13.0f, 16.0f).withCentre (e));
                g.setColour (eyeCol.withAlpha (0.5f));
                g.drawEllipse (Rectangle<float> (13.0f, 16.0f).withCentre (e), 1.0f);

                const Point<float> pu (e.x + lookX * 2.6f, e.y + 1.0f);
                g.setColour (eyeCol);
                g.fillEllipse (Rectangle<float> (7.5f, 9.5f).withCentre (pu));
                g.setColour (Colours::white.withAlpha (0.9f));
                g.fillEllipse (Rectangle<float> (2.6f, 2.6f).withCentre ({ pu.x + 1.0f, pu.y - 2.2f }));
            }
        }

        // boca
        const float mouthOpen = jmax (bounce, jmax (poke, singing ? 0.5f + 0.5f * std::abs (std::sin (t * 8.0f)) : 0.0f));
        const Point<float> mc (head.x, head.y + 13.0f);
        g.setColour (eyeCol);

        if (mouthOpen > 0.08f || tongue > 0.05f)
        {
            const float mh = 4.0f + 11.0f * mouthOpen;
            const float mw = 11.0f + 3.0f * mouthOpen;
            const Point<float> mid (mc.x, mc.y + mh * 0.3f);

            g.fillEllipse (Rectangle<float> (mw, mh).withCentre (mid));
            g.setColour (Colour (0xffc9707f));
            g.fillEllipse (Rectangle<float> (mw * 0.6f, mh * 0.45f).withCentre ({ mid.x, mid.y + mh * 0.22f }));

            if (tongue > 0.05f)
            {
                const float tl = 7.0f + 11.0f * tongue;
                g.setColour (Colour (0xffd9707f));
                g.fillRoundedRectangle (mid.x - 4.0f, mid.y, 8.0f, tl, 4.0f);
                g.setColour (Colours::black.withAlpha (0.22f));
                g.drawLine (mid.x, mid.y + 2.0f, mid.x, mid.y + tl - 3.0f, 1.0f);
            }
        }
        else
        {
            Path smile;
            smile.startNewSubPath (mc.x - 7.0f, mc.y - 0.5f);
            smile.quadraticTo (mc.x, mc.y + 7.0f, mc.x + 7.0f, mc.y - 0.5f);
            g.strokePath (smile, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }

    void drawParticles (juce::Graphics& g) const
    {
        using namespace juce;

        for (auto& p : particles)
        {
            const float a = jlimit (0.0f, 1.0f, p.life / p.maxLife * 1.6f);

            if (p.type == 0)   // notita
            {
                const float x = p.pos.x + std::sin (p.life * 6.0f + p.rot) * 6.0f, y = p.pos.y;
                g.setColour (p.col.withAlpha (a));
                g.fillEllipse (Rectangle<float> (11.0f, 8.0f).withCentre ({ x, y }));
                g.drawLine (x + 4.6f, y, x + 4.6f, y - 15.0f, 1.8f);
                g.drawLine (x + 4.6f, y - 15.0f, x + 9.0f, y - 11.0f, 1.8f);
            }
            else if (p.type == 1)   // chispa
            {
                const float r = 4.0f + 5.0f * a;
                g.setColour (p.col.withAlpha (a));
                g.drawLine (p.pos.x - r, p.pos.y, p.pos.x + r, p.pos.y, 1.8f);
                g.drawLine (p.pos.x, p.pos.y - r, p.pos.x, p.pos.y + r, 1.8f);
                g.fillEllipse (Rectangle<float> (3.0f, 3.0f).withCentre (p.pos));
            }
            else   // pétalo que vuela
            {
                Graphics::ScopedSaveState ss (g);
                g.addTransform (AffineTransform::rotation (p.rot).translated (p.pos.x, p.pos.y));
                g.setColour (p.col.withAlpha (a));
                g.fillEllipse (-5.0f, -8.0f, 10.0f, 16.0f);
            }
        }
    }

    //--------------------------------------------------------------------------
    // Notas: llegan desde cualquier hilo (el de audio incluido), se encolan sin
    // bloquear y se procesan en el hilo de la interfaz.
    //--------------------------------------------------------------------------
    void handleNoteOn (juce::MidiKeyboardState*, int, int note, float vel) override
    {
        ++held;

        const juce::SpinLock::ScopedTryLockType l (lock);
        if (l.isLocked() && qCount < kQ)
            q[(size_t) qCount++] = { note, vel };
    }

    void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override
    {
        held.store (juce::jmax (0, held.load() - 1));
    }

    juce::Point<float> headPos() const { return { kPivotX, kPivotY - 156.0f }; }

    void spawnNotes (int n, juce::Colour c)
    {
        for (int i = 0; i < n; ++i)
        {
            Particle p;
            p.type = 0;
            p.col = c;
            p.pos = headPos().translated (random.nextFloat() * 30.0f - 6.0f, -34.0f - random.nextFloat() * 10.0f);
            p.vel = { 18.0f + random.nextFloat() * 26.0f, -(46.0f + random.nextFloat() * 34.0f) };
            p.maxLife = p.life = 1.5f + random.nextFloat() * 0.5f;
            p.rot = random.nextFloat() * 6.0f;
            particles.push_back (p);
        }
    }

    void spawnPetals (int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float a = random.nextFloat() * juce::MathConstants<float>::twoPi;
            Particle p;
            p.type = 2;
            p.col = juce::Colour (0xffc2707c);
            p.pos = headPos().translated (std::sin (a) * 30.0f, -std::cos (a) * 30.0f);
            const float sp = 60.0f + random.nextFloat() * 40.0f;
            p.vel = { std::sin (a) * sp, -std::cos (a) * sp - 30.0f };
            p.maxLife = p.life = 1.3f;
            p.rot = a;
            p.rotV = random.nextFloat() * 8.0f - 4.0f;
            particles.push_back (p);
        }
    }

    void spawnSparks (int n, juce::Colour c)
    {
        for (int i = 0; i < n; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) n + random.nextFloat() * 0.3f;
            Particle p;
            p.type = 1;
            p.col = c.interpolatedWith (juce::Colours::white, 0.5f);
            p.pos = headPos().translated (std::sin (a) * 30.0f, -std::cos (a) * 30.0f);
            const float sp = 90.0f + random.nextFloat() * 60.0f;
            p.vel = { std::sin (a) * sp, -std::cos (a) * sp };
            p.maxLife = p.life = 0.7f;
            particles.push_back (p);
        }
    }

    void onNote (int note, float vel)
    {
        const int pc = ((note % 12) + 12) % 12;
        bounce = juce::jmax (bounce, 0.55f + 0.45f * vel);
        lookTarget = juce::jlimit (-1.0f, 1.0f, (float) (note - 60) / 16.0f);

        const auto c = toy::rainbow (pc).brighter (0.25f);

        switch (pc % 8)
        {
            case 0: hop = 1.0f;                         spawnNotes (1, c);          break;
            case 1: spin = 1.0f;                        spawnPetals (6);            break;
            case 2: leafAct = 1.0f;                     spawnNotes (2, c);          break;
            case 3: tongue = 1.0f;                      spawnNotes (1, c);          break;
            case 4: wink = 1.0f; winkSide = (note & 1) ? -1 : 1; spawnNotes (1, c); break;
            case 5: grow = 1.0f;                        spawnNotes (2, c);          break;
            case 6: shake = 1.0f;                       spawnPetals (3);            break;
            default: spawnSparks (14, c);               break;
        }
    }

    void timerCallback() override
    {
        const float dt = 1.0f / 30.0f;
        time += dt;

        std::array<Evt, kQ> local {};
        int n = 0;
        {
            const juce::SpinLock::ScopedLockType l (lock);
            n = qCount;
            for (int i = 0; i < n; ++i)
                local[(size_t) i] = q[(size_t) i];
            qCount = 0;
        }
        for (int i = 0; i < n; ++i)
            onNote (local[(size_t) i].note, local[(size_t) i].vel);

        auto dec = [dt] (float& v, float rate) { v = juce::jmax (0.0f, v - rate * dt); };
        dec (bounce, 4.0f);  dec (hop, 2.0f);   dec (grow, 1.8f);  dec (spin, 1.2f);
        dec (leafAct, 1.6f); dec (tongue, 1.4f); dec (wink, 2.2f);  dec (shake, 2.0f);
        dec (poke, 1.2f);

        petalAngle += (0.15f + spin * 10.0f) * dt;
        lookTarget *= 0.96f;
        lookX += (lookTarget - lookX) * 0.3f;

        for (auto& p : particles)
        {
            p.life -= dt;
            p.pos += p.vel * dt;
            p.rot += p.rotV * dt;
            if (p.type == 2)       p.vel.y += 260.0f * dt;
            else if (p.type == 1)  p.vel *= 0.92f;
            else                   p.vel.y *= 0.985f;
        }
        particles.erase (std::remove_if (particles.begin(), particles.end(),
                                         [] (const Particle& p) { return p.life <= 0.0f; }),
                         particles.end());
        if (particles.size() > 140)
            particles.erase (particles.begin(), particles.begin() + (long) (particles.size() - 140));

        if (blinking)
        {
            if (time > blinkEnd)
            {
                blinking = false;
                nextBlink = time + 2.5 + random.nextFloat() * 3.0;
            }
        }
        else if (time > nextBlink)
        {
            blinking = true;
            blinkEnd = time + 0.14;
        }

        repaint();
    }

    //--------------------------------------------------------------------------
    juce::MidiKeyboardState& state;
    juce::Image backdrop;

    std::atomic<int> held { 0 };
    juce::SpinLock lock;
    std::array<Evt, kQ> q {};
    int qCount = 0;

    std::vector<Particle> particles;
    float bounce = 0.0f, poke = 0.0f;
    float hop = 0.0f, grow = 0.0f, spin = 0.0f, leafAct = 0.0f, tongue = 0.0f, wink = 0.0f, shake = 0.0f;
    float petalAngle = 0.0f, lookX = 0.0f, lookTarget = 0.0f;
    int winkSide = 1;
    double time = 0.0, nextBlink = 2.0, blinkEnd = 0.0;
    bool blinking = false;
    juce::Random random;
};
