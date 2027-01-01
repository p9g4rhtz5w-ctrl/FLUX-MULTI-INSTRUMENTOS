#include "BrowserArea.h"
#include "BinaryData.h"

namespace flux
{
namespace
{
    // Coordenadas locales: origen en (0, 95) de la referencia.
    const juce::Rectangle<int> sidebar (13, 20, 150, 330), heroR (173, 22, 456, 327),
                               browser (1157, 4, 277, 348), info (1439, 4, 221, 348),
                               prev (178, 265, 36, 40), next (588, 265, 36, 40);
    juce::Rectangle<int> sidebarRow (int position) { return { 15, 48 + position * 35 / 2, 146, 17 }; }
}

// Imagen de cada categoria. Una foto propia en Documentos/FLUX/Imagenes/<Categoria>.png|jpg tiene prioridad.
static juce::String engineName (const Patch& patch)
{
    const char* names[] = { "Sintetizador", "Cuerda modelada", "Muestras", "Organo de barras", "Arco modelado",
                            "Viento modelado", "Percusion modelada", "Loop al tempo" };
    return names[juce::jlimit (0, 7, (int) patch[model])];
}

static juce::Image categoryImage (const juce::File& data, int cat, const juce::Image& guitar)
{
    for (auto* ext : { ".png", ".jpg" })
        if (const auto f = data.getChildFile ("Imagenes").getChildFile (juce::String (categoryFolders[cat]) + ext); f.existsAsFile())
            if (const auto own = juce::ImageCache::getFromFile (f); own.isValid()) return own;
    const char* files[] = { "", "cat_bass_jpg", "cat_keys_jpg", "cat_lead_jpg", "cat_pad_jpg", "cat_pluck_jpg",
                            "cat_brass_jpg", "cat_fx_jpg", "cat_arp_jpg", "cat_vocal_jpg", "cat_organ_jpg",
                            "cat_pulsada_jpg", "cat_frotada_jpg", "cat_bambu_jpg", "cat_marimba_jpg",
                            "cat_percusion_jpg", "cat_loops_jpg" };
    if (cat == 0) return guitar;
    int size = 0;
    const char* bytes = BinaryData::getNamedResource (files[cat], size);
    return juce::ImageCache::getFromMemory (bytes, size);
}

BrowserArea::BrowserArea (FluxProcessor& p) : proc (p), list (p)
{
    addAndMakeVisible (list);
    list.setBounds (1163, 108, 266, 238);
    addAndMakeVisible (search);
    search.setBounds (1168, 43, 255, 28);
    search.setTextToShowWhenEmpty ("Buscar preset...", col::dim);
    search.setColour (juce::TextEditor::backgroundColourId, col::panel);
    search.setColour (juce::TextEditor::outlineColourId, col::edge);
    search.onTextChange = [this] { list.search = search.getText(); list.refresh(); };
    hero  = juce::ImageCache::getFromMemory (BinaryData::guitar_hero_png,  BinaryData::guitar_hero_pngSize);
    thumb = juce::ImageCache::getFromMemory (BinaryData::guitar_thumb_png, BinaryData::guitar_thumb_pngSize);
}

void BrowserArea::select (int c)
{
    proc.category = (c + numCategories) % numCategories;
    const auto found = proc.presetsFor (proc.category, {}, false);
    if (! found.empty()) proc.loadPreset (found.front());
    refresh();
}

void BrowserArea::paint (juce::Graphics& g)
{
    const int cat = proc.category;
    const auto name = categoryName (cat);
    const int index = proc.currentIndex();
    const bool matches = index >= 0 && proc.presets[(size_t) index].category == cat;
    const auto title = matches ? proc.currentName : juce::String ("Sin preset");
    const auto style = matches ? proc.presets[(size_t) index].style : juce::String ("-");

    drawPanel (g, sidebar);
    drawText (g, "INSTRUMENTOS", { 23, 24, 135, 22 }, 15.0f, col::text, juce::Justification::centredLeft, true);
    for (int position = 0; position < numCategories; ++position)
    {
        const int i = categoryOrder[position];
        const auto row = sidebarRow (position);
        if (i == cat) { g.setColour (col::violet.withAlpha (0.85f)); g.fillRoundedRectangle (row.toFloat(), 4.0f); }
        drawText (g, categoryName (i), row.withTrimmedLeft (19), 13.0f);
        g.setColour (i == cat ? juce::Colours::white : col::dim);
        g.drawEllipse ((float) row.getX() + 6.0f, (float) row.getCentreY() - 3.5f, 7.0f, 7.0f, 1.3f);
    }

    drawPanel (g, heroR);
    const auto picture = categoryImage (proc.dataFolder, cat, hero);
    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (heroR.reduced (1));
        g.drawImageWithin (picture, heroR.getX() + 1, heroR.getY() + 1, heroR.getWidth() - 2, heroR.getHeight() - 2,
                       juce::RectanglePlacement::fillDestination);
    }
    g.setColour (juce::Colour (0xc0060818));
    g.fillRect (heroR.getX() + 1, 260, heroR.getWidth() - 2, 52);
    drawText (g, name, { 220, 264, 330, 22 }, 19.0f, col::text, juce::Justification::centredLeft, true);
    drawText (g, title, { 220, 287, 340, 20 }, 15.0f);
    drawText (g, "<", prev, 30.0f, col::text, juce::Justification::centred);
    drawText (g, ">", next, 30.0f, col::text, juce::Justification::centred);

