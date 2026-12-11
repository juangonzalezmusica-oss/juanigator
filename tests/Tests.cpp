// Tests de DSP de Juanigator. Uso: JuanigatorTests  (devuelve 0 si todo va bien)
#include <juce_core/juce_core.h>
#include "dsp/Convolver.h"
#include "dsp/Engine.h"
#include "Printer.h"
#include <cstdio>

static int failures = 0;
#define CHECK(cond, ...) do { if (! (cond)) { ++failures; std::printf ("  FALLO: " __VA_ARGS__); std::printf ("\n"); } } while (0)

static void testConvolverMatchesDirect()
{
    std::printf ("[1] Convolver == convolucion directa\n");
    const int B = 256, irLen = 1500, N = 6000;
    PartitionedConvolver conv;
    conv.prepare (2, B, irLen);

    juce::Random r (1);
    juce::AudioBuffer<float> ir (2, irLen);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < irLen; ++i)
            ir.setSample (ch, i, (r.nextFloat() * 2 - 1) * std::exp (-i / 300.0f));

    conv.setIRImmediate (conv.makeIR (ir));

    juce::AudioBuffer<float> x (2, N), y (2, N);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < N; ++i)
            x.setSample (ch, i, r.nextFloat() * 2 - 1);
    y.makeCopyOf (x);

    // Bloques de tamaño irregular, como en un host real.
    int pos = 0, sizes[] { 64, 100, 512, 33, 256, 1 };
    for (int k = 0; pos < N; ++k)
    {
        const int n = juce::jmin (sizes[k % 6], N - pos);
        float* ch[2] { y.getWritePointer (0, pos), y.getWritePointer (1, pos) };
        conv.process (ch, n);
        pos += n;
    }

    double maxErr = 0;
    for (int ch = 0; ch < 2; ++ch)
        for (int n = B; n < N; ++n)
        {
            double ref = 0;
            for (int k = 0; k < irLen && n - B - k >= 0; ++k)
                ref += x.getSample (ch, n - B - k) * ir.getSample (ch, k);
            maxErr = std::max (maxErr, std::abs (ref - y.getSample (ch, n)));
        }

    std::printf ("  error maximo = %.2e\n", maxErr);
    CHECK (maxErr < 1e-3, "error demasiado grande");
}

static ParamValues allOff()
{
    ParamValues p;
    p.rrOn = p.dlOn = p.lfOn = p.grOn = p.uwOn = false;
    return p;
}

// Procesa un impulso y devuelve la salida ya compensada por la latencia.
static juce::AudioBuffer<float> runImpulse (const ParamValues& p, double sr, int impulseAt, int length, int& latencyOut, bool wetOnly)
{
    Engine e;
    e.prepare (sr, 512);
    e.updateIRs (p, 120.0, true);
    const int lat = e.getLatency (p);
    latencyOut = lat;

    juce::AudioBuffer<float> b (2, length + lat);
    b.clear();
    b.setSample (0, impulseAt, 1.0f);
    b.setSample (1, impulseAt, 1.0f);

    for (int s = 0; s < b.getNumSamples(); s += 512)
    {
        const int n = juce::jmin (512, b.getNumSamples() - s);
        float* ch[2] { b.getWritePointer (0, s), b.getWritePointer (1, s) };
        juce::AudioBuffer<float> chunk (ch, 2, n);
        e.process (chunk, p, 120.0, wetOnly);
    }

    juce::AudioBuffer<float> out (2, length);
    for (int ch = 0; ch < 2; ++ch)
        out.copyFrom (ch, 0, b, ch, lat, length);
    return out;
}

static void testReverseReverb()
{
    std::printf ("[2] Reverse reverb: el swell va ANTES de la voz\n");
    const double sr = 48000;
    auto p = allOff();
    p.rrOn = true; p.rrDecay = 2.0f; p.rrPreDelayMs = 0; p.rrMix = 50;
    const int at = (int) (3.0 * sr);
    int lat = 0;
    auto out = runImpulse (p, sr, at, (int) (6 * sr), lat, false);

    double before = 0, after = 0;
    for (int i = 0; i < out.getNumSamples(); ++i)
    {
        const double v = (double) out.getSample (0, i) * out.getSample (0, i);
        if (i < at) before += v;
        else if (i > at) after += v;
    }

    std::printf ("  latencia = %d muestras (%.2f s), energia antes = %.3f, despues = %.6f, impulso = %.3f\n",
                 lat, lat / sr, before, after, out.getSample (0, at));
    CHECK (lat == (int) (Params::reverseLookaheadSeconds * sr), "latencia inesperada");
    CHECK (before > 0.1, "no hay swell antes del impulso");
    CHECK (after < before * 0.01, "hay cola despues del impulso");
    CHECK (std::abs (out.getSample (0, at) - 1.0f) < 0.05f, "el sonido seco no esta alineado");

    // El swell debe crecer: más energía en el último medio segundo que en el primero.
    double early = 0, late = 0;
    for (int i = at - (int) (1.9 * sr); i < at - (int) (1.4 * sr); ++i) early += out.getSample (0, i) * out.getSample (0, i);
    for (int i = at - (int) (0.5 * sr); i < at; ++i) late += out.getSample (0, i) * out.getSample (0, i);
    std::printf ("  energia inicio swell = %.4f, final swell = %.4f\n", early, late);
    CHECK (late > early * 5, "el swell no crece hacia la voz");
}

