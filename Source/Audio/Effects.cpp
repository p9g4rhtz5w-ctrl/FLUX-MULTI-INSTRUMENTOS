#include "Effects.h"

namespace flux
{
void Effects::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxChunk = juce::jmax (16, maxBlock);
    const juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxChunk, 2 };
    chorus.prepare (spec);
    flanger.prepare (spec);
    phaser.prepare (spec);
    reverb.setSampleRate (sr);
    echo[0].setSize (2, (int) (sr * 2.0) + 1);
    reset();
}

void Effects::reset()
{
    chorus.reset(); flanger.reset(); phaser.reset(); reverb.reset();
    for (auto& ch : filters) for (auto& f : ch) f.reset();
    echo[0].clear();
    echoPos = 0;
    envelope = 0.0f;
}

void Effects::process (juce::AudioBuffer<float>& buffer, const FxSettings& s, double bpm)
{
    const int n = buffer.getNumSamples(), channels = juce::jmin (2, buffer.getNumChannels());
    using C = juce::IIRCoefficients;
    const double top = sr * 0.45;
    auto freq = [top] (double f) { return juce::jmin (f, top); };
    auto db = [] (float d) { return juce::Decibels::decibelsToGain (d); };

    // Amplificador, cabina y microfono
    if (s.amp)
    {
        const float drives[] = { 1.2f, 5.0f, 14.0f, 1.0f };
        const float drive = 1.0f + s.gain * drives[juce::jlimit (0, 3, s.ampModel)] * 2.0f;
        const float makeup = 0.55f / std::tanh (0.3f * drive);
        const double cabTop[] = { 4800, 6500, 3800 }, cabLow[] = { 75, 95, 120 }, bump[] = { 120, 180, 250 };
        const double micTop[] = { 9000, 4200, 6000 };
        const int cab = juce::jlimit (0, 2, s.cab), mic = juce::jlimit (0, 2, s.mic);
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            auto& f = filters[(size_t) ch];
            for (int i = 0; i < n; ++i) d[i] = std::tanh (d[i] * drive) * makeup;
            f[0].setCoefficients (C::makeLowShelf  (sr, 200, 0.7, db (s.bass + (s.ampModel == 3 ? 2.0f : 0.0f))));
            f[1].setCoefficients (C::makePeakFilter (sr, 750, 0.8, db (s.mid)));
            f[2].setCoefficients (C::makeHighShelf (sr, freq (3000), 0.7, db (s.treble + (s.ampModel == 3 ? -5.0f : 0.0f))));
            f[3].setCoefficients (C::makePeakFilter (sr, freq (4200), 1.0, db (s.presence)));
            f[4].setCoefficients (C::makeHighPass (sr, cabLow[cab]));
            f[5].setCoefficients (C::makePeakFilter (sr, bump[cab], 1.2, db (3.0f)));
            f[6].setCoefficients (C::makeLowPass (sr, freq (juce::jmin (cabTop[cab], micTop[mic]))));
            for (int k = 0; k < 7; ++k) f[(size_t) k].processSamples (d, n);
            if (mic == 2)     // microfono de sala: reflexion corta
            {
                const int back = (int) (sr * (ch == 0 ? 0.011 : 0.014));
                for (int i = n; --i >= back;) d[i] += 0.3f * d[i - back];
            }
        }
    }

    for (int ch = 0; ch < channels; ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        auto& f = filters[(size_t) ch];
        if (s.distortion > 0.001f)
        {
            const float k = 1.0f + 30.0f * s.distortion;
            for (int i = 0; i < n; ++i)
                d[i] += s.distortion * (juce::jlimit (-0.45f, 0.45f, d[i] * k) - d[i]);
        }
        if (s.saturation > 0.001f)
        {
            const float k = 1.0f + 5.0f * s.saturation;
            for (int i = 0; i < n; ++i) d[i] += s.saturation * (std::tanh (d[i] * k) / std::tanh (k * 0.6f) * 0.6f - d[i]);
        }
        if (std::abs (s.eqLow) > 0.05f || std::abs (s.eqMid) > 0.05f || std::abs (s.eqHigh) > 0.05f)
        {
            f[7].setCoefficients (C::makeLowShelf (sr, 150, 0.7, db (s.eqLow)));
            f[7].processSamples (d, n);
            f[8].setCoefficients (C::makePeakFilter (sr, 1000, 0.7, db (s.eqMid)));
            f[8].processSamples (d, n);
            f[9].setCoefficients (C::makeHighShelf (sr, freq (5000), 0.7, db (s.eqHigh)));
            f[9].processSamples (d, n);
        }
        if (std::abs (s.filter) > 0.02f)      // filtro maestro: izquierda paso bajo, derecha paso alto
        {
            f[10].setCoefficients (s.filter < 0 ? C::makeLowPass (sr, freq (18000.0 * std::pow (0.01, (double) -s.filter)))
                                                : C::makeHighPass (sr, 20.0 * std::pow (200.0, (double) s.filter)));
            f[10].processSamples (d, n);
        }
    }

    // Modulaciones (se procesan en trozos no mayores que lo preparado)
    for (int start = 0; start < n; start += maxChunk)
    {
        juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) channels,
                                            (size_t) start, (size_t) juce::jmin (maxChunk, n - start));
        juce::dsp::ProcessContextReplacing<float> context (block);
        if (s.chorus > 0.001f)
        {
            chorus.setRate (0.9f); chorus.setDepth (0.35f); chorus.setCentreDelay (14.0f);
            chorus.setFeedback (0.0f); chorus.setMix (s.chorus * 0.7f);
            chorus.process (context);
        }
        else if (wasChorus) chorus.reset();
        if (s.flanger > 0.001f)
        {
            flanger.setRate (0.3f); flanger.setDepth (0.6f); flanger.setCentreDelay (2.0f);
            flanger.setFeedback (0.6f); flanger.setMix (s.flanger * 0.6f);
            flanger.process (context);
        }
        else if (wasFlanger) flanger.reset();
        if (s.phaser > 0.001f)
        {
            phaser.setRate (0.5f); phaser.setDepth (0.8f); phaser.setCentreFrequency (900.0f);
            phaser.setFeedback (0.4f); phaser.setMix (s.phaser * 0.6f);
            phaser.process (context);
        }
        else if (wasPhaser) phaser.reset();
        wasChorus = s.chorus > 0.001f;
        wasFlanger = s.flanger > 0.001f;
        wasPhaser = s.phaser > 0.001f;
    }

    if (s.compressor > 0.001f && channels > 0)
    {
        const float threshold = db (-4.0f - 22.0f * s.compressor), makeup = db (7.0f * s.compressor);
        const float up = std::exp (-1.0f / (0.005f * (float) sr)), down = std::exp (-1.0f / (0.12f * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < channels; ++ch) peak = juce::jmax (peak, std::abs (buffer.getSample (ch, i)));
            envelope = peak + (peak > envelope ? up : down) * (envelope - peak);
            const float g = (envelope > threshold ? std::pow (envelope / threshold, -0.7f) : 1.0f) * makeup;
            for (int ch = 0; ch < channels; ++ch) buffer.getWritePointer (ch)[i] *= g;
        }
    }

    // Delay ping-pong sincronizado (corchea con puntillo). La linea corre siempre.
    {
        auto& line = echo[0];
        const int size = line.getNumSamples();
        const int time = juce::jlimit (1, size - 1, (int) (sr * 60.0 / bpm * 0.75));
        auto* l = buffer.getWritePointer (0);
        auto* r = buffer.getWritePointer (channels > 1 ? 1 : 0);
        for (int i = 0; i < n; ++i)
        {
            const int read = (echoPos - time + size) % size;
            const float el = line.getSample (0, read), er = line.getSample (1, read);
            const bool on = s.delay > 0.001f;
            line.setSample (0, echoPos, on ? 0.5f * (l[i] + r[i]) + 0.45f * er : 0.0f);
            line.setSample (1, echoPos, on ? 0.45f * el : 0.0f);
            l[i] += el * s.delay;
            if (channels > 1) r[i] += er * s.delay;
            echoPos = (echoPos + 1) % size;
        }
    }

    if (s.reverb > 0.001f)
    {
        juce::Reverb::Parameters p;
        p.roomSize = 0.5f + 0.4f * s.reverb;
        p.wetLevel = 0.35f * s.reverb;
        p.dryLevel = 0.5f * (1.0f - 0.4f * s.reverb);
        p.damping = 0.4f;
        p.width = 1.0f;
        reverb.setParameters (p);
        if (channels > 1) reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
        else              reverb.processMono (buffer.getWritePointer (0), n);
        wasReverb = true;
    }
    else if (wasReverb) { reverb.reset(); wasReverb = false; }

    if (channels > 1 && std::abs (s.width - 1.0f) > 0.01f)
        for (int i = 0; i < n; ++i)
        {
            auto* l = buffer.getWritePointer (0);
            auto* r = buffer.getWritePointer (1);
            const float m = 0.5f * (l[i] + r[i]), side = 0.5f * (l[i] - r[i]) * s.width;
            l[i] = m + side;
            r[i] = m - side;
        }
}
}
