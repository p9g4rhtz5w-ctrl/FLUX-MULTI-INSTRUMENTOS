#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr int seqChannel = 15;
// Parametros que un preset reinicia al cargarse.
const char* const presetParams[] = { "cutoff", "reso", "envamt", "pitch", "reverb", "delay", "chorus", "flanger",
    "phaser", "distortion", "saturation", "compressor", "eqlow", "eqmid", "eqhigh", "filter", "width",
    "ampmodel", "cab", "mic", "gain", "bass", "mid", "treble", "presence" };
}

FluxProcessor::FluxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "FLUX", layout())
{
    dataFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("FLUX");
    shared.reserve();
    running.reserve();
    reloadLibrary();
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].category == 0) { loadPreset (i); break; }
}

juce::AudioProcessorValueTreeState::ParameterLayout FluxProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&l] (const char* id, const char* name, float lo, float hi, float def, float step = 0.0f)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                                                            juce::NormalisableRange<float> (lo, hi, step), def));
    };
    auto choice = [&l] (const char* id, const char* name, juce::StringArray items, int def)
    {
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };
    add ("volume", "Volume", 0, 1, 0.8f);       add ("pan", "Pan", -1, 1, 0);
    add ("cutoff", "Cutoff", -4, 4, 0);         add ("reso", "Resonance", -0.9f, 0.9f, 0);
    add ("envamt", "Filter Env", -4, 4, 0);     add ("pitch", "Pitch", -12, 12, 0, 1);
    for (auto* id : { "reverb", "delay", "chorus", "flanger", "phaser", "distortion", "saturation", "compressor" })
        add (id, id, 0, 1, 0);
    add ("eqlow", "EQ Low", -12, 12, 0);        add ("eqmid", "EQ Mid", -12, 12, 0);
    add ("eqhigh", "EQ High", -12, 12, 0);      add ("filter", "Filter", -1, 1, 0);
    add ("width", "Stereo Width", 0, 2, 1);
    choice ("ampmodel", "Amp", { "Twin Clean", "British Crunch", "High Gain", "Jazz" }, 0);
    choice ("cab", "Cabinet", { "4x12 Vintage", "2x12 Open", "1x12 Combo" }, 0);
    choice ("mic", "Mic", { "Center", "Edge", "Room" }, 0);
    add ("gain", "Amp Gain", 0, 1, 0.25f);      add ("bass", "Bass", -12, 12, 0);
    add ("mid", "Mid", -12, 12, 0);             add ("treble", "Treble", -12, 12, 0);
    add ("presence", "Presence", -12, 12, 0);
    choice ("slideon", "Slide", { "Off", "On" }, 0);
    choice ("slidemode", "Slide Mode", { "Legato", "Canal 2", "Todas" }, 0);
    choice ("slidecurve", "Slide Curve", { "Linear", "Smooth", "Fast", "Exponential", "Custom" }, 1);
    add ("slidetime", "Slide Time", 10, 2000, 180, 1);
    add ("slideamount", "Slide Amount", 0, 1, 1);
    add ("sliderange", "Pitch Range", 1, 48, 24, 1);
    add ("glidespeed", "Glide Speed", 0.25f, 4, 1);
    return l;
}