    drawPanel (g, browser);
    drawText (g, "PRESET BROWSER", { 1170, 12, 250, 24 }, 17.0f, col::text, juce::Justification::centredLeft, true);
    g.setColour (col::violet.withAlpha (0.85f));
    g.fillRoundedRectangle (1166.0f, 80.0f, 258.0f, 26.0f, 4.0f);
    drawText (g, name + "  (" + juce::String ((int) proc.presetsFor (cat, {}, false).size()) + ")", { 1174, 80, 246, 26 }, 15.0f, col::text, juce::Justification::centredLeft, true);
    if (proc.presetsFor (cat, search.getText(), false).empty())
        drawText (g, emptyMessage (cat), { 1175, 120, 240, 80 }, 14.0f, col::amber);

    drawPanel (g, info);
    const juce::Rectangle<int> pic (1449, 15, 201, 128);
    {
        juce::Graphics::ScopedSaveState clip (g);       // fillDestination no recorta solo
        g.reduceClipRegion (pic);
        g.drawImageWithin (cat == 0 ? thumb : picture, pic.getX(), pic.getY(), pic.getWidth(), pic.getHeight(),
                           juce::RectanglePlacement::fillDestination);
    }
    drawText (g, title, { 1451, 148, 200, 26 }, 18.0f, col::text, juce::Justification::centredLeft, true);
    const juce::String keys[] = { "Tipo:", "Estilo:", "Motor:", "Grupo:" },
                       vals[] = { name, style,
        ! matches ? juce::String ("-") : engineName (proc.presets[(size_t) index].patch),
        matches && proc.presets[(size_t) index].group.isNotEmpty() ? proc.presets[(size_t) index].group : juce::String ("-") };
    for (int i = 0; i < 4; ++i)
    {
        drawText (g, keys[i], { 1451, 182 + i * 23, 85, 22 }, 14.0f, col::dim.brighter());
        drawText (g, vals[i], { 1538, 182 + i * 23, 110, 22 }, 14.0f);
    }
    if (matches)
        drawText (g, proc.presets[(size_t) index].patch[arpBeats] > 0.0f
                        ? "Manten varias notas: se arpegian al tempo."
                        : (int) proc.presets[(size_t) index].patch[model] == 7 ? "Manten una tecla para oir el patron. Sigue el BPM."
                        : "Sonido generado por FLUX (sintesis o modelado).",
                  { 1451, 280, 198, 58 }, 13.0f, col::dim.brighter());
}

void BrowserArea::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    for (int i = 0; i < numCategories; ++i)
        if (sidebarRow (i).contains (p)) select (categoryOrder[i]);
    if (prev.contains (p)) { proc.stepPreset (-1); refresh(); }
    if (next.contains (p)) { proc.stepPreset (1); refresh(); }
}
}
