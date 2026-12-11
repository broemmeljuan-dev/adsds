#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SoundLibrary.h"
#include "ToyLookAndFeel.h"

//==============================================================================
// Un bloque de juguete en la biblioteca (con su dibujito)
//==============================================================================
class ToyBlock : public juce::Button
{
public:
    ToyBlock (int idx, const ToySoundPreset& p) : juce::Button (TXT (p.name)), index (idx), preset (p) {}

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto colour = juce::Colour (preset.colour);
        const bool selected = getToggleState();

        auto all  = getLocalBounds().toFloat().reduced (4.0f);
        auto base = all;
        base.removeFromBottom (7.0f);
        auto face = (down || selected) ? base.translated (0.0f, 5.0f) : base;
        if (over && ! down)
            face = face.translated (0.0f, -1.5f);

        // sombra / lateral del bloque
        g.setColour (colour.darker (0.6f));
        g.fillRoundedRectangle (all.withTrimmedTop (5.0f), 18.0f);

        // cara
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.4f), face.getX(), face.getY(),
                                                 colour, face.getX(), face.getBottom(), false));
        g.fillRoundedRectangle (face, 18.0f);

        g.setColour (selected ? toy::ink : colour.darker (0.4f));
        g.drawRoundedRectangle (face, 18.0f, selected ? 4.0f : 2.0f);

        // brillo
        g.setColour (juce::Colours::white.withAlpha (0.3f));
        g.fillRoundedRectangle (face.reduced (14.0f, 6.0f).removeFromTop (face.getHeight() * 0.18f), 6.0f);

        // dibujito
        auto iconArea = face.withTrimmedBottom (face.getHeight() * 0.27f).reduced (4.0f, 7.0f);
        const float side = juce::jmin (iconArea.getWidth(), iconArea.getHeight());
        drawIcon (g, juce::Rectangle<float> (side, side).withCentre (iconArea.getCentre()));

        // nombre
        auto textArea = face.withTop (face.getBottom() - face.getHeight() * 0.3f).reduced (4.0f, 0.0f);
        g.setFont (toy::font (18.0f));
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawFittedText (getButtonText(), textArea.translated (0.0f, 1.5f).toNearestInt(), juce::Justification::centred, 1);
        g.setColour (juce::Colours::white);
        g.drawFittedText (getButtonText(), textArea.toNearestInt(), juce::Justification::centred, 1);
    }

