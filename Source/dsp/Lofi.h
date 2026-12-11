#pragma once

#include <juce_dsp/juce_dsp.h>
#include "ParamValues.h"

// Módulo Lo-Fi: cinta (saturación) -> distorsión -> wobble (wow/flutter) -> chorus.
// La saturación y la distorsión trabajan con oversampling x2 para evitar aliasing.
class LofiModule
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;
    void process (juce::AudioBuffer<float>& buffer, int numSamples, const ParamValues&) noexcept;

private:
    struct OnePole
    {
        float z = 0.0f, a = 0.0f;
        void setCutoff (double sr, double fc) { a = (float) std::exp (-juce::MathConstants<double>::twoPi * fc / sr); }
        float process (float x) noexcept { z = x + a * (z - x); return z; }
    };

    struct DelayLine
    {
        std::vector<float> buf;
        int pos = 0;
        void setSize (int n) { buf.assign ((size_t) n, 0.0f); pos = 0; }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); pos = 0; }
        void push (float x) noexcept { buf[(size_t) pos] = x; if (++pos >= (int) buf.size()) pos = 0; }
        float read (float delay) const noexcept; // interpolación Hermite
    };

    double sr = 48000;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::AudioBuffer<float> dry;

    OnePole tapeTone[2], distTone[2];
    DelayLine wobLine[2], choLine[2];
    double wowPhase = 0, flutterPhase = 0, choPhase = 0;
    float drift = 0, driftTarget = 0;
    int driftCounter = 0;
    uint32_t rng = 22222u;

    juce::SmoothedValue<float> sTape, sDist, sWob, sCho, sMix;
};
