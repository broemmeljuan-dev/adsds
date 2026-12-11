#pragma once

#include <JuceHeader.h>
#include "SoundLibrary.h"

// Un trazo del dibujo: el color (inst) elige el sonido de la biblioteca.
// Los puntos están normalizados (0..1): x = tiempo, y = altura de la nota (arriba = agudo).
struct DrawStroke
{
    int inst = 0;
    std::vector<juce::Point<float>> pts;
};

struct DrawingModel
{
    std::vector<DrawStroke> strokes;

    juce::String toString() const
    {
        juce::StringArray parts;
        for (auto& s : strokes)
        {
            juce::String t = juce::String (s.inst) + ":";
            for (auto& p : s.pts)
                t << juce::String (p.x, 4) << "," << juce::String (p.y, 4) << ";";
            parts.add (t);
        }
        return parts.joinIntoString ("|");
    }

    void fromString (const juce::String& str)
    {
        strokes.clear();

        for (auto& part : juce::StringArray::fromTokens (str, "|", ""))
        {
            if (part.isEmpty())
                continue;

            DrawStroke s;
            s.inst = part.upToFirstOccurrenceOf (":", false, false).getIntValue();

            for (auto& pt : juce::StringArray::fromTokens (part.fromFirstOccurrenceOf (":", false, false), ";", ""))
            {
                if (pt.isEmpty())
                    continue;
                s.pts.push_back ({ pt.upToFirstOccurrenceOf (",", false, false).getFloatValue(),
                                   pt.fromFirstOccurrenceOf (",", false, false).getFloatValue() });
            }

            if (! s.pts.empty())
                strokes.push_back (std::move (s));
        }
    }
};

inline juce::StringArray getDrawScaleNames()
{
    return { TXT ("Pentatónica"), TXT ("Mayor"), TXT ("Menor"), TXT ("Cromática") };
}

inline const std::vector<std::vector<int>>& getDrawScales()
{
    static const std::vector<std::vector<int>> scales = {
        { 0, 2, 4, 7, 9 },
        { 0, 2, 4, 5, 7, 9, 11 },
        { 0, 2, 3, 5, 7, 8, 10 },
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }
    };
    return scales;
}

// Evento de nota generado por el dibujo (mensaje -> audio)
struct DrawEvent
{
    int   channel  = 2;     // canal 2..10 = sonido 0..8 de la biblioteca
    int   note     = 60;
    float velocity = 0.8f;
    bool  on       = true;
};
