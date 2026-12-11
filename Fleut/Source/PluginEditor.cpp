#include "PluginEditor.h"

namespace
{
    constexpr int kWidth = 1200, kHeight = 700;
    constexpr int kLeftW = 920;                        // zona de trabajo; a la derecha vive la flor
    constexpr int kAwningH = 60;
    constexpr int kTitleH  = 84;
    constexpr int kTabsY   = kAwningH + kTitleH - 6;   // 138
    constexpr int kTabsH   = 52;
    constexpr int kFloorH  = 16;
}

//==============================================================================
JugueteriaEditor::JugueteriaEditor (JugueteriaProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      libraryPage (p), studioPage (p), drawPage (p), mascot (p.keyboardState)
{
    setLookAndFeel (&laf);

    struct TabDef { juce::TextButton* b; const char* text; juce::Colour c; };
    for (auto& t : { TabDef { &tabLibrary, "Biblioteca", toy::red },
                     TabDef { &tabStudio,  "Estudio",    toy::blue },
                     TabDef { &tabDraw,    "Dibujo",     toy::green } })
    {
        t.b->setButtonText (TXT (t.text));
        t.b->setColour (juce::TextButton::buttonColourId, t.c);
        t.b->setRadioGroupId (1);
        t.b->setClickingTogglesState (true);
        addAndMakeVisible (t.b);
    }

    tabLibrary.onClick = [this] { showTab (0); };
    tabStudio.onClick  = [this] { showTab (1); };
    tabDraw.onClick    = [this] { showTab (2); };

    addChildComponent (libraryPage);
    addChildComponent (studioPage);
    addChildComponent (drawPage);
    addAndMakeVisible (mascot);
    addAndMakeVisible (grime);      // siempre arriba de todo, no intercepta el mouse

    tabStudio.setToggleState (true, juce::dontSendNotification);
    showTab (1);

    setSize (kWidth, kHeight);
}

JugueteriaEditor::~JugueteriaEditor()
{
    setLookAndFeel (nullptr);
}

void JugueteriaEditor::showTab (int index)
{
    libraryPage.setVisible (index == 0);
    studioPage.setVisible (index == 1);
    drawPage.setVisible (index == 2);
}

//==============================================================================
void JugueteriaEditor::drawWall (juce::Graphics& g) const
{
    using namespace juce;
    const float w = (float) getWidth(), h = (float) getHeight();

    g.setGradientFill (ColourGradient (toy::bgTop, 0.0f, 0.0f, toy::bgBottom, 0.0f, h, false));
    g.fillAll();

    // papel tapiz a rayas
    for (float x = 0.0f; x < w; x += 40.0f)
    {
        g.setColour (Colours::white.withAlpha (0.02f));
        g.fillRect (x, 0.0f, 20.0f, h);
    }

    // juguetitos desvaídos en la pared
    Random rnd (42);
    for (int i = 0; i < 70; ++i)
    {
        const float x = rnd.nextFloat() * w;
        const float y = rnd.nextFloat() * h;
        const float d = 8.0f + rnd.nextFloat() * 18.0f;
        g.setColour (toy::rainbow (i).withAlpha (0.06f));
        if (i % 3 == 0)
            g.fillRoundedRectangle (x, y, d, d, 3.0f);
        else
            g.fillEllipse (x, y, d, d);
    }

    // manchas de humedad
    for (int i = 0; i < 6; ++i)
    {
        const float cx = rnd.nextFloat() * w, cy = rnd.nextFloat() * h * 0.7f;
        const float rad = 60.0f + rnd.nextFloat() * 120.0f;
        g.setGradientFill (ColourGradient (Colour (0xff4a3418).withAlpha (0.18f), cx, cy,
                                           Colour (0xff4a3418).withAlpha (0.0f), cx + rad, cy, true));
        g.fillEllipse (cx - rad, cy - rad * 0.8f, rad * 2.0f, rad * 1.6f);
    }
}

void JugueteriaEditor::drawAwning (juce::Graphics& g, juce::Rectangle<float> area) const
{
    using namespace juce;

    const int stripes = 24;
    const float sw = area.getWidth() / (float) stripes;
    const float bodyH = area.getHeight() - 16.0f;

    // sombra que el toldo tira sobre la pared
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.5f), 0.0f, bodyH + sw * 0.5f,
                                       Colours::transparentBlack, 0.0f, bodyH + sw * 0.5f + 34.0f, false));
    g.fillRect (area.getX(), bodyH, area.getWidth(), sw * 0.5f + 34.0f);

    for (int i = 0; i < stripes; ++i)
    {
        const auto c = (i % 2 == 0) ? Colour (0xff7a3a49) : Colour (0xff9a917f);
        const float x = area.getX() + (float) i * sw;

        Path stripe;
        stripe.addRectangle (x, area.getY(), sw + 0.5f, bodyH);
        stripe.addEllipse (x, bodyH - sw * 0.5f, sw, sw);

        // tela con degradé vertical y pliegue lateral
        g.setGradientFill (ColourGradient (c.brighter (0.15f), 0.0f, area.getY(),
                                           c.darker (0.4f), 0.0f, bodyH + sw * 0.5f, false));
        g.fillPath (stripe);
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.0f), x, 0.0f,
                                           Colours::black.withAlpha (0.3f), x + sw, 0.0f, false));
        g.fillPath (stripe);

        Path edge;
        edge.addCentredArc (x + sw * 0.5f, bodyH, sw * 0.5f, sw * 0.5f, 0.0f,
                            MathConstants<float>::halfPi, MathConstants<float>::halfPi * 3.0f, true);
        g.setColour (c.darker (0.7f).withAlpha (0.7f));
        g.strokePath (edge, PathStrokeType (2.0f));
    }

    // barra de arriba
    g.setColour (Colour (0xff2a1d14));
    g.fillRect (area.getX(), area.getY(), area.getWidth(), 5.0f);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.fillRect (area.getX(), area.getY(), area.getWidth(), 1.5f);

    // goteras que cuelgan de las puntas
    Random rnd (17);
    for (int i = 0; i < 12; ++i)
    {
        const float x = area.getX() + ((float) rnd.nextInt (stripes) + 0.5f) * sw - 1.2f;
        const float y0 = bodyH + sw * 0.5f - 3.0f;
        const float len = 12.0f + rnd.nextFloat() * 36.0f;
        g.setGradientFill (ColourGradient (Colour (0xff1a1008).withAlpha (0.4f), x, y0,
                                           Colour (0xff1a1008).withAlpha (0.0f), x, y0 + len, false));
        g.fillRoundedRectangle (x, y0, 2.6f, len, 1.3f);
    }
}

