# Fleut

Instrumento VST3 para FL Studio con estética de juguetería vieja y sucia, en 3D, y una flor mascota que reacciona a cada nota.

## Pestañas

- **Biblioteca**: 9 sonidos de juguete (piano de juguete, xilófono, caja de música, bocina de payaso, chiptune, robot, órgano de feria, kazoo, pito de goma). Al tocar un bloque se elige el sonido y suena un Do de prueba.
- **Estudio**: perillas y teclado juntos.
  - SONIDO: Volumen, Ataque, Cola (release), Brillo (filtro)
  - ECO: Tiempo, Rebotes, Mezcla
  - SALÓN (reverb): Tamaño, Mezcla
  - **JUGUETE**: baja la resolución (bitcrush + sample rate), suena a parlantito de plástico y la afinación se tambalea como un juguete con pilas gastadas.
  - Teclado en pantalla con selector de sonido (< >) y cambio de octava. También recibe MIDI normal desde FL Studio.
- **Dibujo**: lo que dibujás suena. La altura del trazo es la nota (dentro de una escala: pentatónica, mayor, menor o cromática). "Tocar" pasa un cabezal de izquierda a derecha en bucle. Tiene Borrar todo, Deshacer, Goma y Tempo (50–220 BPM).

## La flor

Vive en una vitrina a la derecha, visible en todas las pestañas. Cada nota que suena (teclado en pantalla, dibujo o MIDI de FL Studio) le dispara una acción según la nota:

| Nota | Acción |
|------|--------|
| Do, Sol#  | salta |
| Do#, La   | gira los pétalos |
| Re, La#   | aletea las hojas |
| Re#, Si   | saca la lengua |
| Mi        | guiña un ojo |
| Fa        | se estira hacia arriba |
| Fa#       | se sacude y suelta pétalos |
| Sol       | tira chispas |

Además mira hacia el lado de la nota (graves a la izquierda, agudos a la derecha), abre la boca según la fuerza y larga notitas de colores. Si le hacés clic, se ríe y hace una acción al azar.

Todas las perillas son parámetros del plugin: se pueden automatizar en FL Studio y se guardan con el proyecto.

## Compilar en Windows

Necesitás (una sola vez): [Visual Studio 2022 Community](https://visualstudio.microsoft.com/) con la carga **Desarrollo para el escritorio con C++**, [CMake](https://cmake.org/download/) y [Git](https://git-scm.com/).

**Opción fácil:** clic derecho en `Compilar-en-Windows.bat` → *Ejecutar como administrador*. Compila e instala `Fleut.vst3` en `C:\Program Files\Common Files\VST3\`. La primera vez descarga JUCE y tarda unos minutos.

**A mano**, desde la carpeta del proyecto:

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target JugueteriaSynth_VST3
```

El resultado queda en `build\JugueteriaSynth_artefacts\Release\VST3\Fleut.vst3`. Copiá esa carpeta a `C:\Program Files\Common Files\VST3\`.

En FL Studio: **Options → Manage plugins → Find installed plugins**. Aparece como *Fleut* en el selector de instrumentos.

> Un VST3 no es un solo archivo `.vst`: `Fleut.vst3` es una carpeta (un "bundle") con el plugin adentro. FL Studio lo lee así.

También se genera una versión **Standalone** (`--target JugueteriaSynth_Standalone`) para probarlo sin FL Studio.

## Compilar sin instalar nada (GitHub Actions)

Subí esta carpeta a un repositorio de GitHub: el workflow `.github/workflows/build.yml` compila el VST3 para Windows solo. Lo descargás desde **Actions → (última ejecución) → Artifacts → Fleut-VST3-Windows**.

## Estructura

```
Source/SoundLibrary.h      recetas de los sonidos (agregar uno = agregar una fila)
Source/ToyEngine.h         voces, efecto Juguete, eco
Source/PluginProcessor.*   parámetros y cadena de audio
Source/ToyLookAndFeel.h    paleta, relieve 3D (drawRaised / drawInset), perillas, botones, teclas
Source/Grime.h             capa de mugre: manchas, goteras, polvo, rayones, viñeta
Source/Pages.h             Biblioteca, perillas, teclado, Estudio
Source/DrawPage.h          pestaña Dibujo
Source/Mascot.h            la flor y su vitrina
Source/PluginEditor.*      ventana principal (toldo, cartel, pestañas, piso)
```

(El destino de CMake sigue llamándose `JugueteriaSynth` por dentro; el plugin que ves en FL Studio se llama Fleut.)

Cadena de audio: sintetizador → Juguete → Brillo (filtro) → Eco → Salón → Volumen.

## Notas

- El dibujo se toca con un temporizador de la interfaz, así que el ritmo puede tener pequeñas imprecisiones y no sigue el tempo de FL Studio. Hacerlo en el hilo de audio, sincronizado con el host, es un buen próximo paso.
- El dibujo todavía no se guarda dentro del proyecto de FL.
- Si FL Studio captura las teclas de la computadora, usá el mouse en el teclado en pantalla o un teclado MIDI.