private:
    void drawIcon (juce::Graphics& g, juce::Rectangle<float> r)
    {
        auto X = [&] (float v) { return r.getX() + r.getWidth()  * v / 10.0f; };
        auto Y = [&] (float v) { return r.getY() + r.getHeight() * v / 10.0f; };
        auto S = [&] (float v) { return r.getWidth() * v / 10.0f; };
        auto rect = [&] (float x, float y, float w, float h, float corner = 0.8f)
        {
            g.fillRoundedRectangle (X (x), Y (y), S (w), S (h), S (corner));
        };

        const auto white = juce::Colours::white;
        const auto ink   = toy::ink.withAlpha (0.8f);

        switch (index)
        {
            case 0: // piano
                g.setColour (white);
                rect (0.5f, 2.0f, 9.0f, 6.5f, 1.0f);
                g.setColour (ink);
                for (int i = 0; i < 3; ++i) rect (2.0f + (float) i * 2.2f, 2.0f, 1.2f, 3.8f, 0.4f);
                g.setColour (ink.withAlpha (0.35f));
                for (int i = 1; i < 4; ++i) rect (0.5f + (float) i * 2.25f - 0.1f, 5.8f, 0.2f, 2.7f, 0.1f);
                break;

            case 1: // xilófono
                for (int i = 0; i < 5; ++i)
                {
                    g.setColour (white);
                    rect (0.8f + (float) i * 1.8f, 1.5f + (float) i * 0.5f, 1.4f, 7.0f - (float) i * 1.0f, 0.5f);
                }
                break;

            case 2: // nota musical
                g.setColour (white);
                g.fillEllipse (X (1.5f), Y (6.0f), S (3.6f), S (2.8f));
                g.fillEllipse (X (5.5f), Y (7.0f), S (3.6f), S (2.8f));
                rect (4.3f, 1.8f, 0.9f, 6.0f, 0.3f);
                rect (8.3f, 2.8f, 0.9f, 6.0f, 0.3f);
                rect (4.3f, 1.5f, 4.9f, 1.4f, 0.3f);
                break;

            case 3: // bocina de payaso
            {
                g.setColour (white);
                juce::Path horn;
                horn.addTriangle (X (1.0f), Y (4.5f), X (1.0f), Y (7.5f), X (6.5f), Y (9.0f));
                horn.addTriangle (X (1.0f), Y (4.5f), X (6.5f), Y (1.0f), X (6.5f), Y (9.0f));
                g.fillPath (horn);
                g.setColour (toy::red);
                g.fillEllipse (X (6.8f), Y (3.0f), S (3.0f), S (4.5f));
                break;
            }

            case 4: // marciano de pixeles
            {
                static const char* px[] = { "..X.....X..", "...X...X...", "..XXXXXXX..", ".XX.XXX.XX.", "XXXXXXXXXXX", "X.XXXXXXX.X", "X.X.....X.X", "...XX.XX..." };
                const float cw = S (10.0f) / 11.0f;
                g.setColour (white);
                for (int row = 0; row < 8; ++row)
                    for (int col = 0; col < 11; ++col)
                        if (px[row][col] == 'X')
                            g.fillRect (r.getX() + (float) col * cw, r.getY() + (float) row * cw + cw, cw * 0.92f, cw * 0.92f);
                break;
            }

            case 5: // robot
                g.setColour (white);
                rect (1.5f, 2.5f, 7.0f, 6.0f, 1.2f);
                rect (4.6f, 0.6f, 0.8f, 2.0f, 0.3f);
                g.fillEllipse (X (3.9f), Y (0.0f), S (2.2f), S (1.6f));
                g.setColour (ink);
                g.fillEllipse (X (2.9f), Y (4.0f), S (1.6f), S (1.6f));
                g.fillEllipse (X (5.5f), Y (4.0f), S (1.6f), S (1.6f));
                rect (3.0f, 6.7f, 4.0f, 0.8f, 0.3f);
                break;

            case 6: // órgano de feria (tubos)
                g.setColour (white);
                for (int i = 0; i < 5; ++i)
                {
                    const float h = 4.0f + (i == 2 ? 3.5f : (i % 2 == 0 ? 2.0f : 0.0f));
                    rect (0.7f + (float) i * 1.85f, 9.0f - h, 1.4f, h, 0.7f);
                }
                break;

            case 7: // kazoo
            {
                g.setColour (white);
                juce::Path tube;
                tube.addRoundedRectangle (X (1.0f), Y (4.0f), S (8.0f), S (2.4f), S (1.2f));
                g.fillPath (tube, juce::AffineTransform::rotation (-0.35f, r.getCentreX(), r.getCentreY()));
                g.setColour (ink);
                g.fillEllipse (X (4.2f), Y (4.0f), S (1.0f), S (1.0f));
                break;
            }

            case 8: // patito de goma
                g.setColour (white);
                g.fillEllipse (X (0.8f), Y (4.2f), S (6.8f), S (4.6f));
                g.fillEllipse (X (4.8f), Y (1.4f), S (3.4f), S (3.4f));
                g.setColour (toy::orange);
                {
                    juce::Path beak;
                    beak.addTriangle (X (8.0f), Y (2.6f), X (10.0f), Y (3.2f), X (8.0f), Y (3.8f));
                    g.fillPath (beak);
                }
                g.setColour (ink);
                g.fillEllipse (X (6.6f), Y (2.3f), S (0.6f), S (0.6f));
                break;

            default: break;
        }
    }

    int index;
    const ToySoundPreset& preset;
};

