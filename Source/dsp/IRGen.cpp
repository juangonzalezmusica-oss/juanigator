#include "IRGen.h"
#include <cmath>

namespace IRGen
{
namespace
{
    // Biquad simple (RBJ), Butterworth de 2º orden.
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

        void setLowPass (double sr, double fc)  { set (sr, fc, false); }
        void setHighPass (double sr, double fc) { set (sr, fc, true); }

        void set (double sr, double fc, bool high)
        {
            fc = juce::jlimit (5.0, sr * 0.45, fc);
            const double w = juce::MathConstants<double>::twoPi * fc / sr;
            const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * 0.7071067811865476);
            const double a0 = 1.0 + alpha;

            if (high)
            {
                b0 = (1.0 + cw) * 0.5 / a0; b1 = -(1.0 + cw) / a0; b2 = b0;
            }
            else
            {
                b0 = (1.0 - cw) * 0.5 / a0; b1 = (1.0 - cw) / a0; b2 = b0;
            }

            a1 = -2.0 * cw / a0;
            a2 = (1.0 - alpha) / a0;
        }

        float process (float x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return (float) y;
        }
    };

    struct Rng
    {
        uint32_t s;
        explicit Rng (uint32_t seed) : s (seed ? seed : 1u) {}
        float next() noexcept // -1..1
        {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            return (float) ((double) s / 2147483648.0 - 1.0);
        }
    };

    void fadeOutTail (juce::AudioBuffer<float>& b, int fadeLen)
    {
        const int n = b.getNumSamples();
        fadeLen = juce::jmin (fadeLen, n);

        for (int ch = 0; ch < b.getNumChannels(); ++ch)
        {
            auto* d = b.getWritePointer (ch);
            for (int i = 0; i < fadeLen; ++i)
            {
                const float g = 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) (i + 1) / (float) fadeLen);
                d[n - fadeLen + i] *= g;
            }
        }
    }
}

juce::AudioBuffer<float> reverb (const ReverbSettings& s, int maxLength)
{
    const double sr = s.sampleRate;
    const int pre = (int) std::round (s.preDelayMs * 0.001 * sr);
    const int tail = (int) std::round (s.decaySeconds * sr);
    const int len = juce::jlimit (1, juce::jmax (1, maxLength), pre + tail);

    juce::AudioBuffer<float> b (2, len);
    b.clear();

    const double highDecay = s.decaySeconds * 0.45;   // los agudos se apagan antes (damping)
    const double kLow  = -6.907755 / (s.decaySeconds * sr);
    const double kHigh = -6.907755 / (highDecay * sr);
    const int attack = juce::jmax (1, (int) (0.004 * sr));
    const float lpCoef = (float) std::exp (-juce::MathConstants<double>::twoPi * 2500.0 / sr);

    for (int ch = 0; ch < 2; ++ch)
    {
        Rng rng (0x9E3779B9u + (uint32_t) ch * 7919u);
        float lp = 0.0f;
        auto* d = b.getWritePointer (ch);

        for (int i = pre; i < len; ++i)
        {
            const int t = i - pre;
            const float noise = rng.next();
            lp = noise + lpCoef * (lp - noise);
            const float high = noise - lp;
            float v = lp * (float) std::exp (kLow * t) + high * (float) std::exp (kHigh * t);

            if (t < attack)
                v *= (float) t / (float) attack;

            d[i] = v;
        }

        Biquad hp1, hp2, lp1;
        hp1.setHighPass (sr, s.lowCutHz);
        hp2.setHighPass (sr, s.lowCutHz);
        lp1.setLowPass (sr, s.highCutHz);

        for (int i = 0; i < len; ++i)
            d[i] = lp1.process (hp2.process (hp1.process (d[i])));
    }

    fadeOutTail (b, juce::jmax (1, (len - pre) / 10));

    // Normaliza la energía para que el nivel no dependa del decay ni de los filtros.
    double energy = 0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < len; ++i)
            energy += (double) b.getSample (ch, i) * b.getSample (ch, i);

    energy *= 0.5;
    if (energy > 1.0e-12)
        b.applyGain ((float) std::sqrt (0.35 / energy));

    return b;
}

juce::AudioBuffer<float> delay (const DelaySettings& s, int maxLength)
{
    const int T = juce::jmax (1, s.delaySamples);
    const float fb = juce::jlimit (0.0f, 0.95f, s.feedback);

    // Duración hasta que las repeticiones caen por debajo de -70 dB.
    int echoes = 1;
    if (fb > 0.0005f)
        echoes = juce::jlimit (1, 400, 1 + (int) std::ceil (std::log (0.0003) / std::log ((double) fb)));

    const int wanted = T * echoes + T / 2 + 64;
    const int len = juce::jlimit (1, juce::jmax (1, maxLength), wanted);
    const bool truncated = wanted > maxLength;

    juce::AudioBuffer<float> b (2, len);
    b.clear();

    if (T >= len)
        return b;

    // Simulación de un delay con realimentación: y = F(x[n-T] + fb * y[n-T]).
    std::vector<float> y ((size_t) len, 0.0f);
    Biquad hp, lp;
    hp.setHighPass (s.sampleRate, s.lowCutHz);
    lp.setLowPass (s.sampleRate, s.highCutHz);

    for (int n = T; n < len; ++n)
    {
        const float in = (n == T ? 1.0f : 0.0f) + fb * y[(size_t) (n - T)];
        y[(size_t) n] = lp.process (hp.process (in));
    }

    auto* L = b.getWritePointer (0);
    auto* R = b.getWritePointer (1);

    for (int n = 0; n < len; ++n)
    {
        const float v = y[(size_t) n];

        if (s.pingPong)
        {
            // Repeticiones impares a la izquierda, pares a la derecha.
            const int echoIndex = (n + T / 4) / T;   // margen para la cola de los filtros
            (echoIndex % 2 == 1 ? L : R)[n] = v;
        }
        else
        {
            L[n] = R[n] = v;
        }
    }

    if (truncated)
        fadeOutTail (b, juce::jmax (1, len / 10));

    return b;
}
}
