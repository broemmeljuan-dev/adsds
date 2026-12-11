#pragma once

#include <JuceHeader.h>
#include "ToyLookAndFeel.h"

//==============================================================================
// Florcita: la mascota. Se mece, parpadea, canta cuando suena una nota
// (venga del teclado, del dibujo o del MIDI de FL Studio) y se ríe si le
// hacés clic.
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
        setInterceptsMouseClicks (true, false);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    ~FlowerMascot() override
    {
        state.removeListener (this);
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        poke = 1.0f;
        bounce = 1.0f;
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;

        const float w = (float) getWidth(), h = (float) getHeight();
        const float t = (float) time;
        const bool singing = held.load() > 0;

        const Point<float> pivot (w * 0.5f, h - 24.0f);
        const float lift   = bounce * 7.0f;
        const float sway   = std::sin (t * 1.3f) * 0.05f
                           + (singing ? std::sin (t * 9.0f) * 0.05f : 0.0f)
                           + std::sin (t * 17.0f) * 0.05f * poke;

        // --- maceta --------------------------------------------------------
        {
            Path pot;
            pot.startNewSubPath (pivot.x - 34.0f, pivot.y);
            pot.lineTo (pivot.x + 34.0f, pivot.y);
            pot.lineTo (pivot.x + 26.0f, pivot.y + 22.0f);
            pot.lineTo (pivot.x - 26.0f, pivot.y + 22.0f);
            pot.closeSubPath();
            g.setColour (Colours::black.withAlpha (0.3f));
            g.fillPath (pot, AffineTransform::translation (3.0f, 3.0f));
            g.setColour (Colour (0xff7a4f45));
            g.fillPath (pot.createPathWithRoundedCorners (5.0f));
            g.setColour (Colour (0xff946358));
            g.fillRoundedRectangle (pivot.x - 38.0f, pivot.y - 4.0f, 76.0f, 9.0f, 4.0f);
            g.setColour (Colours::white.withAlpha (0.1f));
            g.fillRoundedRectangle (pivot.x - 30.0f, pivot.y + 7.0f, 14.0f, 10.0f, 3.0f);
        }

        // --- todo lo que se mece ----------------------------------------------
        g.saveState();
        g.addTransform (AffineTransform::rotation (sway, pivot.x, pivot.y));

        const Point<float> head (pivot.x, pivot.y - 64.0f - lift);

        // tallo
        Path stem;
        stem.startNewSubPath (pivot.x, pivot.y);
        stem.quadraticTo (pivot.x + 9.0f, pivot.y - 32.0f, head.x, head.y + 12.0f);
        g.setColour (Colour (0xff5f7f69));
        g.strokePath (stem, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));

        // hojas
        for (int side = -1; side <= 1; side += 2)
        {
            Path leaf;
            leaf.startNewSubPath (0.0f, 0.0f);
            leaf.quadraticTo (14.0f * (float) side, -16.0f, 28.0f * (float) side, -8.0f);
            leaf.quadraticTo (14.0f * (float) side, 4.0f, 0.0f, 0.0f);
            const float flap = std::sin (t * 2.0f + (float) side) * 0.1f + bounce * 0.25f * (float) side;
            g.setColour (Colour (0xff7a9f84));
            g.fillPath (leaf, AffineTransform::rotation (flap * (float) -side)
                                  .translated (pivot.x + 3.0f * (float) side, pivot.y - (side < 0 ? 22.0f : 34.0f)));
        }

        // pétalos
        const int numPetals = 8;
        const float petalScale = 1.0f + 0.18f * bounce;
        for (int i = 0; i < numPetals; ++i)
        {
            const float ang = MathConstants<float>::twoPi * (float) i / (float) numPetals + t * 0.15f;
            const float pulse = petalScale + 0.04f * std::sin (t * 3.0f + (float) i);
            const Point<float> c (head.x + std::sin (ang) * 22.0f * pulse, head.y - std::cos (ang) * 22.0f * pulse);

            g.saveState();
            g.addTransform (AffineTransform::rotation (ang).translated (c.x, c.y));
            g.setColour ((i % 2 == 0) ? Colour (0xffb5646f) : Colour (0xffa4566a));
            g.fillEllipse (-8.5f, -13.0f, 17.0f, 26.0f);
            g.setColour (Colours::white.withAlpha (0.12f));
            g.fillEllipse (-4.0f, -10.0f, 5.0f, 12.0f);
            g.restoreState();
        }

        // cara
        const float faceR = 19.0f;
        g.setColour (Colour (0xff9a8648));
        g.fillEllipse (Rectangle<float> (faceR * 2.0f + 2.0f, faceR * 2.0f + 2.0f).withCentre (head.translated (0.0f, 1.5f)));
        g.setGradientFill (ColourGradient (Colour (0xffd8c47d), head.x - faceR, head.y - faceR,
                                           Colour (0xffbfa95f), head.x + faceR, head.y + faceR, false));
        g.fillEllipse (Rectangle<float> (faceR * 2.0f, faceR * 2.0f).withCentre (head));

        // mejillas
        g.setColour (Colour (0xffc9707f).withAlpha (0.55f));
        g.fillEllipse (Rectangle<float> (9.0f, 6.0f).withCentre ({ head.x - 12.5f, head.y + 6.0f }));
        g.fillEllipse (Rectangle<float> (9.0f, 6.0f).withCentre ({ head.x + 12.5f, head.y + 6.0f }));

        // ojos
        const Colour eyeCol (0xff2a2030);
        const bool happy = poke > 0.05f;
        const bool closed = blinking && ! happy;
        for (int side = -1; side <= 1; side += 2)
        {
            const Point<float> e (head.x + 8.0f * (float) side, head.y - 3.0f);
            g.setColour (eyeCol);
            if (happy || closed)
            {
                if (happy)
                {
                    // ojo feliz: ^
                    Path caret;
                    caret.startNewSubPath (e.x - 4.0f, e.y + 2.0f);
                    caret.lineTo (e.x, e.y - 2.5f);
                    caret.lineTo (e.x + 4.0f, e.y + 2.0f);
                    g.strokePath (caret, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
                }
                else
                {
                    g.drawLine (e.x - 3.5f, e.y + 1.0f, e.x + 3.5f, e.y + 1.0f, 2.0f);
                }
            }
            else
            {
                g.fillEllipse (Rectangle<float> (6.0f, 8.0f).withCentre (e));
                g.setColour (Colours::white.withAlpha (0.85f));
                g.fillEllipse (Rectangle<float> (2.2f, 2.2f).withCentre ({ e.x + 0.8f, e.y - 1.8f }));
            }
        }

        // boca
        g.setColour (eyeCol);
        if (singing || happy)
        {
            const float mh = 5.0f + 4.0f * bounce + (singing ? std::abs (std::sin (t * 8.0f)) * 2.0f : 0.0f);
            g.fillEllipse (Rectangle<float> (8.0f, mh).withCentre ({ head.x, head.y + 10.0f }));
            g.setColour (Colour (0xffc9707f));
            g.fillEllipse (Rectangle<float> (5.0f, mh * 0.45f).withCentre ({ head.x, head.y + 10.0f + mh * 0.22f }));
        }
        else
        {
            Path smile;
            smile.startNewSubPath (head.x - 6.0f, head.y + 7.5f);
            smile.quadraticTo (head.x, head.y + 14.0f, head.x + 6.0f, head.y + 7.5f);
            g.strokePath (smile, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        g.restoreState();

        // notitas que flotan mientras canta
        if (singing)
        {
            for (int k = 0; k < 3; ++k)
            {
                const float ph = std::fmod (t * 0.8f + (float) k / 3.0f, 1.0f);
                const float x = head.x + 34.0f + std::sin (ph * 7.0f + (float) k) * 8.0f;
                const float y = head.y - 12.0f - ph * 46.0f;
                g.setColour (toy::rainbow (k * 2 + 1).withAlpha (1.0f - ph));
                g.fillEllipse (Rectangle<float> (7.0f, 5.5f).withCentre ({ x, y }));
                g.drawLine (x + 3.0f, y, x + 3.0f, y - 10.0f, 1.6f);
            }
        }
    }

private:
    // estos dos se llaman desde el hilo de audio: solo tocan atómicos
    void handleNoteOn (juce::MidiKeyboardState*, int, int, float) override
    {
        ++held;
        pulse.store (1.0f);
    }

    void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override
    {
        held.store (juce::jmax (0, held.load() - 1));
    }

    void timerCallback() override
    {
        time += 1.0 / 30.0;
        bounce = juce::jmax (pulse.exchange (0.0f), bounce * 0.82f);
        poke *= 0.94f;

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

    juce::MidiKeyboardState& state;
    std::atomic<int>   held  { 0 };
    std::atomic<float> pulse { 0.0f };
    float bounce = 0.0f, poke = 0.0f;
    double time = 0.0, nextBlink = 2.0, blinkEnd = 0.0;
    bool blinking = false;
    juce::Random random;
};
