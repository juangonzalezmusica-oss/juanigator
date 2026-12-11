#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "dsp/Engine.h"
#include "Printer.h"

class JuanigatorProcessor : public juce::AudioProcessor
{
public:
    JuanigatorProcessor();
    ~JuanigatorProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // --- CAPTURE & PRINT (llamar desde el hilo de mensajes) ---------------------
    enum class PrintState { idle, armed, recording, captured, rendering, done, error };

    void armCapture();
    void stopCapture();      // termina la grabación (o cancela si solo estaba armado)
    PrintState getPrintState() const noexcept { return (PrintState) printState.load(); }
    double getCapturedSeconds() const noexcept;
    Printer::Result getLastResult() const;
    juce::String getLatencyText() const;

private:
    class Worker;
    void workerTick();
    void handleCapture (const juce::AudioBuffer<float>&, int numSamples);

    Params::Reader reader;
    Engine engine;
    juce::CriticalSection engineLock;   // prepareToPlay <-> hilo de trabajo (nunca el hilo de audio)
    std::unique_ptr<Worker> worker;

    std::atomic<double> currentBpm { 120.0 };
    std::atomic<bool> prepared { false };
    std::atomic<int> reportedLatency { 0 };

    // Captura
    std::atomic<int> printState { (int) PrintState::idle };
    std::atomic<bool> stopRequested { false };
    juce::AudioBuffer<float> captureBuffer;
    std::atomic<int> captureLength { 0 };
    Printer::CaptureInfo captureInfo;
    double sampleRateNow = 48000;
    mutable juce::CriticalSection resultLock;
    Printer::Result lastResult;

    struct TransportInfo { bool playing = false; bool hasPpq = false; double ppq = 0; double bpm = 120; int num = 4, den = 4; };
    TransportInfo readTransport();

    static constexpr double maxCaptureSeconds = 180.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JuanigatorProcessor)
};
