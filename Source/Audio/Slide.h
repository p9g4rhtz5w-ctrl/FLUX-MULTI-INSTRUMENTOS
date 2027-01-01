#pragma once
#include <juce_core/juce_core.h>
#include <array>

namespace flux
{
enum Curve { linear, smooth, fast, exponential, custom };

// Deslizamiento de tono de UNA voz: de `from` a `to` semitonos respecto a su nota.
struct Slide
{
    float from = 0.0f, to = 0.0f;
    float delay = 0.0f, time = 0.0f;                 // segundos
    int curve = smooth;
    std::array<float, 3> points { 0.25f, 0.5f, 0.75f };  // curva Custom

    float shape (float t) const
    {
        t = juce::jlimit (0.0f, 1.0f, t);
        switch (curve)
        {
            case linear:      return t;
            case fast:        return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
            case exponential: return t * t * t;
            case custom:
            {
                const float ys[] = { 0.0f, points[0], points[1], points[2], 1.0f };
                const int i = juce::jmin (3, (int) (t * 4.0f));
                return ys[i] + (ys[i + 1] - ys[i]) * (t * 4.0f - (float) i);
            }
            default:          return t * t * (3.0f - 2.0f * t);
        }
    }
    float at (double seconds) const
    {
        if (time <= 0.0f) return to == from ? from : (seconds < delay ? from : to);
        return from + (to - from) * shape ((float) ((seconds - delay) / time));
    }
};
}
