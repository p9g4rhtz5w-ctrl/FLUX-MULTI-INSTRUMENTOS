# FLUX - Multi-Instrument VST (v0.5.0)
Dj. Nelson "El Niño"

## Compilar en Windows 10/11
Opcion A, en tu PC:
1. Instala Visual Studio 2022 Community ("Desarrollo para el escritorio con C++"), CMake y Git.
2. Doble clic en `compilar_windows.bat` (la primera vez descarga JUCE).

Opcion B, sin instalar nada: sube el CONTENIDO de esta carpeta (incluida `.github`) a un
repositorio de GitHub, abre Actions > FLUX Windows y descarga el artefacto `FLUX-VST3-Windows`.

## Instalar
Copia la carpeta `FLUX.vst3` a `C:\Program Files\Common Files\VST3` y vuelve a escanear
plugins (FL Studio: Options > Manage plugins > Find installed plugins).

## Que funciona
- 17 categorias en español y 250 presets, ordenados por clases dentro de cada una:
  Guitarras 43 (electricas, acusticas, electroacusticas, clasicas, 12 cuerdas, bajos), Organos 24,
  Percusion 23, Loops 22, Cuerda Pulsada 19 (ukeleles, latinoamericanas, del mundo), Cuerda Frotada 14,
  Marimbas y Kalimbas 14, Vientos de Bambu 12, Bajos 11, Solistas 10, Atmosferas 10, Teclados 9,
  Punteados 9, Metales 8, Efectos 8, Arpegios 8, Voces 8
- Loops de percusion (shakers Afrobeat, champeta, dembow, bachata, salsa...): manten una tecla;
  siguen el BPM del DAW. C4 es la afinacion original.
- Perillas Pitch (±2 semitonos, vuelve al centro) y Mod (vibrato); responden tambien al MIDI del DAW
- Libreria, buscador, favoritos, presets propios
- Efectos, amplificador/cabina/microfono (guitarras), pagina Edit
- Piano Roll: notas, seleccion, copiar/pegar, duplicar, cuantizar, snap, zoom, transponer, BPM, Sync DAW
- Slide por nota (amount, tiempo, inicio, destino, curva dibujable) y Slide en vivo por MIDI
- Automatizacion: Volume, Pan, Cutoff, Reverb, Delay
- Render WAV 16/24/32 float y arrastre del archivo
- Store: instalacion local de expansiones y bancos de muestras

## Uso del Piano Roll
- Clic: crear nota. Arrastrar: mover. Borde derecho: duracion. Clic derecho: borrar.
- Shift+clic o Ctrl+arrastrar: seleccion multiple. Ctrl+C / V / D.
- Rueda: subir/bajar. Ctrl+rueda: zoom horizontal. Alt+rueda: zoom vertical. Shift+rueda: desplazar.
- Automation: clic crea un punto, clic derecho lo borra.
- Con "Sync DAW" activado, la melodia suena cuando reproduces el DAW.

## Slide desde el Piano Roll de FL Studio
Activa ON en el panel SLIDE. Modos: Legato (notas solapadas), Canal 2 (notas de color 2), Todas.
Las notas "slide" nativas de FL no se envian a plugins VST.

## Que NO esta hecho
- Todos los instrumentos y loops son modelados/sinteticos: NO son grabaciones reales
- Los loops no se arrastran como audio a la Playlist: se graban con notas y Render WAV del Piano Roll
- Lejos de 300 presets por categoria; sin clasificacion por articulacion/intensidad
- Las imagenes de categorias (salvo Guitar) son renders 3D, no fotografias; puedes poner tus
  fotos en Documentos/FLUX/Imagenes/<Categoria>.png o .jpg
- Sin instalador, sin tienda en linea, sin polifonia expresiva (aftertouch por nota)
- LFO unico por voz

## Verificacion
Compilado y probado solo en Linux (`Tests/FluxTest.cpp`). NO probado en Windows ni en
FL Studio, Cubase o Ableton.

## Antes de vender
- "Fender Twin" es marca registrada: usa un nombre propio o consigue licencia.
- Las fotos son recortes de tu imagen de referencia, en baja resolucion. Sustituyelas en
  `Assets/` por fotos sobre las que tengas derechos.
- JUCE requiere cumplir su licencia (https://juce.com/get-juce).
