#include "Lofi.h"

using juce::MathConstants;

float LofiModule::DelayLine::read (float delay) const noexcept
{
    const int size = (int) buf.size();
    const float rp = (float) pos - 1.0f - delay;
    float fl = std::floor (rp);
    const float t = rp - fl;
    int i1 = (int) fl;
    while (i1 < 0) i1 += size;
    const int i0 = i1 == 0 ? size - 1 : i1 - 1;
    const int i2 = (i1 + 1) % size;
    const int i3 = (i1 + 2) % size;
    const float y0 = buf[(size_t) i0], y1 = buf[(size_t) i1], y2 = buf[(size_t) i2], y3 = buf[(size_t) i3];
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
}

void LofiModule::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    os = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    os->initProcessing ((size_t) maxBlock);
    dry.setSize (2, maxBlock);

    const int lineLen = (int) (0.06 * sr) + 8;
    for (int ch = 0; ch < 2; ++ch)
    {
        wobLine[ch].setSize (lineLen);
        choLine[ch].setSize (lineLen);
    }

    for (auto* s : { &sTape, &sDist, &sWob, &sCho, &sMix })
        s->reset (sr, 0.05);

    reset();
}

void LofiModule::reset() noexcept
{
    if (os) os->reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        tapeTone[ch].z = distTone[ch].z = 0.0f;
        wobLine[ch].clear();
        choLine[ch].clear();
    }
    drift = driftTarget = 0.0f;
}

void LofiModule::process (juce::AudioBuffer<float>& buffer, int n, const ParamValues& p) noexcept
{
    sTape.setTargetValue (p.tapeOn ? p.tapeDrive * 0.01f : 0.0f);
    sDist.setTargetValue (p.distOn ? p.distDrive * 0.01f : 0.0f);
    sWob.setTargetValue (p.wobOn ? p.wobDepth * 0.01f : 0.0f);
    sCho.setTargetValue (p.choOn ? p.choDepth * 0.01f : 0.0f);
    sMix.setTargetValue (p.lfMix * 0.01f);

    for (int ch = 0; ch < 2; ++ch)
        dry.copyFrom (ch, 0, buffer, ch, 0, n);

    // --- Cinta + distorsión (oversampling x2) -----------------------------------
    const bool needNonLinear = p.tapeOn || p.distOn || sTape.isSmoothing() || sDist.isSmoothing();

    if (needNonLinear)
    {
        juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), 2, (size_t) n);
        auto up = os->processSamplesUp (block);
        const int un = (int) up.getNumSamples();
        const double osr = sr * 2.0;

        // Los tonos se calculan una vez por bloque (no hace falta más precisión).
        const float tapeNow = sTape.getCurrentValue(), distNow = sDist.getCurrentValue();
        const float tapeEnd = sTape.skip (n), distEnd = sDist.skip (n);
        const float distToneHz = 1000.0f * std::pow (2.0f, p.distTone * 0.04f);

        for (int ch = 0; ch < 2; ++ch)
        {
            tapeTone[ch].setCutoff (osr, 20000.0 - 11000.0 * tapeEnd);
            distTone[ch].setCutoff (osr, distToneHz);
            float* d = up.getChannelPointer ((size_t) ch);

            for (int i = 0; i < un; ++i)
            {
                const float frac = (float) i / (float) un;
                float x = d[i];

                const float td = tapeNow + (tapeEnd - tapeNow) * frac;
                if (td > 0.0001f)
                {
                    const float g = 1.0f + 15.0f * td * td;
                    const float bias = 0.15f * td;
                    const float y = std::tanh (g * x + bias) - std::tanh (bias);
                    x = tapeTone[ch].process (y * std::pow (g, -0.75f));
                }

                const float dd = distNow + (distEnd - distNow) * frac;
                if (dd > 0.0001f)
                {
                    const float g = 1.0f + 60.0f * dd * dd;
                    const float gx = g * x;
                    const float y = 0.75f * (2.0f / MathConstants<float>::pi) * std::atan (gx)
                                  + 0.25f * juce::jlimit (-1.0f, 1.0f, gx);
                    x = distTone[ch].process (y * std::pow (g, -0.8f));
                }

                d[i] = x;
            }
        }

        os->processSamplesDown (block);
    }
    else
    {
        sTape.skip (n);
        sDist.skip (n);
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // --- Wobble (wow + flutter + deriva aleatoria) -----------------------------
    const bool wobActive = p.wobOn || sWob.isSmoothing();
    const double wowInc = MathConstants<double>::twoPi * p.wobRate / sr;
    const double flutInc = MathConstants<double>::twoPi * (p.wobRate * 6.7 + 3.0) / sr;
    const float baseDelay = (float) (0.006 * sr);
    const float msToSamples = (float) (0.001 * sr);

    for (int i = 0; i < n; ++i)
    {
        const float depth = sWob.getNextValue();
        wobLine[0].push (L[i]);
        wobLine[1].push (R[i]);

        if (! wobActive)
            continue;

        if (--driftCounter <= 0)
        {
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            driftTarget = (float) ((double) rng / 4294967296.0) * 2.0f - 1.0f;
            driftCounter = (int) (sr * 0.25);
        }
        drift += (driftTarget - drift) * 0.00005f;

        wowPhase += wowInc;
        flutterPhase += flutInc;
        if (wowPhase > MathConstants<double>::twoPi) wowPhase -= MathConstants<double>::twoPi;
        if (flutterPhase > MathConstants<double>::twoPi) flutterPhase -= MathConstants<double>::twoPi;

        const float modMs = depth * (2.5f * (float) std::sin (wowPhase) + 0.4f * (float) std::sin (flutterPhase) + 1.0f * drift);
        const float dly = baseDelay + modMs * msToSamples;
        L[i] = wobLine[0].read (dly);
        R[i] = wobLine[1].read (dly);
    }

    // --- Chorus (una voz por canal, LFO en cuadratura) --------------------------
    const bool choActive = p.choOn || sCho.isSmoothing();
    const double choInc = MathConstants<double>::twoPi * p.choRate / sr;
    const float choBase = (float) (0.012 * sr);

    for (int i = 0; i < n; ++i)
    {
        const float depth = sCho.getNextValue();
        choLine[0].push (L[i]);
        choLine[1].push (R[i]);

        if (! choActive)
            continue;

        choPhase += choInc;
        if (choPhase > MathConstants<double>::twoPi) choPhase -= MathConstants<double>::twoPi;

        const float range = (0.3f + 6.0f * depth) * msToSamples;
        const float dL = choBase + range * 0.5f * (1.0f + (float) std::sin (choPhase));
        const float dR = choBase + range * 0.5f * (1.0f + (float) std::cos (choPhase));
        const float wetAmt = juce::jmin (1.0f, depth * 3.0f) * 0.6f;
        L[i] = L[i] * (1.0f - 0.25f * wetAmt / 0.6f) + choLine[0].read (dL) * wetAmt;
        R[i] = R[i] * (1.0f - 0.25f * wetAmt / 0.6f) + choLine[1].read (dR) * wetAmt;
    }

    // --- Mezcla -----------------------------------------------------------------
    const float* dL = dry.getReadPointer (0);
    const float* dR = dry.getReadPointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float m = sMix.getNextValue();
        L[i] = dL[i] + (L[i] - dL[i]) * m;
        R[i] = dR[i] + (R[i] - dR[i]) * m;
    }
}
