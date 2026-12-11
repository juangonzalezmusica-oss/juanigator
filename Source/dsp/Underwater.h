#pragma once

#include <juce_dsp/juce_dsp.h>
#include "ParamValues.h"

/*  Módulo 5 "BAJO EL MAR": un macro-efecto (estilo Transit) con solo 3 controles.

    HUNDIR (0..100 %) mueve a la vez:
        - filtro paso-bajo resonante que se cierra (el sonido "se mete bajo el agua"),
        - vibrato/flanger con realimentación (burbujeo metálico),
        - reverb cada vez más grande y húmeda,
        - ganancia de compensación.
    OLAS (0..100 %) controla la velocidad y la profundidad del movimiento
        (barrido del filtro, vibrato y paneo estéreo).
    MIX mezcla seco/efecto.
*/
class UnderwaterModule
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;
    void process (juce::AudioBuffer<float>& buffer, int numSamples, const ParamValues&, float dryGain, float wetGain) noexcept;

private:
    struct Line
    {
        std::vector<float> buf;
        int pos = 0;
        void setSize (int n) { buf.assign ((size_t) n, 0.0f); pos = 0; }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); pos = 0; }
        void push (float x) noexcept { buf[(size_t) pos] = x; if (++pos >= (int) buf.size()) pos = 0; }
        float read (float delaySamples) const noexcept;   // interpolación lineal
    };

    // Filtro de estado variable (TPT), estable con modulación rápida.
    struct SVF
    {
        float ic1 = 0, ic2 = 0;
        float lowpass (float x, float g, float k) noexcept
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + g * a1 * v3;
            const float v2 = ic2 + g * v1;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return v2;
        }
    };

    double sr = 48000;
    juce::AudioBuffer<float> dry;
    Line line[2];
    SVF svf[2];
    float fbState[2] {};
    double lfoPhase = 0, bubblePhase = 0;
    juce::Reverb reverb;
    juce::SmoothedValue<float> sSink, sWaves;
};