void FluxProcessor::setValue (const char* id, float v)
{
    auto* p = params.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

// ---------------------------------------------------------------- Libreria
void FluxProcessor::reloadLibrary()
{
    presets = flux::factoryPresets();
    for (const auto& f : dataFolder.getChildFile ("Presets").findChildFiles (juce::File::findFiles, true, "*.fluxpreset"))
        if (auto xml = juce::parseXML (f))
        {
            flux::Preset pr;
            pr.name = xml->getStringAttribute ("name");
            pr.style = "Usuario";
            pr.group = "Mis presets";
            pr.category = juce::jlimit (0, flux::numCategories - 1, xml->getIntAttribute ("category"));
            pr.patch = flux::patchFromString (xml->getStringAttribute ("patch"));
            pr.bankPath = xml->getStringAttribute ("bank");
            pr.user = true;
            for (auto* id : presetParams)
                if (xml->hasAttribute (id)) pr.fx.push_back ({ id, (float) xml->getDoubleAttribute (id) });
            if (pr.name.isNotEmpty()) presets.push_back (pr);
        }

    for (int c = 0; c < flux::numCategories; ++c)
        for (const auto& folder : dataFolder.getChildFile ("Bibliotecas").getChildFile (flux::categoryFolders[c])
                                      .findChildFiles (juce::File::findDirectories, false))
        {
            flux::Preset pr;
            pr.name = folder.getFileName();
            pr.style = "Muestras";
            pr.group = "Mis muestras";
            pr.category = c;
            auto& v = pr.patch.v;
            v[flux::model] = 2; v[flux::attack] = 0.001f; v[flux::decay] = 1; v[flux::sustainLv] = 1;
            v[flux::release] = 0.25f; v[flux::cutoff] = 18000; v[flux::gain] = 1; v[flux::unison] = 1;
            pr.bankPath = folder.getFullPathName();
            presets.push_back (pr);
        }

    favourites.clear();
    juce::StringArray lines;
    dataFolder.getChildFile ("favoritos.txt").readLines (lines);
    for (const auto& l : lines) if (l.isNotEmpty()) favourites.insert (l);
}

int FluxProcessor::currentIndex() const
{
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].name == currentName) return i;
    return -1;
}

void FluxProcessor::publishPatch()
{
    const juce::SpinLock::ScopedLockType lock (patchLock);
    pendingPatch = editPatch;
}

void FluxProcessor::setPatchField (flux::Field f, float v)
{
    editPatch.v[(size_t) f] = v;
    publishPatch();
}

void FluxProcessor::loadPreset (int index)
{
    if (index < 0 || index >= (int) presets.size()) return;
    const auto pr = presets[(size_t) index];

    flux::Bank* bank = nullptr;
    if (pr.bankPath.isNotEmpty())
    {
        auto& slot = banks[pr.bankPath];
        if (slot == nullptr) slot = flux::Bank::load (juce::File (pr.bankPath));
        bank = slot.get();
    }
    currentName = pr.name;
    category = pr.category;
    editPatch = pr.patch;
    {
        const juce::SpinLock::ScopedLockType lock (patchLock);
        pendingPatch = editPatch;
        pendingBank = bank;
    }
    for (auto* id : presetParams)
    {
        auto* p = params.getParameter (id);
        p->setValueNotifyingHost (p->getDefaultValue());
    }
    for (const auto& f : pr.fx) setValue (f.first.toRawUTF8(), f.second);
}

std::vector<int> FluxProcessor::presetsFor (int cat, const juce::String& search, bool onlyFav) const
{
    std::vector<int> result;
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const auto& pr = presets[(size_t) i];
        if (cat >= 0 && pr.category != cat) continue;
        if (onlyFav && favourites.count (pr.name) == 0) continue;
        if (search.isNotEmpty() && ! pr.name.containsIgnoreCase (search) && ! pr.style.containsIgnoreCase (search)) continue;
        result.push_back (i);
    }
    // Agrupa por subgrupo respetando el orden de aparicion.
    juce::StringArray groups;
    for (int i : result) groups.addIfNotAlreadyThere (presets[(size_t) i].group);
    std::stable_sort (result.begin(), result.end(), [this, &groups] (int a, int b)
    { return groups.indexOf (presets[(size_t) a].group) < groups.indexOf (presets[(size_t) b].group); });
    return result;
}

void FluxProcessor::stepPreset (int direction)
{
    const auto list = presetsFor (category, {}, false);
    if (list.empty()) return;
    const int size = (int) list.size();
    int pos = direction > 0 ? -1 : 0;
    for (int i = 0; i < size; ++i) if (list[(size_t) i] == currentIndex()) pos = i;
    loadPreset (list[(size_t) ((pos + direction + size) % size)]);
}