void JugueteriaEditor::drawTitle (juce::Graphics& g, juce::Rectangle<float> area) const
{
    using namespace juce;

    const String title ("FLEUT");
    const float fontH = 44.0f;
    const auto font = toy::font (fontH);

    std::vector<float> widths;
    float total = 0.0f;
    for (auto ch : title)
    {
        GlyphArrangement ga;
        ga.addLineOfText (font, String::charToString (ch), 0.0f, 0.0f);
        const float cw = ga.getBoundingBox (0, -1, true).getWidth() + 14.0f;
        widths.push_back (cw);
        total += cw;
    }

    auto sign = Rectangle<float> (total + 90.0f, area.getHeight() - 28.0f).withCentre (area.getCentre().translated (0.0f, 2.0f));

    toy::drawRaised (g, sign, 16.0f, Colour (0xff5a4030), 7.0f);

    // veta de la madera
    {
        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addRoundedRectangle (sign, 16.0f);
        g.reduceClipRegion (clip);

        Random rnd (9);
        for (int i = 0; i < 12; ++i)
        {
            const float y0 = sign.getY() + rnd.nextFloat() * sign.getHeight();
            const float ph = rnd.nextFloat() * 6.0f;
            Path grain;
            grain.startNewSubPath (sign.getX(), y0);
            for (float x = sign.getX(); x <= sign.getRight(); x += 10.0f)
                grain.lineTo (x, y0 + std::sin (x * 0.03f + ph) * 1.8f);
            g.setColour ((i % 2 == 0 ? Colours::black : Colours::white).withAlpha (0.1f));
            g.strokePath (grain, PathStrokeType (1.0f));
        }
    }

    // clavos
    for (auto c : { sign.getTopLeft().translated (14.0f, 14.0f), sign.getTopRight().translated (-14.0f, 14.0f),
                    sign.getBottomLeft().translated (14.0f, -14.0f), sign.getBottomRight().translated (-14.0f, -14.0f) })
    {
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillEllipse (Rectangle<float> (8.0f, 8.0f).withCentre (c.translated (0.0f, 1.5f)));
        g.setGradientFill (ColourGradient (Colour (0xffa59d8a), c.x - 3.0f, c.y - 3.0f, Colour (0xff4a463c), c.x + 3.0f, c.y + 3.0f, false));
        g.fillEllipse (Rectangle<float> (7.0f, 7.0f).withCentre (c));
    }

    // letras con volumen (extrusión + luz arriba)
    float x = sign.getCentreX() - total * 0.5f;
    int colourIdx = 0;
    g.setFont (font);
    for (int i = 0; i < title.length(); ++i)
    {
        const auto cell = Rectangle<float> (x, sign.getY() + 2.0f, widths[(size_t) i], sign.getHeight() - 4.0f);
        const auto ch = String::charToString (title[i]);
        const auto col = toy::rainbow (colourIdx++ * 2 + 1);

        for (int d = 7; d >= 1; --d)
        {
            g.setColour (col.darker (0.85f));
            g.drawText (ch, cell.translated ((float) d * 0.45f, (float) d * 0.9f), Justification::centred);
        }

        g.setColour (col);
        g.drawText (ch, cell, Justification::centred);

        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (cell.withHeight (cell.getHeight() * 0.42f).toNearestInt());
            g.setColour (Colours::white.withAlpha (0.24f));
            g.drawText (ch, cell, Justification::centred);
        }

        x += widths[(size_t) i];
    }
}

