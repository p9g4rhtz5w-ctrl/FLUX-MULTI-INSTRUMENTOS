#include "SynthEngine.h"
#include <cstring>

namespace flux
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;

struct AnySound : juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

double blep (double t, double dt)
{
    if (t < dt)       { t /= dt;             return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt;  return t * t + t + t + 1.0; }
    return 0.0;
}

double osc (int wave, double p, double dt)
{
    switch (wave)
    {
        case 1:  return 2.0 * p - 1.0 - blep (p, dt);
        case 2:  return (p < 0.5 ? 1.0 : -1.0) + blep (p, dt) - blep (std::fmod (p + 0.5, 1.0), dt);
        case 3:  return 1.0 - 4.0 * std::abs (p - 0.5);
        default: return std::sin (twoPi * p);
    }
}

// ---------------- Percusion de los loops: tono + ruido filtrado ----------------
struct KitSound { float f, ratio2, tone, toneDec, sweep, noise, noiseDec, noiseHz, q, attack, rasp; };
const KitSound kit[] = {
    //  Hz   r2   tono  dec  barrido ruido dec    filtro   q   ataque raspado
    { 0,    0,    0,   0,    0,   1.3f, .045f, 6800, .55f, .012f, 0 },    // 0 shaker
    { 0,    0,    0,   0,    0,   1.5f, .085f, 4300, .60f, .018f, 0 },    // 1 shekere
    { 52,   0,  1.3f, .16f, 2.2f,  .15f, .006f, 2000, 1.0f, 0, 0 },       // 2 bombo
    { 190,  1.6f,.5f, .07f, .3f,   1.1f, .10f,  2600, 1.2f, 0, 0 },       // 3 redoblante
    { 430,  2.3f,.7f, .035f, 0,    .6f, .020f,  3200, .5f, 0, 0 },        // 4 aro
    { 2450, 0,  1.0f, .055f, 0,    0, 0, 1000, 1, 0, 0 },                 // 5 clave
    { 900,  1.55f,.8f, .045f, 0,   .3f, .008f, 2000, .8f, 0, 0 },         // 6 bloque
    { 215,  1.52f,1.0f, .16f, .25f, .3f, .012f, 2500, 1.0f, 0, 0 },       // 7 conga abierta
    { 290,  1.9f, .6f, .045f, .2f, .9f, .028f, 2400, .7f, 0, 0 },         // 8 conga tapada
    { 420,  1.5f, .9f, .08f, .2f,  .3f, .010f, 3000, 1.0f, 0, 0 },        // 9 bongo
    { 560,  1.48f,.8f, .14f, 0,    .15f, .01f,  3000, 1.0f, 0, 0 },       // 10 cencerro
    { 0,    0,    0,   0,    0,   1.4f, .075f, 5200, .45f, .006f, 95 },   // 11 guira
    { 0,    0,    0,   0,    0,   1.4f, .090f, 2900, .40f, .008f, 62 },   // 12 guacharaca
    { 0,    0,    0,   0,    0,   1.2f, .028f, 9500, .7f, 0, 0 },         // 13 hat cerrado
    { 0,    0,    0,   0,    0,   1.0f, .20f,  9000, .7f, 0, 0 },         // 14 hat abierto
    { 0,    0,    0,   0,    0,   1.8f, .09f,  1500, .7f, .004f, 110 },   // 15 palmas
    { 4700, 1.37f,.25f,.12f, 0,    1.0f, .10f,  8200, .4f, .004f, 38 },   // 16 pandereta
    { 0,    0,    0,   0,    0,   1.4f, .055f, 5200, .5f, .016f, 0 },     // 17 maraca
    { 145,  1.5f,1.1f, .22f, .25f,  .25f, .012f, 1800, 1.0f, 0, 0 },      // 18 tumbadora
    { 900,  1.5f, .8f, .16f, 0,    .1f, .006f, 4000, 1.0f, 0, 0 },        // 19 agogo agudo
    { 660,  1.5f, .8f, .18f, 0,    .1f, .006f, 3000, 1.0f, 0, 0 },        // 20 agogo grave
    { 330,  1.72f,.8f, .18f, .1f,  .45f, .030f, 4200, .8f, 0, 0 },        // 21 timbal
};

