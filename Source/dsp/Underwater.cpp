#include "Underwater.h"

using juce::MathConstants;

float UnderwaterModule::Line::read (float d) const noexcept
{
    const int size = (int) buf.size();
    float rp = (float) pos - 1.0f - d;
    while (rp < 0.0f) rp += (float) size;
    const int i0 = (int) rp;
    const int i1 = (i0 + 1) % size;
    const float t = rp - (float) i0;
    return buf[(size_t) i0] + t * (buf[(size_t) i1] - buf[(size_t) i0]);
}

void UnderwaterModule::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    dry.setSize (2, maxBlock);
    for (auto& l : line)
        l.setSize ((int) (0.03 * sr) + 8);
    reverb.setSampleRate (sr);
    sSink.reset (sr, 0.08);
    sWaves.reset (sr, 0.08);
    reset();
}

void UnderwaterModule::reset() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        line[ch].clear();
        svf[ch] = {};
        fbState[ch] = 0.0f;
    }
    reverb.reset();
    lfoPhase = bubblePhase = 0.0;
}

void UnderwaterModule::process (juce::AudioBuffer<float>& b, int n, const ParamValues& p, float dryGain, float wetGain) noexcept
{
    sSink.setTargetValue (juce::jlimit (0.0f, 1.0f, p.uwSink * 0.01f));
    sWaves.setTargetValue (juce::jlimit (0.0f, 1.0f, p.uwWaves * 0.01f));

    for (int ch = 0; ch < 2; ++ch)
        dry.copyFrom (ch, 0, b, ch, 0, n);

    // Reverb: parámetros por bloque (la clase ya suaviza internamente)
    {
        const float s = sSink.getTargetValue();
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.55f + 0.42f * s;
        rp.damping = 0.55f + 0.3f * s;
        rp.wetLevel = 0.12f + 0.38f * s;
        rp.dryLevel = 1.0f - 0.35f * s;
        rp.width = 1.0f;
        reverb.setParameters (rp);
    }

    float* L = b.getWritePointer (0);
    float* R = b.getWritePointer (1);
    const float nyq = (float) sr * 0.45f;

    for (int i = 0; i < n; ++i)
    {
        const float s = sSink.getNextValue();
        const float w = sWaves.getNextValue();

        // LFOs: ola lenta + burbujeo rápido
        const double rate = 0.06 + 1.1 * (double) w;
        lfoPhase += rate / sr;
        if (lfoPhase >= 1.0) lfoPhase -= 1.0;
        bubblePhase += (3.0 + 5.0 * (double) w) / sr;
        if (bubblePhase >= 1.0) bubblePhase -= 1.0;
        const float lfoL = (float) std::sin (MathConstants<double>::twoPi * lfoPhase);
        const float lfoR = (float) std::sin (MathConstants<double>::twoPi * (lfoPhase + 0.25));
        const float bub = (float) std::sin (MathConstants<double>::twoPi * bubblePhase);

        // Vibrato / flanger
        const float baseMs = 3.0f + 2.0f * s;
        const float depthMs = (0.2f + 3.2f * w) * s + 0.25f * w * s * bub;
        const float fb = 0.45f * s;

        // Filtro: se cierra con HUNDIR y respira con OLAS
        const float baseCut = 20000.0f * std::pow (280.0f / 20000.0f, std::pow (s, 0.85f));
        const float k = 1.0f / (0.7f + 3.6f * s);   // 1/Q

        float* io[2] { L + i, R + i };
        const float lfos[2] { lfoL, lfoR };
        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = *io[ch];
            line[ch].push (x + fbState[ch] * fb);
            const float d = (baseMs + depthMs * lfos[ch]) * 0.001f * (float) sr;
            const float v = line[ch].read (juce::jmax (1.0f, d));
            fbState[ch] = v;
            const float voiced = x + (v - x) * juce::jmin (1.0f, s * 1.5f);   // con poco HUNDIR, casi seco

            const float cut = juce::jlimit (60.0f, nyq, baseCut * std::exp2 (lfos[ch] * w * 0.9f * s));
            const float g = std::tan (MathConstants<float>::pi * cut / (float) sr);
            *io[ch] = svf[ch].lowpass (voiced, g, k);
        }

        // Paneo que va y viene con las olas
        const float pan = 0.45f * w * lfoL;
        const float gl = std::sqrt (0.5f * (1.0f - pan)), gr = std::sqrt (0.5f * (1.0f + pan));
        const float makeup = juce::Decibels::decibelsToGain (5.0f * s);
        L[i] *= gl * 1.4142f * makeup;
        R[i] *= gr * 1.4142f * makeup;
    }

    reverb.processStereo (L, R, n);

    for (int ch = 0; ch < 2; ++ch)
    {
        auto* out = b.getWritePointer (ch);
        const auto* d = dry.getReadPointer (ch);
        for (int i = 0; i < n; ++i)
            out[i] = d[i] * dryGain + out[i] * wetGain;
    }
}
