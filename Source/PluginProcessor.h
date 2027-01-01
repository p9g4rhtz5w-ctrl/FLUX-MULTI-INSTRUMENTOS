#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <set>
#include <map>
#include "Audio/SynthEngine.h"
#include "Audio/ScopeFifo.h"
#include "Audio/Arpeggiator.h"
#include "Audio/Effects.h"
#include "Audio/Sequence.h"

struct ExportOptions
{
    double sampleRate = 44100.0;
    int bits = 24;
    bool tail = true;
    juce::String name = "FLUX melodia";
};

class FluxProcessor : public juce::AudioProcessor
{
public:
    FluxProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                  { return true; }
    const juce::String getName() const override      { return "FLUX"; }
    bool acceptsMidi() const override                { return true; }
    bool producesMidi() const override               { return false; }
    double getTailLengthSeconds() const override     { return 4.0; }
    int getNumPrograms() override                    { return 1; }
    int getCurrentProgram() override                 { return 0; }
    void setCurrentProgram (int) override            {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState params;
    juce::MidiKeyboardState keyboardState;
    flux::ScopeFifo scope;

    float value (const char* id) const     { return params.getRawParameterValue (id)->load(); }
    void  setValue (const char* id, float v);

    // ---- Libreria (hilo de interfaz) ----
    std::vector<flux::Preset> presets;
    std::set<juce::String> favourites;
    juce::String currentName;
    juce::File dataFolder;                                 // Documentos/FLUX
    void loadPreset (int index);
    int  currentIndex() const;
    void stepPreset (int direction);
    std::vector<int> presetsFor (int category, const juce::String& search, bool onlyFavourites) const;
    bool saveUserPreset (const juce::String& name);
    void toggleFavourite (const juce::String& name);
    void reloadLibrary();
    juce::String installExpansion (const juce::File& zipOrFolder);   // devuelve un mensaje

    // ---- Edicion del sonido actual ----
    flux::Patch patch() const               { return editPatch; }
    void setPatchField (flux::Field, float);

    // ---- Secuencia del Piano Roll ----
    flux::Sequence sequence() const;
    void setSequence (const flux::Sequence&);
    std::atomic<bool> playing { false }, followHost { false };
    std::atomic<float> internalBpm { 120.0f }, shownBpm { 120.0f };
    std::atomic<double> playBeat { 0.0 };
    void play()                             { restart = true; playing = true; }
    void stop()                             { playing = false; }

    // ---- Exportacion ----
    juce::File exportWav (const ExportOptions&, juce::String& error);

    std::atomic<int>  category { 0 }, tab { 0 }, polyphony { 16 }, velocity { 100 }, octave { 0 };
    std::atomic<bool> sustain { false }, chord { false };
    std::atomic<float> uiPitch { 0.0f }, uiMod { 0.0f };   // perillas Pitch (-1..1) y Mod (0..1)
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };
    std::atomic<int>   voiceCount { 0 };
    double cpuLoad() const   { return load.getLoadAsProportion(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void publishPatch();
    void startNote (int channel, int note, float velocity, const flux::Slide&);
    void handleMidi (const juce::MidiMessage&);
    void silenceSequencer();
    flux::Slide liveSlide (int channel, int note) const;

    float sentPitch = 0.0f, sentMod = 0.0f;
    flux::SynthEngine synth;
    flux::Arpeggiator arp;
    flux::Effects effects;
    juce::AudioProcessLoadMeasurer load;
    juce::SmoothedValue<float> gainL, gainR;

    flux::Patch editPatch, pendingPatch;
    flux::Bank* pendingBank = nullptr;
    std::map<juce::String, std::unique_ptr<flux::Bank>> banks;  // nunca se borran mientras viva el plugin
    mutable juce::SpinLock patchLock, sequenceLock;

    flux::Sequence shared, running;                             // interfaz / audio
    std::atomic<int> sequenceVersion { 1 };
    int runningVersion = 0;
    std::atomic<bool> restart { false };
    struct Off { double beat; int pitch; bool used; };
    std::array<Off, 64> offs {};
    double beatPos = 0.0;
    int lastNote = -1, heldNotes = 0, currentCategory = 0;
    bool sustainSent = false, arpWasOn = false, wasPlaying = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FluxProcessor)
};