// Patrones de 16 o 32 semicorcheas: '.' silencio, 'o' suave, 'x' normal, 'X' acento.
struct Lane { int sound; const char* steps; };
struct Pattern { Lane lane[5]; float swing; bool oneShot; };
const Pattern patterns[] = {
    /* 0 shaker Lagos */    { { { 0, "xoXoxoXoxoXoxoXo" } }, .10f, false },
    /* 1 shaker suave */    { { { 0, "o.xoo.xoo.xoo.xo" } }, .16f, false },
    /* 2 shekere */         { { { 1, "X.oxX.oxX.oxXoox" } }, .12f, false },
    /* 3 amapiano */        { { { 0, "ooXoooXoooXoooXo" }, { 17, "..x...x...x..xx." } }, .18f, false },
    /* 4 afrobeat full */   { { { 0, "xoXoxoXoxoXoxoXo" }, { 2, "X......x..X....." }, { 4, "...x..x....x..x." }, { 7, "..........x.x..." } }, .10f, false },
    /* 5 afro claves */     { { { 5, "x..x..x...x.x..." }, { 4, "....x.......x..o" } }, .08f, false },
    /* 6 champeta bat */    { { { 2, "X...X...X...X..." }, { 3, "...x..x....x..x." }, { 13, "x.xxx.xxx.xxx.xx" }, { 10, "..x...x...x...x." } }, 0, false },
    /* 7 champeta shaker */ { { { 0, "XoxoXoxoXoxoXoxo" }, { 6, "..x..x....x..x.." } }, 0, false },
    /* 8 dembow */          { { { 2, "X...X...X...X..." }, { 3, "...x..x....x..x." } }, 0, false },
    /* 9 perreo hats */     { { { 2, "X...X...X...X..." }, { 3, "...x..x....x..x." }, { 13, "x.x.x.x.x.x.xxxx" }, { 15, "....x.......x..." } }, 0, false },
    /* 10 dancehall */      { { { 2, "X.....x.X......." }, { 4, "...x..x....x..x." }, { 0, "x.x.x.x.x.x.x.x." } }, 0, false },
    /* 11 one drop */       { { { 2, "........X......." }, { 4, "....o...x...o..." }, { 13, "x.X.x.X.x.X.x.X." } }, .22f, false },
    /* 12 bachata guira */  { { { 11, "X.xxX.xxX.xxX.xx" } }, 0, false },
    /* 13 bachata bongo */  { { { 9, "o.x.o.X.o.x.o.XX" }, { 11, "X.xxX.xxX.xxX.xx" } }, 0, false },
    /* 14 cumbia */         { { { 12, "X.xxX.xxX.xxX.xx" }, { 2, "X.......X......." }, { 7, "......x.......x." } }, 0, false },
    /* 15 clave 3-2 */      { { { 5, "X.....X.....X.......X...X......." } }, 0, false },
    /* 16 clave 2-3 */      { { { 5, "....X...X.......X.....X.....X..." } }, 0, false },
    /* 17 tumbao */         { { { 8, "..x...o...x....." }, { 7, "..............xx" }, { 18, ".......x........" } }, 0, false },
    /* 18 campana salsa */  { { { 10, "X...x.x.X...x.x." } }, 0, false },
    /* 19 trap hats */      { { { 13, "x.x.x.x.x.x.xxxxx.x.xxx.x.x.x.xx" }, { 2, "X.........x.....X.........x....." }, { 15, "........X...............X......." } }, 0, false },
    /* 20 pandereta pop */  { { { 16, "o.x.X.x.o.x.X.xx" } }, 0, false },
    /* 21 merengue */       { { { 11, "XxxxXxxxXxxxXxxx" }, { 2, "X...X...X...X..." }, { 7, "..............xx" } }, 0, false },
    // Golpes sueltos (instrumentos de percusion)
    /* 22 */ { { { 0, "X" } }, 0, true },  /* 23 */ { { { 17, "X" } }, 0, true }, /* 24 */ { { { 11, "X" } }, 0, true },
    /* 25 */ { { { 12, "X" } }, 0, true }, /* 26 */ { { { 16, "X" } }, 0, true }, /* 27 */ { { { 15, "X" } }, 0, true },
    /* 28 */ { { { 7, "X" } }, 0, true },  /* 29 */ { { { 8, "X" } }, 0, true },  /* 30 */ { { { 18, "X" } }, 0, true },
    /* 31 */ { { { 9, "X" } }, 0, true },  /* 32 */ { { { 21, "X" } }, 0, true }, /* 33 */ { { { 2, "X" } }, 0, true },
    /* 34 */ { { { 3, "X" } }, 0, true },  /* 35 */ { { { 1, "X" } }, 0, true },
};

