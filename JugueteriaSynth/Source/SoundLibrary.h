#pragma once

#include <JuceHeader.h>

// Texto con acentos/ñ seguro en cualquier plataforma
#define TXT(s) juce::String (juce::CharPointer_UTF8 (s))

//==============================================================================
// Biblioteca de sonidos. Cada "juguete" es una receta para el motor de sintesis.
// Para agregar un sonido nuevo: sumar una fila en getSoundLibrary() y listo
// (aparece solo en la biblioteca, en el teclado y en el menu del plugin).
//==============================================================================
enum class Wave { Sine, Triangle, Saw, Square, Pulse };

struct ToySoundPreset
{
    const char* name;
    Wave   wave1;
    Wave   wave2;
    float  osc2Mix;        // 0 = oscilador 2 apagado
    float  osc2Ratio;      // multiplo de frecuencia del oscilador 2
    float  fmDepth;        // 0 = sin modulacion de fase (campanitas, robot)
    float  fmRatio;
    float  fmDecay;        // segundos (0 = constante)
    float  noise;          // soplido (kazoo)
    float  attack, decay, sustain, release;   // segundos / nivel
    float  vibratoRate;    // Hz
    float  vibratoDepth;   // semitonos
    float  pitchEnv;       // semitonos de arranque que caen a 0
    float  pitchEnvTime;   // segundos
    float  transpose;      // semitonos
    juce::uint32 colour;   // color del bloque
    float  gain;
};

inline const std::vector<ToySoundPreset>& getSoundLibrary()
{
    static const std::vector<ToySoundPreset> library =
    {
        // name                 w1             w2             o2mix o2rat fmD   fmR   fmDec noise  A      D     S     R     vibHz vibD  pEnv  pTime trans colour       gain
        { "Piano de Juguete",   Wave::Triangle, Wave::Sine,    0.45f, 2.0f, 0.0f, 0.0f, 0.0f, 0.00f, 0.002f, 0.70f, 0.0f, 0.25f, 0.0f, 0.00f, 0.0f, 0.00f, 0.0f, 0xffb5586f, 0.9f },
        { "Xilófono",           Wave::Sine,     Wave::Sine,    0.00f, 1.0f, 2.6f, 3.5f, 0.18f, 0.00f, 0.001f, 0.55f, 0.0f, 0.20f, 0.0f, 0.00f, 0.0f, 0.00f, 0.0f, 0xffc58a4e, 0.9f },
        { "Caja de Música",     Wave::Sine,     Wave::Sine,    0.25f, 3.0f, 0.9f, 5.0f, 0.30f, 0.00f, 0.001f, 1.40f, 0.0f, 0.60f, 0.0f, 0.00f, 0.0f, 0.00f, 12.0f, 0xff8d77b8, 0.8f },
        { "Bocina de Payaso",   Wave::Square,   Wave::Saw,     0.60f, 1.01f,0.0f, 0.0f, 0.0f, 0.00f, 0.005f, 0.10f, 0.80f, 0.08f, 5.5f, 0.25f,-3.0f, 0.08f, 0.0f, 0xffc9b35a, 0.6f },
        { "Chiptune",           Wave::Pulse,    Wave::Square,  0.30f, 0.5f, 0.0f, 0.0f, 0.0f, 0.00f, 0.001f, 0.12f, 0.60f, 0.06f, 6.0f, 0.08f, 0.0f, 0.00f, 0.0f, 0xff6aa27d, 0.6f },
        { "Robot",              Wave::Saw,      Wave::Square,  0.25f, 0.5f, 1.6f, 2.0f, 0.0f, 0.00f, 0.003f, 0.15f, 0.70f, 0.10f,30.0f, 0.12f, 0.0f, 0.00f, 0.0f, 0xff7f90a6, 0.6f },
        { "Órgano de Feria",    Wave::Square,   Wave::Square,  0.50f, 2.0f, 0.0f, 0.0f, 0.0f, 0.00f, 0.010f, 0.05f, 1.00f, 0.12f, 5.0f, 0.08f, 0.0f, 0.00f, 0.0f, 0xffa84f55, 0.5f },
        { "Kazoo",              Wave::Saw,      Wave::Saw,     0.80f, 1.005f,0.0f,0.0f, 0.0f, 0.08f, 0.020f, 0.10f, 0.85f, 0.10f, 5.5f, 0.30f, 0.0f, 0.00f, 0.0f, 0xff4f9a98, 0.6f },
        { "Pito de Goma",       Wave::Sine,     Wave::Sine,    0.20f, 3.0f, 0.0f, 0.0f, 0.0f, 0.00f, 0.005f, 0.35f, 0.0f, 0.10f, 0.0f, 0.00f,-5.0f, 0.12f, 0.0f, 0xff5f8fc0, 0.9f },
    };
    return library;
}