//==============================================================================
// PESTAÑA 1: Biblioteca de sonidos
//==============================================================================
class LibraryPage : public juce::Component
{
public:
    LibraryPage (JugueteriaProcessor& p)
        : processor (p),
          attachment (*p.apvts.getParameter ("sound"),
                      [this] (float v) { select ((int) std::round (v)); })
    {
        const auto& lib = getSoundLibrary();
        for (int i = 0; i < (int) lib.size(); ++i)
        {
            auto* b = blocks.add (new ToyBlock (i, lib[(size_t) i]));
            b->onClick = [this, i]
            {
                attachment.setValueAsCompleteGesture ((float) i);
                audition();
            };
            addAndMakeVisible (b);
        }

        attachment.sendInitialUpdate();
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (10);
        area.removeFromTop (34);

        const int cols = 3;
        const int rows = ((int) blocks.size() + cols - 1) / cols;
        const int cw = area.getWidth() / cols;
        const int ch = area.getHeight() / rows;

        for (int i = 0; i < blocks.size(); ++i)
            blocks[i]->setBounds (juce::Rectangle<int> (area.getX() + (i % cols) * cw,
                                                        area.getY() + (i / cols) * ch, cw, ch).reduced (6));
    }

    void paint (juce::Graphics& g) override
    {
        g.setFont (toy::font (24.0f));
        g.setColour (toy::ink);
        g.drawText (TXT ("¡Elegí tu juguete!  Tocá un bloque para escucharlo"),
                    getLocalBounds().removeFromTop (40), juce::Justification::centred);
    }

private:
    void select (int index)
    {
        for (int i = 0; i < blocks.size(); ++i)
            blocks[i]->setToggleState (i == index, juce::dontSendNotification);
    }

    // toca un Do central para escuchar el sonido elegido
    void audition()
    {
        auto& ks = processor.keyboardState;
        ks.noteOn (1, 60, 0.8f);
        juce::Timer::callAfterDelay (450, [&ks] { ks.noteOff (1, 60, 0.0f); });
    }

    JugueteriaProcessor& processor;
    juce::OwnedArray<ToyBlock> blocks;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// PESTAÑA 2: Perillas
//==============================================================================
struct ToyKnob
{
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    ToyKnob (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
             const juce::String& paramId, const juce::String& title, juce::Colour colour,
             std::function<juce::String (double)> formatter)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 20);
        slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
        slider.setColour (juce::Slider::textBoxTextColourId, toy::ink);
        slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::white.withAlpha (0.85f));
        slider.setColour (juce::Slider::textBoxOutlineColourId, toy::ink.withAlpha (0.25f));
        slider.setDoubleClickReturnValue (true, apvts.getParameter (paramId)->convertFrom0to1 (
                                                    apvts.getParameter (paramId)->getDefaultValue()));

        attachment = std::make_unique<Attachment> (apvts, paramId, slider);

        // el attachment pisa el formato de texto, así que se define después
        slider.textFromValueFunction = std::move (formatter);
        slider.updateText();

        label.setText (title, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (toy::font (17.0f));
        label.setColour (juce::Label::textColourId, toy::ink);

        parent.addAndMakeVisible (slider);
        parent.addAndMakeVisible (label);
    }

    void setBounds (juce::Rectangle<int> cell)
    {
        label.setBounds (cell.removeFromTop (22));
        slider.setBounds (cell);
    }

    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<Attachment> attachment;
};

