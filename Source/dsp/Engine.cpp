#include "Engine.h"
#include "IRGen.h"

void Engine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    maxBlock = juce::jmax (32, maxBlockSize);

    rr.prepare (sr, maxBlock, Params::reverseLookaheadSeconds);
    dl.prepare (sr, maxBlock, Params::reverseLookaheadSeconds);
    lofi.prepare (sr, maxBlock);
    gr.prepare (sr, maxBlock);
    uw.prepare (sr, maxBlock);

    inGain.reset (sr, 0.05);
    outGain.reset (sr, 0.05);
    rrWasOn = dlWasOn = lfWasOn = grWasOn = uwWasOn = false;

    // Fuerza regenerar las IR en la siguiente llamada a updateIRs.
    rrKey = {};
    dlKey = {};
}

int Engine::getLatency (const ParamValues& p) const noexcept
{
    return (p.rrOn ? rr.getLatency() : 0) + (p.dlOn ? dl.getLatency() : 0);
}

void Engine::updateIRs (const ParamValues& p, double bpm, bool immediate)
{
    const RRKey rk { p.rrDecay, p.rrPreDelayMs, p.rrLowCut, p.rrHighCut };
    if (! (rk == rrKey))
    {
        rrKey = rk;
        IRGen::ReverbSettings s;
        s.sampleRate = sr;
        s.decaySeconds = p.rrDecay;
        s.preDelayMs = p.rrPreDelayMs;
        s.lowCutHz = p.rrLowCut;
        s.highCutHz = p.rrHighCut;
        rr.setIR (rr.buildIR (IRGen::reverb (s, rr.getMaxEffectLength())), immediate);
    }

    const double spb = sr * 60.0 / juce::jlimit (20.0, 999.0, bpm);
    const DLKey dk { (int) std::round (spb * delayRateQuarters (p.dlRate)), p.dlFeedback, p.dlLowCut, p.dlHighCut, p.dlPingPong };
    if (! (dk == dlKey))
    {
        dlKey = dk;
        IRGen::DelaySettings s;
        s.sampleRate = sr;
        s.delaySamples = dk.delay;
        s.feedback = p.dlFeedback * 0.01f;
        s.lowCutHz = p.dlLowCut;
        s.highCutHz = p.dlHighCut;
        s.pingPong = p.dlPingPong;
        dl.setIR (dl.buildIR (IRGen::delay (s, dl.getMaxEffectLength())), immediate);
    }
}

void Engine::collectGarbage()
{
    rr.collectGarbage();
    dl.collectGarbage();
}

void Engine::process (juce::AudioBuffer<float>& buffer, const ParamValues& p, double, bool wetOnly) noexcept
{
    jassert (buffer.getNumChannels() >= 2);
    const int total = buffer.getNumSamples();

    // Trocea por si el host manda bloques más grandes de lo anunciado.
    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, total - start);
        float* chans[2] { buffer.getWritePointer (0, start), buffer.getWritePointer (1, start) };
        juce::AudioBuffer<float> chunk (chans, 2, n);
        processChunk (chunk, n, p, wetOnly);
    }
}

void Engine::processChunk (juce::AudioBuffer<float>& b, int n, const ParamValues& p, bool wetOnly) noexcept
{
    inGain.setTargetValue (juce::Decibels::decibelsToGain (p.inGainDb));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (p.outGainDb));
    inGain.applyGain (b, n);

    if (p.rrOn)
    {
        if (! rrWasOn) rr.reset();
        rr.process (b, n, wetOnly ? 0.0f : dryGainFor (p.rrMix), wetGainFor (p.rrMix));
    }
    rrWasOn = p.rrOn;

    if (p.dlOn)
    {
        if (! dlWasOn) dl.reset();
        dl.process (b, n, wetOnly ? 0.0f : dryGainFor (p.dlMix), wetGainFor (p.dlMix));
    }
    dlWasOn = p.dlOn;

    if (p.lfOn)
    {
        if (! lfWasOn) lofi.reset();
        lofi.process (b, n, p);
    }
    lfWasOn = p.lfOn;

    if (p.grOn)
    {
        if (! grWasOn) gr.reset();
        gr.process (b, n, p, wetOnly ? 0.0f : dryGainFor (p.grMix), wetGainFor (p.grMix));
    }
    grWasOn = p.grOn;

    if (p.uwOn)
    {
        if (! uwWasOn) uw.reset();
        uw.process (b, n, p, dryGainFor (p.uwMix), wetGainFor (p.uwMix));
    }
    uwWasOn = p.uwOn;

    outGain.applyGain (b, n);
}