bool FluxProcessor::saveUserPreset (const juce::String& rawName)
{
    const auto name = rawName.trim();
    const int base = currentIndex();
    if (name.isEmpty() || base < 0) return false;
    for (const auto& pr : presets)
        if (pr.name.equalsIgnoreCase (name)) return false;

    juce::XmlElement xml ("FLUXPRESET");
    xml.setAttribute ("name", name);
    xml.setAttribute ("category", presets[(size_t) base].category);
    xml.setAttribute ("patch", flux::patchToString (editPatch));
    xml.setAttribute ("bank", presets[(size_t) base].bankPath);
    for (auto* id : presetParams) xml.setAttribute (id, value (id));
    const auto folder = dataFolder.getChildFile ("Presets");
    if (! folder.createDirectory()) return false;
    if (! xml.writeTo (folder.getNonexistentChildFile (juce::File::createLegalFileName (name), ".fluxpreset"))) return false;
    reloadLibrary();
    currentName = name;
    return true;
}

void FluxProcessor::toggleFavourite (const juce::String& name)
{
    if (favourites.erase (name) == 0) favourites.insert (name);
    juce::StringArray lines;
    for (const auto& f : favourites) lines.add (f);
    dataFolder.createDirectory();
    dataFolder.getChildFile ("favoritos.txt").replaceWithText (lines.joinIntoString ("\n"));
}

// Una expansion es un zip o carpeta con "Bibliotecas/" y/o "Presets/".
juce::String FluxProcessor::installExpansion (const juce::File& source)
{
    dataFolder.createDirectory();
    if (source.isDirectory())
    {
        bool found = false;
        for (auto* sub : { "Bibliotecas", "Presets" })
            if (const auto from = source.getChildFile (sub); from.isDirectory())
                found = from.copyDirectoryTo (dataFolder.getChildFile (sub)) || found;
        if (! found) return "La carpeta no contiene Bibliotecas ni Presets.";
    }
    else
    {
        juce::ZipFile zip (source);
        bool found = false;
        for (int i = 0; i < zip.getNumEntries(); ++i)
        {
            const auto path = zip.getEntry (i)->filename.replaceCharacter ('\\', '/');
            if (path.contains ("..") || ! (path.startsWith ("Bibliotecas/") || path.startsWith ("Presets/"))) continue;
            if (path.endsWithChar ('/')) continue;
            if (zip.uncompressEntry (i, dataFolder).wasOk()) found = true;
        }
        if (! found) return "El zip no contiene Bibliotecas/ ni Presets/.";
    }
    reloadLibrary();
    return "Expansion instalada.";
}

// ---------------------------------------------------------------- Secuencia
flux::Sequence FluxProcessor::sequence() const
{
    const juce::SpinLock::ScopedLockType lock (sequenceLock);
    return shared;
}

void FluxProcessor::setSequence (const flux::Sequence& s)
{
    const juce::SpinLock::ScopedLockType lock (sequenceLock);
    shared.bars = juce::jlimit (1, 16, s.bars);
    shared.notes.assign (s.notes.begin(), s.notes.begin() + juce::jmin ((int) s.notes.size(), flux::maxNotes));
    for (size_t i = 0; i < shared.lanes.size(); ++i)
    {
        shared.lanes[i].assign (s.lanes[i].begin(), s.lanes[i].begin() + juce::jmin ((int) s.lanes[i].size(), flux::maxPoints));
        std::sort (shared.lanes[i].begin(), shared.lanes[i].end(),
                   [] (const flux::Point& a, const flux::Point& b) { return a.beat < b.beat; });
    }
    ++sequenceVersion;
}

// ---------------------------------------------------------------- Audio
bool FluxProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void FluxProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sr);
    synth.allNotesOff (0, false);
    keyboardState.reset();
    effects.prepare (sr, samplesPerBlock);
    load.reset (sr, samplesPerBlock);
    gainL.reset (sr, 0.02);
    gainR.reset (sr, 0.02);
    gainL.setCurrentAndTargetValue (value ("volume") * juce::jmin (1.0f, 1.0f - value ("pan")));
    gainR.setCurrentAndTargetValue (value ("volume") * juce::jmin (1.0f, 1.0f + value ("pan")));
    sustainSent = false;
    arp.reset();
    for (auto& o : offs) o.used = false;
    heldNotes = 0;
    lastNote = -1;
}

