#include "PresetList.h"

namespace flux
{
juce::String emptyMessage (int category)
{
    juce::ignoreUnused (category);
    return "No hay presets con ese filtro.";
}

PresetList::PresetList (FluxProcessor& p) : proc (p)
{
    box.setModel (this);
    box.setRowHeight (23);
    box.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (box);
    box.getViewport()->setScrollBarThickness (10);
}

void PresetList::refresh()
{
    std::vector<int> updated;
    juce::StringArray titles;
    juce::String group;
    for (int i : proc.presetsFor (proc.category, search, onlyFavourites))
    {
        const auto& g = proc.presets[(size_t) i].group;
        if (g.isNotEmpty() && g != group) { group = g; titles.add (g); updated.push_back (-titles.size()); }
        updated.push_back (i);
    }
    if (updated != rows || titles != headers)
    {
        rows = std::move (updated);
        headers = std::move (titles);
        box.updateContent();
    }
    if (shownCategory != proc.category) { shownCategory = proc.category; box.getViewport()->setViewPosition (0, 0); }
    box.repaint();
}

void PresetList::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (row < 0 || row >= (int) rows.size() || rows[(size_t) row] >= (int) proc.presets.size()) return;
    if (const int r = rows[(size_t) row]; r < 0)
    {
        g.setColour (col::edge.withAlpha (0.55f));
        g.fillRect (0, h - 3, w - 2, 2);
        drawText (g, headers[-1 - r], { 6, 0, w - 12, h }, 12.5f, col::cyan, juce::Justification::centredLeft, true);
        return;
    }
    const auto& pr = proc.presets[(size_t) rows[(size_t) row]];
    if (pr.name == proc.currentName) { g.setColour (col::violet.withAlpha (0.7f)); g.fillRoundedRectangle (0.0f, 1.0f, (float) w - 2.0f, (float) h - 2.0f, 4.0f); }

    juce::Path star;
    star.addStar ({ 14.0f, (float) h * 0.5f }, 5, 3.0f, 7.0f);
    g.setColour (col::amber);
    if (proc.favourites.count (pr.name) != 0) g.fillPath (star);
    else g.strokePath (star, juce::PathStrokeType (1.0f));

    drawText (g, pr.name, { 28, 0, w - 34, h }, 14.0f);
    if (w > 400)
        drawText (g, pr.style, { w - 190, 0, 180, h }, 13.0f, col::dim.brighter(), juce::Justification::centredRight);
}

void PresetList::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) rows.size()) return;
    const int index = rows[(size_t) row];
    if (index < 0) return;
    if (e.x < 27) proc.toggleFavourite (proc.presets[(size_t) index].name);
    else          proc.loadPreset (index);
    refresh();
}
}
