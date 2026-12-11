#pragma once

#include "Convolver.h"

/*  Efecto "reverse" en tiempo real con anticipación (lookahead).

    Hacer reverse reverb a mano = invertir la voz, poner reverb, printear y volver a invertir.
    Matemáticamente eso equivale a convolucionar la voz con la respuesta al impulso
    INVERTIDA en el tiempo. Como eso necesita audio "del futuro", el módulo retrasa todo
    `lookahead` muestras y se lo comunica al host (Ableton compensa la latencia).
    El mismo truco sirve para el reverse delay: solo cambia la respuesta al impulso.
*/
class ReverseModule
{
public:
    void prepare (double sampleRate, int maxBlock, double lookaheadSeconds)
    {
        const int block = sampleRate > 50000.0 ? 2048 : 1024;
        lookahead = juce::jmax (block + 1, (int) std::round (lookaheadSeconds * sampleRate));
        maxEffectLength = lookahead - block;   // duración máxima de la IR hacia delante
        conv.prepare (2, block, maxEffectLength + 1);

        dryLine.setSize (2, lookahead);
        wet.setSize (2, maxBlock);
        dryGain.reset (sampleRate, 0.05);
        wetGain.reset (sampleRate, 0.05);
        reset();
    }

    void reset() noexcept
    {
        conv.reset();
        dryLine.clear();
        linePos = 0;
    }

    int getLatency() const noexcept        { return lookahead; }
    int getMaxEffectLength() const noexcept { return maxEffectLength; }

    // Convierte una IR normal (h[0] = sonido original) en la IR que usa el convolver.
    std::unique_ptr<PartitionedConvolver::IR> buildIR (const juce::AudioBuffer<float>& h) const
    {
        const int base = maxEffectLength;   // = lookahead - latencia del convolver
        juce::AudioBuffer<float> g (h.getNumChannels(), base + 1);
        g.clear();
        const int len = juce::jmin (h.getNumSamples(), base + 1);

        for (int ch = 0; ch < h.getNumChannels(); ++ch)
        {
            const float* src = h.getReadPointer (ch);
            float* dst = g.getWritePointer (ch);
            for (int t = 0; t < len; ++t)
                dst[base - t] = src[t];
        }

        return conv.makeIR (g);
    }

    void setIR (std::unique_ptr<PartitionedConvolver::IR> ir, bool immediate)
    {
        if (immediate) conv.setIRImmediate (std::move (ir));
        else           conv.setIR (std::move (ir));
    }

    void collectGarbage() { conv.collectGarbage(); }

    // buffer: 2 canales. dry/wet: ganancias lineales.
    void process (juce::AudioBuffer<float>& buffer, int numSamples, float dry, float wetLevel) noexcept
    {
        dryGain.setTargetValue (dry);
        wetGain.setTargetValue (wetLevel);

        for (int ch = 0; ch < 2; ++ch)
            wet.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        conv.process (wet.getArrayOfWritePointers(), numSamples);

        float* L = buffer.getWritePointer (0);
        float* R = buffer.getWritePointer (1);
        float* dL = dryLine.getWritePointer (0);
        float* dR = dryLine.getWritePointer (1);
        const float* wL = wet.getReadPointer (0);
        const float* wR = wet.getReadPointer (1);

        for (int i = 0; i < numSamples; ++i)
        {
            const float g = dryGain.getNextValue();
            const float w = wetGain.getNextValue();
            const float oL = dL[linePos], oR = dR[linePos];
            dL[linePos] = L[i];
            dR[linePos] = R[i];
            if (++linePos >= lookahead) linePos = 0;

            L[i] = oL * g + wL[i] * w;
            R[i] = oR * g + wR[i] * w;
        }
    }

private:
    PartitionedConvolver conv;
    juce::AudioBuffer<float> dryLine, wet;
    int lookahead = 0, maxEffectLength = 0, linePos = 0;
    juce::SmoothedValue<float> dryGain, wetGain;
};
