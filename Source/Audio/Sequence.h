#pragma once
#include <juce_data_structures/juce_data_structures.h>
#include "Slide.h"

namespace flux
{
struct Note
{
    double start = 0.0, length = 1.0;      // en negras
    int pitch = 60;
    float velocity = 0.8f;
    bool slide = false;
    float amount = 1.0f;                   // intensidad 0..1
    float timeMs = 180.0f;
    float from = 0.5f;                     // punto de inicio: fraccion de la nota
    float target = -2.0f;                  // punto final: semitonos
    int curve = smooth;
    std::array<float, 3> points { 0.25f, 0.5f, 0.75f };
};

struct Point { double beat = 0.0; float value = 0.5f; };

constexpr int numLanes = 5, maxNotes = 2000, maxPoints = 256;
inline const char* const laneIds[numLanes]   = { "volume", "pan", "cutoff", "reverb", "delay" };
inline const char* const laneNames[numLanes] = { "Volume", "Pan", "Cutoff", "Reverb", "Delay" };

struct Sequence
{
    std::vector<Note> notes;
    std::array<std::vector<Point>, numLanes> lanes;
    int bars = 4;

    void reserve()   { notes.reserve (maxNotes); for (auto& l : lanes) l.reserve (maxPoints); }
    double beats() const   { return bars * 4.0; }

    static float valueAt (const std::vector<Point>& p, double beat)    // p ordenado por beat
    {
        if (beat <= p.front().beat) return p.front().value;
        for (size_t i = 1; i < p.size(); ++i)
            if (beat < p[i].beat)
            {
                const auto& a = p[i - 1];
                return a.value + (p[i].value - a.value) * (float) ((beat - a.beat) / juce::jmax (1.0e-6, p[i].beat - a.beat));
            }
        return p.back().value;
    }

    juce::ValueTree toTree() const
    {
        juce::ValueTree t ("SEQUENCE");
        t.setProperty ("bars", bars, nullptr);
        for (const auto& n : notes)
        {
            juce::ValueTree c ("N");
            c.setProperty ("s", n.start, nullptr);      c.setProperty ("l", n.length, nullptr);
            c.setProperty ("p", n.pitch, nullptr);      c.setProperty ("v", n.velocity, nullptr);
            c.setProperty ("sl", n.slide, nullptr);     c.setProperty ("am", n.amount, nullptr);
            c.setProperty ("ms", n.timeMs, nullptr);    c.setProperty ("fr", n.from, nullptr);
            c.setProperty ("to", n.target, nullptr);    c.setProperty ("cu", n.curve, nullptr);
            c.setProperty ("a", n.points[0], nullptr);  c.setProperty ("b", n.points[1], nullptr);
            c.setProperty ("c", n.points[2], nullptr);
            t.appendChild (c, nullptr);
        }
        for (int i = 0; i < numLanes; ++i)
            for (const auto& p : lanes[(size_t) i])
            {
                juce::ValueTree c ("A");
                c.setProperty ("lane", i, nullptr); c.setProperty ("b", p.beat, nullptr); c.setProperty ("v", p.value, nullptr);
                t.appendChild (c, nullptr);
            }
        return t;
    }

    void fromTree (const juce::ValueTree& t)
    {
        notes.clear();
        for (auto& l : lanes) l.clear();
        bars = juce::jlimit (1, 16, (int) t.getProperty ("bars", 4));
        for (const auto& c : t)
        {
            if (c.hasType ("N") && (int) notes.size() < maxNotes)
            {
                Note n;
                n.start = c["s"];           n.length = juce::jmax (0.0625, (double) c["l"]);
                n.pitch = juce::jlimit (0, 127, (int) c["p"]);   n.velocity = c["v"];
                n.slide = c["sl"];          n.amount = c["am"];
                n.timeMs = c["ms"];         n.from = c["fr"];
                n.target = c["to"];         n.curve = c["cu"];
                n.points = { (float) c["a"], (float) c["b"], (float) c["c"] };
                notes.push_back (n);
            }
            else if (c.hasType ("A"))
            {
                auto& lane = lanes[(size_t) juce::jlimit (0, numLanes - 1, (int) c["lane"])];
                if ((int) lane.size() < maxPoints) lane.push_back ({ (double) c["b"], (float) c["v"] });
            }
        }
    }
};
}