void JugueteriaEditor::drawFloor (juce::Graphics& g, juce::Rectangle<float> r) const
{
    using namespace juce;

    g.setGradientFill (ColourGradient (Colour (0xff4a3526), 0.0f, r.getY(), Colour (0xff26190f), 0.0f, r.getBottom(), false));
    g.fillRect (r);

    Random rnd (3);
    for (float x = 40.0f; x < r.getRight(); x += 90.0f + rnd.nextFloat() * 40.0f)
    {
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRect (x, r.getY(), 1.6f, r.getHeight());
    }

    g.setColour (Colours::white.withAlpha (0.16f));
    g.fillRect (r.getX(), r.getY(), r.getWidth(), 1.6f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillRect (r.getX(), r.getY() - 5.0f, r.getWidth(), 5.0f);
}

void JugueteriaEditor::renderBackground()
{
    if (getWidth() <= 0 || getHeight() <= 0)
        return;

    background = juce::Image (juce::Image::ARGB, getWidth(), getHeight(), true);
    juce::Graphics g (background);

    drawWall (g);
    drawAwning (g, juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), (float) kAwningH));
    drawTitle  (g, juce::Rectangle<float> (0.0f, (float) kAwningH - 6.0f, (float) getWidth(), (float) kTitleH));
    drawFloor  (g, juce::Rectangle<float> (0.0f, (float) (getHeight() - kFloorH), (float) getWidth(), (float) kFloorH));
}

void JugueteriaEditor::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);
}

void JugueteriaEditor::resized()
{
    auto area = getLocalBounds().withWidth (kLeftW);
    area.removeFromTop (kTabsY);
    area.removeFromBottom (kFloorH);

    auto tabs = area.removeFromTop (kTabsH).reduced (14, 2);
    const int tw = 160;
    tabLibrary.setBounds (tabs.removeFromLeft (tw));
    tabs.removeFromLeft (10);
    tabStudio.setBounds (tabs.removeFromLeft (tw));
    tabs.removeFromLeft (10);
    tabDraw.setBounds (tabs.removeFromLeft (tw));

    auto content = area.withTrimmedTop (8).reduced (10, 4);
    libraryPage.setBounds (content);
    studioPage.setBounds (content);
    drawPage.setBounds (content);

    mascot.setBounds (kLeftW + 6, kTabsY + 2, getWidth() - kLeftW - 14, getHeight() - kFloorH - kTabsY - 8);
    grime.setBounds (getLocalBounds());

    renderBackground();
}
