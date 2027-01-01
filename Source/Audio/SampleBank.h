#pragma once
#include <juce_audio_formats/juce_audio_formats.h>

// Banco de muestras: carpeta con WAV/AIFF/FLAC llamados NOTA[_vNN][_rrN], p. ej. C3.wav, F#2_v80_rr2.wav
namespace flux
{
struct Zone
{
    juce::AudioBuffer<float> audio;
    double rate = 44100.0;
    int root = 60, maxVelocity = 127, robin = 1;
};

struct Bank
{
    std::vector<std::unique_ptr<Zone>> zones;
    int counter = 0;                       // round robin (hilo de audio)

    static int noteFromName (const juce::String&);
    static std::unique_ptr<Bank> load (const juce::File& folder);
    const Zone* find (int note, int velocity);
};
}
