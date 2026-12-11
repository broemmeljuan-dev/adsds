#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ToyLookAndFeel.h"
#include "Pages.h"

//==============================================================================
// PESTAÑA: Dibujo
//
// Lo que dibujás se convierte en música:
//   - la altura de cada trazo es la nota (siempre dentro de una escala)
//   - al darle a "Tocar", un cabezal recorre el lienzo de izquierda a derecha
//     en bucle y toca todo lo que va cruzando
//   - mientras dibujás también suena, así escuchás lo que trazás
//==============================================================================
class DrawPage : public juce::Component, private juce::Timer
{
public:
    explicit DrawPage (JugueteriaProcessor& p)
        : processor (p), picker (p)
    {
        playBtn.setButtonText ("Tocar");
        playBtn.setClickingTogglesState (true);
        playBtn.setColour (juce::TextButton::buttonColourId, toy::green);
        playBtn.onClick = [this] { setPlaying (playBtn.getToggleState()); };

        clearBtn.setButtonText ("Borrar todo");
        clearBtn.setColour (juce::TextButton::buttonColourId, toy::red);
        clearBtn.onClick = [this] { pushHistory(); strokes.clear(); rasterise(); repaint(); };

        undoBtn.setButtonText ("Deshacer");
        undoBtn.setColour (juce::TextButton::buttonColourId, toy::orange);
        undoBtn.onClick = [this] { undo(); };

        eraserBtn.setButtonText ("Goma");
        eraserBtn.setClickingTogglesState (true);
        eraserBtn.setColour (juce::TextButton::buttonColourId, toy::purple);

        scaleBtn.setColour (juce::TextButton::buttonColourId, toy::blue);
        scaleBtn.onClick = [this] { scaleIndex = (scaleIndex + 1) % numScales; updateScaleText(); repaint(); };
        updateScaleText();

        tempo.setSliderStyle (juce::Slider::LinearHorizontal);
        tempo.setRange (50.0, 220.0, 1.0);
        tempo.setValue (110.0, juce::dontSendNotification);
        tempo.setTextBoxStyle (juce::Slider::TextBoxRight, false, 90, 22);
        tempo.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " BPM"; };
        tempo.updateText();
        tempo.setColour (juce::Slider::thumbColourId, toy::yellow);
        tempo.setColour (juce::Slider::trackColourId, toy::yellow.darker (0.3f));
        tempo.setColour (juce::Slider::textBoxTextColourId, toy::text);
        tempo.setColour (juce::Slider::textBoxBackgroundColourId, toy::ink.withAlpha (0.75f));
        tempo.setColour (juce::Slider::textBoxOutlineColourId, toy::dim.withAlpha (0.35f));

        tempoLabel.setText ("Tempo", juce::dontSendNotification);
        tempoLabel.setFont (toy::font (17.0f));
        tempoLabel.setColour (juce::Label::textColourId, toy::text);

        for (auto* c : std::initializer_list<juce::Component*> { &playBtn, &clearBtn, &undoBtn, &eraserBtn, &scaleBtn,
                                                                 &picker, &tempoLabel, &tempo })
            addAndMakeVisible (c);

