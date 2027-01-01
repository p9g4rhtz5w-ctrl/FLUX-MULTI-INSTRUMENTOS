#include "Patch.h"
#include <algorithm>
#include <cstring>
// Guitarras por clase, cuerdas pulsadas y frotadas, vientos de bambu, laminas, percusion y loops.
namespace flux
{
namespace
{
using Fx = std::vector<std::pair<juce::String, float>>;
juce::String u (const char* s) { return juce::String::fromUTF8 (s); }

Preset make (const char* name, const char* style, const char* group, int category, int engine, Fx fx)
{
    Preset p;
    p.name = u (name); p.style = u (style); p.group = u (group); p.category = category;
    auto& v = p.patch.v;
    v[model] = (float) engine;
    v[attack] = 0.001f; v[decay] = 1; v[sustainLv] = 1; v[release] = 0.2f;
    v[cutoff] = 16000; v[reso] = 0.05f; v[gain] = 1.4f; v[unison] = 1; v[fmRatio] = 1; v[arpOct] = 1; v[noAmp] = 1;
    p.fx = std::move (fx);
    return p;
}
}

void addWorld (std::vector<Preset>& list)
{
    // ---------------- Cuerda pulsada (guitarras y familia) ----------------
    // nombre, estilo, grupo, categoria, brillo, duracion, pua, dobles, corte, release, tremolo Hz, efectos
    auto str = [&list] (const char* name, const char* style, const char* group, int cat, float br, float sus,
                        float pk, int tw, float cut, float rel, float tremolo, Fx fx)
    {
        auto p = make (name, style, group, cat, 1, std::move (fx));
        auto& v = p.patch.v;
        v[bright] = br; v[sustainStr] = sus; v[pick] = pk; v[twelve] = (float) tw;
        v[cutoff] = cut; v[release] = rel; v[trem] = tremolo; v[gain] = 1.5f;
        list.push_back (std::move (p));
    };
    const char* ac = "Acústicas";
    str ("Acústica Dreadnought", "Folk",        ac, 0, .82f, 3.2f, .19f, 0, 9500,  .28f, 0, { {"eqlow",3}, {"reverb",.18f} });
    str ("Acústica Fingerstyle", "Dedos",       ac, 0, .55f, 3.0f, .33f, 0, 7500,  .35f, 0, { {"reverb",.25f}, {"compressor",.2f} });
    str ("Acústica Rasgueo Pop", "Pop",         ac, 0, .93f, 2.0f, .12f, 0, 12500, .18f, 0, { {"eqhigh",3}, {"compressor",.35f} });
    str ("Acústica Apagada",     "Palm mute",   ac, 0, .50f, .22f, .22f, 0, 3800,  .05f, 0, { {"compressor",.4f} });
    str ("Acústica Parlor",      "Blues",       ac, 0, .68f, 1.5f, .27f, 0, 5200,  .15f, 0, { {"eqmid",4}, {"saturation",.2f} });
    const char* ea = "Electroacústicas";
    str ("Electroacústica Brillante", "Directa", ea, 0, .90f, 3.0f, .11f, 0, 12000, .25f, 0, { {"chorus",.18f}, {"compressor",.35f} });
    str ("Electroacústica Cálida",    "Balada",  ea, 0, .62f, 3.4f, .30f, 0, 6800,  .4f,  0, { {"reverb",.35f}, {"eqlow",2} });
    str ("Electroacústica Ambiente",  "Worship", ea, 0, .74f, 4.5f, .24f, 0, 9000,  .9f,  0, { {"reverb",.6f}, {"delay",.3f} });
    const char* cl = "Clásicas y nylon";
    str ("Flamenca Rasgueo",  "Flamenco", cl, 0, .66f, 1.1f, .10f, 0, 6000, .12f, 0, { {"compressor",.3f}, {"reverb",.2f} });
    str ("Flamenca Picado",   "Flamenco", cl, 0, .58f, .7f,  .15f, 0, 5200, .08f, 0, { {"reverb",.25f} });
    str ("Requinto Bolero",   "Bolero",   cl, 0, .52f, 2.0f, .18f, 0, 5600, .3f,  0, { {"reverb",.32f}, {"delay",.1f} });
    str ("Bossa Nova",        "Bossa",    cl, 0, .24f, 1.6f, .46f, 0, 3000, .25f, 0, { {"reverb",.2f} });
    const char* do12 = "12 cuerdas";
    str ("Doce Folk",         "Folk",     do12, 0, .80f, 3.0f, .20f, 1, 10000, .3f, 0, { {"compressor",.3f}, {"reverb",.2f} });
    str ("Doce Eléctrica",    "Jangle",   do12, 0, .94f, 3.5f, .10f, 1, 11000, .25f, 0, { {"chorus",.45f}, {"compressor",.45f} });
    const char* bj = "Bajos (guitarra bajo)";
    str ("Bajo Eléctrico Dedos",  "Dedos",     bj, 0, .34f, 2.6f, .36f, 0, 2400, .10f, 0, { {"compressor",.4f}, {"eqlow",4} });
    str ("Bajo Eléctrico Púa",    "Rock",      bj, 0, .68f, 2.4f, .13f, 0, 4200, .08f, 0, { {"compressor",.45f}, {"saturation",.3f} });
    str ("Bajo Slap",             "Funk",      bj, 0, .98f, 1.2f, .07f, 0, 7000, .06f, 0, { {"compressor",.65f}, {"eqlow",4}, {"eqhigh",4} });
    str ("Bajo Fretless",         "Jazz",      bj, 0, .22f, 3.6f, .45f, 0, 1500, .22f, 0, { {"chorus",.3f}, {"compressor",.3f} });
    str ("Bajo Acústico",         "Acústico",  bj, 0, .45f, 1.6f, .28f, 0, 2000, .18f, 0, { {"reverb",.15f}, {"eqlow",3} });
    str ("Bajo Apagado Champeta", "Champeta",  bj, 0, .50f, .3f,  .24f, 0, 2200, .04f, 0, { {"compressor",.5f}, {"eqlow",5} });
    str ("Bajo Reggae Roots",     "Reggae",    bj, 0, .15f, 1.8f, .48f, 0, 900,  .08f, 0, { {"eqlow",7} });

    const char* uk = "Ukeleles";
    str ("Ukelele Soprano",  "Hawaiano", uk, 11, .50f, .9f,  .30f, 0, 7500, .12f, 0, { {"reverb",.15f}, {"eqlow",-4} });
    str ("Ukelele Concierto","Dulce",    uk, 11, .46f, 1.2f, .34f, 0, 6800, .15f, 0, { {"reverb",.2f} });
    str ("Ukelele Tenor",    "Cálido",   uk, 11, .40f, 1.6f, .38f, 0, 5600, .2f,  0, { {"reverb",.22f}, {"eqlow",2} });
    str ("Ukelele Barítono", "Grave",    uk, 11, .34f, 1.9f, .40f, 0, 4200, .22f, 0, { {"reverb",.2f}, {"eqlow",4} });
    const char* lat = "Latinoamericanas";
    str ("Cuatro Llanero",     "Joropo",    lat, 11, .82f, .8f,  .14f, 0, 9000,  .08f, 0,  { {"compressor",.3f} });
    str ("Tiple Colombiano",   "Bambuco",   lat, 11, .92f, 2.0f, .12f, 1, 11500, .2f,  0,  { {"reverb",.18f} });
    str ("Charango Andino",    "Andino",    lat, 11, .76f, .7f,  .20f, 1, 9500,  .1f,  0,  { {"reverb",.28f}, {"eqlow",-5} });
    str ("Charango Tremolo",   "Andino",    lat, 11, .70f, .8f,  .22f, 1, 8500,  .12f, 12, { {"reverb",.35f} });
    str ("Tres Cubano",        "Son",       lat, 11, .86f, 1.5f, .11f, 1, 9800,  .12f, 0,  { {"compressor",.35f} });
    str ("Arpa Llanera",       "Joropo",    lat, 11, .72f, 2.6f, .46f, 0, 10000, 1.2f, 0,  { {"reverb",.25f} });
    const char* mun = "Del mundo";
    str ("Banjo",            "Bluegrass", mun, 11, .99f, .75f, .06f, 0, 12000, .06f, 0,  { {"eqmid",5}, {"eqlow",-6} });
    str ("Mandolina",        "Folk",      mun, 11, .84f, 1.1f, .15f, 1, 10500, .1f,  0,  { {"reverb",.2f} });
    str ("Mandolina Tremolo","Napolitana",mun, 11, .78f, 1.2f, .18f, 1, 9500,  .15f, 13, { {"reverb",.3f} });
    str ("Laúd",             "Árabe",     mun, 11, .48f, 1.4f, .14f, 1, 4600,  .15f, 0,  { {"eqmid",3}, {"reverb",.25f} });
    str ("Bouzouki",         "Griego",    mun, 11, .88f, 2.4f, .09f, 1, 10800, .2f,  0,  { {"chorus",.15f}, {"reverb",.2f} });
    str ("Sitar",            "India",     mun, 11, .97f, 4.0f, .04f, 1, 9000,  .6f,  0,  { {"flanger",.45f}, {"reverb",.35f} });
    str ("Koto",             "Japón",     mun, 11, .74f, 2.2f, .07f, 0, 8000,  .7f,  0,  { {"reverb",.4f} });
    str ("Kora Africana",    "Africa",    mun, 11, .64f, 2.0f, .26f, 0, 9000,  .9f,  0,  { {"delay",.2f}, {"reverb",.28f} });
    str ("Arpa Clásica",     "Orquesta",  mun, 11, .42f, 4.0f, .50f, 0, 8500,  2.0f, 0,  { {"reverb",.45f} });

    // ---------------- Cuerda frotada ----------------
    // caja (0 violin, 1 viola, 2 cello, 3 contrabajo), musicos, desafinado, ataque, release, corte, arco, vibrato, tremolo
    auto bow = [&list] (const char* name, const char* style, const char* group, float body, float players, float det,
                        float at, float rel, float cut, float noiseAmount, float vib, float tremolo, Fx fx)
    {
        auto p = make (name, style, group, 12, 4, std::move (fx));
        auto& v = p.patch.v;
        v[wave1] = 1; v[wave2] = 1; v[modal] = body; v[unison] = players; v[detune] = det; v[attack] = at;
        v[release] = rel; v[cutoff] = cut; v[noise] = noiseAmount; v[lfoRate] = 5.4f; v[lfoPitch] = vib;
        v[trem] = tremolo; v[gain] = 1.3f;
        list.push_back (std::move (p));
    };
    bow ("Violín Solista",      "Solista",  "Solistas", 0, 1, 0,  .10f, .2f,  7500, .045f, .22f, 0, { {"reverb",.3f} });
    bow ("Viola Solista",       "Solista",  "Solistas", 1, 1, 0,  .13f, .25f, 5600, .04f,  .19f, 0, { {"reverb",.3f} });
    bow ("Cello Solista",       "Solista",  "Solistas", 2, 1, 0,  .15f, .3f,  4200, .035f, .18f, 0, { {"reverb",.32f} });
    bow ("Contrabajo Arco",     "Solista",  "Solistas", 3, 1, 0,  .18f, .3f,  2200, .03f,  .10f, 0, { {"reverb",.25f} });
    bow ("Violín de Son",       "Tropical", "Solistas", 0, 1, 0,  .03f, .12f, 9000, .06f,  .28f, 0, { {"delay",.12f}, {"reverb",.2f} });
    bow ("Sección de Violines", "Orquesta", "Secciones",0, 7, 17, .35f, .7f,  6500, .02f,  .09f, 0, { {"reverb",.5f}, {"width",1.4f} });
    bow ("Sección de Cellos",   "Orquesta", "Secciones",2, 5, 13, .4f,  .8f,  3600, .02f,  .08f, 0, { {"reverb",.5f} });
    bow ("Cuarteto de Cuerdas", "Clásico",  "Secciones",1, 4, 9,  .2f,  .45f, 5200, .03f,  .13f, 0, { {"reverb",.4f} });
    bow ("Cuerdas Cinemáticas", "Cine",     "Secciones",2, 7, 26, 1.1f, 2.2f, 4000, .015f, .06f, 0, { {"reverb",.75f}, {"chorus",.25f} });
    bow ("Tremolo Orquestal",   "Suspenso", "Articulaciones", 0, 6, 15, .2f,  .6f,  6000, .03f,  .0f,  .85f, { {"reverb",.5f} });
    bow ("Staccato Violines",   "Corto",    "Articulaciones", 0, 5, 14, .012f,.09f, 7000, .06f,  .0f,  0, { {"reverb",.35f} });
    bow ("Marcato Cellos",      "Corto",    "Articulaciones", 2, 4, 11, .025f,.14f, 4800, .07f,  .04f, 0, { {"reverb",.3f} });
    str ("Pizzicato Violín",      "Pizzicato", "Pizzicato", 12, .40f, .32f, .42f, 0, 5000, .08f, 0, { {"reverb",.3f} });
    str ("Pizzicato Contrabajo",  "Jazz",      "Pizzicato", 12, .22f, 1.0f, .47f, 0, 1600, .12f, 0, { {"eqlow",5}, {"reverb",.15f} });

    // ---------------- Vientos de bambu ----------------
    // armonicos 1..4 (0-9), aire, soplo inicial, ataque, release, vibrato, drive, corte
    auto wind = [&list] (const char* name, const char* style, const char* group, const char* harm, float breath,
                         float chiff, float at, float rel, float vib, float over, float cut, Fx fx)
    {
        auto p = make (name, style, group, 13, 5, std::move (fx));
        auto& v = p.patch.v;
        for (size_t i = 0; i < 6 && i < std::strlen (harm); ++i) v[(size_t) draw0 + i] = (float) (harm[i] - '0') / 9.0f;
        v[noise] = breath; v[click] = chiff; v[attack] = at; v[release] = rel; v[lfoRate] = 5.0f; v[lfoPitch] = vib;
        v[drive] = over; v[cutoff] = cut; v[gain] = 1.5f;
        list.push_back (std::move (p));
    };
    wind ("Flauta de Bambú",  "Suave",    "Flautas", "921",    .30f, .35f, .06f,  .18f, .16f, 0,    8000,  { {"reverb",.35f} });
    wind ("Quena Andina",     "Andino",   "Flautas", "9321",   .45f, .55f, .045f, .15f, .24f, .05f, 9000,  { {"reverb",.4f} });
    wind ("Zampoña",          "Andino",   "Flautas", "90401",  .80f, .90f, .025f, .12f, .05f, 0,    8500,  { {"reverb",.35f} });
    wind ("Bansuri",          "India",    "Flautas", "93",     .35f, .20f, .11f,  .25f, .30f, 0,    6000,  { {"reverb",.45f}, {"delay",.15f} });
    wind ("Shakuhachi",       "Japón",    "Flautas", "941",    .95f, .70f, .09f,  .35f, .38f, .1f,  7000,  { {"reverb",.55f} });
    wind ("Dizi Chino",       "China",    "Flautas", "955231", .25f, .30f, .03f,  .12f, .18f, .25f, 11000, { {"reverb",.25f} });
    wind ("Pífano",           "Fiesta",   "Flautas", "95",     .20f, .45f, .015f, .08f, .10f, 0,    13000, { {"reverb",.2f} });
    wind ("Gaita Colombiana", "Cumbia",   "Caribe",  "94321",  .40f, .40f, .05f,  .14f, .34f, .3f,  7500,  { {"reverb",.25f} });
    wind ("Gaita Macho",      "Cumbia",   "Caribe",  "9531",   .55f, .30f, .06f,  .16f, .22f, .2f,  5000,  { {"reverb",.28f} });
    wind ("Caña de Millo",    "Folclor",  "Cañas",   "796857", .18f, .50f, .018f, .07f, .26f, .55f, 9500,  { {"reverb",.2f} });
    wind ("Clarinete de Bambú","Folk",    "Cañas",   "908060", .10f, .20f, .045f, .14f, .12f, .15f, 6500,  { {"reverb",.25f} });
    wind ("Duduk",            "Oriente",  "Cañas",   "975421", .12f, .10f, .14f,  .3f,  .20f, .1f,  2600,  { {"reverb",.55f} });

    // ---------------- Marimbas, kalimbas y laminas ----------------
    // tabla, duracion s, golpe, tremolo, corte
    auto modalPreset = [&list] (const char* name, const char* style, const char* group, int cat, float table,
                                float sus, float strike, float tremolo, float cut, Fx fx)
    {
        auto p = make (name, style, group, cat, 6, std::move (fx));
        auto& v = p.patch.v;
        v[modal] = table; v[sustainStr] = sus; v[click] = strike; v[trem] = tremolo; v[lfoRate] = 5.5f;
        v[cutoff] = cut; v[release] = juce::jmax (0.08f, sus * 0.7f); v[gain] = 1.6f;
        list.push_back (std::move (p));
    };
    modalPreset ("Marimba de Concierto", "Madera",   "Marimbas", 14, 0, 1.4f, .10f, 0, 7000,  { {"reverb",.3f} });
    modalPreset ("Marimba de Chonta",    "Pacifico", "Marimbas", 14, 0, .8f,  .45f, 0, 5000,  { {"reverb",.22f}, {"saturation",.2f} });
    modalPreset ("Marimba Tropical",     "Tropical", "Marimbas", 14, 0, .5f,  .25f, 0, 10000, { {"delay",.18f}, {"reverb",.2f} });
    modalPreset ("Balafon Africano",     "Africa",   "Marimbas", 14, 5, .6f,  .35f, 0, 9000,  { {"saturation",.3f}, {"reverb",.2f} });
    modalPreset ("Xilófono",             "Orquesta", "Marimbas", 14, 1, .45f, .35f, 0, 14000, { {"reverb",.25f} });
    modalPreset ("Vibráfono",            "Jazz",     "Laminas",  14, 2, 3.5f, .08f, .45f, 11000, { {"reverb",.4f} });
    modalPreset ("Glockenspiel",         "Campanas", "Laminas",  14, 3, 2.0f, .20f, 0, 16000, { {"reverb",.35f} });
    modalPreset ("Kalimba Africana",     "Africa",   "Kalimbas", 14, 4, 1.6f, .18f, 0, 9000,  { {"reverb",.25f} });
    modalPreset ("Kalimba Suave",        "Relax",    "Kalimbas", 14, 4, 2.6f, .04f, 0, 4500,  { {"reverb",.5f}, {"chorus",.2f} });
    modalPreset ("Kalimba Afrobeat",     "Afrobeat", "Kalimbas", 14, 4, .55f, .30f, 0, 11000, { {"delay",.28f}, {"reverb",.15f} });
    modalPreset ("Mbira",                "Zimbabue", "Kalimbas", 14, 4, 1.1f, .45f, .2f, 7000, { {"saturation",.45f}, {"reverb",.25f} });
    modalPreset ("Sanza Lo-Fi",          "Lo-Fi",    "Kalimbas", 14, 4, .9f,  .15f, 0, 2800,  { {"chorus",.4f}, {"saturation",.3f} });

    // ---------------- Percusion ----------------
    const char* wood = "Madera";
    const char* metal = "Metal";
    modalPreset ("Bloque de Madera", "Orquesta", wood,  15, 6,  .14f, .35f, 0, 12000, { {"reverb",.15f} });
    modalPreset ("Claves Cubanas",   "Son",      wood,  15, 7,  .20f, .20f, 0, 15000, { {"reverb",.12f} });
    modalPreset ("Tronco Africano",  "Africa",   wood,  15, 14, .35f, .40f, 0, 8000,  { {"reverb",.2f} });
    modalPreset ("Cencerro",         "Salsa",    metal, 15, 10, .40f, .30f, 0, 10000, { {"saturation",.25f} });
    modalPreset ("Agogó",            "Samba",    metal, 15, 11, .70f, .20f, 0, 13000, { {"reverb",.18f} });
    modalPreset ("Triángulo",        "Orquesta", metal, 15, 12, 2.2f, .10f, 0, 18000, { {"reverb",.3f} });
    modalPreset ("Gong",             "Oriente",  metal, 15, 13, 6.0f, .15f, 0, 8000,  { {"reverb",.6f} });
    modalPreset ("Campana Tubular",  "Orquesta", metal, 15, 9,  4.0f, .15f, 0, 12000, { {"reverb",.5f} });
    modalPreset ("Steelpan",         "Caribe",   metal, 15, 8,  .9f,  .12f, 0, 11000, { {"chorus",.2f}, {"reverb",.25f} });

    // Golpes sueltos y loops: 'pattern' indica el patron en el motor. La tecla C4 da la afinacion original.
    auto loop = [&list] (const char* name, const char* style, const char* group, int cat, float pattern, Fx fx)
    {
        auto p = make (name, style, group, cat, 7, std::move (fx));
        auto& v = p.patch.v;
        v[modal] = pattern; v[release] = cat == 15 ? 0.5f : 0.04f; v[cutoff] = 18000; v[gain] = cat == 15 ? 2.6f : 2.2f;
        list.push_back (std::move (p));
    };
    const char* drums = "Parches";
    const char* shaken = "Agitadas y raspadas";
    loop ("Shaker",            "Afro",     shaken, 15, 22, {});
    loop ("Maracas",           "Latino",   shaken, 15, 23, {});
    loop ("Güira Dominicana",  "Bachata",  shaken, 15, 24, {});
    loop ("Guacharaca",        "Vallenato",shaken, 15, 25, {});
    loop ("Pandereta",         "Pop",      shaken, 15, 26, { {"reverb",.12f} });
    loop ("Shekere",           "Africa",   shaken, 15, 35, {});
    loop ("Palmas",            "Flamenco", drums,  15, 27, { {"reverb",.2f} });
    loop ("Conga Abierta",     "Salsa",    drums,  15, 28, { {"reverb",.12f} });
    loop ("Conga Tapada",      "Salsa",    drums,  15, 29, {});
    loop ("Tumbadora",         "Rumba",    drums,  15, 30, { {"reverb",.12f} });
    loop ("Bongó",             "Bachata",  drums,  15, 31, {});
    loop ("Timbal",            "Salsa",    drums,  15, 32, { {"reverb",.15f} });
    loop ("Bombo",             "Urbano",   drums,  15, 33, {});
    loop ("Redoblante",        "Urbano",   drums,  15, 34, {});

    const char* afro = "Afrobeat";
    const char* carib = "Champeta y urbano";
    const char* latin = "Latinos";
    loop ("Shaker Afrobeat Lagos",  "Shaker",   afro,  16, 0,  {});
    loop ("Shaker Afrobeat Suave",  "Shaker",   afro,  16, 1,  { {"reverb",.12f} });
    loop ("Shekere Afrobeat",       "Shekere",  afro,  16, 2,  {});
    loop ("Shaker Amapiano",        "Shaker",   afro,  16, 3,  { {"reverb",.1f} });
    loop ("Afrobeat Completo",      "Ritmo",    afro,  16, 4,  { {"compressor",.3f} });
    loop ("Afrobeat Claves y Aro",  "Claves",   afro,  16, 5,  { {"delay",.12f} });
    loop ("Champeta Batería",       "Champeta", carib, 16, 6,  { {"compressor",.3f} });
    loop ("Champeta Shaker",        "Champeta", carib, 16, 7,  {});
    loop ("Dembow Reggaeton",       "Reggaeton",carib, 16, 8,  { {"compressor",.35f} });
    loop ("Perreo con Hats",        "Reggaeton",carib, 16, 9,  { {"compressor",.35f} });
    loop ("Dancehall Riddim",       "Dancehall",carib, 16, 10, {});
    loop ("Reggae One Drop",        "Reggae",   carib, 16, 11, { {"reverb",.15f} });
    loop ("Trap Hats",              "Trap",     carib, 16, 19, {});
    loop ("Bachata Güira",          "Bachata",  latin, 16, 12, {});
    loop ("Bachata Bongó y Güira",  "Bachata",  latin, 16, 13, {});
    loop ("Cumbia Guacharaca",      "Cumbia",   latin, 16, 14, {});
    loop ("Salsa Clave 3-2",        "Salsa",    latin, 16, 15, { {"reverb",.12f} });
    loop ("Salsa Clave 2-3",        "Salsa",    latin, 16, 16, { {"reverb",.12f} });
    loop ("Conga Tumbao",           "Salsa",    latin, 16, 17, { {"reverb",.1f} });
    loop ("Campana Salsera",        "Salsa",    latin, 16, 18, {});
    loop ("Merengue Güira",         "Merengue", latin, 16, 21, {});
    loop ("Pandereta Pop",          "Pop",      latin, 16, 20, {});

    // ---------------- Orden por clases de los sonidos anteriores ----------------
    for (auto& p : list)
    {
        if (p.name == "Marimba Teclado") { p.category = 14; p.group = "Marimbas"; }
        if (p.name == "Kalimba")         { p.category = 14; p.group = "Kalimbas"; }
        if (p.category == 0 && p.group.isEmpty())
        {
            if (p.name == "Acustica Acero")     p.group = u ("Acústicas");
            else if (p.name == "Nylon Clasica") p.group = u ("Clásicas y nylon");
            else if (p.name == "Doce Cuerdas")  p.group = "12 cuerdas";
            else                                { p.group = u ("Eléctricas"); p.patch.v[noAmp] = 0; }
        }
    }
    // Las guitarras se muestran por clase, empezando por las electricas.
    const juce::StringArray order { u ("Eléctricas"), u ("Acústicas"), u ("Electroacústicas"), u ("Clásicas y nylon"),
                                    "12 cuerdas", "Bajos (guitarra bajo)", "Marimbas", "Kalimbas", "Laminas" };
    std::stable_sort (list.begin(), list.end(), [&order] (const Preset& a, const Preset& b)
    {
        if (a.category != b.category) return a.category < b.category;
        const int x = order.indexOf (a.group), y = order.indexOf (b.group);
        if (x != y) return x < y;
        return a.category == 14 && a.patch[model] > 0.5f && b.patch[model] < 0.5f;   // las de teclado al final
    });
}
}
