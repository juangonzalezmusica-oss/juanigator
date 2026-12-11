#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/ParamValues.h"

// Identificadores de parámetros. No cambiarlos una vez publicado el plugin:
// las sesiones guardadas de Ableton dependen de ellos.
namespace PID
{
    // Global
    inline constexpr auto inGain       = "inGain";
    inline constexpr auto outGain      = "outGain";
    inline constexpr auto printWetOnly = "printWetOnly";

    // 1. Reverse Reverb
    inline constexpr auto rrOn       = "rrOn";
    inline constexpr auto rrDecay    = "rrDecay";
    inline constexpr auto rrPreDelay = "rrPreDelay";
    inline constexpr auto rrLowCut   = "rrLowCut";
    inline constexpr auto rrHighCut  = "rrHighCut";

    // 2. Reverse Delay
    inline constexpr auto dlOn       = "dlOn";
    inline constexpr auto dlRate     = "dlRate";
    inline constexpr auto dlFeedback = "dlFeedback";
    inline constexpr auto dlLowCut   = "dlLowCut";
    inline constexpr auto dlHighCut  = "dlHighCut";
    inline constexpr auto dlPingPong = "dlPingPong";

    // 3. Lo-Fi
    inline constexpr auto lfOn      = "lfOn";
    inline constexpr auto tapeOn    = "tapeOn";
    inline constexpr auto tapeDrive = "tapeDrive";
    inline constexpr auto wobOn     = "wobOn";
    inline constexpr auto wobDepth  = "wobDepth";
    inline constexpr auto wobRate   = "wobRate";
    inline constexpr auto distOn    = "distOn";
    inline constexpr auto distDrive = "distDrive";
    inline constexpr auto distTone  = "distTone";
    inline constexpr auto choOn     = "choOn";
    inline constexpr auto choRate   = "choRate";
    inline constexpr auto choDepth  = "choDepth";
    inline constexpr auto lfMix     = "lfMix";

    // 4. Granular Atmos
    inline constexpr auto grOn      = "grOn";
    inline constexpr auto grSize    = "grSize";
    inline constexpr auto grDensity = "grDensity";
    inline constexpr auto grSpray   = "grSpray";
    inline constexpr auto grPitch   = "grPitch";
    inline constexpr auto grReverse = "grReverse";
    inline constexpr auto grSpace   = "grSpace";
    inline constexpr auto grFreeze  = "grFreeze";
    inline constexpr auto grMix     = "grMix";

    // 5. Bajo el mar
    inline constexpr auto uwOn    = "uwOn";
    inline constexpr auto uwSink  = "uwSink";
    inline constexpr auto uwWaves = "uwWaves";
    inline constexpr auto uwMix   = "uwMix";
}

namespace Params
{
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Lee los parámetros sin bloqueos (apto para el hilo de audio).
    class Reader
    {
    public:
        explicit Reader (juce::AudioProcessorValueTreeState&);
        ParamValues snapshot() const noexcept;

    private:
        std::vector<std::atomic<float>*> ptrs;
    };
}
