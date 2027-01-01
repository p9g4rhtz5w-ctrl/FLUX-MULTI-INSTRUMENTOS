#include "SampleBank.h"

namespace flux
{
int Bank::noteFromName (const juce::String& name)
{
    const auto s = name.upToFirstOccurrenceOf ("_", false, false).trim().toUpperCase();
    const int letter = juce::String ("C D EF G A B").indexOfChar (s[0]);
    if (s.isEmpty() || letter < 0 || s[0] == ' ') return -1;
    int pos = 1, semi = letter;
    if (s[pos] == '#') { ++semi; ++pos; }
    else if (s[pos] == 'B') { --semi; ++pos; }
    const auto octave = s.substring (pos);
    if (octave.isEmpty() || ! octave.containsOnly ("-0123456789")) return -1;
    const int note = (octave.getIntValue() + 1) * 12 + semi;   // C4 = 60
    return note >= 0 && note < 128 ? note : -1;
}

std::unique_ptr<Bank> Bank::load (const juce::File& folder)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto bank = std::make_unique<Bank>();
    juce::int64 total = 0;
    for (const auto& f : folder.findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac"))
    {
        const auto stem = f.getFileNameWithoutExtension();
        const int note = noteFromName (stem);
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (f));
        if (note < 0 || reader == nullptr || reader->lengthInSamples < 2) continue;
        const int length = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 20.0));
        total += length;
        if (total > 120000000) break;       // limite de memoria (~1 GB)
        auto z = std::make_unique<Zone>();
        z->root = note;
        z->rate = reader->sampleRate;
        z->audio.setSize (juce::jmin (2, (int) reader->numChannels), length);
        reader->read (&z->audio, 0, length, 0, true, true);
        for (const auto& part : juce::StringArray::fromTokens (stem.toLowerCase(), "_", ""))
        {
            if (part.startsWith ("v"))  z->maxVelocity = juce::jlimit (1, 127, part.substring (1).getIntValue());
            if (part.startsWith ("rr")) z->robin = juce::jmax (1, part.substring (2).getIntValue());
        }
        bank->zones.push_back (std::move (z));
    }
    return bank->zones.empty() ? nullptr : std::move (bank);
}

const Zone* Bank::find (int note, int velocity)
{
    // Nota mas cercana, luego la capa de velocidad que cubre el golpe, luego round robin.
    int bestDistance = 1000, root = 0;
    for (const auto& z : zones)
        if (std::abs (z->root - note) < bestDistance) { bestDistance = std::abs (z->root - note); root = z->root; }
    int layer = 128, top = 0;
    for (const auto& z : zones)
        if (z->root == root)
        {
            top = juce::jmax (top, z->maxVelocity);
            if (z->maxVelocity >= velocity) layer = juce::jmin (layer, z->maxVelocity);
        }
    if (layer == 128) layer = top;
    int count = 0;
    for (const auto& z : zones) if (z->root == root && z->maxVelocity == layer) ++count;
    if (count == 0) return nullptr;
    int wanted = counter++ % count;
    for (const auto& z : zones)
        if (z->root == root && z->maxVelocity == layer && wanted-- == 0) return z.get();
    return nullptr;
}
}