class KnobsPage : public juce::Component
{
public:
    KnobsPage (JugueteriaProcessor& p)
    {
        auto& s = p.apvts;

        auto pct = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
        auto mult = [] (double v) { return "x" + juce::String (v, 2); };
        auto ms = [] (double v) { return juce::String (juce::roundToInt (v * 1000.0)) + " ms"; };
        auto hz = [] (double v) { return v >= 1000.0 ? juce::String (v / 1000.0, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; };

        volume   = add (s, "volume",        "Volumen",  toy::red,    pct);
        attack   = add (s, "attack",        "Ataque",   toy::orange, mult);
        release  = add (s, "release",       "Cola",     toy::yellow, mult);
        cutoff   = add (s, "cutoff",        "Brillo",   toy::green,  hz);

        delayT   = add (s, "delayTime",     "Tiempo",   toy::blue,   ms);
        delayFb  = add (s, "delayFeedback", "Rebotes",  toy::purple, pct);
        delayMix = add (s, "delayMix",      "Mezcla",   toy::pink,   pct);

        roomSize = add (s, "reverbSize",    TXT ("Tamaño"), toy::teal, pct);
        roomMix  = add (s, "reverbMix",     "Mezcla",   toy::blue,   pct);

        toyKnob  = add (s, "toy",           "JUGUETE",  toy::pink,   pct);
        toyKnob->label.setFont (toy::font (22.0f));
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (6);
        auto top = area.removeFromTop (area.getHeight() / 2).reduced (4);
        auto bottom = area.reduced (4);

        panelSound = top.removeFromLeft (top.getWidth() * 4 / 7).withTrimmedRight (6);
        panelEcho  = top.withTrimmedLeft (6);
        panelRoom  = bottom.removeFromLeft (bottom.getWidth() * 2 / 7).withTrimmedRight (6);
        panelToy   = bottom.withTrimmedLeft (6);

        layoutKnobs (panelSound, { volume, attack, release, cutoff });
        layoutKnobs (panelEcho,  { delayT, delayFb, delayMix });
        layoutKnobs (panelRoom,  { roomSize, roomMix });

        auto toyArea = panelToy.withTrimmedTop (30);
        toyKnob->setBounds (toyArea.removeFromLeft (juce::jmin (230, toyArea.getWidth() / 2)));
    }

    void paint (juce::Graphics& g) override
    {
        drawPanel (g, panelSound, "SONIDO", toy::red);
        drawPanel (g, panelEcho,  "ECO", toy::blue);
        drawPanel (g, panelRoom,  TXT ("SALÓN"), toy::teal);
        drawPanel (g, panelToy,   "MODO JUGUETE", toy::pink);

        auto txt = panelToy.reduced (16).withTrimmedLeft (juce::jmin (230, panelToy.getWidth() / 2) + 6).withTrimmedTop (30);
        g.setColour (toy::ink);
        g.setFont (toy::font (18.0f));
        g.drawFittedText (TXT ("Girá la perilla para convertir cualquier sonido en un juguete con las pilas gastadas: "
                               "baja la resolución, suena a parlantito de plástico y la afinación se tambalea."),
                          txt, juce::Justification::centredLeft, 6);
    }

private:
    ToyKnob* add (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& title,
                  juce::Colour c, std::function<juce::String (double)> fmt)
    {
        knobs.push_back (std::make_unique<ToyKnob> (*this, s, id, title, c, std::move (fmt)));
        return knobs.back().get();
    }

    static void layoutKnobs (juce::Rectangle<int> panel, std::initializer_list<ToyKnob*> list)
    {
        auto area = panel.withTrimmedTop (30).reduced (8, 2);
        const int w = area.getWidth() / (int) list.size();
        for (auto* k : list)
            k->setBounds (area.removeFromLeft (w));
    }

    static void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, juce::Colour c)
    {
        auto rf = r.toFloat();
        g.setColour (c.darker (0.3f).withAlpha (0.25f));
        g.fillRoundedRectangle (rf.translated (0.0f, 4.0f), 22.0f);
        g.setColour (juce::Colours::white.withAlpha (0.92f));
        g.fillRoundedRectangle (rf, 22.0f);
        g.setColour (c);
        g.drawRoundedRectangle (rf.reduced (1.5f), 22.0f, 3.5f);

        auto tag = rf.withHeight (26.0f).withWidth (juce::jmin (rf.getWidth() - 30.0f, 36.0f + 11.0f * (float) title.length()))
                     .withX (rf.getX() + 16.0f).withY (rf.getY() + 5.0f);
        g.setColour (c);
        g.fillRoundedRectangle (tag, 13.0f);
        g.setColour (juce::Colours::white);
        g.setFont (toy::font (15.0f));
        g.drawText (title, tag, juce::Justification::centred);
    }

