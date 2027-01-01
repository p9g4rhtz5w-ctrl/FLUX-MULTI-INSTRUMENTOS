#include "LowerArea.h"

namespace flux
{
LowerArea::LowerArea (FluxProcessor& p, RollState& s) : proc (p), st (s), roll (p, s, true), exporter (p, true)
{
    addAndMakeVisible (roll);
    addAndMakeVisible (exporter);
    roll.setBounds (13, 4, 997, 224);
    exporter.setBounds (1392, 18, 267, 208);
}

void LowerArea::refresh() { roll.refresh(); repaint(); }

void LowerArea::paint (juce::Graphics& g)
{
    const juce::Rectangle<int> panel (1018, 32, 363, 194), plot (1062, 70, 300, 130);
    drawPanel (g, panel);
    drawText (g, juce::String (laneNames[st.lane]) + " Automation", { 1067, 38, 250, 24 }, 15.0f, col::text,
              juce::Justification::centredLeft, true);
    drawText (g, "100%", { 1024, 62, 36, 18 }, 12.0f, col::dim.brighter());
    drawText (g, "0%", { 1024, 188, 36, 18 }, 12.0f, col::dim.brighter());
    g.setColour (col::edge);
    g.drawRect (plot);
    const auto s = proc.sequence();
    const auto& points = s.lanes[(size_t) st.lane];
    if (points.empty())
    {
        drawText (g, "Sin puntos. Pulsa Automation.", plot, 13.0f, col::dim, juce::Justification::centred);
        return;
    }
    juce::Path path;
    for (int i = 0; i <= 150; ++i)
    {
        const float v = Sequence::valueAt (points, s.beats() * i / 150.0);
        const juce::Point<float> pt ((float) plot.getX() + 2.0f * (float) i, (float) plot.getBottom() - v * (float) plot.getHeight());
        if (i == 0) path.startNewSubPath (pt); else path.lineTo (pt);
    }
    g.setColour (col::violet.brighter());
    g.strokePath (path, juce::PathStrokeType (2.0f));
}
}
