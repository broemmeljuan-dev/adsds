#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout JugueteriaProcessor::createLayout()
{
    using juce::ParameterID;
    using juce::NormalisableRange;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::StringArray soundNames;
    for (auto& p : getSoundLibrary())
        soundNames.add (TXT (p.name));

    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "sound", 1 }, "Sonido", soundNames, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "volume", 1 }, "Volumen",
                                                             NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    auto envRange = NormalisableRange<float> (0.1f, 5.0f, 0.001f);
    envRange.setSkewForCentre (1.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "attack", 1 }, "Ataque", envRange, 1.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "release", 1 }, "Cola", envRange, 1.0f));

    auto cutoffRange = NormalisableRange<float> (150.0f, 18000.0f, 1.0f);
    cutoffRange.setSkewForCentre (2000.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Brillo", cutoffRange, 12000.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "delayTime", 1 }, "Eco Tiempo",
                                                             NormalisableRange<float> (0.02f, 1.0f, 0.001f), 0.32f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "delayFeedback", 1 }, "Eco Rebotes",
                                                             NormalisableRange<float> (0.0f, 0.9f, 0.001f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "delayMix", 1 }, "Eco Mezcla",
                                                             NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "reverbSize", 1 }, TXT ("Salón Tamaño"),
                                                             NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "reverbMix", 1 }, TXT ("Salón Mezcla"),
                                                             NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "toy", 1 }, "Juguete",
                                                             NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

    return layout;
}

//==============================================================================
JugueteriaProcessor::JugueteriaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "JUGUETERIA", createLayout())
{
    for (int i = 0; i < 16; ++i)
        synth.addVoice (new ToyVoice (shared));

    synth.addSound (new ToySound());

    pSound         = apvts.getRawParameterValue ("sound");
    pVolume        = apvts.getRawParameterValue ("volume");
    pAttack        = apvts.getRawParameterValue ("attack");
    pRelease       = apvts.getRawParameterValue ("release");
    pCutoff        = apvts.getRawParameterValue ("cutoff");
    pDelayTime     = apvts.getRawParameterValue ("delayTime");
    pDelayFeedback = apvts.getRawParameterValue ("delayFeedback");
    pDelayMix      = apvts.getRawParameterValue ("delayMix");
    pReverbSize    = apvts.getRawParameterValue ("reverbSize");
    pReverbMix     = apvts.getRawParameterValue ("reverbMix");
    pToy           = apvts.getRawParameterValue ("toy");
}

bool JugueteriaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void JugueteriaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    toyFx.prepare (sampleRate);
    delay.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    filter.prepare (spec);
    filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setResonance (0.9f);

    reverb.setSampleRate (sampleRate);
    reverb.reset();

    volume.reset (sampleRate, 0.05);
    volume.setCurrentAndTargetValue (pVolume->load());
}

void JugueteriaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    // teclas tocadas con el mouse en la pestaña "Teclado" -> MIDI
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    shared.sound        = (int) pSound->load();
    shared.attackScale  = pAttack->load();
    shared.releaseScale = pRelease->load();
    shared.toy          = pToy->load();

    // 1) sintetizador
    synth.renderNextBlock (buffer, midi, 0, numSamples);

    // 2) efecto juguete
    toyFx.process (buffer, pToy->load());

    // 3) filtro (Brillo)
    filter.setCutoffFrequency (pCutoff->load());
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        filter.process (ctx);
    }

    // 4) eco
    delay.setTime (pDelayTime->load());
    delay.process (buffer, pDelayFeedback->load(), pDelayMix->load());

    // 5) salón (reverb)
    if (buffer.getNumChannels() >= 2)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize   = pReverbSize->load();
        rp.damping    = 0.45f;
        rp.width      = 1.0f;
        rp.wetLevel   = pReverbMix->load() * 0.33f;
        rp.dryLevel   = 0.5f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
        reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
    }

    // 6) volumen + limite de seguridad
    volume.setTargetValue (pVolume->load());
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = volume.getNextValue();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, juce::jlimit (-1.0f, 1.0f, buffer.getSample (ch, i) * g));
    }
}

//==============================================================================
juce::AudioProcessorEditor* JugueteriaProcessor::createEditor()
{
    return new JugueteriaEditor (*this);
}

void JugueteriaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void JugueteriaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JugueteriaProcessor();
}
