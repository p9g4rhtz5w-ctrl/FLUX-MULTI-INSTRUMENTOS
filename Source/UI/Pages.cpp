#include "Pages.h"

namespace flux
{
EditPage::Control& EditPage::add (const juce::String& label, int column)
{
    controls.push_back (std::make_unique<Control>());
    auto& c = *controls.back();
    c.label = label;
    c.column = column;
    c.row = rows[(size_t) column]++;
    c.slider.setSliderStyle (juce::Slider::LinearHorizontal);
    c.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 20);
    c.slider.setBounds (150 + column * 405, 126 + c.row * 36, 260, 26);
    addAndMakeVisible (c.slider);
    return c;
}

EditPage::EditPage (FluxProcessor& p) : proc (p)
{
    auto patch = [this] (const char* label, int column, Field f, double lo, double hi, double step, double skewMid = 0)
    {
        auto& c = add (label, column);
        c.field = f;
        c.slider.setRange (lo, hi, step);
        if (skewMid > 0) c.slider.setSkewFactorFromMidPoint (skewMid);
        c.slider.onValueChange = [this, f, &c] { proc.setPatchField (f, (float) c.slider.getValue()); };
    };
    auto param = [this] (const char* label, int column, const char* id)
    {
        auto& c = add (label, column);
        c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, id, c.slider);
        c.slider.textFromValueFunction = [] (double v) { return juce::String (v, 2); };
        c.slider.updateText();
    };
    // Columna 0: osciladores
    patch ("Osc mezcla", 0, mix, 0, 1, 0.01);          patch ("Osc2 semitonos", 0, semi2, -24, 24, 1);
    patch ("Unison", 0, unison, 1, 7, 1);              patch ("Detune", 0, detune, 0, 50, 0.1);
    patch ("Sub", 0, sub, 0, 1, 0.01);                 patch ("Ruido", 0, noise, 0, 1, 0.005);
    patch ("FM", 0, fm, 0, 6, 0.01);                   patch ("FM ratio", 0, fmRatio, 0.5, 8, 0.01);
    patch ("Portamento s", 0, glide, 0, 1, 0.005);     patch ("Cuerda brillo", 0, bright, 0, 1, 0.01);
    patch ("Cuerda dura s", 0, sustainStr, 0.05, 8, 0.01, 1.5);
    const size_t oscillatorControls = controls.size();
    rows[0] = 0;
    const char* bars[] = { "Barra 16'", "Barra 5 1/3'", "Barra 8'", "Barra 4'", "Barra 2 2/3'", "Barra 2'",
                           "Barra 1 3/5'", "Barra 1 1/3'", "Barra 1'" };
    for (int i = 0; i < 9; ++i) patch (bars[i], 0, (Field) (draw0 + i), 0, 1, 0.125);
    patch ("Percusion", 0, perc, 0, 1, 0.01);
    patch ("Key click", 0, click, 0, 1, 0.01);
    patch ("Rotary", 0, trem, 0, 0.6, 0.01);
    for (size_t i = 0; i < controls.size(); ++i) controls[i]->group = i < oscillatorControls ? 1 : 2;
    // Columna 1: envolventes, filtro, LFO
    patch ("Attack s", 1, attack, 0.001, 4, 0.001, 0.3);   patch ("Decay s", 1, decay, 0.01, 4, 0.01, 0.5);
    patch ("Sustain", 1, sustainLv, 0, 1, 0.01);           patch ("Release s", 1, release, 0.01, 4, 0.01, 0.5);
    patch ("Corte Hz", 1, cutoff, 40, 18000, 1, 1500);     patch ("Resonancia", 1, reso, 0, 0.95, 0.01);
    patch ("Env filtro oct", 1, envAmt, -4, 6, 0.01);      patch ("Env filtro s", 1, fDecay, 0.02, 6, 0.01, 0.5);
    patch ("LFO Hz", 1, lfoRate, 0.05, 20, 0.01, 4);       patch ("LFO a tono", 1, lfoPitch, 0, 6, 0.01, 0.5);
    patch ("LFO a filtro", 1, lfoCut, 0, 4, 0.01);         patch ("Env tono st", 1, pitchAmt, -36, 36, 0.1);
    patch ("Env tono s", 1, pitchTime, 0.01, 4, 0.01, 0.3); patch ("Drive voz", 1, drive, 0, 1, 0.01);
    // Columna 2: efectos
    param ("Distortion", 2, "distortion");   param ("Saturation", 2, "saturation");
    param ("Compressor", 2, "compressor");   param ("EQ graves dB", 2, "eqlow");
    param ("EQ medios dB", 2, "eqmid");      param ("EQ agudos dB", 2, "eqhigh");
    param ("Filter LP/HP", 2, "filter");     param ("Stereo width", 2, "width");
    param ("Volume", 2, "volume");           param ("Pan", 2, "pan");
    // Columna 3: amplificador y slide en vivo
    param ("Amp gain", 3, "gain");           param ("Amp bass", 3, "bass");
    param ("Amp mid", 3, "mid");             param ("Amp treble", 3, "treble");
    param ("Presence", 3, "presence");       param ("Slide time ms", 3, "slidetime");
    param ("Slide amount", 3, "slideamount"); param ("Pitch range st", 3, "sliderange");
    param ("Glide speed", 3, "glidespeed");

    for (auto* w : { &waves[0], &waves[1] }) w->addItemList ({ "Seno", "Sierra", "Cuadrada", "Triangulo" }, 1);
    waves[2].addItemList ({ "Sin vocal", "A", "O", "E", "U" }, 1);
    const Field fields[] = { wave1, wave2, vowel };
    for (int i = 0; i < 3; ++i)
    {
        waves[(size_t) i].setBounds (150 + i * 250, 82, 140, 28);
        waves[(size_t) i].onChange = [this, i, f = fields[i]] { proc.setPatchField (f, (float) waves[(size_t) i].getSelectedItemIndex()); };
        addAndMakeVisible (waves[(size_t) i]);
    }
}

