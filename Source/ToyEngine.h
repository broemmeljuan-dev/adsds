#pragma once

#include <JuceHeader.h>
#include "SoundLibrary.h"

//==============================================================================
// Estado compartido entre el procesador y las voces (se lee en el hilo de audio)
//==============================================================================
struct ToyShared
{
    std::atomic<int>   sound        { 0 };
    std::atomic<float> attackScale  { 1.0f };
    std::atomic<float> releaseScale { 1.0f };
    std::atomic<float> toy          { 0.0f };
};

struct ToySound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

//==============================================================================
// Osciladores (con polyBLEP para que saw/square/pulse no suenen tan aliasados)
//==============================================================================
namespace toydsp
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    inline float polyBlep (float t, float dt)
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    inline float renderPulse (float phase, float dt, float width)
    {
        float v = phase < width ? 1.0f : -1.0f;
        v += polyBlep (phase, dt);
        float p2 = phase + (1.0f - width);
        p2 -= std::floor (p2);
        v -= polyBlep (p2, dt);
        return v;
    }

    inline float renderOsc (Wave w, float phase, float dt)
    {
        switch (w)
        {
            case Wave::Sine:     return std::sin (twoPi * phase);
            case Wave::Triangle: return 1.0f - 4.0f * std::abs (phase - 0.5f);
            case Wave::Saw:      return (2.0f * phase - 1.0f) - polyBlep (phase, dt);
            case Wave::Square:   return renderPulse (phase, dt, 0.5f);
            case Wave::Pulse:    return renderPulse (phase, dt, 0.25f);
        }
        return 0.0f;
    }
}

//==============================================================================
// Voz del sintetizador: lee la receta del sonido elegido en la biblioteca
//==============================================================================
class ToyVoice : public juce::SynthesiserVoice
{
public:
    explicit ToyVoice (const ToyShared& s) : shared (s) {}

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<ToySound*> (s) != nullptr;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        const auto& lib = getSoundLibrary();
        preset = &lib[(size_t) juce::jlimit (0, (int) lib.size() - 1, shared.sound.load())];

        const auto sr = (float) getSampleRate();
        baseFreq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote) * std::exp2 (preset->transpose / 12.0f);
        level    = velocity;

        phase1 = phase2 = phaseM = vibPhase = 0.0f;
        wobPhase = random.nextFloat();
        age = 0.0f;

        pitchEnvValue = preset->pitchEnv;
        pitchEnvCoef  = preset->pitchEnvTime > 0.0f ? std::exp (-1.0f / (preset->pitchEnvTime * sr)) : 0.0f;

        fmLevel = 1.0f;
        fmCoef  = preset->fmDecay > 0.0f ? std::exp (-1.0f / (preset->fmDecay * sr)) : 1.0f;

        attackTime = preset->attack * shared.attackScale.load();
        decayTime  = preset->decay;

        env.setSampleRate ((double) sr);
        env.setParameters ({ attackTime, decayTime, preset->sustain,
                             preset->release * shared.releaseScale.load() });
        env.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            env.noteOff();
        }
        else
        {
            env.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int startSample, int numSamples) override
    {
        if (preset == nullptr || ! isVoiceActive())
            return;

        using namespace toydsp;

        const float sr     = (float) getSampleRate();
        const float toyAmt = shared.toy.load();
        const int   numCh  = out.getNumChannels();

        for (int i = 0; i < numSamples; ++i)
        {
            const float e = env.getNextSample();

            // vibrato propio del sonido + "wow" de juguete con mal de pilas
            const float vib = preset->vibratoDepth * std::sin (twoPi * vibPhase);
            vibPhase += preset->vibratoRate / sr;
            vibPhase -= std::floor (vibPhase);

            const float wob = toyAmt * 0.45f * std::sin (twoPi * wobPhase);
            wobPhase += 5.3f / sr;
            wobPhase -= std::floor (wobPhase);

            const float semis = pitchEnvValue + vib + wob;
            pitchEnvValue *= pitchEnvCoef;

            const float f  = baseFreq * std::exp2 (semis / 12.0f);
            const float dt = juce::jmin (0.45f, f / sr);

            // modulacion de fase (campanitas / robot)
            float pm = 0.0f;
            if (preset->fmDepth > 0.0f)
            {
                pm = preset->fmDepth * fmLevel * std::sin (twoPi * phaseM);
                phaseM += dt * preset->fmRatio;
                phaseM -= std::floor (phaseM);
                fmLevel *= fmCoef;
            }

            float p1 = phase1 + pm / twoPi;
            p1 -= std::floor (p1);
            float s = renderOsc (preset->wave1, p1, dt);
            phase1 += dt;
            phase1 -= std::floor (phase1);

            if (preset->osc2Mix > 0.0f)
            {
                const float dt2 = juce::jmin (0.45f, dt * preset->osc2Ratio);
                s += preset->osc2Mix * renderOsc (preset->wave2, phase2, dt2);
                phase2 += dt2;
                phase2 -= std::floor (phase2);
            }

            if (preset->noise > 0.0f)
                s += preset->noise * (random.nextFloat() * 2.0f - 1.0f);

            s *= e * level * preset->gain * 0.35f;

            for (int ch = 0; ch < numCh; ++ch)
                out.addSample (ch, startSample + i, s);

            age += 1.0f / sr;
        }

        // sonidos "plink" (sustain 0): liberar la voz apenas se apaga
        const bool decayedToNothing = preset->sustain < 0.001f && age >= attackTime + decayTime;

        if (! env.isActive() || decayedToNothing)
        {
            env.reset();
            clearCurrentNote();
        }
    }

