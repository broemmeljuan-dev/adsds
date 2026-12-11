# Juguetería Synth

Instrumento VST3 para FL Studio con estética de juguetería de noche (colores apagados) y una mascota flor.

## Pestañas

- **Biblioteca**: 9 sonidos de juguete (piano de juguete, xilófono, caja de música, bocina de payaso, chiptune, robot, órgano de feria, kazoo, pito de goma). Al tocar un bloque se elige el sonido y suena un Do de prueba.
- **Estudio**: perillas y teclado juntos.
  - SONIDO: Volumen, Ataque, Cola (release), Brillo (filtro)
  - ECO: Tiempo, Rebotes, Mezcla
  - SALÓN (reverb): Tamaño, Mezcla
  - **JUGUETE**: baja la resolución (bitcrush + sample rate), suena a parlantito de plástico y la afinación se tambalea como un juguete con pilas gastadas.
  - Teclado en pantalla con selector de sonido (< >) y cambio de octava. También recibe MIDI normal desde FL Studio.
- **Dibujo**: lo que dibujás suena.
  - La altura del trazo es la nota (siempre dentro de una escala: pentatónica, mayor, menor o cromática).
  - **Tocar**: un cabezal recorre el lienzo de izquierda a derecha en bucle y toca lo que cruza (hasta 5 notas a la vez por columna). Mientras dibujás también suena.
  - Borrar todo, Deshacer, Goma y Tempo (50–220 BPM). Usa el sonido elegido.
  - El dibujo todavía no se guarda dentro del proyecto de FL.

La mascota se mece, parpadea, canta cuando suena una nota (del teclado, del dibujo o del MIDI de FL) y se ríe si le hacés clic.

Todas las perillas son parámetros del plugin: se pueden automatizar en FL Studio y se guardan con el proyecto.

## Compilar en Windows

Necesitás (una sola vez): [Visual Studio 2022 Community](https://visualstudio.microsoft.com/) con la carga **Desarrollo para el escritorio con C++**, [CMake](https://cmake.org/download/) y [Git](https://git-scm.com/).

**Opción fácil:** doble clic en `Compilar-en-Windows.bat` (clic derecho → *Ejecutar como administrador* para que lo instale solo). La primera vez descarga JUCE y tarda unos minutos.

**A mano**, desde la carpeta del proyecto:

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target JugueteriaSynth_VST3
```

El resultado queda en `build\JugueteriaSynth_artefacts\Release\VST3\Jugueteria Synth.vst3`. Copiá esa carpeta a `C:\Program Files\Common Files\VST3\`.

En FL Studio: **Options → Manage plugins → Find installed plugins**. Aparece como *Jugueteria Synth* en el selector de instrumentos.

También se genera una versión **Standalone** (`--target JugueteriaSynth_Standalone`) para probarlo sin FL Studio.

## Compilar sin instalar nada (GitHub Actions)

Subí esta carpeta a un repositorio de GitHub: el workflow `.github/workflows/build.yml` compila el VST3 para Windows solo. Lo descargás desde **Actions → (última ejecución) → Artifacts**.

## Estructura

```
Source/SoundLibrary.h      recetas de los sonidos (agregar uno = agregar una fila)
Source/ToyEngine.h         voces, efecto Juguete, eco
Source/PluginProcessor.*   parámetros y cadena de audio
Source/ToyLookAndFeel.h    paleta y estética: perillas, botones, teclas
Source/Pages.h             Biblioteca, perillas, teclado, Estudio
Source/DrawPage.h          pestaña Dibujo
Source/Mascot.h            la flor
Source/PluginEditor.*      ventana principal (toldo, cartel, pestañas)
```

Cadena de audio: sintetizador → Juguete → Brillo (filtro) → Eco → Salón → Volumen.

## Notas

- El dibujo se toca con un temporizador de la interfaz, así que el ritmo puede tener pequeñas imprecisiones y no sigue el tempo de FL Studio. Hacerlo en el hilo de audio, sincronizado con el host, es un buen próximo paso.
- Si FL Studio captura las teclas de la computadora, usá el mouse en el teclado en pantalla o un teclado MIDI.
