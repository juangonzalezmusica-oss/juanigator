#include "Granular.h"
#include <cmath>

using juce::MathConstants;

void GranularModule::FDN::prepare (double sr)
{
    static const double ms[N] { 31.3, 37.9, 41.7, 47.3, 53.1, 61.7, 67.9, 73.1 };
    for (int i = 0; i < N; ++i)
    {
        len[(size_t) i] = (int) (ms[i] * 1.6 * 0.001 * sr);
        lines[(size_t) i].assign ((size_t) len[(size_t) i], 0.0f);
    }
    clear();
}

void GranularModule::FDN::clear()
{
    for (int i = 0; i < N; ++i)
    {
        std::fill (lines[(size_t) i].begin(), lines[(size_t) i].end(), 0.0f);
        pos[(size_t) i] = 0;
        lp[(size_t) i] = 0.0f;
    }
}

void GranularModule::FDN::process (float inL, float inR, float feedback, float damp, float& outL, float& outR) noexcept
{
    float o[N];
    for (int i = 0; i < N; ++i)
    {
        const float v = lines[(size_t) i][(size_t) pos[(size_t) i]];
        lp[(size_t) i] = v + damp * (lp[(size_t) i] - v);   // amortiguación de agudos
        o[i] = lp[(size_t) i];
    }

    outL = 0.5f * (o[0] + o[2] + o[4] + o[6]);
    outR = 0.5f * (o[1] + o[3] + o[5] + o[7]);

    // Transformada de Hadamard rápida (mezcla todas las líneas sin perder energía).
    for (int h = 1; h < N; h <<= 1)
        for (int i = 0; i < N; i += h << 1)
            for (int j = i; j < i + h; ++j)
            {
                const float a = o[j], b = o[j + h];
                o[j] = a + b;
                o[j + h] = a - b;
            }

    const float norm = feedback * 0.35355339f; // 1/sqrt(8)
    for (int i = 0; i < N; ++i)
    {
        const float in = (i & 1) ? inR : inL;
        lines[(size_t) i][(size_t) pos[(size_t) i]] = in * 0.35f + o[i] * norm;
        if (++pos[(size_t) i] >= len[(size_t) i]) pos[(size_t) i] = 0;
    }
}

void GranularModule::prepare (double sampleRate, int)
{
    sr = sampleRate;
    buffer.assign ((size_t) (4.5 * sr), 0.0f);

    for (int i = 0; i <= windowSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * (float) i / (float) windowSize);

    fdn.prepare (sr);
    dryGain.reset (sr, 0.05);
    wetGain.reset (sr, 0.05);
    space.reset (sr, 0.1);
    reset();
}

void GranularModule::reset() noexcept
{
    std::fill (buffer.begin(), buffer.end(), 0.0f);
    writePos = 0;
    for (auto& g : grains) g.active = false;
    untilNextGrain = 0;
    fdn.clear();
}

float GranularModule::readBuffer (double pos) const noexcept
{
    const int size = (int) buffer.size();
    const int i0 = (int) pos;
    const float t = (float) (pos - i0);
    const int i1 = i0 + 1 >= size ? 0 : i0 + 1;
    return buffer[(size_t) i0] + t * (buffer[(size_t) i1] - buffer[(size_t) i0]);
}

void GranularModule::spawnGrain (const ParamValues& p, double rate) noexcept
{
    for (auto& g : grains)
    {
        if (g.active)
            continue;

        const int size = (int) buffer.size();
        g.length = juce::jmax (16, (int) (p.grSize * 0.001 * sr * (0.8 + 0.4 * random01())));
        const double detune = std::pow (2.0, (random01() - 0.5) * 0.1 / 12.0); // ±5 cents
        const bool reverse = random01() * 100.0f < p.grReverse;
        g.inc = rate * detune * (reverse ? -1.0 : 1.0);

        double back = random01() * p.grSpray * 0.001 * sr + 64.0;
        if (g.inc > 0)
            back += g.length * g.inc;   // que el grano no alcance la cabeza de escritura

        back = juce::jmin (back, (double) size - 2.0 - std::abs (g.inc) * g.length);
        double start = writePos - back;
        while (start < 0) start += size;
        g.pos = start;
        g.age = 0;

        const float pan = 0.5f + (random01() - 0.5f) * 0.9f;
        g.gainL = std::cos (pan * MathConstants<float>::halfPi);
        g.gainR = std::sin (pan * MathConstants<float>::halfPi);
        g.active = true;
        return;
    }
}

void GranularModule::process (juce::AudioBuffer<float>& io, int n, const ParamValues& p, float dry, float wet) noexcept
{
    dryGain.setTargetValue (dry);
    wetGain.setTargetValue (wet);
    space.setTargetValue (p.grSpace * 0.01f);

    const double rate = std::pow (2.0, p.grPitch / 12.0);
    const double interval = sr / juce::jmax (0.5f, p.grDensity);
    const float overlap = p.grDensity * p.grSize * 0.001f;
    const float norm = 1.0f / std::sqrt (juce::jmax (1.0f, overlap));
    const int size = (int) buffer.size();
    const float damp = 0.35f;

    float* L = io.getWritePointer (0);
    float* R = io.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        const float xL = L[i], xR = R[i];

        if (! p.grFreeze)
        {
            buffer[(size_t) writePos] = 0.5f * (xL + xR);
            if (++writePos >= size) writePos = 0;
        }

        untilNextGrain -= 1.0;
        if (untilNextGrain <= 0.0)
        {
            spawnGrain (p, rate);
            untilNextGrain += interval * (0.7 + 0.6 * random01());
        }

        float gl = 0.0f, gr = 0.0f;
        for (auto& g : grains)
        {
            if (! g.active)
                continue;

            const float w = window[(size_t) ((g.age * windowSize) / g.length)];
            const float s = readBuffer (g.pos) * w;
            gl += s * g.gainL;
            gr += s * g.gainR;

            g.pos += g.inc;
            if (g.pos >= size) g.pos -= size;
            else if (g.pos < 0) g.pos += size;

            if (++g.age >= g.length)
                g.active = false;
        }

        gl *= norm;
        gr *= norm;

        const float sp = space.getNextValue();
        float rl, rr;
        fdn.process (gl, gr, 0.70f + 0.27f * sp, damp, rl, rr);

        const float wetL = gl * (1.0f - 0.5f * sp) + rl * sp * 0.8f;
        const float wetR = gr * (1.0f - 0.5f * sp) + rr * sp * 0.8f;
        const float dg = dryGain.getNextValue(), wg = wetGain.getNextValue();

        L[i] = xL * dg + wetL * wg;
        R[i] = xR * dg + wetR * wg;
    }
}
