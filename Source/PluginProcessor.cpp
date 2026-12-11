#include "PluginProcessor.h"
#include "PluginEditor.h"

// Hilo en segundo plano: regenera las IR cuando cambian los parámetros y hace los renders.
class JuanigatorProcessor::Worker : public juce::Thread
{
public:
    explicit Worker (JuanigatorProcessor& o) : juce::Thread ("Juanigator worker"), owner (o) {}

    void run() override
    {
        while (! threadShouldExit())
        {
            owner.workerTick();
            wait (30);
        }
    }

private:
    JuanigatorProcessor& owner;
};

JuanigatorProcessor::JuanigatorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "JUANIGATOR", Params::createLayout()),
      reader (apvts)
{
    worker = std::make_unique<Worker> (*this);
    worker->startThread (juce::Thread::Priority::low);
}

JuanigatorProcessor::~JuanigatorProcessor()
{
    worker->stopThread (5000);
}

bool JuanigatorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    return out == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void JuanigatorProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl (engineLock);
    sampleRateNow = sampleRate;
    engine.prepare (sampleRate, samplesPerBlock);

    const auto p = reader.snapshot();
    engine.updateIRs (p, currentBpm.load(), true);

    reportedLatency = engine.getLatency (p);
    setLatencySamples (reportedLatency);
    prepared = true;
}

JuanigatorProcessor::TransportInfo JuanigatorProcessor::readTransport()
{
    TransportInfo t;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            t.playing = pos->getIsPlaying();
            if (auto bpm = pos->getBpm()) t.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition()) { t.ppq = *ppq; t.hasPpq = true; }
            if (auto ts = pos->getTimeSignature()) { t.num = ts->numerator; t.den = ts->denominator; }
        }
    }
    return t;
}

void JuanigatorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // Entrada mono -> duplicar al canal derecho.
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    const auto p = reader.snapshot();
    const auto transport = readTransport();
    currentBpm.store (transport.bpm);

    // Captura del audio de entrada (antes de cualquier efecto).
    const auto state = (PrintState) printState.load (std::memory_order_acquire);
    if (state == PrintState::armed || state == PrintState::recording)
    {
        if (state == PrintState::armed && transport.playing && transport.hasPpq)
        {
            captureInfo.sampleRate = sampleRateNow;
            captureInfo.startPpq = transport.ppq;
            captureInfo.bpm = transport.bpm;
            captureInfo.timeSigNum = transport.num;
            captureInfo.timeSigDen = transport.den;
            captureLength.store (0);
            int expected = (int) PrintState::armed;
            printState.compare_exchange_strong (expected, (int) PrintState::recording, std::memory_order_acq_rel);
        }

        if ((PrintState) printState.load (std::memory_order_acquire) == PrintState::recording)
            handleCapture (buffer, transport.playing ? n : 0);
    }

    engine.process (buffer, p, transport.bpm, false);

    const int latency = engine.getLatency (p);
    if (latency != reportedLatency)
    {
        reportedLatency = latency;
        setLatencySamples (latency);
    }
}

void JuanigatorProcessor::handleCapture (const juce::AudioBuffer<float>& buffer, int n)
{
    int len = captureLength.load (std::memory_order_relaxed);
    const int space = captureBuffer.getNumSamples() - len;
    const int toCopy = juce::jmin (n, space);

    for (int ch = 0; ch < 2; ++ch)
        captureBuffer.copyFrom (ch, len, buffer, ch, 0, toCopy);

    len += toCopy;
    captureLength.store (len, std::memory_order_release);

    // Se termina al parar el transporte, al pulsar STOP o si se llena el buffer.
    if (n == 0 || toCopy < n || stopRequested.exchange (false))
        printState.store ((int) PrintState::captured, std::memory_order_release);
}

void JuanigatorProcessor::armCapture()
{
    const auto s = getPrintState();
    if (s == PrintState::armed || s == PrintState::recording || s == PrintState::captured || s == PrintState::rendering)
        return;

    const double sr = sampleRateNow > 0 ? sampleRateNow : 48000.0;
    captureBuffer.setSize (2, (int) (maxCaptureSeconds * sr), false, true, false);
    captureLength.store (0);
    stopRequested.store (false);
    printState.store ((int) PrintState::armed, std::memory_order_release);
}

void JuanigatorProcessor::stopCapture()
{
    // Armado pero sin grabar todavía: se cancela sin más.
    int expected = (int) PrintState::armed;
    if (printState.compare_exchange_strong (expected, (int) PrintState::idle, std::memory_order_acq_rel))
        return;

    if (expected == (int) PrintState::recording)
        stopRequested.store (true);
}

double JuanigatorProcessor::getCapturedSeconds() const noexcept
{
    return captureLength.load() / juce::jmax (1.0, sampleRateNow);
}

Printer::Result JuanigatorProcessor::getLastResult() const
{
    const juce::ScopedLock sl (resultLock);
    return lastResult;
}

juce::String JuanigatorProcessor::getLatencyText() const
{
    const double s = reportedLatency / juce::jmax (1.0, sampleRateNow);
    return reportedLatency == 0 ? juce::String ("Latencia: 0 ms") : "Latencia: " + juce::String (s, 2) + " s (Ableton la compensa)";
}

void JuanigatorProcessor::workerTick()
{
    if (prepared)
    {
        const juce::ScopedLock sl (engineLock);
        engine.updateIRs (reader.snapshot(), currentBpm.load(), false);
        engine.collectGarbage();
    }

    if (getPrintState() == PrintState::captured)
    {
        printState.store ((int) PrintState::rendering);
        auto result = Printer::renderToFile (captureBuffer, captureLength.load (std::memory_order_acquire),
                                             captureInfo, reader.snapshot(), Printer::defaultFolder());
        {
            const juce::ScopedLock sl (resultLock);
            lastResult = result;
        }
        captureBuffer.setSize (0, 0);   // libera memoria
        printState.store ((int) (result.ok ? PrintState::done : PrintState::error));
    }
}

void JuanigatorProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void JuanigatorProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* JuanigatorProcessor::createEditor()
{
    return new JuanigatorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JuanigatorProcessor();
}
