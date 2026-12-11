#pragma once

#include <JuceHeader.h>
#include "ToyEngine.h"

class JugueteriaProcessor : public juce::AudioProcessor
{
public:
    JugueteriaProcessor();
    ~JugueteriaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;   // teclas de la pestaña "Teclado"

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    ToyShared shared;
    juce::Synthesiser synth;
    ToyEffect toyFx;
    StereoDelay delay;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Reverb reverb;
    juce::SmoothedValue<float> volume;

    std::atomic<float>* pSound = nullptr;
    std::atomic<float>* pVolume = nullptr;
    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pCutoff = nullptr;
    std::atomic<float>* pDelayTime = nullptr;
    std::atomic<float>* pDelayFeedback = nullptr;
    std::atomic<float>* pDelayMix = nullptr;
    std::atomic<float>* pReverbSize = nullptr;
    std::atomic<float>* pReverbMix = nullptr;
    std::atomic<float>* pToy = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JugueteriaProcessor)
};