// Slide para notas tocadas en vivo o desde el DAW.
flux::Slide FluxProcessor::liveSlide (int channel, int note) const
{
    flux::Slide s;
    if (value ("slideon") < 0.5f || lastNote < 0) return s;
    const int mode = (int) value ("slidemode");
    if ((mode == 0 && heldNotes == 0) || (mode == 1 && channel != 2)) return s;
    const float range = value ("sliderange");
    s.from = juce::jlimit (-range, range, (float) (lastNote - note)) * value ("slideamount");
    s.time = value ("slidetime") * 0.001f / value ("glidespeed");
    s.curve = (int) value ("slidecurve");
    return s;
}

void FluxProcessor::startNote (int channel, int note, float vel, const flux::Slide& slide)
{
    auto s = slide;
    if (s.time <= 0.0f && s.from == 0.0f && s.to == 0.0f && synth.patch[flux::glide] > 0.0f && lastNote >= 0)
    {
        s.from = (float) (lastNote - note);          // portamento del sonido
        s.time = synth.patch[flux::glide];
    }
    synth.nextSlide = s;
    synth.noteOn (channel, note, vel);
    synth.nextSlide = {};
}

void FluxProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        startNote (m.getChannel(), m.getNoteNumber(), m.getFloatVelocity(), liveSlide (m.getChannel(), m.getNoteNumber()));
        lastNote = m.getNoteNumber();
        ++heldNotes;
        return;
    }
    // Lo que llega del DAW o del controlador tambien mueve las perillas.
    if (m.isPitchWheel() && m.getChannel() != seqChannel)
    {
        const float v = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        if (std::abs (v - sentPitch) > 0.001f) uiPitch = sentPitch = v;
    }
    if (m.isController() && m.getControllerNumber() == 1)
    {
        const float v = (float) m.getControllerValue() / 127.0f;
        if (std::abs (v - sentMod) > 0.005f) uiMod = sentMod = v;
    }
    if (m.isNoteOff()) heldNotes = juce::jmax (0, heldNotes - 1);
    if (m.isAllNotesOff() || m.isAllSoundOff()) heldNotes = 0;
    if (m.isController() && m.getControllerNumber() == 1) synth.modWheel = (float) m.getControllerValue() / 127.0f;
    if (m.isChannelPressure()) synth.modWheel = (float) m.getChannelPressureValue() / 127.0f;
    synth.handle (m);
}

void FluxProcessor::silenceSequencer()
{
    for (auto& o : offs)
        if (o.used) { synth.noteOff (seqChannel, o.pitch, 0.0f, true); o.used = false; }
}

void FluxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::AudioProcessLoadMeasurer::ScopedTimer timer (load, buffer.getNumSamples());
    const int n = buffer.getNumSamples();
    const double sr = getSampleRate();
    buffer.clear();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    // Perillas Pitch y Mod de la interfaz -> mensajes MIDI (teclado, canal 2 y secuenciador).
    if (const float v = uiPitch.load(); v != sentPitch)
    {
        sentPitch = v;
        const int wheel = juce::jlimit (0, 16383, juce::roundToInt (8192.0f + v * 8192.0f));
        for (int ch : { 1, 2, seqChannel }) midi.addEvent (juce::MidiMessage::pitchWheel (ch, wheel), 0);
    }
    if (const float v = uiMod.load(); v != sentMod)
    {
        sentMod = v;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, juce::roundToInt (v * 127.0f)), 0);
    }
    if (const bool s = sustain.load(); s != sustainSent)
    {
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, s ? 127 : 0), 0);
        sustainSent = s;
    }
    {
        const juce::SpinLock::ScopedTryLockType lock (patchLock);
        if (lock.isLocked()) { synth.patch = pendingPatch; synth.bank = pendingBank; }
    }
    if (runningVersion != sequenceVersion.load())
    {
        const juce::SpinLock::ScopedTryLockType lock (sequenceLock);
        if (lock.isLocked())
        {
            running.bars = shared.bars;
            running.notes.assign (shared.notes.begin(), shared.notes.end());
            for (size_t i = 0; i < running.lanes.size(); ++i)
                running.lanes[i].assign (shared.lanes[i].begin(), shared.lanes[i].end());
            runningVersion = sequenceVersion.load();
        }
    }

    // Tempo y transporte
    double bpm = internalBpm.load(), hostPpq = -1.0;
    bool hostPlaying = false;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
        {
            if (const auto t = pos->getBpm()) bpm = juce::jlimit (30.0, 300.0, *t);
            if (const auto q = pos->getPpqPosition()) hostPpq = *q;
            hostPlaying = pos->getIsPlaying();
        }
    shownBpm = (float) bpm;
    const double loop = running.beats(), perSample = bpm / 60.0 / sr;
    const bool sync = followHost.load() && hostPpq >= 0.0;
    const bool isPlaying = sync ? hostPlaying : playing.load();
    if (restart.exchange (false)) { silenceSequencer(); beatPos = 0.0; }
    if (isPlaying && sync)
    {
        const double host = std::fmod (juce::jmax (0.0, hostPpq), loop);
        if (std::abs (host - beatPos) > 0.01) beatPos = host;    // solo si el DAW salto
    }
    if (! isPlaying && wasPlaying) silenceSequencer();
    wasPlaying = isPlaying;

    // Automatizacion (solo mientras suena la secuencia)
    float automated[flux::numLanes];
    bool has[flux::numLanes];
    for (int i = 0; i < flux::numLanes; ++i)
    {
        has[i] = isPlaying && ! running.lanes[(size_t) i].empty();
        automated[i] = has[i] ? flux::Sequence::valueAt (running.lanes[(size_t) i], beatPos) : 0.0f;
    }
    synth.live = { has[2] ? automated[2] * 8.0f - 4.0f : value ("cutoff"), value ("reso"), value ("envamt"), value ("pitch") };
    synth.setPolyphony (polyphony.load());

    const float beats = synth.patch[flux::arpBeats];
    const bool arpOn = beats > 0.0f;
    if (arpOn != arpWasOn) { synth.allNotesOff (0, true); arp.reset(); arpWasOn = arpOn; }
    if (arpOn) arp.process (midi, n, sr * 60.0 / bpm * beats, (int) synth.patch[flux::arpMode], (int) synth.patch[flux::arpOct]);

    // Mezcla eventos MIDI y del secuenciador con precision de muestra
    auto midiIt = midi.begin();
    int done = 0;
    while (done < n)
    {
        while (midiIt != midi.end() && (*midiIt).samplePosition <= done)
        {
            handleMidi ((*midiIt).getMessage());
            ++midiIt;
        }
        int next = midiIt != midi.end() ? juce::jmin (n, (*midiIt).samplePosition) : n;

        if (isPlaying)
        {
            next = juce::jmin (next, done + 32);                 // resolucion del secuenciador
            const double from = beatPos, to = from + (next - done) * perSample;
            for (auto& o : offs)
                if (o.used && o.beat < to) { synth.noteOff (seqChannel, o.pitch, 0.0f, true); o.used = false; }
            auto startRange = [&] (double a, double b)
            {
                for (const auto& note : running.notes)
                {
                    if (note.start < a || note.start >= b || note.start >= loop) continue;
                    flux::Slide s;
                    const double seconds = note.length * 60.0 / bpm;
                    if (note.slide)
                    {
                        s.to = note.target * note.amount;
                        s.delay = (float) (seconds * note.from);
                        s.time = note.timeMs * 0.001f;
                        s.curve = note.curve;
                        s.points = note.points;
                    }
                    for (auto& o : offs)
                        if (! o.used) { o = { note.start + juce::jmin (note.length, loop - note.start) - 1.0e-6, note.pitch, true }; break; }
                    synth.nextSlide = s;                         // solo esta nota
                    synth.noteOn (seqChannel, note.pitch, note.velocity);
                    synth.nextSlide = {};
                }
            };
            startRange (from, juce::jmin (to, loop));
            beatPos = to;
            if (beatPos >= loop)
            {
                silenceSequencer();
                beatPos -= loop;
                startRange (0.0, beatPos);
            }
        }
        synth.bpm = bpm;
        synth.beatNow = isPlaying ? beatPos - (next - done) * perSample
                      : hostPlaying && hostPpq >= 0.0 ? hostPpq + done * perSample : -1.0;
        synth.renderNextBlock (buffer, juce::MidiBuffer(), done, next - done);
        done = next;
    }
    playBeat = beatPos;
    voiceCount = synth.activeVoices();

    flux::FxSettings fx;
    fx.reverb = has[3] ? automated[3] : value ("reverb");
    fx.delay = has[4] ? automated[4] : value ("delay");
    fx.chorus = value ("chorus");         fx.flanger = value ("flanger");
    fx.phaser = value ("phaser");         fx.distortion = value ("distortion");
    fx.saturation = value ("saturation"); fx.compressor = value ("compressor");
    fx.eqLow = value ("eqlow");           fx.eqMid = value ("eqmid");
    fx.eqHigh = value ("eqhigh");         fx.filter = value ("filter");
    fx.width = value ("width");
    fx.amp = synth.patch[flux::model] > 0.5f && synth.patch[flux::model] < 1.5f && synth.patch[flux::noAmp] < 0.5f;
    fx.ampModel = (int) value ("ampmodel"); fx.cab = (int) value ("cab"); fx.mic = (int) value ("mic");
    fx.gain = value ("gain");             fx.bass = value ("bass");
    fx.mid = value ("mid");               fx.treble = value ("treble");
    fx.presence = value ("presence");
    effects.process (buffer, fx, bpm);

    const float vol = has[0] ? automated[0] : value ("volume");
    const float pan = has[1] ? automated[1] * 2.0f - 1.0f : value ("pan");
    gainL.setTargetValue (vol * juce::jmin (1.0f, 1.0f - pan));
    gainR.setTargetValue (vol * juce::jmin (1.0f, 1.0f + pan));
    if (buffer.getNumChannels() > 1)
        for (int i = 0; i < n; ++i)
        {
            buffer.getWritePointer (0)[i] *= gainL.getNextValue();
            buffer.getWritePointer (1)[i] *= gainR.getNextValue();
        }
    else
        buffer.applyGain (vol);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (auto* d = buffer.getWritePointer (ch), *e = d + n; d != e; ++d)
            if (std::abs (*d) > 0.8f)
                *d = std::copysign (0.8f + 0.19f * std::tanh ((std::abs (*d) - 0.8f) / 0.19f), *d);

    peakL = buffer.getMagnitude (0, 0, n);
    peakR = buffer.getMagnitude (buffer.getNumChannels() > 1 ? 1 : 0, 0, n);
    scope.push (buffer.getReadPointer (0), n);
}