private:
    const ToyShared& shared;
    const ToySoundPreset* preset = nullptr;
    juce::ADSR env;
    juce::Random random;

    float baseFreq = 440.0f, level = 0.0f;
    float phase1 = 0.0f, phase2 = 0.0f, phaseM = 0.0f, vibPhase = 0.0f, wobPhase = 0.0f;
    float pitchEnvValue = 0.0f, pitchEnvCoef = 0.0f;
    float fmLevel = 1.0f, fmCoef = 1.0f;
    float attackTime = 0.0f, decayTime = 0.0f, age = 0.0f;
};

//==============================================================================
// Efecto "JUGUETE": baja la resolucion (bitcrush + sample rate), agrega ese
// timbre de parlantito de plastico y, junto al "wow" de las voces, suena a
// juguete con las pilas gastadas.
//==============================================================================
class ToyEffect
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            held[c] = 0.0f;
            counter[c] = 1000.0f;
            lp[c] = 0.0f;
        }
    }

    void process (juce::AudioBuffer<float>& buffer, float amount)
    {
        if (amount < 0.002f)
            return;

        const float step   = 1.0f + amount * amount * 22.0f;       // retencion de muestras
        const float bits   = 16.0f - amount * 11.5f;               // de 16 a 4.5 bits
        const float levels = std::exp2 (bits - 1.0f);
        const float fc     = 250.0f + amount * 900.0f;             // corte del "parlantito"
        const float a      = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) sampleRate);
        const float tinny  = amount * 0.85f;
        const float makeup = 1.0f + amount * 0.4f;

        const int numCh = juce::jmin (2, buffer.getNumChannels());

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);

            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                counter[ch] += 1.0f;
                if (counter[ch] >= step)
                {
                    counter[ch] -= step;
                    held[ch] = data[i];
                }

                float y = std::round (held[ch] * levels) / levels;

                lp[ch] += a * (y - lp[ch]);
                const float hp = y - lp[ch];
                y += tinny * (hp - y);

                data[i] = y * makeup;
            }
        }
    }

private:
    double sampleRate = 44100.0;
    float held[2] {}, counter[2] {}, lp[2] {};
};

//==============================================================================
// Eco estereo con repeticiones que se van oscureciendo
//==============================================================================
class StereoDelay
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        const size_t size = (size_t) (sr * 2.0) + 8;
        for (auto& b : buffer)
            b.assign (size, 0.0f);

        writePos = 0;
        fbLP[0] = fbLP[1] = 0.0f;
        timeSmoothed.reset (sr, 0.15);
        timeSmoothed.setCurrentAndTargetValue (0.3f);
    }

    void setTime (float seconds) { timeSmoothed.setTargetValue (seconds); }

    void process (juce::AudioBuffer<float>& buf, float feedback, float mix)
    {
        const int size = (int) buffer[0].size();
        const int numCh = juce::jmin (2, buf.getNumChannels());

        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float t = timeSmoothed.getNextValue();
            const float delaySamples = juce::jlimit (1.0f, (float) (size - 2), t * (float) sampleRate);

            float readPos = (float) writePos - delaySamples;
            if (readPos < 0.0f)
                readPos += (float) size;

            const int   i0   = (int) readPos;
            const int   i1   = (i0 + 1) % size;
            const float frac = readPos - (float) i0;

            for (int ch = 0; ch < numCh; ++ch)
            {
                const float in      = buf.getSample (ch, i);
                const float delayed = buffer[(size_t) ch][(size_t) i0] * (1.0f - frac)
                                    + buffer[(size_t) ch][(size_t) i1] * frac;

                fbLP[ch] += 0.45f * (delayed - fbLP[ch]);
                buffer[(size_t) ch][(size_t) writePos] = in + fbLP[ch] * feedback;

                buf.setSample (ch, i, in + delayed * mix);
            }

            writePos = (writePos + 1) % size;
        }
    }

private:
    double sampleRate = 44100.0;
    std::array<std::vector<float>, 2> buffer;
    int writePos = 0;
    float fbLP[2] {};
    juce::SmoothedValue<float> timeSmoothed;
};
