#include "Patch.h"
// Organos de barras (drawbars 16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1'), registro 0-8.
namespace flux
{
void addOrgans (std::vector<Preset>& list)
{
    auto add = [&list] (const char* name, const char* style, const char* bars, float percussion, float keyClick,
                        float tremRate, float tremDepth, float att, float rel, float over,
                        std::vector<std::pair<juce::String, float>> fx)
    {
        Preset p;
        p.name = name; p.style = style; p.category = 10;
        auto& v = p.patch.v;
        v[model] = 3;
        for (int i = 0; i < 9; ++i) v[(size_t) (draw0 + i)] = (float) (bars[i] - '0') / 8.0f;
        v[perc] = percussion; v[click] = keyClick; v[lfoRate] = tremRate; v[trem] = tremDepth;
        v[lfoPitch] = tremDepth * 0.35f;
        v[attack] = att; v[decay] = 1; v[sustainLv] = 1; v[release] = rel; v[drive] = over;
        v[cutoff] = 14000; v[gain] = 1.0f; v[unison] = 1; v[fmRatio] = 1; v[arpOct] = 1;
        p.fx = std::move (fx);
        list.push_back (std::move (p));
    };
    add ("Jazz Clasico", "Jazz", "888000000", 0.6f, 0.2f, 6.6f, 0.12f, 0.004f, 0.06f, 0.0f, {  });
    add ("Jazz Suave Noche", "Jazz", "838000000", 0.35f, 0.1f, 0.9f, 0.18f, 0.006f, 0.09f, 0.0f, { {"reverb",0.25f} });
    add ("Gospel Lleno", "Gospel", "888888888", 0.0f, 0.25f, 6.8f, 0.3f, 0.004f, 0.1f, 0.12f, { {"chorus",0.35f}, {"reverb",0.3f} });
    add ("Gospel Suave", "Gospel", "808800008", 0.0f, 0.1f, 0.8f, 0.2f, 0.02f, 0.2f, 0.0f, { {"reverb",0.4f} });
    add ("Soul Calido", "Soul", "886000000", 0.2f, 0.2f, 6.2f, 0.25f, 0.005f, 0.08f, 0.08f, { {"saturation",0.25f} });
    add ("Blues Rasposo", "Blues", "888600000", 0.5f, 0.4f, 6.7f, 0.2f, 0.003f, 0.07f, 0.45f, { {"distortion",0.12f} });
    add ("Rock Overdrive", "Rock", "888886000", 0.0f, 0.45f, 6.9f, 0.28f, 0.003f, 0.08f, 0.75f, { {"distortion",0.3f}, {"reverb",0.15f} });
    add ("Rock Progresivo", "Rock", "880088808", 0.3f, 0.3f, 5.8f, 0.2f, 0.004f, 0.12f, 0.4f, { {"phaser",0.4f} });
    add ("Reggae Burbuja", "Reggae", "008800000", 0.8f, 0.3f, 6.0f, 0.08f, 0.003f, 0.04f, 0.0f, { {"reverb",0.18f} });
    add ("Reggae Roots", "Reggae", "868000000", 0.0f, 0.2f, 1.2f, 0.22f, 0.005f, 0.07f, 0.1f, { {"delay",0.2f}, {"reverb",0.2f} });
    add ("Champeta Alegre", "Champeta", "808808000", 0.5f, 0.35f, 7.0f, 0.2f, 0.003f, 0.05f, 0.0f, { {"chorus",0.4f} });
    add ("Champeta Picotero", "Champeta", "008080808", 0.3f, 0.5f, 0.0f, 0.0f, 0.002f, 0.03f, 0.2f, { {"delay",0.25f}, {"compressor",0.35f} });
    add ("Afrobeat Lagos", "Afrobeat", "688600000", 0.7f, 0.35f, 5.5f, 0.15f, 0.003f, 0.05f, 0.15f, { {"phaser",0.25f} });
    add ("Dancehall Burbuja", "Dancehall", "880000080", 0.9f, 0.4f, 0.0f, 0.0f, 0.002f, 0.03f, 0.1f, { {"delay",0.18f} });
    add ("Reggaeton Oscuro", "Reggaeton", "860000000", 0.0f, 0.0f, 0.6f, 0.15f, 0.01f, 0.15f, 0.2f, { {"reverb",0.35f}, {"filter",-0.3f} });
    add ("Tropical Brillante", "Tropical", "800808008", 0.4f, 0.2f, 6.4f, 0.22f, 0.004f, 0.06f, 0.0f, { {"chorus",0.3f}, {"reverb",0.15f} });
    add ("Bachata Dulce", "Bachata", "708050000", 0.0f, 0.05f, 5.2f, 0.18f, 0.025f, 0.25f, 0.0f, { {"chorus",0.25f}, {"reverb",0.35f} });
    add ("Pop Limpio", "Pop", "808000008", 0.25f, 0.15f, 3.0f, 0.08f, 0.005f, 0.1f, 0.0f, { {"reverb",0.2f} });
    add ("Combo Retro 60", "Retro", "008888880", 0.0f, 0.3f, 6.0f, 0.05f, 0.003f, 0.05f, 0.3f, {  });
    add ("Teatro Vintage", "Teatro", "846868400", 0.0f, 0.0f, 6.3f, 0.4f, 0.03f, 0.3f, 0.0f, { {"chorus",0.45f}, {"reverb",0.45f} });
    add ("Catedral Tubos", "Iglesia", "868868068", 0.0f, 0.0f, 0.0f, 0.0f, 0.09f, 0.6f, 0.0f, { {"reverb",0.85f} });
    add ("Capilla Flautas", "Iglesia", "006060000", 0.0f, 0.0f, 0.0f, 0.0f, 0.12f, 0.5f, 0.0f, { {"reverb",0.65f} });
    add ("Organo Pleno", "Iglesia", "888888678", 0.0f, 0.0f, 0.0f, 0.0f, 0.06f, 0.45f, 0.0f, { {"reverb",0.75f}, {"width",1.4f} });
    add ("Pedal Profundo", "Bajo organo", "880000000", 0.0f, 0.1f, 0.0f, 0.0f, 0.015f, 0.15f, 0.1f, { {"reverb",0.15f} });
}
}
