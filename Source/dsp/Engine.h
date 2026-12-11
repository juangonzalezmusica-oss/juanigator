#pragma once

#include "ReverseModule.h"
#include "Lofi.h"
#include "Granular.h"
#include "Underwater.h"
#include "ParamValues.h"

/*  Cadena completa: IN -> Reverse Reverb -> Reverse Delay -> Lo-Fi -> Granular -> Bajo el mar -> OUT

    Se usa igual en tiempo real (plugin) y offline (render del CAPTURE).
    Los módulos apagados no consumen CPU.
*/
class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize);

    // Hilo de audio. buffer debe tener 2 canales.
    void process (juce::AudioBuffer<float>& buffer, const ParamValues&, double bpm, bool wetOnly) noexcept;

    // Latencia total según los módulos encendidos.
    int getLatency (const ParamValues&) const noexcept;
    int getReverseLatency() const noexcept { return rr.getLatency(); }

    // Regenera las respuestas al impulso si cambiaron los parámetros o el tempo.
    // Hilo de trabajo (o síncrono con immediate = true antes de procesar offline).
    void updateIRs (const ParamValues&, double bpm, bool immediate);
    void collectGarbage();

    static float dryGainFor (float mixPercent) noexcept { return juce::jmin (1.0f, 2.0f * (1.0f - mixPercent * 0.01f)); }
    static float wetGainFor (float mixPercent) noexcept { return juce::jmin (1.0f, 2.0f * mixPercent * 0.01f); }

private:
    void processChunk (juce::AudioBuffer<float>& chunk, int n, const ParamValues&, bool wetOnly) noexcept;

    double sr = 48000;
    int maxBlock = 512;
    ReverseModule rr, dl;
    LofiModule lofi;
    GranularModule gr;
    UnderwaterModule uw;
    bool rrWasOn = false, dlWasOn = false, lfWasOn = false, grWasOn = false, uwWasOn = false;

    juce::SmoothedValue<float> inGain, outGain;

    // Claves para saber si hay que regenerar (solo hilo de trabajo).
    struct RRKey { float decay = -1, pre = -1, lo = -1, hi = -1; bool operator== (const RRKey&) const = default; } rrKey;
    struct DLKey { int delay = -1; float fb = -1, lo = -1, hi = -1; bool pp = false; bool operator== (const DLKey&) const = default; } dlKey;
};