// ---------------- Percusion afinada: parciales (frecuencia, nivel, duracion relativa) ----------------
struct Partial { float ratio, amp, decay; };
const Partial modes[][6] = {
    { { 1, 1, 1 }, { 3.98f, .35f, .25f }, { 9.9f, .1f, .1f } },                                   // 0 marimba
    { { 1, 1, 1 }, { 3.0f, .55f, .4f }, { 6.3f, .25f, .2f } },                                    // 1 xilofono
    { { 1, 1, 1 }, { 3.99f, .3f, .6f }, { 9.8f, .08f, .2f } },                                    // 2 vibrafono
    { { 1, 1, 1 }, { 2.76f, .45f, .6f }, { 5.4f, .2f, .35f }, { 8.93f, .08f, .2f } },             // 3 glockenspiel
    { { 1, 1, 1 }, { 5.95f, .28f, .18f }, { 2.01f, .06f, .5f }, { 14.6f, .08f, .06f } },          // 4 kalimba
    { { 1, 1, 1 }, { 3.9f, .45f, .35f }, { 9.2f, .18f, .15f }, { 1.02f, .3f, .7f } },             // 5 balafon
    { { 1, 1, 1 }, { 1.52f, .5f, .6f }, { 2.41f, .35f, .4f } },                                   // 6 bloque
    { { 1, 1, 1 }, { 2.81f, .25f, .5f } },                                                        // 7 claves
    { { 1, 1, 1 }, { 2.0f, .7f, .8f }, { 3.01f, .35f, .5f }, { 4.17f, .15f, .3f } },              // 8 steelpan
    { { 1, .8f, .8f }, { .5f, .4f, 1 }, { 1.19f, .5f, .7f }, { 1.5f, .35f, .6f }, { 2, .45f, .45f }, { 2.74f, .25f, .3f } }, // 9 campana
    { { 1, 1, 1 }, { 1.48f, .8f, .8f }, { 2.6f, .2f, .3f } },                                     // 10 cencerro
    { { 1, 1, 1 }, { 1.52f, .6f, .8f }, { 2.9f, .3f, .4f } },                                     // 11 agogo
    { { 4, .7f, 1 }, { 11.04f, .6f, .85f }, { 21.6f, .4f, .6f }, { 4.03f, .5f, 1 }, { 16.2f, .25f, .7f } },  // 12 triangulo
    { { .5f, 1, 1 }, { .735f, .7f, .9f }, { 1.045f, .6f, .8f }, { 1.28f, .5f, .7f }, { 1.55f, .4f, .55f }, { 2.1f, .35f, .4f } }, // 13 gong
    { { 1, 1, 1 }, { 2.13f, .4f, .45f }, { 3.31f, .2f, .25f } },                                  // 14 tronco
};
// Resonancias de caja de violin, viola, cello y contrabajo.
const float bodies[4][3] = { { 290, 1150, 2900 }, { 230, 900, 2300 }, { 180, 420, 1500 }, { 90, 240, 900 } };

// 2 osciladores + unison + sub + ruido + FM -> saturacion -> filtro paso bajo -> ADSR.
struct SynthVoice : juce::SynthesiserVoice
{
    explicit SynthVoice (const SynthEngine& e) : engine (e) {}

    bool canPlaySound (juce::SynthesiserSound*) override { return true; }

