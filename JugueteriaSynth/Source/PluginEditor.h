#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ToyLookAndFeel.h"
#include "Pages.h"

class JugueteriaEditor : public juce::AudioProcessorEditor
{
public:
    explicit JugueteriaEditor (JugueteriaProcessor&);
    ~JugueteriaEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void showTab (int index);
    void drawAwning (juce::Graphics&, juce::Rectangle<float>) const;
    void drawTitle (juce::Graphics&, juce::Rectangle<float>) const;

    ToyLookAndFeel laf;
    JugueteriaProcessor& processor;

    juce::TextButton tabLibrary, tabKnobs, tabKeys;
    LibraryPage libraryPage;
    KnobsPage   knobsPage;
    KeyboardPage keyboardPage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JugueteriaEditor)
};