        startTimerHz (60);
    }

    ~DrawPage() override
    {
        stopTimer();
        releaseAllNotes();
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (8, 6);

        auto row1 = area.removeFromTop (46);
        playBtn.setBounds   (row1.removeFromLeft (110));  row1.removeFromLeft (8);
        clearBtn.setBounds  (row1.removeFromLeft (130));  row1.removeFromLeft (8);
        undoBtn.setBounds   (row1.removeFromLeft (110));  row1.removeFromLeft (8);
        eraserBtn.setBounds (row1.removeFromLeft (90));   row1.removeFromLeft (8);
        scaleBtn.setBounds  (row1.removeFromLeft (230));

        area.removeFromTop (4);
        auto row2 = area.removeFromTop (44);
        picker.setBounds (row2.removeFromLeft (380));
        row2.removeFromLeft (20);
        tempoLabel.setBounds (row2.removeFromLeft (60));
        tempo.setBounds (row2);

        area.removeFromTop (4);
        canvas = area;
        rasterise();
    }

    //--------------------------------------------------------------------------
    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        auto cf = canvas.toFloat();

        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (cf.translated (0.0f, 4.0f), 18.0f);
        g.setColour (Colour (0xff16121f));
        g.fillRoundedRectangle (cf, 18.0f);

        {
            Graphics::ScopedSaveState ss (g);
            Path clip;
            clip.addRoundedRectangle (cf, 18.0f);
            g.reduceClipRegion (clip);

            // bandas: las filas que son la nota base de la escala se marcan
            const int len = scaleLength();
            const float rh = cf.getHeight() / (float) kRows;
            for (int r = 0; r < kRows; ++r)
            {
                const float y = cf.getBottom() - (float) (r + 1) * rh;
                if (r % len == 0)
                {
                    g.setColour (toy::purple.withAlpha (0.14f));
                    g.fillRect (cf.getX(), y, cf.getWidth(), rh);
                }
                g.setColour (Colours::white.withAlpha (0.04f));
                g.drawHorizontalLine ((int) y, cf.getX(), cf.getRight());
            }

            const float cw = cf.getWidth() / (float) kCols;
            for (int c = 1; c < kCols; ++c)
            {
                g.setColour (Colours::white.withAlpha (c % 4 == 0 ? 0.09f : 0.035f));
                g.drawVerticalLine ((int) (cf.getX() + (float) c * cw), cf.getY(), cf.getBottom());
            }

            // trazos
            for (auto& s : strokes)
                paintStroke (g, s);
            if (drawingNow)
                paintStroke (g, current);

            // celdas que acaban de sonar
            const double now = Time::getMillisecondCounterHiRes();
            if (litCol >= 0 && now < litUntil)
            {
                const float k = (float) ((litUntil - now) / (stepMs * 0.9));
                for (int r = 0; r < kRows; ++r)
                    if (ink[litCol][r])
                    {
                        const auto c = Point<float> (cf.getX() + ((float) litCol + 0.5f) * cw,
                                                     cf.getBottom() - ((float) r + 0.5f) * rh);
                        g.setColour (toy::text.withAlpha (0.55f * jlimit (0.0f, 1.0f, k)));
                        g.fillEllipse (Rectangle<float> (22.0f, 22.0f).withCentre (c));
                    }
            }

            // cabezal
            if (playing)
            {
                const float phase = (float) jlimit (0.0, 1.0, (now - lastStepMs) / stepMs);
                const int   col   = (step - 1 + kCols) % kCols;
                const float x     = cf.getX() + ((float) col + phase) * cw;
                g.setGradientFill (ColourGradient (toy::text.withAlpha (0.0f), x - 22.0f, 0.0f,
                                                   toy::text.withAlpha (0.18f), x, 0.0f, false));
                g.fillRect (x - 22.0f, cf.getY(), 22.0f, cf.getHeight());
                g.setColour (toy::text.withAlpha (0.85f));
                g.fillRect (x - 1.5f, cf.getY(), 3.0f, cf.getHeight());
            }

            if (strokes.empty() && ! drawingNow)
            {
                g.setColour (toy::dim);
                g.setFont (toy::font (20.0f));
                g.drawFittedText (TXT ("Dibujá acá con el mouse. La altura es la nota;\n"
                                       "apretá «Tocar» y el cabezal la va tocando de izquierda a derecha."),
                                  canvas.reduced (40), Justification::centred, 3);
            }
        }

        g.setColour (toy::purple.withAlpha (0.7f));
        g.drawRoundedRectangle (cf.reduced (1.0f), 18.0f, 2.5f);
    }

    //--------------------------------------------------------------------------
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! canvas.contains (e.getPosition()))
            return;

        pushHistory();

        if (eraserBtn.getToggleState())
        {
            eraseAt (e.getPosition());
            return;
        }

        current.pts.clear();
        current.colour = toy::rainbow (colourIndex++);
        current.pts.push_back (toNorm (e.getPosition()));
        drawingNow = true;
        playLive (rowFor (current.pts.back().y));
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (eraserBtn.getToggleState())
        {
            if (canvas.contains (e.getPosition()))
                eraseAt (e.getPosition());
            return;
        }

        if (! drawingNow)
            return;

        const auto n = toNorm (e.getPosition());
        const auto last = current.pts.back();
        if (std::abs (n.x - last.x) * (float) canvas.getWidth() + std::abs (n.y - last.y) * (float) canvas.getHeight() < 2.0f)
            return;

        current.pts.push_back (n);
        playLive (rowFor (n.y));
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (drawingNow)
        {
            strokes.push_back (current);
            drawingNow = false;
            rasterise();
        }
        stopLive();
        repaint();
    }

