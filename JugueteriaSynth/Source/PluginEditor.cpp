#include "PluginEditor.h"

namespace
{
    constexpr int kWidth = 920, kHeight = 700;
    constexpr int kAwningH = 60;
    constexpr int kTitleH  = 84;
    constexpr int kTabsY   = kAwningH + kTitleH - 6;   // 138
    constexpr int kTabsH   = 52;
}

//==============================================================================
JugueteriaEditor::JugueteriaEditor (JugueteriaProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      libraryPage (p), studioPage (p), drawPage (p), mascot (p.keyboardState)
{
    setLookAndFeel (&laf);
    setSize (kWidth, kHeight);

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

    tabStudio.setToggleState (true, juce::dontSendNotification);
    showTab (1);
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
void JugueteriaEditor::drawAwning (juce::Graphics& g, juce::Rectangle<float> area) const
{
    // toldo a rayas vino / marfil gastado, con festón
    const int stripes = 16;
    const float sw = area.getWidth() / (float) stripes;
    const float bodyH = area.getHeight() - 16.0f;

    for (int i = 0; i < stripes; ++i)
    {
        const auto c = (i % 2 == 0) ? juce::Colour (0xff6b3341) : juce::Colour (0xff8f8676);
        const float x = area.getX() + (float) i * sw;

        g.setColour (c);
        g.fillRect (x, area.getY(), sw + 0.5f, bodyH);
        g.fillEllipse (x, area.getY() + bodyH - sw * 0.5f, sw, sw);
    }

    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRect (area.getX(), area.getY() + bodyH - 6.0f, area.getWidth(), 6.0f);
}

void JugueteriaEditor::drawTitle (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const juce::String title = TXT ("JUGUETERÍA SYNTH");
    const float fontH = 36.0f;
    const auto font = toy::font (fontH);

    std::vector<float> widths;
    float total = 0.0f;
    for (auto ch : title)
    {
        float w = fontH * 0.4f;
        if (ch != ' ')
        {
            juce::GlyphArrangement ga;
            ga.addLineOfText (font, juce::String::charToString (ch), 0.0f, 0.0f);
            w = ga.getBoundingBox (0, -1, true).getWidth() + 9.0f;
        }
        widths.push_back (w);
        total += w;
    }

    auto sign = juce::Rectangle<float> (total + 56.0f, area.getHeight() - 16.0f).withCentre (area.getCentre());
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (sign.translated (0.0f, 5.0f), 16.0f);
    g.setColour (juce::Colour (0xff4a3526));
    g.fillRoundedRectangle (sign, 16.0f);
    g.setColour (juce::Colour (0xff2e2118));
    g.drawRoundedRectangle (sign.reduced (2.0f), 16.0f, 3.0f);

    float x = sign.getX() + 28.0f;
    int colourIdx = 0;
    g.setFont (font);
    for (int i = 0; i < title.length(); ++i)
    {
        const auto ch = title[i];
        if (ch != ' ')
        {
            auto cell = juce::Rectangle<float> (x, sign.getY() + 4.0f, widths[(size_t) i], sign.getHeight() - 8.0f);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.drawText (juce::String::charToString (ch), cell.translated (1.5f, 2.5f), juce::Justification::centred);
            g.setColour (toy::rainbow (colourIdx++));
            g.drawText (juce::String::charToString (ch), cell, juce::Justification::centred);
        }
        x += widths[(size_t) i];
    }
}

void JugueteriaEditor::paint (juce::Graphics& g)
{
    // pared de la juguetería de noche
    g.setGradientFill (juce::ColourGradient (toy::bgTop, 0.0f, 0.0f, toy::bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // confeti / lunares casi invisibles
    juce::Random rnd (42);
    for (int i = 0; i < 70; ++i)
    {
        const float x = rnd.nextFloat() * (float) getWidth();
        const float y = rnd.nextFloat() * (float) getHeight();
        const float d = 8.0f + rnd.nextFloat() * 18.0f;
        g.setColour (toy::rainbow (i).withAlpha (0.07f));
        if (i % 3 == 0)
            g.fillRoundedRectangle (x, y, d, d, 3.0f);
        else
            g.fillEllipse (x, y, d, d);
    }

    drawAwning (g, juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), (float) kAwningH));
    drawTitle  (g, juce::Rectangle<float> (0.0f, (float) kAwningH - 6.0f, (float) getWidth(), (float) kTitleH));

    // repisa donde se apoya la mascota
    g.setColour (juce::Colour (0xff3a2a1f));
    g.fillRoundedRectangle ((float) getWidth() - 176.0f, (float) kTabsY + (float) kTabsH + 1.0f, 168.0f, 6.0f, 3.0f);

    // piso de madera
    auto floorR = juce::Rectangle<float> (0.0f, (float) getHeight() - 14.0f, (float) getWidth(), 14.0f);
    g.setColour (juce::Colour (0xff3a2a1f));
    g.fillRect (floorR);
    g.setColour (juce::Colour (0xff261b13));
    g.fillRect (floorR.withHeight (3.0f));
}

void JugueteriaEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (kTabsY);
    area.removeFromBottom (14);

    auto tabs = area.removeFromTop (kTabsH).reduced (14, 2);
    const int tw = 160;
    tabLibrary.setBounds (tabs.removeFromLeft (tw));
    tabs.removeFromLeft (10);
    tabStudio.setBounds (tabs.removeFromLeft (tw));
    tabs.removeFromLeft (10);
    tabDraw.setBounds (tabs.removeFromLeft (tw));

    mascot.setBounds (getWidth() - 176, kAwningH - 2, 168, kTabsY + kTabsH - kAwningH + 2);

    auto content = area.withTrimmedTop (8).reduced (10, 4);
    libraryPage.setBounds (content);
    studioPage.setBounds (content);
    drawPage.setBounds (content);
}
