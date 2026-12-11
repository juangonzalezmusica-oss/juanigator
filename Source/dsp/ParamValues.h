#pragma once

#include <juce_core/juce_core.h>

// Divisiones de tempo del delay (en negras).
inline const juce::StringArray& delayRateNames()
{
    static const juce::StringArray names { "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8",
                                           "1/8D", "1/4T", "1/4", "1/4D", "1/2", "1/1" };
    return names;
}

inline double delayRateQuarters (int index)
{
    static const double q[] { 0.125, 1.0 / 6.0, 0.25, 0.375, 1.0 / 3.0, 0.5,
                              0.75, 2.0 / 3.0, 1.0, 1.5, 2.0, 4.0 };
    return q[juce::jlimit (0, (int) std::size (q) - 1, index)];
}

// Copia instantánea de todos los parámetros (valores "planos" para el DSP).
struct ParamValues
{
    float inGainDb = 0, outGainDb = 0;
    bool printWetOnly = true;

    bool rrOn = false;
    float rrDecay = 2.5f, rrPreDelayMs = 20, rrLowCut = 200, rrHighCut = 9000;
    float rrMix = 100;   // fijo al 100 % (sin control en el plugin)

    bool dlOn = false;
    int dlRate = 8;
    float dlFeedback = 45, dlLowCut = 250, dlHighCut = 6000;
    bool dlPingPong = true;
    float dlMix = 100;   // fijo al 100 % (sin control en el plugin)

    bool lfOn = false;
    bool tapeOn = true;  float tapeDrive = 40;
    bool wobOn = true;   float wobDepth = 30, wobRate = 0.8f;
    bool distOn = false; float distDrive = 30, distTone = 60;
    bool choOn = false;  float choRate = 0.6f, choDepth = 40;
    float lfMix = 100;

    bool grOn = false;
    float grSize = 150, grDensity = 15, grSpray = 300, grPitch = 0, grReverse = 30, grSpace = 70;
    bool grFreeze = false;
    float grMix = 50;

    bool uwOn = false;
    float uwSink = 60, uwWaves = 40, uwMix = 100;
};

namespace Params
{
    // Valores máximos que determinan la latencia (anticipación) de los módulos reverse.
    inline constexpr double reverseLookaheadSeconds = 4.0;
    inline constexpr float  rrDecayMax              = 3.5f;
    inline constexpr float  rrPreDelayMaxMs         = 250.0f;
}
