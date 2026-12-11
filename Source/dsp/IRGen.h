#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// Generadores de respuestas al impulso "hacia delante" (h[0] = instante del sonido original).
// El módulo reverse las invierte en el tiempo.
namespace IRGen
{
    struct ReverbSettings
    {
        double sampleRate = 48000;
        float decaySeconds = 2.5f;   // tiempo hasta -60 dB
        float preDelayMs = 20.0f;
        float lowCutHz = 200.0f, highCutHz = 9000.0f;
    };

    struct DelaySettings
    {
        double sampleRate = 48000;
        int delaySamples = 24000;
        float feedback = 0.45f;      // 0..0.95
        float lowCutHz = 250.0f, highCutHz = 6000.0f;
        bool pingPong = true;
    };

    // Reverb estéreo sintética (ruido decorrelado con caída exponencial y agudos que caen antes).
    juce::AudioBuffer<float> reverb (const ReverbSettings&, int maxLength);

    // Delay con realimentación filtrada (cada repetición se filtra otra vez, como un delay real).
    juce::AudioBuffer<float> delay (const DelaySettings&, int maxLength);
}