static void testReverseDelay()
{
    std::printf ("[3] Reverse delay: repeticiones antes de la voz, en su sitio\n");
    const double sr = 48000;
    auto p = allOff();
    p.dlOn = true; p.dlRate = 8; /* 1/4 = 0.5 s a 120 bpm */ p.dlFeedback = 50; p.dlMix = 100;
    p.dlLowCut = 20; p.dlHighCut = 20000; p.dlPingPong = false;
    const int at = (int) (3.0 * sr);
    int lat = 0;
    auto out = runImpulse (p, sr, at, (int) (4 * sr), lat, true);

    const int T = (int) (0.5 * sr);
    for (int k = 1; k <= 3; ++k)
    {
        int peakPos = 0; float peak = 0;
        for (int i = at - k * T - 200; i < at - k * T + 200; ++i)
            if (std::abs (out.getSample (0, i)) > peak) { peak = std::abs (out.getSample (0, i)); peakPos = i; }
        std::printf ("  repeticion %d: pico %.3f en %d (esperado %d)\n", k, peak, peakPos, at - k * T);
        CHECK (std::abs (peakPos - (at - k * T)) < 20, "repeticion fuera de sitio");
        CHECK (peak > 0.05f, "repeticion inexistente");
    }
    CHECK (std::abs (out.getSample (0, at)) < 0.01f, "con solo efecto no deberia sonar la voz");
}

static void testAllModulesStable()
{
    std::printf ("[4] Todos los modulos: estabilidad y CPU\n");
    const double sr = 48000;
    ParamValues p;
    p.rrOn = p.dlOn = p.lfOn = p.grOn = p.uwOn = true;
    p.distOn = p.choOn = true;
    p.uwSink = 100; p.uwWaves = 100;
    p.grDensity = 50; p.grSize = 500; p.grSpace = 100; p.dlFeedback = 90;

    Engine e;
    e.prepare (sr, 256);
    e.updateIRs (p, 120.0, true);

    juce::Random r (7);
    const int seconds = 20;
    juce::AudioBuffer<float> b (2, 256);
    double peak = 0;
    bool finite = true;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();

    for (int blk = 0; blk < seconds * (int) sr / 256; ++blk)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
                b.setSample (ch, i, (r.nextFloat() * 2 - 1) * 0.5f);

        if (blk == 2000) { p.rrDecay = 1.0f; p.dlRate = 3; e.updateIRs (p, 120.0, false); }
        e.process (b, p, 120.0, false);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
            {
                const float v = b.getSample (ch, i);
                finite = finite && std::isfinite (v);
                peak = std::max (peak, (double) std::abs (v));
            }
    }

    const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
    std::printf ("  %d s de audio en %.0f ms  (=> %.1f%% de un nucleo, todo encendido al maximo), pico %.2f\n",
                 seconds, ms, ms / (seconds * 10.0), peak);
    CHECK (finite, "valores NaN/inf");
    CHECK (peak < 30.0, "salida desbocada");
}

static void testPrinterAlignment()
{
    std::printf ("[5] Print: alineacion a compas\n");
    const double sr = 48000;
    auto p = allOff();
    p.rrOn = true; p.rrDecay = 2.0f; p.rrPreDelayMs = 0; p.rrMix = 50; p.printWetOnly = false;

    // Captura que empieza en el compás 9 (ppq 32) + 1 negra, con un impulso 0.25 s después.
    Printer::CaptureInfo info;
    info.sampleRate = sr; info.startPpq = 33.0; info.bpm = 120; info.timeSigNum = 4; info.timeSigDen = 4;
    juce::AudioBuffer<float> cap (2, (int) (2 * sr));
    cap.clear();
    const int imp = (int) (0.25 * sr);
    cap.setSample (0, imp, 1.0f); cap.setSample (1, imp, 1.0f);

    int bar = 0; bool trunc = false;
    auto out = Printer::render (cap, cap.getNumSamples(), info, p, bar, trunc);

    // Latencia 4 s = 8 negras -> el swell empieza en ppq 25 -> archivo desde el compás 7 (ppq 24).
    const double spq = sr * 0.5;
    const int expected = (int) std::round ((33.0 - 24.0) * spq) + imp;
    int peakPos = 0; float pk = 0;
    for (int i = 0; i < out.getNumSamples(); ++i)
        if (std::abs (out.getSample (0, i)) > pk) { pk = std::abs (out.getSample (0, i)); peakPos = i; }

    std::printf ("  compas = %d, impulso en %d (esperado %d), longitud %.2f s\n", bar, peakPos, expected, out.getNumSamples() / sr);
    CHECK (bar == 7, "compas incorrecto");
    CHECK (std::abs (peakPos - expected) <= 1, "desalineado");
    CHECK (! trunc, "no deberia recortarse");
}

int main()
{
    testConvolverMatchesDirect();
    testReverseReverb();
    testReverseDelay();
    testAllModulesStable();
    testPrinterAlignment();
    std::printf (failures == 0 ? "\nTODO OK\n" : "\n%d FALLOS\n", failures);
    return failures == 0 ? 0 : 1;
}
