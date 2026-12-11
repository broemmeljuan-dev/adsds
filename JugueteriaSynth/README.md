# Juguetería Synth

Instrumento VST3 para FL Studio con estética de juguetería.

## Qué tiene (versión base 0.1)

- **Biblioteca**: 9 sonidos de juguete (piano de juguete, xilófono, caja de música, bocina de payaso, chiptune, robot, órgano de feria, kazoo, pito de goma). Al tocar un bloque se elige el sonido y suena un Do de prueba.
- **Perillas**
  - SONIDO: Volumen, Ataque, Cola (release), Brillo (filtro)
  - ECO: Tiempo, Rebotes, Mezcla
  - SALÓN (reverb): Tamaño, Mezcla
  - **MODO JUGUETE**: baja la resolución (bitcrush + sample rate), suena a parlantito de plástico y la afinación se tambalea como un juguete con pilas gastadas.
- **Teclado**: teclado en pantalla de colores con selector de sonido (< >) y cambio de octava. También recibe MIDI normal desde FL Studio (piano roll, teclado MIDI).
- Todas las perillas son parámetros del plugin: se pueden automatizar en FL Studio y se guardan con el proyecto.

## Compilar en Windows

Necesitás (una sola vez):

1. [Visual Studio 2022 Community](https://visualstudio.microsoft.com/) con la carga de trabajo **Desarrollo para el escritorio con C++**
2. [CMake](https://cmake.org/download/) (3.22 o más nuevo)
3. [Git](https://git-scm.com/)

Desde la carpeta del proyecto, en una terminal:

```
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release --target JugueteriaSynth_VST3
```

La primera vez descarga JUCE automáticamente (tarda unos minutos). El resultado queda en:

```
build\JugueteriaSynth_artefacts\Release\VST3\Jugueteria Synth.vst3
```

Copiá esa carpeta `.vst3` a `C:\Program Files\Common Files\VST3\`.

En FL Studio: **Options → Manage plugins → Find installed plugins** (con "Verify plugins" activado). Aparece como *Jugueteria Synth* y se carga desde el selector de instrumentos.

> También se genera una versión **Standalone** (`--target JugueteriaSynth_Standalone`) para probarlo sin FL Studio.

## Compilar sin instalar nada (GitHub Actions)

Si subís esta carpeta a un repositorio de GitHub, el workflow `.github/workflows/build.yml` compila el VST3 para Windows solo. Lo descargás desde la pestaña **Actions → (última ejecución) → Artifacts**.

## Estructura

```
Source/SoundLibrary.h      recetas de los sonidos (agregar uno nuevo = agregar una fila)
Source/ToyEngine.h         voces, efecto Juguete, eco
Source/PluginProcessor.*   parámetros y cadena de audio
Source/ToyLookAndFeel.h    estética: perillas, botones, teclas
Source/Pages.h             las tres pestañas
Source/PluginEditor.*      ventana principal (toldo, cartel, pestañas)
```

Cadena de audio: sintetizador → Juguete → Brillo (filtro) → Eco → Salón → Volumen.

## Notas

- Si FL Studio captura las teclas del teclado de la computadora, usá el mouse en la pestaña Teclado o un teclado MIDI.
