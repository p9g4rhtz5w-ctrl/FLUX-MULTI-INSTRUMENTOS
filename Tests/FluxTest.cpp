// Prueba automatica: audio, controles, estado y captura de la interfaz.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>

static int failures = 0;
static void check (bool ok, const char* what)
{
    std::cout << (ok ? "OK    " : "FALLO ") << what << std::endl;
    if (! ok) ++failures;
}

static float run (FluxProcessor& p, juce::MidiBuffer midi, int blocks, float* right = nullptr)
{
    juce::AudioBuffer<float> b (2, 512);
    float peak = 0.0f, peakR = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        p.processBlock (b, midi);
        midi.clear();
        peak  = juce::jmax (peak,  b.getMagnitude (0, 0, 512));
        peakR = juce::jmax (peakR, b.getMagnitude (1, 0, 512));
    }
    if (right != nullptr) *right = peakR;
    return peak;
}

static juce::MidiBuffer note (bool on, int n)
{
    juce::MidiBuffer m;
    m.addEvent (on ? juce::MidiMessage::noteOn (1, n, 0.8f) : juce::MidiMessage::noteOff (1, n), 0);
    return m;
}

// Frecuencia por cruces por cero ascendentes en un tramo.
static double pitchOf (const juce::AudioBuffer<float>& a, double fromSec, double toSec, double sr)
{
    const auto* d = a.getReadPointer (0);
    int first = -1, last = -1, count = 0;
    for (int i = (int) (fromSec * sr) + 1; i < (int) (toSec * sr); ++i)
        if (d[i - 1] < 0.0f && d[i] >= 0.0f) { if (first < 0) first = i; else ++count; last = i; }
    return count > 0 ? count * sr / (last - first) : 0.0;
}

static juce::AudioBuffer<float> record (FluxProcessor& p, double seconds)
{
    juce::AudioBuffer<float> all (2, (int) (seconds * 44100.0)), block (2, 512);
    juce::MidiBuffer m;
    for (int pos = 0; pos < all.getNumSamples(); pos += 512)
    {
        p.processBlock (block, m);
        const int n = juce::jmin (512, all.getNumSamples() - pos);
        for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, block, c, 0, n);
    }
    return all;
}

