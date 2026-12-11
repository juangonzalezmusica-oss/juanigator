// Herramienta de desarrollo: guarda una captura PNG de la interfaz.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdlib>

// Simula el transporte de Ableton para probar CAPTURE de principio a fin.
struct FakePlayHead : juce::AudioPlayHead
{
    bool playing = false; double ppq = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (playing); p.setPpqPosition (ppq); p.setBpm (120.0);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

static int captureTest()
{
    juce::ScopedJuceInitialiser_GUI init;
    JuanigatorProcessor proc;
    FakePlayHead ph;
    proc.setPlayHead (&ph);
    proc.apvts.getParameter (PID::rrOn)->setValueNotifyingHost (1.0f);
    proc.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> b (2, 512);
    juce::MidiBuffer m;
    proc.armCapture();
    ph.playing = true; ph.ppq = 16.0;     // play desde el compás 5
    for (int blk = 0; blk < 300; ++blk)   // 3.2 s
    {
        b.clear();
        if (blk == 50) b.setSample (0, 0, 1.0f), b.setSample (1, 0, 1.0f);
        proc.processBlock (b, m);
        ph.ppq += 512.0 / 24000.0;
    }
    ph.playing = false;
    proc.processBlock (b, m);
    for (int i = 0; i < 200 && proc.getPrintState() != JuanigatorProcessor::PrintState::done
                           && proc.getPrintState() != JuanigatorProcessor::PrintState::error; ++i)
        juce::Thread::sleep (50);
    auto r = proc.getLastResult();
    std::printf ("estado=%d ok=%d compas=%d archivo=%s latencia=%d\n", (int) proc.getPrintState(), (int) r.ok, r.startBar,
                 r.file.getFullPathName().toRawUTF8(), proc.getLatencySamples());
    return r.ok && r.startBar == 3 ? 0 : 1;
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "--capture-test")
        return captureTest();

    juce::ScopedJuceInitialiser_GUI init;
    JuanigatorProcessor proc;
    proc.prepareToPlay (48000, 512);
    if (argc > 2)
        for (auto id : juce::StringArray::fromTokens (argv[2], ",", ""))
            if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (1.0f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditorIfNeeded());
    if (auto* off = std::getenv ("JGTR_WORLD_OFFSET"))
        if (auto* je = dynamic_cast<JuanigatorEditor*> (ed.get()))
            je->debugOffsetWorld (juce::String (off).getDoubleValue());
    // argv[3] = parámetro a tocar, argv[4] = segundos a esperar (para ver animaciones)
    if (argc > 4)
    {
        juce::String paramToTouch (argv[3]);
        juce::Timer::callAfterDelay (300, [&proc, paramToTouch]
        {
            if (auto* p = proc.apvts.getParameter (paramToTouch)) p->setValueNotifyingHost (0.8f);
        });
        juce::Timer::callAfterDelay ((int) (juce::String (argv[4]).getDoubleValue() * 1000),
                                     [] { juce::MessageManager::getInstance()->stopDispatchLoop(); });
        juce::MessageManager::getInstance()->runDispatchLoop();
    }
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    juce::File out (argc > 1 ? argv[1] : "snapshot.png");
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (img, os);
    ed.reset();
    proc.editorBeingDeleted (nullptr);
    return 0;
}
