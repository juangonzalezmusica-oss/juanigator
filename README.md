# Juanigator

Plugin de efectos (VST3 + Audio Unit) para Ableton Live y cualquier DAW, con 4 módulos independientes:

| # | Módulo | Qué hace | Controles |
|---|--------|----------|-----------|
| 1 | **Reverse Reverb** | Swell de reverb que entra en la voz, en tiempo real | Decay, Pre-delay, Low cut, High cut, Mix |
| 2 | **Reverse Delay** | Repeticiones que crecen hacia la palabra (delay + print + reverse) | Rate (sincronizado al tempo), Feedback, Ping-pong, Low/High cut, Mix |
| 3 | **Lo-Fi** | Cinta, wobble, distorsión y chorus, cada uno con su ON | Drive, Depth/Rate, Drive/Tone, Rate/Depth, Mix |
| 4 | **Granular Atmos** | Nube granular con reverb para texturas atmosféricas | Size, Density, Spray, Pitch, Reverse, Space, Freeze, Mix |

Orden de la cadena: `IN → Reverse Reverb → Reverse Delay → Lo-Fi → Granular → OUT`.

## Cómo funciona el reverse en tiempo real

Hacer un reverse reverb a mano consiste en invertir la voz, ponerle reverb, printear y volver a invertir. Matemáticamente equivale a aplicar la reverb **invertida en el tiempo**, y eso necesita "ver el futuro". Por eso los módulos 1 y 2 añaden **4 segundos de latencia** cuando están encendidos.

- **Ableton compensa esa latencia automáticamente** al reproducir: todo suena en su sitio.
- **No dejes estos módulos encendidos mientras grabas**: oirías la pista con retraso.

## CAPTURE (printear a audio)

1. Inserta Juanigator en la pista de la voz y ajusta los efectos.
2. Pulsa **● CAPTURE**.
3. Dale al **PLAY** en Ableton y deja sonar la parte.
4. Para el transporte o pulsa **STOP**. El plugin renderiza un WAV.
5. **Arrastra el WAV** desde la zona verde a una pista de audio y suéltalo en el **compás que indica** el plugin (con la cuadrícula activada). El swell ya va incluido antes de la primera palabra.

- Con **SOLO EFECTO** activado, el WAV lleva solo los efectos sin la voz seca, ideal para ponerlo en una pista aparte.
- Los archivos se guardan en `~/Music/Juanigator Prints` (botón **FINDER**).
- La captura dura como máximo 3 minutos. Supone tempo constante y que el compás 1 es el inicio de la canción.

## Instalar (Mac)

Cada vez que se sube código a GitHub, GitHub Actions compila el plugin para Mac (Apple Silicon e Intel), pasa los tests y `pluginval`/`auval`, y publica `Juanigator-Mac.zip` en la pestaña **Releases**. Dentro del zip, `LEEME.txt` explica la instalación.

## Desarrollo

Requisitos: CMake ≥ 3.22 y un compilador C++20 (en Mac, Xcode). JUCE 8 se descarga solo.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DJGTR_BUILD_TESTS=ON
cmake --build build --config Release -j 8
./build/JuanigatorTests_artefacts/Release/JuanigatorTests
```

Estructura:

```
Source/
  PluginProcessor.*   Conexión con el DAW, hilo de trabajo, captura
  PluginEditor.*      Interfaz
  Params.*            Parámetros (IDs: no cambiarlos, las sesiones dependen de ellos)
  Printer.*           Render offline del CAPTURE a WAV alineado a compás
  dsp/
    Convolver.*       Convolución particionada FFT sin bloqueos (base del reverse)
    IRGen.*           Genera las respuestas al impulso de reverb y delay
    ReverseModule.h   Reverse en tiempo real con anticipación
    Lofi.*            Cinta, distorsión (oversampling x2), wobble, chorus
    Granular.*        Motor granular y reverb FDN
    Engine.*          Cadena completa (la usan el plugin y el render)
tests/                Tests de DSP
```

## Licencia de JUCE

Usa JUCE 8. Para venderlo, revisa las condiciones de la licencia de JUCE (https://juce.com/get-juce): la licencia gratuita tiene límite de facturación.