void EditPage::refresh()
{
    const auto p = proc.patch();
    const int engine = (int) p[model];
    const bool organ = engine == 3;
    // Solo se muestran los controles que actuan sobre el motor del preset.
    for (auto& c : controls)
        if (c->group != 0)
            c->slider.setVisible (c->group == 2 ? organ : ! organ && (engine < 5 || (engine == 6 && c->field == sustainStr)));
    for (auto& w : waves) w.setVisible (engine == 0 || engine == 4);
    if (juce::Component::isMouseButtonDownAnywhere()) return;
    for (auto& c : controls)
        if (c->field >= 0) c->slider.setValue (p.v[(size_t) c->field], juce::dontSendNotification);
    const Field fields[] = { wave1, wave2, vowel };
    for (int i = 0; i < 3; ++i) waves[(size_t) i].setSelectedItemIndex ((int) p[fields[i]], juce::dontSendNotification);
}

void EditPage::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().reduced (13, 4));
    drawText (g, "EDIT  -  " + proc.currentName, { 40, 24, 900, 40 }, 28.0f, col::text, juce::Justification::centredLeft, true);
    const char* osc[] = { "Onda 1", "Onda 2", "Vocal" };
    for (int i = 0; i < 3; ++i) drawText (g, osc[i], { 40 + i * 250 + (i ? 60 : 0), 82, 100, 28 }, 14.0f);
    for (const auto& c : controls)
        if (c->slider.isVisible())
            drawText (g, c->label, { 30 + c->column * 405, 126 + c->row * 36, 118, 26 }, 14.0f, col::dim.brighter());
}

StorePage::StorePage (FluxProcessor& p) : proc (p)
{
    zip.onClick = [this] { choose (false); };
    dir.onClick = [this] { choose (true); };
    open.onClick = [this]
    {
        const auto f = proc.dataFolder.getChildFile ("Bibliotecas");
        for (auto* c : categoryFolders) f.getChildFile (c).createDirectory();
        f.revealToUser();
    };
    rescan.onClick = [this] { proc.reloadLibrary(); message = "Biblioteca actualizada."; repaint(); };
    int y = 120;
    for (auto* b : { &zip, &dir, &open, &rescan }) { addAndMakeVisible (b); b->setBounds (50, y, 320, 46); y += 60; }
}

void StorePage::choose (bool folder)
{
    chooser = std::make_unique<juce::FileChooser> ("Elegir expansion", juce::File(), folder ? "" : "*.zip");
    const auto flags = juce::FileBrowserComponent::openMode
                     | (folder ? juce::FileBrowserComponent::canSelectDirectories : juce::FileBrowserComponent::canSelectFiles);
    chooser->launchAsync (flags, [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult() != juce::File()) message = proc.installExpansion (fc.getResult());
        repaint();
    });
}

void StorePage::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().reduced (13, 4));
    drawText (g, "STORE - Expansiones", { 50, 36, 700, 44 }, 30.0f, col::text, juce::Justification::centredLeft, true);
    drawText (g, message, { 50, 380, 700, 30 }, 16.0f, col::amber);
    drawText (g, "Como agregar sonidos con muestras", { 440, 120, 900, 30 }, 20.0f, col::text,
              juce::Justification::centredLeft, true);
    const juce::String lines[] = {
        "1. Crea una carpeta con el nombre del instrumento dentro de Bibliotecas / Guitar (o la categoria que sea).",
        "2. Pon dentro un WAV por nota, con la nota como nombre: C3.wav, E3.wav, G#3.wav",
        "3. Opcional: capas de velocidad y round robin: C3_v60.wav, C3_v127_rr2.wav",
        "4. Pulsa Volver a buscar: aparece en la Libreria.",
        "Una expansion .zip contiene las carpetas Bibliotecas/ y/o Presets/.",
        "No hay tienda en linea ni compras: solo instalacion de archivos que tengas en tu PC." };
    for (int i = 0; i < 6; ++i) drawText (g, lines[i], { 440, 165 + i * 34, 1150, 30 }, 16.0f, col::dim.brighter());
}
}