    std::vector<std::unique_ptr<ToyKnob>> knobs;
    ToyKnob *volume, *attack, *release, *cutoff, *delayT, *delayFb, *delayMix, *roomSize, *roomMix, *toyKnob;
    juce::Rectangle<int> panelSound, panelEcho, panelRoom, panelToy;
};

//==============================================================================
// PESTAÑA 3: Teclado
//==============================================================================
class KeyboardPage : public juce::Component
{
public:
    KeyboardPage (JugueteriaProcessor& p)
        : keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
          attachment (*p.apvts.getParameter ("sound"),
                      [this] (float v) { showSound ((int) std::round (v)); })
    {
        prev.setButtonText ("<");
        next.setButtonText (">");
        octDown.setButtonText ("Oct -");
        octUp.setButtonText ("Oct +");

        prev.setColour (juce::TextButton::buttonColourId, toy::orange);
        next.setColour (juce::TextButton::buttonColourId, toy::orange);
        octDown.setColour (juce::TextButton::buttonColourId, toy::blue);
        octUp.setColour (juce::TextButton::buttonColourId, toy::blue);

        prev.onClick = [this] { step (-1); };
        next.onClick = [this] { step (+1); };
        octDown.onClick = [this] { shiftOctave (-1); };
        octUp.onClick   = [this] { shiftOctave (+1); };

        soundName.setJustificationType (juce::Justification::centred);
        soundName.setFont (toy::font (28.0f));
        soundName.setColour (juce::Label::textColourId, toy::ink);

        keyboard.setAvailableRange (24, 108);
        keyboard.setKeyWidth (46.0f);
        keyboard.setScrollButtonsVisible (false);
        keyboard.setVelocity (0.85f, true);
        keyboard.setMidiChannel (1);
        shiftOctave (0);

        for (auto* c : std::initializer_list<juce::Component*> { &prev, &next, &octDown, &octUp, &soundName, &keyboard })
            addAndMakeVisible (c);

        attachment.sendInitialUpdate();
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (10);
        auto top = area.removeFromTop (60);

        prev.setBounds (top.removeFromLeft (70));
        next.setBounds (top.removeFromRight (70));
        octDown.setBounds (top.removeFromLeft (100).withTrimmedLeft (10));
        octUp.setBounds (top.removeFromRight (100).withTrimmedRight (10));
        soundName.setBounds (top);

        area.removeFromTop (8);
        keyboard.setBounds (area);
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colours::white.withAlpha (0.6f));
        g.fillRoundedRectangle (getLocalBounds().reduced (4).toFloat(), 22.0f);
    }

private:
    void showSound (int i)
    {
        const auto& lib = getSoundLibrary();
        currentIndex = juce::jlimit (0, (int) lib.size() - 1, i);
        soundName.setText (TXT (lib[(size_t) currentIndex].name), juce::dontSendNotification);
    }

    void step (int dir)
    {
        const int n = (int) getSoundLibrary().size();
        attachment.setValueAsCompleteGesture ((float) ((currentIndex + dir + n) % n));
    }

    void shiftOctave (int dir)
    {
        octave = juce::jlimit (-2, 2, octave + dir);
        keyboard.setLowestVisibleKey (48 + 12 * octave);
        keyboard.setKeyPressBaseOctave (5 + octave);
    }

    ToyKeyboard keyboard;
    juce::TextButton prev, next, octDown, octUp;
    juce::Label soundName;
    int currentIndex = 0, octave = 0;
    juce::ParameterAttachment attachment;
};