private:
    static constexpr int kCols = 32;
    static constexpr int kRows = 15;
    static constexpr int numScales = 4;

    struct Stroke
    {
        std::vector<juce::Point<float>> pts;   // coordenadas normalizadas 0..1
        juce::Colour colour;
    };

    struct ActiveNote { int note; double offAt; };

    //--------------------------------------------------------------------------
    const std::vector<int>& scaleSteps() const
    {
        static const std::vector<int> scales[numScales] = {
            { 0, 2, 4, 7, 9 },                         // pentatónica mayor
            { 0, 2, 4, 5, 7, 9, 11 },                  // mayor
            { 0, 2, 3, 5, 7, 8, 10 },                  // menor
            { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }  // cromática
        };
        return scales[scaleIndex];
    }

    int scaleLength() const { return (int) scaleSteps().size(); }

    int noteForRow (int row) const
    {
        const auto& sc = scaleSteps();
        const int len = (int) sc.size();
        return 48 + 12 * (row / len) + sc[(size_t) (row % len)];
    }

    void updateScaleText()
    {
        static const char* names[numScales] = { "Pentatónica", "Mayor", "Menor", "Cromática" };
        scaleBtn.setButtonText (TXT ("Escala: ") + TXT (names[scaleIndex]));
    }

    juce::Point<float> toNorm (juce::Point<int> p) const
    {
        return { juce::jlimit (0.0f, 1.0f, (float) (p.x - canvas.getX()) / (float) juce::jmax (1, canvas.getWidth())),
                 juce::jlimit (0.0f, 1.0f, (float) (p.y - canvas.getY()) / (float) juce::jmax (1, canvas.getHeight())) };
    }

    static int rowFor (float normY)
    {
        return juce::jlimit (0, kRows - 1, (int) ((1.0f - normY) * (float) kRows));
    }

    //--------------------------------------------------------------------------
    void paintStroke (juce::Graphics& g, const Stroke& s) const
    {
        if (s.pts.empty())
            return;

        auto toPx = [this] (juce::Point<float> p)
        {
            return juce::Point<float> ((float) canvas.getX() + p.x * (float) canvas.getWidth(),
                                       (float) canvas.getY() + p.y * (float) canvas.getHeight());
        };

        juce::Path path;
        path.startNewSubPath (toPx (s.pts.front()));
        for (size_t i = 1; i < s.pts.size(); ++i)
            path.lineTo (toPx (s.pts[i]));
        if (s.pts.size() == 1)
            path.lineTo (toPx (s.pts.front()).translated (0.1f, 0.0f));

        g.setColour (s.colour.withAlpha (0.2f));
        g.strokePath (path, juce::PathStrokeType (18.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (s.colour);
        g.strokePath (path, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // convierte los trazos en la grilla de notas que lee el cabezal
    void rasterise()
    {
        for (auto& col : ink)
            for (auto& cell : col)
                cell = false;

        auto mark = [this] (float x, float y)
        {
            const int c = juce::jlimit (0, kCols - 1, (int) (x * (float) kCols));
            ink[c][rowFor (y)] = true;
        };

        for (auto& s : strokes)
        {
            if (s.pts.size() == 1)
                mark (s.pts[0].x, s.pts[0].y);

            for (size_t i = 1; i < s.pts.size(); ++i)
            {
                const auto a = s.pts[i - 1], b = s.pts[i];
                const int n = juce::jmax (2, (int) (a.getDistanceFrom (b) * 400.0f));
                for (int k = 0; k <= n; ++k)
                {
                    const float t = (float) k / (float) n;
                    mark (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
                }
            }
        }
    }

    void eraseAt (juce::Point<int> p)
    {
        const float radius = 20.0f;
        const auto before = strokes.size();

        strokes.erase (std::remove_if (strokes.begin(), strokes.end(), [&] (const Stroke& s)
        {
            for (auto& q : s.pts)
            {
                const float px = (float) canvas.getX() + q.x * (float) canvas.getWidth();
                const float py = (float) canvas.getY() + q.y * (float) canvas.getHeight();
                if (juce::Point<float> (px, py).getDistanceFrom (p.toFloat()) < radius)
                    return true;
            }
            return false;
        }), strokes.end());

        if (strokes.size() != before)
        {
            rasterise();
            repaint();
        }
    }

    void pushHistory()
    {
        history.push_back (strokes);
        if (history.size() > 40)
            history.erase (history.begin());
    }

    void undo()
    {
        if (history.empty())
            return;
        strokes = history.back();
        history.pop_back();
        rasterise();
        repaint();
    }

    //--------------------------------------------------------------------------
    void setPlaying (bool shouldPlay)
    {
        playing = shouldPlay;
        playBtn.setButtonText (playing ? "Parar" : "Tocar");

        if (playing)
        {
            step = 0;
            stepMs = 60000.0 / tempo.getValue() / 2.0;
            lastStepMs = nextStepMs = juce::Time::getMillisecondCounterHiRes();
        }
        else
        {
            releaseAllNotes();
        }
        repaint();
    }

    void noteOn (int note, double lengthMs)
    {
        auto& ks = processor.keyboardState;
        for (auto it = active.begin(); it != active.end();)
        {
            if (it->note == note) { ks.noteOff (1, note, 0.0f); it = active.erase (it); }
            else ++it;
        }
        ks.noteOn (1, note, 0.7f);
        active.push_back ({ note, juce::Time::getMillisecondCounterHiRes() + lengthMs });
    }

    void triggerColumn (int col)
    {
        int count = 0;
        for (int r = 0; r < kRows && count < 5; ++r)
            if (ink[col][r])
            {
                noteOn (noteForRow (r), stepMs * 0.85);
                ++count;
            }

        if (count > 0)
        {
            litCol = col;
            litUntil = juce::Time::getMillisecondCounterHiRes() + stepMs * 0.9;
        }
    }

    void playLive (int row)
    {
        if (row == liveRow)
            return;
        stopLive();
        liveRow = row;
        processor.keyboardState.noteOn (1, noteForRow (row), 0.75f);
        liveNote = noteForRow (row);
    }

    void stopLive()
    {
        if (liveNote >= 0)
            processor.keyboardState.noteOff (1, liveNote, 0.0f);
        liveNote = -1;
        liveRow = -1;
    }

    void releaseAllNotes()
    {
        for (auto& a : active)
            processor.keyboardState.noteOff (1, a.note, 0.0f);
        active.clear();
        stopLive();
    }

    void timerCallback() override
    {
        const double now = juce::Time::getMillisecondCounterHiRes();

        for (auto it = active.begin(); it != active.end();)
        {
            if (now >= it->offAt)
            {
                processor.keyboardState.noteOff (1, it->note, 0.0f);
                it = active.erase (it);
            }
            else ++it;
        }

        if (playing)
        {
            stepMs = 60000.0 / tempo.getValue() / 2.0;   // corcheas
            while (now >= nextStepMs)
            {
                triggerColumn (step);
                lastStepMs = nextStepMs;
                nextStepMs += stepMs;
                step = (step + 1) % kCols;
            }
        }

        if (playing || now < litUntil)
            repaint (canvas);
    }

    //--------------------------------------------------------------------------
    JugueteriaProcessor& processor;
    SoundPicker picker;

    juce::TextButton playBtn, clearBtn, undoBtn, eraserBtn, scaleBtn;
    juce::Slider tempo;
    juce::Label tempoLabel;

    juce::Rectangle<int> canvas;
    std::vector<Stroke> strokes;
    std::vector<std::vector<Stroke>> history;
    Stroke current;
    bool drawingNow = false;
    int colourIndex = 0;

    bool ink[kCols][kRows] {};
    int scaleIndex = 0;

    bool playing = false;
    int step = 0;
    double stepMs = 272.0, nextStepMs = 0.0, lastStepMs = 0.0;
    int litCol = -1;
    double litUntil = 0.0;

    std::vector<ActiveNote> active;
    int liveRow = -1, liveNote = -1;
};
