#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace flux
{
struct FxSettings
{
    float reverb = 0, delay = 0, chorus = 0, flanger = 0, phaser = 0, distortion = 0, saturation = 0,
          compressor = 0, eqLow = 0, eqMid = 0, eqHigh = 0, filter = 0, width = 1;
    bool amp = false;                       // solo Guitar
    int ampModel = 0, cab = 0, mic = 0;
    float gain = 0.3f, bass = 0, mid = 0, treble = 0, presence = 0;
};

class Effects
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (juce::AudioBuffer<float>&, const FxSettings&, double bpm);
private:
    double sr = 44100.0;
    juce::dsp::Chorus<float> chorus, flanger;
    juce::dsp::Phaser<float> phaser;
    juce::Reverb reverb;
    std::array<std::array<juce::IIRFilter, 11>, 2> filters;   // 0-6 amp, 7-9 EQ, 10 LP/HP
    std::array<juce::AudioBuffer<float>, 1> echo;
    int echoPos = 0, maxChunk = 512;
    float envelope = 0.0f;
    bool wasChorus = false, wasFlanger = false, wasPhaser = false, wasReverb = false;
};
}