// Afinacion por autocorrelacion (valida para señales con muchos armonicos).
static double tunedPitch (const juce::AudioBuffer<float>& a, double expected, double sr)
{
    const auto* d = a.getReadPointer (0);
    const int start = 4410, n = 16384;
    auto corr = [&] (int lag) { double c = 0; for (int i = start; i < start + n; ++i) c += (double) d[i] * d[i + lag]; return c; };
    const int lo = (int) (sr / expected * 0.94), hi = (int) (sr / expected * 1.06) + 2;
    int best = lo; double top = -1.0e30;
    for (int lag = lo; lag <= hi; ++lag) { const double c = corr (lag); if (c > top) { top = c; best = lag; } }
    const double l = corr (best - 1), r = corr (best + 1), shift = 0.5 * (l - r) / (l - 2 * top + r);
    return sr / (best + shift);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    FluxProcessor p;
    p.setPlayConfigDetails (0, 2, 44100.0, 512);
    p.prepareToPlay (44100.0, 512);

    check (run (p, {}, 10) < 1.0e-9f, "silencio sin notas");
    check (run (p, note (true, 60), 10) > 0.01f, "una nota MIDI produce audio");
    run (p, note (false, 60), 80);
    check (p.voiceCount == 0, "la voz se libera al soltar");

    p.sustain = true;
    run (p, note (true, 60), 2);
    run (p, note (false, 60), 80);
    check (p.voiceCount == 1, "sustain mantiene la nota");
    p.sustain = false;
    run (p, {}, 80);
    check (p.voiceCount == 0, "al quitar sustain se libera");

    p.polyphony = 2;
    for (int n : { 60, 64, 67, 71 }) run (p, note (true, n), 2);
    check (p.voiceCount == 2, "limite de polifonia");
    for (int n : { 60, 64, 67, 71 }) run (p, note (false, n), 1);
    run (p, {}, 80);

    auto set = [&p] (const char* id, float v) { auto* q = p.params.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set ("pan", -1.0f);
    run (p, {}, 4);
    float right = 1.0f;
    check (run (p, note (true, 60), 10, &right) > 0.01f && right < 1.0e-6f, "pan a la izquierda");
    set ("volume", 0.0f);
    run (p, {}, 4);
    check (run (p, {}, 4) < 1.0e-6f, "volumen en cero silencia");
    run (p, note (false, 60), 80);
    set ("volume", 0.8f); set ("pan", 0.0f);

    p.category = 3; p.octave = 1;
    juce::MemoryBlock state;
    p.getStateInformation (state);
    FluxProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    check (q.category == 3 && q.octave == 1 && q.polyphony == 2, "el estado se guarda y se recupera");

    // ---- Libreria ----
    p.dataFolder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("FluxPrueba");
    p.dataFolder.deleteRecursively();
    p.reloadLibrary();
    p.polyphony = 16; p.octave = 0;
    int bad = 0, same = 0;
    std::vector<std::vector<float>> prints;
    for (int i = 0; i < (int) p.presets.size(); ++i)
    {
        p.loadPreset (i);
        p.prepareToPlay (44100.0, 512);
        juce::AudioBuffer<float> a (2, 512);
        auto midi = note (true, 55);
        std::vector<float> print;
        float peak = 0.0f;
        bool finite = true;
        for (int blk = 0; blk < 170; ++blk)          // unos 2 segundos
        {
            p.processBlock (a, midi);
            midi.clear();
            const float m = a.getMagnitude (0, 512);
            finite = finite && std::isfinite (m) && std::isfinite (a.getRMSLevel (0, 0, 512));
            peak = juce::jmax (peak, m);
            print.push_back (a.getRMSLevel (0, 0, 512));
            print.push_back (a.getSample (0, 100));
        }
        if (! finite || peak < 0.01f || peak > 1.0f) { ++bad; std::cout << "  preset malo: " << p.currentName << " " << peak << std::endl; }
        for (const auto& other : prints) if (other == print) ++same;
        prints.push_back (print);
    }
    std::cout << p.presets.size() << " presets" << std::endl;
    check (bad == 0, "todos los presets suenan sin saturar");
    check (same == 0, "no hay dos presets que suenen igual");

    auto find = [&p] (const juce::String& n) { for (int i = 0; i < (int) p.presets.size(); ++i) if (p.presets[(size_t) i].name == n) return i; return -1; };
    p.loadPreset (find ("Arpegio Ascendente"));
    p.prepareToPlay (44100.0, 512);
    run (p, note (true, 60), 40);
    check (run (p, {}, 40) > 0.01f, "el arpegiador sigue sonando con la nota mantenida");
    run (p, note (false, 60), 200);
    check (p.voiceCount == 0, "el arpegiador para al soltar");

    p.loadPreset (find ("Acid Line"));
    set ("cutoff", 2.0f);
    check (p.saveUserPreset ("Mi Acid"), "guardar preset propio");
    check (! p.saveUserPreset ("mi acid"), "rechaza nombres repetidos");
    p.reloadLibrary();
    check (find ("Mi Acid") >= 0 && p.presets[(size_t) find ("Mi Acid")].category == 1, "el preset propio se vuelve a leer");
    p.toggleFavourite ("Mi Acid");
    p.reloadLibrary();
    check (p.presetsFor (1, {}, true).size() == 1, "favoritos guardados");
    juce::MemoryBlock st2;
    p.getStateInformation (st2);
    FluxProcessor r;
    r.setStateInformation (st2.getData(), (int) st2.getSize());
    check (r.currentName == "Mi Acid", "el proyecto recuerda el preset");

    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto& canvas = static_cast<FluxEditor*> (ed.get())->getCanvas();
    ed->setSize (1672, 909);
    // ---- Slide por nota: se mide el tono real ----
    p.loadPreset (find ("Sub Profundo"));
    p.prepareToPlay (44100.0, 512);
    flux::Sequence seq;
    flux::Note a1; a1.start = 0; a1.length = 2; a1.pitch = 57; a1.slide = true; a1.target = 12; a1.from = 0.4f; a1.timeMs = 100;
    flux::Note a2 = a1; a2.start = 2; a2.slide = false;
    seq.notes = { a1, a2 };
    seq.bars = 1;
    p.setSequence (seq);
    p.internalBpm = 120.0f;
    p.play();
    const auto rec = record (p, 2.0);
    p.stop();
    const double before = pitchOf (rec, 0.05, 0.38, 44100), after = pitchOf (rec, 0.6, 0.95, 44100),
                 plain = pitchOf (rec, 1.6, 1.95, 44100);
    std::cout << "  Hz: " << before << " -> " << after << " | nota sin slide " << plain << std::endl;
    check (std::abs (before - 220) < 4 && std::abs (after - 440) < 8, "la nota con Slide sube una octava");
    check (std::abs (plain - 220) < 4, "la nota sin Slide no se desliza");

    // Polifonico: solo una de dos notas simultaneas se desliza
    p.prepareToPlay (44100.0, 512);
    a2 = a1; a2.slide = false; a2.pitch = 33;
    seq.notes = { a2 };
    p.setSequence (seq); p.play();
    const auto low = record (p, 0.95);
    seq.notes = { a2, a1 };
    p.prepareToPlay (44100.0, 512);
    p.setSequence (seq); p.play();
    auto both = record (p, 0.95);
    p.stop();
    for (int c = 0; c < 2; ++c) both.addFrom (c, 0, low, c, 0, low.getNumSamples(), -1.0f);
    check (std::abs (pitchOf (both, 0.6, 0.9, 44100) - 440) < 12, "en acorde solo se desliza la nota marcada");

    // Slide en vivo (MIDI)
    p.prepareToPlay (44100.0, 512);
    p.setValue ("slideon", 1); p.setValue ("slidemode", 2); p.setValue ("slidetime", 400);
    run (p, note (true, 45), 4); run (p, note (false, 45), 60);
    juce::MidiBuffer m2 = note (true, 57);
    juce::AudioBuffer<float> tmp (2, 512);
    p.processBlock (tmp, m2);
    auto live = record (p, 1.0);
    check (pitchOf (live, 0.0, 0.1, 44100) < 160 && std::abs (pitchOf (live, 0.6, 0.95, 44100) - 220) < 4,
           "Slide con notas MIDI en vivo");
    run (p, note (false, 57), 80);
    p.setValue ("slideon", 0);

    // ---- WAV ----
    seq.notes = { a1 };
    p.setSequence (seq);
    ExportOptions o;
    juce::String error;
    for (int bits : { 16, 24, 32 })
    {
        o.bits = bits; o.sampleRate = bits == 16 ? 44100 : 48000; o.tail = false;
        const auto f = p.exportWav (o, error);
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> rd (wav.createReaderFor (f.createInputStream().release(), true));
        const bool ok = rd != nullptr && (int) rd->bitsPerSample == bits && std::abs (rd->sampleRate - o.sampleRate) < 1
                        && std::abs ((double) rd->lengthInSamples - 2.0 * o.sampleRate) < 2 && rd->numChannels == 2;
        check (ok, "WAV con formato y duracion correctos");
        if (rd != nullptr && bits == 24)
        {
            juce::AudioBuffer<float> w (2, (int) rd->lengthInSamples);
            rd->read (&w, 0, w.getNumSamples(), 0, true, true);
            check (std::abs (pitchOf (w, 0.6, 0.95, 48000) - 440) < 8, "el WAV conserva el Slide");
        }
    }
    o.tail = true; o.bits = 24; o.sampleRate = 44100;
    p.setValue ("reverb", 0.8f);
    check (p.exportWav (o, error).getSize() > (juce::int64) (2.5 * 44100 * 6), "la cola de efectos alarga el WAV");
    p.setValue ("reverb", 0.0f);

    // ---- Automatizacion ----
    p.prepareToPlay (44100.0, 512);
    seq.notes = { a2 }; seq.notes[0].pitch = 57;
    seq.lanes[0] = { { 0.0, 0.0f } };
    p.setSequence (seq); p.play();
    check (record (p, 0.5).getMagnitude (4410, 4410) < 1.0e-4f, "la automatizacion de volumen actua");
    p.stop();
    seq.lanes[0].clear();
    p.setSequence (seq);

    // ---- Cada efecto cambia el audio ----
    p.loadPreset (find ("Electrica Clean"));
    auto render = [&p]
    {
        p.prepareToPlay (44100.0, 512);
        juce::MidiBuffer m = note (true, 52);
        juce::AudioBuffer<float> first (2, 512);
        juce::Random::getSystemRandom().setSeed (1);
        p.processBlock (first, m);
        return record (p, 1.0);
    };
    auto level = [] (const juce::AudioBuffer<float>& x, const juce::AudioBuffer<float>& y)
    {
        double diff = 0;
        for (int i = 0; i < x.getNumSamples(); ++i) diff += std::pow (x.getSample (0, i) - y.getSample (0, i), 2);
        return std::sqrt (diff / x.getNumSamples());
    };
    // Cuerda con ruido aleatorio: para comparar efectos se usa un preset sin azar.
    p.loadPreset (find ("Sierra Brillante"));
    p.setPatchField (flux::unison, 1);
    const auto dry = render();
    check (level (dry, render()) < 1.0e-6, "render repetible");
    const char* fxIds[] = { "reverb", "delay", "chorus", "flanger", "phaser", "distortion", "saturation", "compressor",
                            "eqlow", "eqmid", "eqhigh", "filter", "width", "cutoff", "envamt" };
    for (auto* id : fxIds)
    {
        const float old = p.value (id);
        p.setValue (id, juce::String (id).startsWith ("eq") ? 9.0f : juce::String (id) == "filter" ? -0.6f
                        : juce::String (id) == "width" ? 0.0f : juce::String (id) == "cutoff" ? -3.0f : 1.0f);
        if (juce::String (id) == "width") p.setPatchField (flux::unison, 5);
        const auto ref = juce::String (id) == "width" ? (p.setValue (id, 1.0f), render()) : dry;
        if (juce::String (id) == "width") p.setValue (id, 0.0f);
        const auto wet = render();
        const bool changed = level (ref, wet) > 1.0e-4 && std::isfinite (wet.getRMSLevel (0, 0, wet.getNumSamples()));
        if (juce::String (id) != "envamt")
            check (changed, (juce::String ("efecto ") + id + " cambia el audio").toRawUTF8());
        p.setValue (id, old);
        p.setPatchField (flux::unison, 1);
    }
    p.loadPreset (find ("Electrica Clean"));
    for (auto* id : { "ampmodel", "cab", "mic", "gain" })
    {
        p.loadPreset (find ("Electrica Clean"));
        const auto one = render();
        p.setValue (id, juce::String (id) == "gain" ? 1.0f : 2.0f);
        check (level (one, render()) > 0.01, (juce::String ("guitarra: ") + id + " cambia el audio").toRawUTF8());
    }
    for (auto* id : { "eqhigh", "filter" })
    {
        p.loadPreset (find ("Electrica Clean"));
        const auto one = render();
        p.setValue (id, juce::String (id) == "filter" ? -0.7f : 12.0f);
        check (level (one, render()) > 0.002, (juce::String ("guitarra: ") + id + " cambia el audio").toRawUTF8());
    }
    p.loadPreset (find ("Acustica Acero"));
    p.setValue ("reverb", 0); p.setValue ("compressor", 0);
    for (int n : { 40, 52, 57, 64, 76 })
    {
        p.prepareToPlay (44100.0, 512);
        { auto m = note (true, n); juce::AudioBuffer<float> b0 (2, 512); p.processBlock (b0, m); }
        const double want = 440.0 * std::pow (2.0, (n - 69) / 12.0), got = tunedPitch (record (p, 0.6), want, 44100);
        const double cents = 1200.0 * std::log2 (got / want);
        std::cout << "  guitarra nota " << n << ": " << cents << " cents" << std::endl;
        check (std::abs (cents) < 10, "guitarra afinada");
    }

    // ---- Muestras y expansiones ----
    const auto pack = p.dataFolder.getChildFile ("paquete");
    const auto bankDir = pack.getChildFile ("Bibliotecas/Guitar/Prueba");
    bankDir.createDirectory();
    {
        juce::AudioBuffer<float> sine (1, 44100);
        for (int i = 0; i < 44100; ++i) sine.setSample (0, i, 0.5f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * i / 44100.0f));
        juce::WavAudioFormat wav;
        auto stream = bankDir.getChildFile ("A3.wav").createOutputStream();
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (stream.release(), 44100, 1, 16, {}, 0));
        w->writeFromAudioSampleBuffer (sine, 0, 44100);
    }
    check (flux::Bank::noteFromName ("C4") == 60 && flux::Bank::noteFromName ("F#2_v80") == 42
               && flux::Bank::noteFromName ("Bb3") == 58 && flux::Bank::noteFromName ("kick") == -1, "nombres de nota");
    p.installExpansion (pack);
    check (find ("Prueba") >= 0, "la expansion aparece en la Libreria");
    p.loadPreset (find ("Prueba"));
    p.prepareToPlay (44100.0, 512);
    { auto m = note (true, 69); juce::AudioBuffer<float> b0 (2, 512); p.processBlock (b0, m); }
    const double sampled = pitchOf (record (p, 0.4), 0.05, 0.35, 44100);
    check (std::abs (sampled - 440) < 8, "la muestra se transpone a la nota tocada");

    juce::MemoryBlock st3;
    p.setSequence (seq);
    p.getStateInformation (st3);
    FluxProcessor other;
    other.dataFolder = p.dataFolder;
    other.reloadLibrary();
    other.setStateInformation (st3.getData(), (int) st3.getSize());
    check (other.sequence().notes.size() == 1 && other.currentName == "Prueba", "el proyecto guarda la melodia");

    // Melodia de ejemplo para las capturas
    p.loadPreset (find ("Bachata Romantica"));
    flux::Sequence demo;
    const int tune[] = { 64, 67, 71, 69, 64, 72 };
    for (int i = 0; i < 6; ++i)
    {
        flux::Note nn; nn.start = i * 2.5; nn.length = 2.0; nn.pitch = tune[i];
        if (i == 2) { nn.slide = true; nn.target = -4; }
        demo.notes.push_back (nn);
    }
    demo.lanes[0] = { { 0, 0.4f }, { 5, 0.55f }, { 10, 0.75f }, { 16, 1.0f } };
    p.setSequence (demo);
    canvas.rollState.selected = { 2 };

    p.loadPreset (find ("Piano Electrico Suave"));
    p.prepareToPlay (44100.0, 512);
    run (p, {}, 100);

    for (int n : { 55, 59, 62, 76 }) run (p, note (true, n), 1);
    juce::AudioBuffer<float> b (2, 512);
    juce::MidiBuffer m;
    for (int i = 0; i < 12; ++i)
    {
        for (int k = 0; k < 3; ++k) p.processBlock (b, m);
        canvas.refresh();
    }

    const juce::File dir (argc > 1 ? juce::String (argv[1]) : juce::String ("."));
    auto shot = [&] (const juce::String& name)
    {
        auto f = dir.getChildFile (name);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
    };
    shot ("play.png");
    check (p.presetsFor (10, {}, false).size() == 24, "24 organos en la categoria Organ");
    p.loadPreset (find ("Jazz Clasico"));
    p.setValue ("slideon", 0);
    p.prepareToPlay (44100.0, 512);
    { auto m = note (true, 69); juce::AudioBuffer<float> b0 (2, 512); p.processBlock (b0, m); }
    { auto x = record (p, 0.6); const double hz = tunedPitch (x, 220.0, 44100); std::cout << "  organo A4, barra 16': " << hz << " Hz" << std::endl;
      check (std::abs (hz - 220.0) < 3, "organo afinado (suena la barra de 16')"); }
    { juce::MemoryBlock st4; p.getStateInformation (st4); FluxProcessor z; z.setStateInformation (st4.getData(), (int) st4.getSize());
      check (z.category == 10 && z.patch()[flux::model] > 2.5f, "el proyecto recuerda el organo"); }
    // ---- Categorias, grupos, loops y perillas ----
    for (int c = 0; c < flux::numCategories; ++c)
    {
        const auto list = p.presetsFor (c, {}, false);
        std::cout << "  " << flux::categoryName (c) << ": " << list.size() << std::endl;
        check (list.size() >= 8, "la categoria tiene presets");
    }
    {
        juce::StringArray names;
        for (const auto& pr : p.presets) names.addIfNotAlreadyThere (pr.name.toLowerCase());
        check (names.size() == (int) p.presets.size(), "ningun nombre repetido");
    }
    // Un loop al tempo: cuenta golpes con 120 BPM (dembow: bombo en cada pulso).
    p.loadPreset (find ("Bombo"));
    p.setValue ("slideon", 0);
    flux::Sequence empty;
    p.setSequence (empty);
    p.loadPreset (find ("Dembow Reggaeton"));
    for (float bpm : { 120.0f, 90.0f })
    {
        p.internalBpm = bpm;
        p.prepareToPlay (44100.0, 512);
        { auto m = note (true, 60); juce::AudioBuffer<float> b0 (2, 512); p.processBlock (b0, m); }
        const auto x = record (p, 4.0);
        // periodo del patron de un pulso: autocorrelacion de la envolvente
        std::vector<float> env;
        for (int i = 0; i + 441 <= x.getNumSamples(); i += 441) env.push_back (x.getRMSLevel (0, i, 441));
        const int beat = juce::roundToInt (6000.0f / bpm);
        double best = -1; int bestLag = 0;
        for (int lag = 30; lag < 90; ++lag)
        {
            double c = 0;
            for (size_t i = 0; i + 90 < env.size(); ++i) c += env[i] * env[i + (size_t) lag];
            if (c > best) { best = c; bestLag = lag; }
        }
        std::cout << "  loop a " << bpm << " BPM: pulso medido " << bestLag * 10 << " ms" << std::endl;
        check (std::abs (bestLag - beat) <= 1, "el loop sigue el tempo");
        run (p, note (false, 60), 80);
        check (p.voiceCount == 0, "el loop para al soltar");
    }
    p.internalBpm = 120.0f;
    // Perillas Pitch y Mod
    p.loadPreset (find ("Sub Profundo"));
    p.prepareToPlay (44100.0, 512);
    p.uiPitch = 1.0f;
    run (p, {}, 2);
    { auto m = note (true, 57); juce::AudioBuffer<float> b0 (2, 512); p.processBlock (b0, m); }
    const double bent = pitchOf (record (p, 0.4), 0.05, 0.35, 44100);
    check (std::abs (bent - 220.0 * std::pow (2.0, 2.0 / 12.0)) < 4, "la perilla Pitch sube 2 semitonos");
    p.uiPitch = 0.0f;
    const double centred = pitchOf (record (p, 0.4), 0.1, 0.35, 44100);
    check (std::abs (centred - 220) < 4, "Pitch vuelve al centro");
    const auto flat = record (p, 0.5);
    p.uiMod = 1.0f;
    const auto wobble = record (p, 0.5);
    double minHz = 1e9, maxHz = 0;
    for (double t = 0.05; t < 0.44; t += 0.03)
    { const double f = pitchOf (wobble, t, t + 0.05, 44100); minHz = std::min (minHz, f); maxHz = std::max (maxHz, f); }
    check (maxHz - minHz > 6, "la perilla Mod agrega vibrato");
    p.uiMod = 0.0f;
    run (p, note (false, 57), 80);

    canvas.showTab (0);
    for (int c = 0; c < flux::numCategories; ++c)
    {
        canvas.browser.select (c);
        canvas.refresh();
        shot ("cat" + juce::String (c) + ".png");
    }
    p.loadPreset (find ("Gospel Lleno"));
    canvas.showTab (3);
    shot ("edit_organo.png");
    const char* shots[] = { "libreria", "pianoroll", "edit", "store" };
    for (int t = 1; t <= 4; ++t) { canvas.showTab (t); shot (juce::String (shots[t - 1]) + ".png"); }

    std::cout << failures << " fallos" << std::endl;
    return failures == 0 ? 0 : 1;
}
