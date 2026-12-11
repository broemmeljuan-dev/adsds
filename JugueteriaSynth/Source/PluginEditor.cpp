#include "PluginEditor.h"

namespace
{
    constexpr int kWidth = 920, kHeight = 620;
    constexpr int kAwningH = 64;
    constexpr int kTitleH  = 64;
    constexpr int kTabsH   = 54;
}

//==============================================================================
JugueteriaEditor::JugueteriaEditor (JugueteriaProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      libraryPage (p), knobsPage (p), keyboardPage (p)
{
    setLookAndFeel (&laf);
    setSize (kWidth, kHeight);

    struct TabDef { juce::TextButton* b; const char* text; juce::Colour c; };
    for (auto& t : { TabDef { &tabLibrary, "Biblioteca", toy::red },
                     TabDef { &tabKnobs,   "Perillas",   toy::blue },
                     TabDef { &tabKeys,    "Teclado",    toy::green } })
    {
        t.b->setButtonText (TXT (t.text));
        t.b->setColour (juce::TextButton::buttonColourId, t.c);
        t.b->setRadioGroupId (1);
        t.b->setClickingTogglesState (true);
        addAndMakeVisible (t.b);
    }

    tabLibrary.onClick = [this] { showTab (0); };
    tabKnobs.onClick   = [this] { showTab (1); };
    tabKeys.onClick    = [this] { showTab (2); };

    addChildComponent (libraryPage);
    addChildComponent (knobsPage);
    addChildComponent (keyboardPage);

    tabLibrary.setToggleState (true, juce::dontSendNotification);
    showTab (0);
}

JugueteriaEditor::~JugueteriaEditor()
{
    setLookAndFeel (nullptr);
}

void JugueteriaEditor::showTab (int index)
{
    libraryPage.setVisible (index == 0);
    knobsPage.setVisible (index == 1);
    keyboardPage.setVisible (index == 2);
}

//==============================================================================
void JugueteriaEditor::drawAwning (juce::Graphics& g, juce::Rectangle<float> area) const
{
    // toldo a rayas rojo/blanco con festón abajo
    const int stripes = 16;
    const float sw = area.getWidth() / (float) stripes;
    const float bodyH = area.getHeight() - 16.0f;

    for (int i = 0; i < stripes; ++i)
    {
        const auto c = (i % 2 == 0) ? toy::red : juce::Colours::white;
        const float x = area.getX() + (float) i * sw;

        g.setColour (c);
        g.fillRect (x, area.getY(), sw + 0.5f, bodyH);
        g.fillEllipse (x, area.getY() + bodyH - sw * 0.5f, sw, sw);   // festón
    }

    g.setColour (juce::Colours::black.withAlpha (0.12f));
    g.fillRect (area.getX(), area.getY() + bodyH - 6.0f, area.getWidth(), 6.0f);
}

void JugueteriaEditor::drawTitle (juce::Graphics& g, juce::Rectangle<float> area) const
{
    // cartel de madera con letras de bloques de colores
    const juce::String title = TXT ("JUGUETERÍA SYNTH");
    const float fontH = 38.0f;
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
            w = ga.getBoundingBox (0, -1, true).getWidth() + 10.0f;
        }
        widths.push_back (w);
        total += w;
    }

    auto sign = juce::Rectangle<float> (total + 60.0f, area.getHeight() - 8.0f).withCentre (area.getCentre());
    g.setColour (juce::Colour (0xff8a5a2b).darker (0.3f));
    g.fillRoundedRectangle (sign.translated (0.0f, 4.0f), 16.0f);
    g.setColour (juce::Colour (0xffc98b4a));
    g.fillRoundedRectangle (sign, 16.0f);
    g.setColour (juce::Colour (0xff8a5a2b));
    g.drawRoundedRectangle (sign.reduced (2.0f), 16.0f, 3.0f);

    float x = sign.getX() + 30.0f;
    int colourIdx = 0;
    g.setFont (font);
    for (int i = 0; i < title.length(); ++i)
    {
        const auto ch = title[i];
        if (ch != ' ')
        {
            auto cell = juce::Rectangle<float> (x, sign.getY() + 6.0f, widths[(size_t) i], sign.getHeight() - 12.0f);
            g.setColour (juce::Colours::black.withAlpha (0.3f));
            g.drawText (juce::String::charToString (ch), cell.translated (1.5f, 2.5f), juce::Justification::centred);
            g.setColour (toy::rainbow (colourIdx++));
            g.drawText (juce::String::charToString (ch), cell, juce::Justification::centred);
        }
        x += widths[(size_t) i];
    }
}

void JugueteriaEditor::paint (juce::Graphics& g)
{
    // cielo -> crema, como la pared de la juguetería
    g.setGradientFill (juce::ColourGradient (toy::sky, 0.0f, 0.0f, toy::cream, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // lunares / confeti
    juce::Random rnd (42);
    for (int i = 0; i < 70; ++i)
    {
        const float x = rnd.nextFloat() * (float) getWidth();
        const float y = rnd.nextFloat() * (float) getHeight();
        const float d = 8.0f + rnd.nextFloat() * 18.0f;
        g.setColour (toy::rainbow (i).withAlpha (0.16f));
        if (i % 3 == 0)
            g.fillRoundedRectangle (x, y, d, d, 3.0f);
        else
            g.fillEllipse (x, y, d, d);
    }

    drawAwning (g, juce::Rectangle<float> (0.0f, 0.0f, (float) getWidth(), (float) kAwningH));
    drawTitle  (g, juce::Rectangle<float> (0.0f, (float) kAwningH - 6.0f, (float) getWidth(), (float) kTitleH));

    // piso de madera
    auto floorR = juce::Rectangle<float> (0.0f, (float) getHeight() - 14.0f, (float) getWidth(), 14.0f);
    g.setColour (juce::Colour (0xffc98b4a));
    g.fillRect (floorR);
    g.setColour (juce::Colour (0xff8a5a2b));
    g.fillRect (floorR.withHeight (3.0f));
}

void JugueteriaEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (kAwningH + kTitleH - 6);
    area.removeFromBottom (14);

    auto tabs = area.removeFromTop (kTabsH).reduced (14, 2);
    const int tw = 170;
    tabLibrary.setBounds (tabs.removeFromLeft (tw));
    tabs.removeFromLeft (10);
    tabKnobs.setBounds (tabs.removeFromLeft (tw));
    tabs.removeFromLeft (10);
    tabKeys.setBounds (tabs.removeFromLeft (tw));

    auto content = area.reduced (10, 4);
    libraryPage.setBounds (content);
    knobsPage.setBounds (content);
    keyboardPage.setBounds (content);
}
