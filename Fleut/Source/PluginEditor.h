#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ToyLookAndFeel.h"
#include "Pages.h"
#include "DrawPage.h"
#include "Mascot.h"
#include "Grime.h"

class JugueteriaEditor : public juce::AudioProcessorEditor
{
public:
    explicit JugueteriaEditor (JugueteriaProcessor&);
    ~JugueteriaEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void showTab (int index);
    void renderBackground();
    void drawWall (juce::Graphics&) const;
    void drawAwning (juce::Graphics&, juce::Rectangle<float>) const;
    void drawTitle (juce::Graphics&, juce::Rectangle<float>) const;
    void drawFloor (juce::Graphics&, juce::Rectangle<float>) const;

    ToyLookAndFeel laf;
    JugueteriaProcessor& processor;

    juce::TextButton tabLibrary, tabStudio, tabDraw;
    LibraryPage  libraryPage;
    StudioPage   studioPage;
    DrawPage     drawPage;
    FlowerMascot mascot;
    GrimeOverlay grime;

    juce::Image background;   // pared, toldo, cartel y piso: se dibujan una sola vez

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JugueteriaEditor)
};
