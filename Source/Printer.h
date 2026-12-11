#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/ParamValues.h"

/*  Render offline del audio capturado ("print").

    El archivo resultante empieza SIEMPRE en el inicio de un compás, con el swell del
    reverse ya incluido antes de la primera palabra. Así basta con soltarlo en ese compás
    de Ableton (con la cuadrícula activada) para que quede perfectamente alineado.
*/
namespace Printer
{
    struct CaptureInfo
    {
        double sampleRate = 48000;
        double startPpq = 0;       // posición (en negras) donde empezó la captura
        double bpm = 120;
        int timeSigNum = 4, timeSigDen = 4;
    };

    struct Result
    {
        bool ok = false;
        juce::File file;
        int startBar = 1;          // compás de Ableton donde colocar el archivo
        bool truncatedAtSongStart = false;
        juce::String error;
    };

    // Procesa el audio con la cadena completa y devuelve el audio alineado a compás.
    // outStartBar: compás (1 = inicio de la canción) en el que empieza el resultado.
    juce::AudioBuffer<float> render (const juce::AudioBuffer<float>& captured, int numCaptured,
                                     const CaptureInfo&, const ParamValues&,
                                     int& outStartBar, bool& outTruncated);

    // Render + escritura de WAV de 24 bits en la carpeta indicada.
    Result renderToFile (const juce::AudioBuffer<float>& captured, int numCaptured,
                         const CaptureInfo&, const ParamValues&, const juce::File& folder);

    juce::File defaultFolder();
}
