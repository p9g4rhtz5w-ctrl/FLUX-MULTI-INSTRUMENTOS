#include "Patch.h"
// Guitarras modeladas (cuerda Karplus-Strong) y voces sinteticas (formantes).
namespace flux
{
void addGuitarAndVocal (std::vector<Preset>& list)
{
    using Fx = std::vector<std::pair<juce::String, float>>;
    // nombre, genero, brillo, duracion, punteo, 12 cuerdas, corte, ataque, release, efectos
    auto guitarPreset = [&list] (const char* name, const char* style, float br, float sus, float pk,
                                 float tw, float cut, float rel, Fx fx)
    {
        Preset p;
        p.name = name; p.style = style; p.category = 0;
        auto& v = p.patch.v;
        v[model] = 1; v[bright] = br; v[sustainStr] = sus; v[pick] = pk; v[twelve] = tw;
        v[attack] = 0.001f; v[decay] = 1; v[sustainLv] = 1; v[release] = rel;
        v[cutoff] = cut; v[reso] = 0.05f; v[gain] = 1.5f; v[unison] = 1; v[fmRatio] = 1; v[arpOct] = 1;
        p.fx = std::move (fx);
        list.push_back (std::move (p));
    };
    guitarPreset ("Champeta Brillante",   "Champeta",   .85f, 1.6f, .18f, 0, 9000,  .12f, { {"ampmodel",0}, {"chorus",.25f}, {"reverb",.15f}, {"treble",4} });
    guitarPreset ("Champeta Picotera",    "Champeta",   .95f, 0.8f, .10f, 0, 11000, .06f, { {"ampmodel",0}, {"delay",.22f}, {"compressor",.4f} });
    guitarPreset ("Afrobeat Highlife",    "Afrobeat",   .75f, 1.2f, .25f, 0, 7000,  .10f, { {"ampmodel",0}, {"compressor",.35f}, {"reverb",.2f} });
    guitarPreset ("Afrobeat Muteada",     "Afrobeat",   .60f, 0.25f,.30f, 0, 4500,  .05f, { {"ampmodel",0}, {"delay",.15f} });
    guitarPreset ("Reggaeton Nocturna",   "Reggaeton",  .65f, 2.0f, .35f, 0, 5500,  .25f, { {"reverb",.35f}, {"delay",.25f} });
    guitarPreset ("Reggae Skank",         "Reggae",     .70f, 0.22f,.22f, 0, 5000,  .04f, { {"ampmodel",0}, {"treble",3}, {"reverb",.12f} });
    guitarPreset ("Bachata Romantica",    "Bachata",    .80f, 2.2f, .14f, 0, 8500,  .20f, { {"chorus",.3f}, {"reverb",.3f} });
    guitarPreset ("Bachata Requinto",     "Bachata",    .92f, 1.4f, .08f, 0, 11000, .10f, { {"chorus",.15f}, {"delay",.12f}, {"reverb",.18f} });
    guitarPreset ("Rock Crunch",          "Rock",       .80f, 3.0f, .20f, 0, 9000,  .15f, { {"ampmodel",1}, {"gain",.6f}, {"mid",3} });
    guitarPreset ("Electrica Distorsion", "Distorsion", .85f, 5.0f, .18f, 0, 10000, .18f, { {"ampmodel",2}, {"gain",.85f}, {"distortion",.35f} });
    guitarPreset ("Electrica Clean",      "Limpia",     .72f, 3.2f, .28f, 0, 8000,  .25f, { {"ampmodel",0}, {"reverb",.2f} });
    guitarPreset ("Jazz Suave",           "Jazz",       .40f, 2.0f, .42f, 0, 2800,  .20f, { {"ampmodel",3}, {"reverb",.18f} });
    guitarPreset ("Nylon Clasica",        "Nylon",      .35f, 2.4f, .38f, 0, 4200,  .35f, { {"reverb",.28f} });
    guitarPreset ("Acustica Acero",       "Acero",      .90f, 3.6f, .16f, 0, 13000, .30f, { {"reverb",.2f}, {"compressor",.25f} });
    guitarPreset ("Doce Cuerdas",         "12 Cuerdas", .85f, 3.8f, .17f, 1, 12000, .35f, { {"reverb",.25f}, {"chorus",.1f} });
    guitarPreset ("Ambiental Infinita",   "Ambiental",  .60f, 7.0f, .45f, 1, 6000,  1.6f, { {"reverb",.75f}, {"delay",.4f}, {"chorus",.4f} });
    guitarPreset ("Dancehall Stab",       "Dancehall",  .70f, 0.45f,.12f, 0, 6500,  .05f, { {"phaser",.35f}, {"delay",.2f} });
    guitarPreset ("Tropical Melodica",    "Tropical",   .78f, 1.8f, .21f, 0, 8000,  .18f, { {"flanger",.2f}, {"reverb",.22f} });
    guitarPreset ("Urbana Lo-Fi",         "Urbano",     .30f, 1.3f, .33f, 0, 2200,  .15f, { {"saturation",.45f}, {"reverb",.25f} });
    guitarPreset ("RnB Sedosa",           "R&B",        .50f, 2.8f, .40f, 0, 4800,  .40f, { {"chorus",.45f}, {"reverb",.4f} });
    guitarPreset ("Pop Cristal",          "Pop",        .88f, 2.6f, .24f, 0, 10500, .22f, { {"compressor",.45f}, {"chorus",.2f}, {"delay",.1f} });

    auto voice = [&list] (const char* name, const char* style, float vw, float at, float rel,
                          float uni, float det, float breath, float vib, Fx fx)
    {
        Preset p;
        p.name = name; p.style = style; p.category = 9;
        auto& v = p.patch.v;
        v[wave1] = 1; v[wave2] = 1; v[vowel] = vw; v[attack] = at; v[decay] = .5f; v[sustainLv] = 1;
        v[release] = rel; v[unison] = uni; v[detune] = det; v[noise] = breath; v[lfoRate] = 5.2f;
        v[lfoPitch] = vib; v[cutoff] = 7000; v[gain] = 1.6f; v[fmRatio] = 1; v[arpOct] = 1;
        p.fx = std::move (fx);
        list.push_back (std::move (p));
    };
    voice ("Coro Aaah",        "Coro",    1, .25f, .8f, 7, 16, .03f, .12f, { {"reverb",.45f} });
    voice ("Coro Oooh",        "Coro",    2, .35f, 1.0f,7, 14, .03f, .10f, { {"reverb",.5f} });
    voice ("Voz Solista Eee",  "Solista", 3, .06f, .2f, 1, 0,  .02f, .25f, { {"delay",.15f}, {"reverb",.2f} });
    voice ("Susurro",          "Textura", 1, .4f,  1.2f,3, 8,  .45f, .05f, { {"reverb",.55f} });
    voice ("Coro Grave Uuu",   "Coro",    4, .5f,  1.4f,5, 12, .02f, .08f, { {"reverb",.6f} });
    voice ("Voz Chop",         "Urbano",  3, .005f,.08f,1, 0,  .01f, .0f,  { {"delay",.35f} });
    voice ("Robot Vocal",      "FX",      2, .01f, .15f,3, 30, .0f,  .0f,  { {"phaser",.6f}, {"saturation",.3f} });
    voice ("Coro Celestial",   "Ambiental",1,.9f,  2.4f,7, 22, .05f, .14f, { {"reverb",.75f}, {"chorus",.35f} });
}
}
