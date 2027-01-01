#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace flux
{
// Todos los parametros de un sonido. El orden de Field es el orden de las tablas de presets.
enum Field { wave1, wave2, mix, semi2, detune, unison, sub, noise, fm, fmRatio,
             attack, decay, sustainLv, release, cutoff, reso, envAmt, fDecay,
             lfoRate, lfoPitch, lfoCut, pitchAmt, pitchTime, drive, gain,
             arpBeats, arpMode, arpOct,
             model, bright, sustainStr, pick, twelve, vowel, glide,
             draw0, draw1, draw2, draw3, draw4, draw5, draw6, draw7, draw8, perc, click, trem,
             modal, noAmp, numFields };

constexpr int numCategories = 17;
// Nombre de carpeta (Bibliotecas e Imagenes). Los 11 primeros se mantienen por compatibilidad.
inline const char* const categoryFolders[numCategories] = { "Guitar", "Bass", "Keys", "Lead", "Pad", "Pluck", "Brass",
    "FX", "Arp", "Vocal", "Organ", "Cuerda Pulsada", "Cuerda Frotada", "Vientos de Bambu", "Marimbas y Kalimbas",
    "Percusion", "Loops" };

struct Patch { std::array<float, numFields> v {}; float operator[] (Field f) const { return v[(size_t) f]; } };

struct Preset
{
    juce::String name, style;
    int category = 0;
    Patch patch;
    bool user = false;
    std::vector<std::pair<juce::String, float>> fx {};    // efectos/amp propios del preset
    juce::String bankPath {};                             // banco de muestras
    juce::String group {};                                // subgrupo dentro de la categoria
};

const std::vector<Preset>& factoryPresets();
void addGuitarAndVocal (std::vector<Preset>&);
void addOrgans (std::vector<Preset>&);
void addWorld (std::vector<Preset>&);
juce::String patchToString (const Patch&);
Patch patchFromString (const juce::String&);
}
