#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include "Patch.h"
#include "Slide.h"
#include "SampleBank.h"

namespace flux
{
struct Live { float cutoffOct = 0, reso = 0, envOct = 0, pitch = 0; };

class SynthEngine : public juce::Synthesiser
{
public:
    SynthEngine();
    void setPolyphony (int n)          { limit = juce::jlimit (1, maxVoices, n); }
    int  activeVoices() const;
    void handle (const juce::MidiMessage& m) { handleMidiEvent (m); }
    static constexpr int maxVoices = 32;
    Patch patch;                       // solo hilo de audio
    Bank* bank = nullptr;
    Live live;
    Slide nextSlide;                   // se aplica a la siguiente nota que arranque
    float modWheel = 0.0f;
    double bpm = 120.0, beatNow = -1.0;   // para los loops; beatNow < 0 = transporte parado

protected:
    juce::SynthesiserVoice* findFreeVoice (juce::SynthesiserSound*, int, int, bool) const override;
private:
    std::atomic<int> limit { 16 };
};
}
