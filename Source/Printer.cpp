#include "Printer.h"
#include "dsp/Engine.h"

namespace Printer
{
juce::File defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Juanigator Prints");
}

juce::AudioBuffer<float> render (const juce::AudioBuffer<float>& captured, int numCaptured,
                                 const CaptureInfo& info, const ParamValues& params,
                                 int& outStartBar, bool& outTruncated)
{
    const double sr = info.sampleRate;
    const int block = 2048;

    Engine engine;
    engine.prepare (sr, block);
    engine.updateIRs (params, info.bpm, true);

    const int latency = engine.getLatency (params);
    const double samplesPerQuarter = sr * 60.0 / juce::jlimit (20.0, 999.0, info.bpm);
    const double barQuarters = juce::jmax (0.25, info.timeSigNum * 4.0 / juce::jmax (1, info.timeSigDen));

    // Inicio del archivo: el compás anterior al comienzo del swell.
    const double leadQuarters = latency / samplesPerQuarter;
    double startQ = std::floor ((info.startPpq - leadQuarters) / barQuarters) * barQuarters;
    outTruncated = startQ < 0.0;
    startQ = juce::jmax (0.0, startQ);
    outStartBar = juce::roundToInt (startQ / barQuarters) + 1;

    const int pad = juce::jmax (0, (int) std::round ((info.startPpq - startQ) * samplesPerQuarter));
    const int tail = (int) (8.0 * sr);
    const int length = pad + numCaptured + tail;
    const int total = length + latency;

    juce::AudioBuffer<float> work (2, total);
    work.clear();
    for (int ch = 0; ch < 2; ++ch)
        work.copyFrom (ch, pad, captured, juce::jmin (ch, captured.getNumChannels() - 1), 0, numCaptured);

    const bool wetOnly = params.printWetOnly;
    for (int start = 0; start < total; start += block)
    {
        const int n = juce::jmin (block, total - start);
        float* chans[2] { work.getWritePointer (0, start), work.getWritePointer (1, start) };
        juce::AudioBuffer<float> chunk (chans, 2, n);
        engine.process (chunk, params, info.bpm, wetOnly);
    }

    // Quita la latencia (alineación) y el silencio final.
    int end = length;
    const float threshold = juce::Decibels::decibelsToGain (-90.0f);
    while (end > pad + numCaptured
           && std::abs (work.getSample (0, latency + end - 1)) < threshold
           && std::abs (work.getSample (1, latency + end - 1)) < threshold)
        --end;

    end = juce::jmin (length, end + (int) (0.01 * sr));

    juce::AudioBuffer<float> out (2, juce::jmax (1, end));
    for (int ch = 0; ch < 2; ++ch)
        out.copyFrom (ch, 0, work, ch, latency, out.getNumSamples());

    return out;
}

Result renderToFile (const juce::AudioBuffer<float>& captured, int numCaptured,
                     const CaptureInfo& info, const ParamValues& params, const juce::File& folder)
{
    Result r;

    if (numCaptured <= 0)
    {
        r.error = "No se ha capturado audio";
        return r;
    }

    auto audio = render (captured, numCaptured, info, params, r.startBar, r.truncatedAtSongStart);

    if (! folder.createDirectory())
    {
        r.error = "No se pudo crear la carpeta " + folder.getFullPathName();
        return r;
    }

    const auto stamp = juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S");
    auto file = folder.getNonexistentChildFile ("Juanigator_compas" + juce::String (r.startBar) + "_" + stamp, ".wav", false);

    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);
    if (! static_cast<juce::FileOutputStream*> (stream.get())->openedOk())
    {
        r.error = "No se pudo escribir " + file.getFullPathName();
        return r;
    }

    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                   .withSampleRate (info.sampleRate)
                                                   .withNumChannels (2)
                                                   .withBitsPerSample (24));
    if (writer == nullptr || ! writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples()))
    {
        r.error = "Error al escribir el WAV";
        return r;
    }

    writer.reset();
    r.ok = true;
    r.file = file;
    return r;
}
}