// ---------------------------------------------------------------- Estado
void FluxProcessor::getStateInformation (juce::MemoryBlock& data)
{
    auto state = params.copyState();
    state.setProperty ("category", category.load(), nullptr);
    state.setProperty ("tab", tab.load(), nullptr);
    state.setProperty ("polyphony", polyphony.load(), nullptr);
    state.setProperty ("velocity", velocity.load(), nullptr);
    state.setProperty ("octave", octave.load(), nullptr);
    state.setProperty ("chord", chord.load(), nullptr);
    state.setProperty ("preset", currentName, nullptr);
    state.setProperty ("patch", flux::patchToString (editPatch), nullptr);
    state.setProperty ("bpm", internalBpm.load(), nullptr);
    state.setProperty ("follow", followHost.load(), nullptr);
    state.removeChild (state.getChildWithName ("SEQUENCE"), nullptr);
    state.appendChild (sequence().toTree(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, data);
}

void FluxProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (params.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);

    currentName = state.getProperty ("preset", currentName).toString();
    if (const int i = currentIndex(); i >= 0) loadPreset (i);   // banco de muestras
    if (state.hasProperty ("patch")) { editPatch = flux::patchFromString (state["patch"].toString()); publishPatch(); }

    category  = juce::jlimit (0, flux::numCategories - 1, (int) state.getProperty ("category", 0));
    tab       = juce::jlimit (0, 4, (int) state.getProperty ("tab", 0));
    polyphony = juce::jlimit (1, 32, (int) state.getProperty ("polyphony", 16));
    velocity  = juce::jlimit (1, 100, (int) state.getProperty ("velocity", 100));
    octave    = juce::jlimit (-2, 2, (int) state.getProperty ("octave", 0));
    chord     = (bool) state.getProperty ("chord", false);
    internalBpm = juce::jlimit (30.0f, 300.0f, (float) state.getProperty ("bpm", 120.0));
    followHost = (bool) state.getProperty ("follow", false);
    flux::Sequence s;
    s.fromTree (state.getChildWithName ("SEQUENCE"));
    setSequence (s);
    state.removeChild (state.getChildWithName ("SEQUENCE"), nullptr);
    params.replaceState (state);
}