    void startNote (int note, float velocity, juce::SynthesiserSound*, int wheel) override
    {
        p = engine.patch;                       // cada voz conserva su sonido
        midiNote = note;
        level = 0.22f * velocity * p[gain];
        for (auto& x : ph1) x = random.nextDouble();
        ph2 = ph1;
        if (p[unison] < 1.5f) { ph1.fill (0.0); ph2.fill (0.0); }
        subPh = modPh = lfoPh = time = 0.0;
        ic1L = ic2L = ic1R = ic2R = 0.0f;
        slide = engine.nextSlide;
        for (auto& f : formant) f.fill (0.0f);
        zone = ((int) p[model] == 2 && engine.bank != nullptr) ? engine.bank->find (note, (int) (velocity * 127.0f)) : nullptr;
        samplePos = 0.0;
        organPhase.fill (0.0);
        modalPhase.fill (0.0);
        for (auto& h : hits) h.on = false;
        breathLow = breathBand = modPhase2 = 0.0f;
        nextPluck = 0.085;
        loopBeat = engine.beatNow >= 0.0 ? engine.beatNow : 0.0;
        lastStep = (long long) std::floor (loopBeat * 4.0 - 0.05);
        if ((int) p[model] == 3) level = 0.2f * (0.7f + 0.3f * velocity) * p[gain];
        if (zone != nullptr) level = 0.8f * velocity * p[gain];
        if (p[model] > 0.5f && p[model] < 1.5f) pluckStrings (velocity);
        env.setSampleRate (getSampleRate());
        env.setParameters ({ p[attack], p[decay], p[sustainLv], p[release] });
        env.reset();
        env.noteOn();
        pitchWheelMoved (wheel);
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) { env.noteOff(); return; }
        env.reset();
        clearCurrentNote();
    }

    void pitchWheelMoved (int value) override  { bend = 2.0 * (value - 8192) / 8192.0; }
    void controllerMoved (int, int) override   {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int count) override
    {
        const double sr = getSampleRate();
        const int uni = juce::jlimit (1, 7, (int) p[unison]);
        const float norm = 1.0f / std::sqrt ((float) uni);
        std::array<double, 7> ratio {};
        std::array<float, 7> panL {}, panR {};
        for (int u = 0; u < uni; ++u)
        {
            const float pos = uni > 1 ? (float) u / (float) (uni - 1) * 2.0f - 1.0f : 0.0f;
            ratio[(size_t) u] = std::pow (2.0, pos * p[detune] / 1200.0);
            panL[(size_t) u] = norm * (1.0f - 0.6f * juce::jmax (0.0f, pos));
            panR[(size_t) u] = norm * (1.0f + 0.6f * juce::jmin (0.0f, pos));
        }
        const double ratio2 = std::pow (2.0, p[semi2] / 12.0 + (uni == 1 ? p[detune] / 1200.0 : 0.0));
        const float resonance = juce::jlimit (0.0f, 0.95f, p[reso] + engine.live.reso);

        int i = start, end = start + count;
        while (i < end && isVoiceActive())
        {
            // Control a bloques de 16 muestras: LFO, envolventes de tono y filtro.
            const int n = juce::jmin (16, end - i);
            const double lfo = std::sin (lfoPh * twoPi);
            const double pitchEnv = p[pitchAmt] * std::exp (-time / juce::jmax (0.005, (double) p[pitchTime]) * 3.0);
            const int mode = (int) p[model];
            // Vibrato propio del sonido (en arco y viento entra poco a poco) + rueda Mod.
            const double onset = (mode == 4 || mode == 5) ? juce::jlimit (0.0, 1.0, (time - 0.12) * 2.5) : 1.0;
            const double semis = midiNote - 69 + bend + engine.live.pitch + slide.at (time)
                               + lfo * p[lfoPitch] * onset + std::sin (twoPi * modPhase2) * engine.modWheel * 0.6 + pitchEnv;
            const double step = juce::jmin (0.45, 440.0 * std::pow (2.0, semis / 12.0) / sr);

            const double fEnv = (p[envAmt] + engine.live.envOct) * std::exp (-time / juce::jmax (0.01, (double) p[fDecay]) * 3.0);
            const double fc = juce::jlimit (30.0, juce::jmin (18000.0, sr * 0.45),
                                            p[cutoff] * std::pow (2.0, fEnv + engine.live.cutoffOct + lfo * p[lfoCut]));
            const float g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
            const float k = 2.0f - 1.9f * resonance;
            const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            auto filter = [&] (float x, float& s1, float& s2)
            {
                const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
                s1 = 2.0f * v1 - s1;
                s2 = 2.0f * v2 - s2;
                return v2;
            };

            if (mode == 1 && p[trem] > 0.0f && time >= nextPluck)   // tremolo de pua
            {
                pluckStrings (0.75f);
                nextPluck = time + 1.0 / p[trem];
            }
            for (int s = 0; s < n; ++s, ++i)
            {
                float l = 0.0f, r = 0.0f;
                if (mode == 1) stringSample (step * sr, sr, l, r);
                else if (mode == 2) sampleSample (semis, sr, l, r);
                else if (mode == 3) organSample (step, lfo, l, r);
                else if (mode == 5) windSample (step, sr, l, r);
                else if (mode == 6) modalSample (step, lfo, sr, l, r);
                else if (mode == 7) loopSample (semis, sr, l, r);
                else
                {
                double phaseMod = 0.0;
                if (p[fm] > 0.0f)
                {
                    // La profundidad FM decae con el sonido, como en un piano electrico.
                    phaseMod = p[fm] / twoPi * (0.35 + 0.65 * std::exp (-time * 3.0)) * std::sin (twoPi * modPh);
                    modPh = std::fmod (modPh + step * p[fmRatio], 1.0);
                }
                for (int u = 0; u < uni; ++u)
                {
                    const size_t x = (size_t) u;
                    const double dt = step * ratio[x], dt2 = juce::jmin (0.45, dt * ratio2);
                    double v = osc ((int) p[wave1], std::fmod (ph1[x] + phaseMod + 2.0, 1.0), dt) * (1.0 - p[mix]);
                    if (p[mix] > 0.0f) v += osc ((int) p[wave2], ph2[x], dt2) * p[mix];
                    ph1[x] = std::fmod (ph1[x] + dt, 1.0);
                    ph2[x] = std::fmod (ph2[x] + dt2, 1.0);
                    l += (float) v * panL[x];
                    r += (float) v * panR[x];
                }
                float centre = (float) std::sin (twoPi * subPh) * p[sub]
                             + (random.nextFloat() * 2.0f - 1.0f) * p[noise];
                subPh = std::fmod (subPh + step * 0.5, 1.0);
                l += centre;
                r += centre;
                if (mode == 4) bodyResonance (l, r, sr);
                }
                if (p[vowel] > 0.5f) applyVowel (l, r, sr);
                if (p[drive] > 0.0f)
                {
                    const float d = 1.0f + 8.0f * p[drive];
                    l = std::tanh (l * d) / std::tanh (d) ;
                    r = std::tanh (r * d) / std::tanh (d);
                }
                float a = env.getNextSample() * level;
                if (mode == 4 && p[trem] > 0.0f) a *= 1.0f - p[trem] * 0.5f * (1.0f - (float) std::sin (twoPi * 11.0 * time));
                l = filter (l, ic1L, ic2L) * a;
                r = filter (r, ic1R, ic2R) * a;
                if (out.getNumChannels() > 1) { out.addSample (0, i, l); out.addSample (1, i, r); }
                else                          out.addSample (0, i, 0.5f * (l + r));
                time += 1.0 / sr;
                const bool spent = (mode == 6 && time > p[sustainStr] * 1.3)
                                || (mode == 7 && patternNow().oneShot && time > 0.6);
                if (! env.isActive() || spent) { env.reset(); clearCurrentNote(); i = end; break; }
            }
            lfoPh = std::fmod (lfoPh + p[lfoRate] * n / sr, 1.0);
            modPhase2 = (float) std::fmod (modPhase2 + 5.5 * n / sr, 1.0);
        }
    }

    // --- Cuerda modelada (Karplus-Strong con retardo fraccional) ---
    void pluckStrings (float velocity)
    {
        const double sr = getSampleRate();
        const double hz = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
        const int period = juce::jlimit (8, stringSize - 1, (int) (sr / hz));
        const int comb = juce::jmax (1, (int) ((float) period * p[pick]));
        const float tone = juce::jlimit (0.05f, 1.0f, p[bright] * (0.55f + 0.45f * velocity));
        for (int k = 0; k < 2; ++k)
        {
            auto& d = delay[(size_t) k];
            d.fill (0.0f);
            std::array<float, stringSize> burst;
            float lp = 0.0f;
            for (int j = 0; j < period; ++j)
            {
                lp += tone * ((random.nextFloat() * 2.0f - 1.0f) - lp);
                burst[(size_t) j] = lp;
            }
            float mean = 0.0f;
            for (int j = 0; j < period; ++j)     // posicion de la pua (filtro peine)
            {
                d[(size_t) j] = burst[(size_t) j] - burst[(size_t) ((j + comb) % period)];
                mean += d[(size_t) j];
            }
            for (int j = 0; j < period; ++j) d[(size_t) j] -= mean / (float) period;
            write[(size_t) k] = period;
            last[(size_t) k] = 0.0f;
        }
    }

    void stringSample (double hz, double sr, float& l, float& r)
    {
        const int strings = p[twelve] > 0.5f ? 2 : 1;
        for (int k = 0; k < strings; ++k)
        {
            const double f = k == 0 ? hz : hz * (midiNote < 62 ? 2.003 : 1.004);   // 12 cuerdas: octava o unisono
            const float damp = 0.5f - 0.42f * p[bright];
            const double length = juce::jlimit (4.0, (double) stringSize - 4.0, sr / f - damp);
            auto& d = delay[(size_t) k];
            int& w = write[(size_t) k];
            double read = w - length;
            while (read < 0) read += stringSize;
            const int a = (int) read;
            const float frac = (float) (read - a);
            const float x = d[(size_t) (a % stringSize)] * (1.0f - frac) + d[(size_t) ((a + 1) % stringSize)] * frac;
            const float loop = (float) std::pow (0.001, 1.0 / (f * juce::jmax (0.05f, p[sustainStr])));
            d[(size_t) w] = loop * ((1.0f - damp) * x + damp * last[(size_t) k]);
            last[(size_t) k] = x;
            w = (w + 1) % stringSize;
            l += x * (k == 0 ? 1.0f : 0.5f);
            r += x * (k == 0 ? (strings > 1 ? 0.6f : 1.0f) : 0.9f);
        }
    }

    // --- Organo de barras: 9 armonicos, percusion, click de tecla, drive y tremolo (rotary) ---
    void organSample (double step, double lfo, float& l, float& r)
    {
        static const double ratios[9] = { 0.5, 1.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0 };
        float sum = 0.0f, total = 0.0f;
        for (int k = 0; k < 9; ++k)
        {
            const float amount = p.v[(size_t) (draw0 + k)];
            const double dt = step * ratios[k];
            if (amount <= 0.0f || dt >= 0.45) continue;
            sum += amount * (float) std::sin (twoPi * organPhase[(size_t) k]);
            organPhase[(size_t) k] = std::fmod (organPhase[(size_t) k] + dt, 1.0);
            total += amount;
        }
        float x = sum / std::sqrt (juce::jmax (1.0f, total));
        if (p[perc] > 0.0f)
        {
            x += p[perc] * (float) (std::sin (twoPi * organPhase[9]) * std::exp (-time * 9.0));
            organPhase[9] = std::fmod (organPhase[9] + juce::jmin (0.45, step * 2.0), 1.0);
        }
        if (time < 0.006) x += p[click] * (random.nextFloat() * 2.0f - 1.0f) * (float) (1.0 - time / 0.006);
        if (p[drive] > 0.0f)
        {
            const float d = 1.0f + 5.0f * p[drive];
            x = std::tanh (x * d) / std::tanh (d);
        }
        const float side = p[trem] * (float) lfo;
        l = x * (1.0f + side);
        r = x * (1.0f - side);
    }

    // --- Cuerda frotada: ruido de arco ya va en el oscilador; aqui la caja del instrumento ---
    void bodyResonance (float& l, float& r, double sr)
    {
        const auto& f = bodies[juce::jlimit (0, 3, (int) p[modal])];
        const float in = 0.5f * (l + r);
        float body = 0.0f;
        for (int k = 0; k < 3; ++k)
        {
            const float g = std::tan (juce::MathConstants<float>::pi * f[k] / (float) sr), q = 0.3f;
            const float a1 = 1.0f / (1.0f + g * (g + q)), a2 = g * a1;
            auto& z = formant[(size_t) k];
            const float v3 = in - z[1], v1 = a1 * z[0] + a2 * v3, v2 = z[1] + g * v1;
            z[0] = 2.0f * v1 - z[0];
            z[1] = 2.0f * v2 - z[1];
            body += v1 * q;
        }
        l = 0.55f * l + 0.9f * body;
        r = 0.55f * r + 0.9f * body;
    }

    // --- Vientos: armonicos + aire filtrado alrededor del tono + soplo inicial ---
    void windSample (double step, double sr, float& l, float& r)
    {
        float x = 0.0f, total = 0.0f;
        for (int k = 0; k < 6; ++k)
        {
            const float amount = p.v[(size_t) (draw0 + k)];
            const double dt = step * (k + 1);
            if (amount <= 0.0f || dt >= 0.45) continue;
            x += amount * (float) std::sin (twoPi * modalPhase[(size_t) k]);
            modalPhase[(size_t) k] = std::fmod (modalPhase[(size_t) k] + dt, 1.0);
            total += amount;
        }
        x /= juce::jmax (1.0f, 0.6f * total);
        const float hz = juce::jlimit (100.0f, (float) (0.2 * sr), (float) (step * sr) * 2.0f);
        const float g = 2.0f * (float) std::sin (juce::MathConstants<double>::pi * hz / sr);
        const float white = random.nextFloat() * 2.0f - 1.0f;
        breathLow += g * breathBand;
        breathBand += g * (white - breathLow - 0.18f * breathBand);
        const float chiff = p[click] * (float) std::exp (-time * 28.0);
        const float air = breathBand * (p[noise] + chiff) * 0.35f + white * chiff * 0.15f;
        l = x + air;
        r = x * 0.96f + air;
    }

    // --- Laminas, maderas y metales: suma de parciales que se apagan ---
    void modalSample (double step, double lfo, double sr, float& l, float& r)
    {
        const auto& table = modes[juce::jlimit (0, 14, (int) p[modal])];
        const double base = 6.9 / juce::jmax (0.03f, p[sustainStr]);
        float x = 0.0f, side = 0.0f;
        for (int k = 0; k < 6; ++k)
        {
            const auto& m = table[k];
            const double dt = step * m.ratio;
            if (m.amp <= 0.0f || dt >= 0.47) continue;
            const float v = m.amp * (float) (std::sin (twoPi * modalPhase[(size_t) k]) * std::exp (-time * base / m.decay));
            modalPhase[(size_t) k] = std::fmod (modalPhase[(size_t) k] + dt, 1.0);
            x += v;
            side += (k % 2 == 0 ? 0.15f : -0.15f) * v;
        }
        if (time < 0.012) x += p[click] * (random.nextFloat() * 2.0f - 1.0f) * (float) (1.0 - time / 0.012);
        const float tremolo = 1.0f - p[trem] * 0.5f * (1.0f - (float) lfo);
        l = (x + side) * tremolo * 0.8f;
        r = (x - side) * tremolo * 0.8f;
        juce::ignoreUnused (sr);
    }

    // --- Loops: secuenciador de 16 pasos al tempo; cada tecla los afina (C4 = original) ---
    const Pattern& patternNow() const
    {
        return patterns[juce::jlimit (0, (int) std::size (patterns) - 1, (int) p[modal])];
    }

    void trigger (int sound, float amp)
    {
        auto* slot = &hits[0];
        for (auto& h : hits)
        {
            if (! h.on) { slot = &h; break; }
            if (h.t > slot->t) slot = &h;
        }
        *slot = { true, sound, amp, 0.0, 0.0, 0.0, 0.0f, 0.0f };
    }

    void loopSample (double semis, double sr, float& l, float& r)
    {
        const auto& pat = patternNow();
        // Los pasos impares se retrasan (swing).
        double pos = loopBeat * 4.0;
        long long now = (long long) std::floor (pos);
        if ((now & 1) != 0 && pos - (double) now < pat.swing) --now;
        if (now > lastStep)
        {
            lastStep = now;
            for (const auto& lane : pat.lane)
            {
                if (lane.steps == nullptr || (pat.oneShot && time > 0.02)) continue;
                const char c = lane.steps[(size_t) (lastStep % (long long) std::strlen (lane.steps))];
                const float amp = c == 'X' ? 1.0f : c == 'x' ? 0.72f : c == 'o' ? 0.4f : 0.0f;
                if (amp > 0.0f) trigger (lane.sound, amp * (0.9f + 0.1f * random.nextFloat()));
            }
        }
        loopBeat += engine.bpm / 60.0 / sr;

        const double transpose = std::pow (2.0, (semis + 9.0) / 12.0);   // semis = 0 en A4
        for (auto& h : hits)
        {
            if (! h.on) continue;
            const auto& k = kit[h.sound];
            const double rise = k.attack > 0 ? juce::jmin (1.0, h.t / k.attack) : 1.0;
            float x = 0.0f;
            bool alive = h.t < k.attack;
            if (k.tone > 0.0f)
            {
                const double e = std::exp (-h.t * 4.0 / k.toneDec);
                alive = alive || e > 0.002;
                x += k.tone * (float) (e * (std::sin (twoPi * h.ph1) + (k.ratio2 > 0 ? 0.45 * std::sin (twoPi * h.ph2) : 0.0)));
                const double f = juce::jmin (0.45 * sr, k.f * transpose * (1.0 + k.sweep * std::exp (-h.t * 45.0))) / sr;
                h.ph1 = std::fmod (h.ph1 + f, 1.0);
                h.ph2 = std::fmod (h.ph2 + juce::jmin (0.45, f * k.ratio2), 1.0);
            }
            if (k.noise > 0.0f)
            {
                double e = std::exp (-juce::jmax (0.0, h.t - k.attack) * 4.0 / k.noiseDec);
                alive = alive || e > 0.002;
                if (k.rasp > 0.0f) e *= 0.35 + 0.65 * std::abs (std::sin (juce::MathConstants<double>::pi * k.rasp * h.t));
                const float hz = (float) juce::jlimit (200.0, 0.22 * sr, k.noiseHz * std::sqrt (transpose));
                const float g = 2.0f * (float) std::sin (juce::MathConstants<double>::pi * hz / sr);
                h.low += g * h.band;
                const float high = (random.nextFloat() * 2.0f - 1.0f) - h.low - k.q * h.band;
                h.band += g * high;
                x += k.noise * (float) e * h.band * 0.8f;
            }
            x *= h.amp * (float) rise;
            const float pan = (h.sound % 5 - 2) * 0.12f;
            l += x * (1.0f - pan);
            r += x * (1.0f + pan);
            h.t += 1.0 / sr;
            if (! alive) h.on = false;
        }
    }

    // --- Muestras ---
    void sampleSample (double semis, double sr, float& l, float& r)
    {
        if (zone == nullptr) return;
        const int length = zone->audio.getNumSamples();
        if (samplePos >= length - 1) { env.reset(); return; }
        const int a = (int) samplePos;
        const float frac = (float) (samplePos - a);
        const auto* left = zone->audio.getReadPointer (0);
        const auto* right = zone->audio.getReadPointer (zone->audio.getNumChannels() > 1 ? 1 : 0);
        l = left[a] + (left[a + 1] - left[a]) * frac;
        r = right[a] + (right[a + 1] - right[a]) * frac;
        samplePos += zone->rate / sr * std::pow (2.0, (semis + 69 - zone->root) / 12.0);
    }

    // --- Formantes vocales (A, O, E, U) ---
    void applyVowel (float& l, float& r, double sr)
    {
        static const float freqs[4][3] = { { 800, 1150, 2900 }, { 450, 800, 2830 }, { 400, 1700, 2600 }, { 325, 700, 2530 } };
        const auto& f = freqs[juce::jlimit (0, 3, (int) p[vowel] - 1)];
        const float in = 0.5f * (l + r);
        float outL = 0.0f, outR = 0.0f;
        for (int k = 0; k < 3; ++k)
        {
            const float g = std::tan (juce::MathConstants<float>::pi * f[k] / (float) sr), q = 0.11f;
            const float a1 = 1.0f / (1.0f + g * (g + q)), a2 = g * a1;
            auto& z = formant[(size_t) k];
            const float v3 = in - z[1], v1 = a1 * z[0] + a2 * v3, v2 = z[1] + g * v1;
            z[0] = 2.0f * v1 - z[0];
            z[1] = 2.0f * v2 - z[1];
            const float band = v1 * q * (k == 0 ? 3.0f : k == 1 ? 2.2f : 1.2f);
            outL += band * (k == 1 ? 0.8f : 1.0f);
            outR += band * (k == 2 ? 0.8f : 1.0f);
        }
        l = outL;
        r = outR;
    }

    static constexpr int stringSize = 8192;
    std::array<std::array<float, stringSize>, 2> delay {};
    std::array<int, 2> write {};
    std::array<float, 2> last {};
    std::array<std::array<float, 2>, 3> formant {};
    std::array<double, 10> organPhase {};
    std::array<double, 6> modalPhase {};
    struct Hit { bool on; int sound; float amp; double t, ph1, ph2; float low, band; };
    std::array<Hit, 12> hits {};
    float breathLow = 0, breathBand = 0, modPhase2 = 0;
    double nextPluck = 0, loopBeat = 0;
    long long lastStep = -1;
    const Zone* zone = nullptr;
    double samplePos = 0.0;
    Slide slide;

    const SynthEngine& engine;
    Patch p;
    juce::ADSR env;
    juce::Random random;
    std::array<double, 7> ph1 {}, ph2 {};
    double subPh = 0, modPh = 0, lfoPh = 0, time = 0, bend = 0;
    float level = 0, ic1L = 0, ic2L = 0, ic1R = 0, ic2R = 0;
    int midiNote = 60;
};
}

SynthEngine::SynthEngine()
{
    patch = factoryPresets().front().patch;
    for (int i = 0; i < maxVoices; ++i) addVoice (new SynthVoice (*this));
    addSound (new AnySound());
}

int SynthEngine::activeVoices() const
{
    int n = 0;
    for (auto* v : voices) if (v->isVoiceActive()) ++n;
    return n;
}

juce::SynthesiserVoice* SynthEngine::findFreeVoice (juce::SynthesiserSound* sound, int channel,
                                                    int note, bool steal) const
{
    if (activeVoices() >= limit.load())
    {
        // Roba la voz ACTIVA mas antigua (nunca una libre: subiria la polifonia).
        juce::SynthesiserVoice* oldest = nullptr;
        for (auto* v : voices)
            if (v->isVoiceActive() && (oldest == nullptr || v->wasStartedBefore (*oldest)))
                oldest = v;
        return steal ? oldest : nullptr;
    }
    return juce::Synthesiser::findFreeVoice (sound, channel, note, steal);
}
}
