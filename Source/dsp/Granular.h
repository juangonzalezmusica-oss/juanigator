#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "ParamValues.h"
#include <array>

// Motor granular + reverb FDN para texturas atmosféricas.
class GranularModule
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;
    void process (juce::AudioBuffer<float>& buffer, int numSamples, const ParamValues&, float dry, float wet) noexcept;

private:
    struct Grain
    {
        bool active = false;
        double pos = 0, inc = 1;
        int length = 0, age = 0;
        float gainL = 0, gainR = 0;
    };

    // Reverb de red de retardos realimentada (8 líneas, matriz de Hadamard).
    struct FDN
    {
        static constexpr int N = 8;
        std::array<std::vector<float>, N> lines;
        std::array<int, N> pos {}, len {};
        std::array<float, N> lp {};
        void prepare (double sr);
        void clear();
        void process (float inL, float inR, float feedback, float damp, float& outL, float& outR) noexcept;
    };

    float random01() noexcept
    {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return (float) ((double) rng / 4294967296.0);
    }

    void spawnGrain (const ParamValues&, double rate) noexcept;
    float readBuffer (double pos) const noexcept;

    static constexpr int maxGrains = 64;
    static constexpr int windowSize = 2048;

    double sr = 48000;
    std::vector<float> buffer;
    int writePos = 0;
    std::array<Grain, maxGrains> grains;
    std::array<float, windowSize + 1> window {};
    double untilNextGrain = 0;
    uint32_t rng = 12345u;
    FDN fdn;
    juce::SmoothedValue<float> dryGain, wetGain, space;
};