// ---------------------------------------------------------------- WAV
// Renderiza con una segunda instancia: mismo sonido, efectos, Slide y automatizacion.
juce::File FluxProcessor::exportWav (const ExportOptions& options, juce::String& error)
{
    const auto seq = sequence();
    if (seq.notes.empty()) { error = "El Piano Roll esta vacio."; return {}; }

    juce::MemoryBlock state;
    getStateInformation (state);
    FluxProcessor offline;
    offline.dataFolder = dataFolder;
    offline.reloadLibrary();
    offline.setStateInformation (state.getData(), (int) state.getSize());
    offline.followHost = false;
    offline.internalBpm = shownBpm.load();
    offline.setNonRealtime (true);
    offline.setPlayConfigDetails (0, 2, options.sampleRate, 512);
    offline.prepareToPlay (options.sampleRate, 512);

    const auto folder = dataFolder.getChildFile ("Exports");
    if (! folder.createDirectory()) { error = "No se pudo crear la carpeta de exportacion."; return {}; }
    auto name = juce::File::createLegalFileName (options.name.trim());
    if (name.isEmpty()) name = "FLUX melodia";
    const auto file = folder.getNonexistentChildFile (name, ".wav");

    juce::WavAudioFormat wav;
    auto stream = file.createOutputStream();
    if (stream == nullptr) { error = "No se pudo escribir el archivo."; return {}; }
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), options.sampleRate, 2, options.bits, {}, 0));
    if (writer == nullptr) { error = "Formato no admitido."; return {}; }
    stream.release();

    const auto length = (juce::int64) std::llround (seq.beats() * 60.0 / shownBpm.load() * options.sampleRate);
    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;
    offline.play();
    for (juce::int64 pos = 0; pos < length; pos += 512)
    {
        const int count = (int) juce::jmin ((juce::int64) 512, length - pos);
        juce::AudioBuffer<float> part (block.getArrayOfWritePointers(), 2, count);
        offline.processBlock (part, midi);
        midi.clear();
        writer->writeFromAudioSampleBuffer (part, 0, count);
    }
    if (options.tail)
    {
        offline.stop();
        int quiet = 0;
        const int limit = (int) (options.sampleRate * 10.0 / 512.0);
        for (int i = 0; i < limit && quiet < 60; ++i)     // hasta que los efectos callen
        {
            offline.processBlock (block, midi);
            writer->writeFromAudioSampleBuffer (block, 0, 512);
            quiet = block.getMagnitude (0, 512) < 0.0005f ? quiet + 1 : 0;
        }
    }
    return file;
}

juce::AudioProcessorEditor* FluxProcessor::createEditor() { return new FluxEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()  { return new FluxProcessor(); }
