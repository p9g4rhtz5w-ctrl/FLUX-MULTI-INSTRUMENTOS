#include "PluginEditor.h"
using namespace flux;

LibraryPage::LibraryPage (FluxProcessor& p) : proc (p), list (p)
{
    addAndMakeVisible (list);
    list.setBounds (270, 135, 1340, 500);
    for (auto* e : { &search, &newName })
    {
        addAndMakeVisible (e);
        e->setColour (juce::TextEditor::backgroundColourId, col::panel);
        e->setColour (juce::TextEditor::outlineColourId, col::edge);
    }
    search.setBounds (270, 90, 420, 32);
    search.setTextToShowWhenEmpty ("Buscar por nombre o estilo...", col::dim);
    search.onTextChange = [this] { list.search = search.getText(); refresh(); };
    newName.setBounds (270, 655, 420, 34);
    newName.setTextToShowWhenEmpty ("Nombre del nuevo preset", col::dim);
    newName.setInputRestrictions (40);
    addAndMakeVisible (favourites);
    favourites.setBounds (720, 90, 180, 32);
    favourites.onClick = [this] { list.onlyFavourites = favourites.getToggleState(); refresh(); };
    addAndMakeVisible (save);
    save.setBounds (705, 655, 220, 34);
    save.onClick = [this]
    {
        status = proc.saveUserPreset (newName.getText()) ? "Preset guardado en Documentos/FLUX/Presets"
                                                         : "No se guardo: escribe un nombre que no exista";
        newName.clear();
        refresh();
    };
}

void LibraryPage::refresh()
{
    list.refresh();
    repaint();
}

void LibraryPage::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().reduced (13, 4));
    drawText (g, "LIBRERIA", { 50, 30, 500, 44 }, 32.0f, col::text, juce::Justification::centredLeft, true);
        for (int position = 0; position < numCategories; ++position)
        {
            const int i = categoryOrder[position];
            const juce::Rectangle<int> row (40, 86 + position * 36, 210, 33);
            drawPanel (g, row);
            if (proc.category == i) { g.setColour (col::violet.withAlpha (0.7f)); g.fillRoundedRectangle (row.toFloat(), 7.0f); }
            drawText (g, categoryName (i), row.withTrimmedLeft (12), 14.5f, col::text, juce::Justification::centredLeft, true);
            drawText (g, juce::String ((int) proc.presetsFor (i, {}, false).size()), row.withTrimmedRight (16), 15.0f,
                      col::dim.brighter(), juce::Justification::centredRight);
        }
        if (proc.presetsFor (proc.category, search.getText(), favourites.getToggleState()).empty())
            drawText (g, emptyMessage (proc.category), { 290, 145, 1000, 40 }, 16.0f, col::amber);
        drawText (g, "Seleccionado: " + proc.currentName, { 950, 90, 660, 32 }, 16.0f, col::dim.brighter(),
                  juce::Justification::centredRight);
        drawText (g, status, { 950, 655, 660, 34 }, 15.0f, col::amber);
}

void LibraryPage::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < numCategories; ++i)
        if (juce::Rectangle<int> (40, 86 + i * 36, 210, 33).contains (e.getPosition()))
        {
            const int c = categoryOrder[i];
            proc.category = c;
            const auto found = proc.presetsFor (c, {}, false);
            if (! found.empty()) proc.loadPreset (found.front());
            refresh();
        }
}

Canvas::Canvas (FluxProcessor& p)
    : proc (p), top (p), browser (p), sphere (p), rack (p), lower (p, rollState), keyboard (p),
      library (p), rollPage (p, rollState), edit (p), store (p)
{
    for (auto* c : std::initializer_list<juce::Component*> { &top, &browser, &sphere, &rack, &lower,
                                                             &library, &rollPage, &edit, &store, &keyboard })
        addAndMakeVisible (c);

    // y = coordenada de la referencia menos la barra de titulo (32)
    auto place = [] (juce::Component& c, int x, int y, int w, int h) { c.setBounds (x, y - designTop, w, h); };
    place (top,      0, 32, designW, 63);
    place (browser,  0, 95, designW, 355);
    place (sphere,   630, 95, 525, 355);
    place (rack,     0, 452, designW, 133);
    place (lower,    0, 585, designW, 235);
    for (auto* page : std::initializer_list<juce::Component*> { &library, &rollPage, &edit, &store })
        place (*page, 0, 95, designW, 725);
    place (keyboard, 0, 822, designW, 117);
    top.onTab = [this] (int t) { showTab (t); };
    showTab (p.tab);
}

void Canvas::showTab (int t)
{
    proc.tab = t;
    for (auto* c : std::initializer_list<juce::Component*> { &browser, &sphere, &rack, &lower })
        c->setVisible (t == 0);
    library.setVisible (t == 1);
    rollPage.setVisible (t == 2);
    edit.setVisible (t == 3);
    store.setVisible (t == 4);
    refresh();
}

void Canvas::refresh()
{
    const int t = proc.tab;
    juce::Component* pages[] = { &browser, &library, &rollPage, &edit, &store };
    if (! pages[t]->isVisible()) { showTab (t); return; }   // el host restauro un proyecto
    keyboard.syncFromProcessor();
    top.repaint();
    keyboard.repaint();
    if (t == 0) { sphere.update(); browser.refresh(); rack.repaint(); lower.refresh(); }
    if (t == 1) library.refresh();
    if (t == 2) rollPage.refresh();
    if (t == 3) { edit.refresh(); edit.repaint(); }
}

FluxEditor::FluxEditor (FluxProcessor& p) : AudioProcessorEditor (p), canvas (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    setResizeLimits (836, 455, 2508, 1364);
    setSize (1254, 682);
    startTimerHz (30);
}

FluxEditor::~FluxEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void FluxEditor::resized()
{
    canvas.setBounds (0, 0, designW, designH);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / designW));
}
