#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/Theme.h"
#include "ui/Mascot.h"
#include "ui/PixelWorld.h"
#include "ui/FlipIntro.h"
#include "ui/WindowGhost.h"
#include "ui/Horror.h"
#include "ui/Water.h"

namespace UI
{
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float start, float end, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override       { return Theme::cute (15.0f); }
        juce::Font getPopupMenuFont() override                      { return Theme::cute (15.0f); }
        juce::Font getLabelFont (juce::Label&) override;
        void drawLabel (juce::Graphics&, juce::Label&) override;
    };

    // Potenciómetro con nombre encima y valor (en "LCD") debajo.
    class Knob : public juce::Component
    {
    public:
        Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& name, juce::Colour accent);
        void resized() override;

    private:
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAttachment> attachment;
    };

    // Tecla conmutadora ligada a un parámetro booleano.
    class Toggle : public juce::TextButton
    {
    public:
        Toggle (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& buttonText, juce::Colour accent);

    private:
        std::unique_ptr<ButtonAttachment> attachment;
    };

    // Pantallita LCD animada de cada módulo (dibujo pixelado que reacciona a los parámetros).
    class MiniScreen : public juce::Component
    {
    public:
        using Painter = std::function<void (juce::Graphics&, juce::Rectangle<float>, float px, double t)>;
        MiniScreen (juce::RangedAudioParameter* powerParam, juce::Colour colour) : power (powerParam), accent (colour) {}
        void setPainter (Painter p) { painter = std::move (p); }
        void advance (double now) { t = now; repaint(); }
        void paint (juce::Graphics&) override;

    private:
        juce::RangedAudioParameter* power;
        juce::Colour accent;
        Painter painter;
        double t = 0;
    };

    // Panel de un módulo. Su fondo se pinta en la imagen cacheada del editor.
    class ModulePanel : public juce::Component
    {
    public:
        ModulePanel (juce::AudioProcessorValueTreeState&, const juce::String& title, const juce::String& subtitle,
                     const juce::String& powerParamID, juce::Colour accent);

        /** Alturas de cada fila y altura de la pantallita (0 = sin pantalla). */
        void setLayout (std::vector<int> rowHeights, int screenHeight, bool stripes = false);
        /** Panel apaisado: titulo y ON a la izquierda, knobs en fila y pantallita a la derecha
            (screenHeight pasa a ser el ancho de la pantallita). */
        void setHorizontal (bool h) { horizontal = h; }
        MiniScreen& getScreen() { return screen; }

        juce::Component& addKnob (const juce::String& paramID, const juce::String& name, int col, int row);
        juce::Component& addToggle (const juce::String& paramID, const juce::String& buttonText, int col, int row);
        juce::Component& addCombo (const juce::String& paramID, int col, int row);
        juce::Component& getPower() { return power; }
        void paintOverChildren (juce::Graphics&) override;

        void drawBackground (juce::Graphics&) const;   // en coordenadas del panel
        void resized() override;

    private:
        struct Cell { juce::Component* comp; int col, row; bool compact; };

        juce::AudioProcessorValueTreeState& state;
        juce::String title, subtitle;
        juce::Colour accent;
        Toggle power;
        MiniScreen screen;
        std::vector<int> rowHeights;
        int screenHeight = 0;
        bool stripes = false, horizontal = false;
        std::vector<juce::Rectangle<int>> rowRects;
        std::vector<std::unique_ptr<juce::Component>> owned;
        std::vector<std::unique_ptr<ComboAttachment>> comboAttachments;
        std::vector<Cell> cells;
    };

    // Dado: al pulsarlo rueda y elige valores aleatorios (con sentido musical).
    class DiceButton : public juce::Component, private juce::Timer
    {
    public:
        std::function<void (int face)> onRolled;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }

    private:
        void timerCallback() override;
        int face = 5, ticks = 0;
        bool rolling = false, hover = false;
        float angle = 0.0f;
        juce::Random rng;
    };

    // "MMS" desde el que se arrastra el WAV renderizado a Ableton.
    class DragZone : public juce::Component
    {
    public:
        void setFile (const juce::File& f) { if (f != file) { file = f; repaint(); } }
        void paint (juce::Graphics&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override { dragging = false; }

    private:
        juce::File file;
        bool dragging = false;
    };
}

class JuanigatorEditor : public juce::AudioProcessorEditor,
                         private juce::Timer,
                         private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit JuanigatorEditor (JuanigatorProcessor&);
    ~JuanigatorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Solo para la herramienta de capturas: adelanta el mundo de 8 bits. */
    void debugOffsetWorld (double seconds) { worldStart -= seconds; }

private:
    void timerCallback() override;
    void parameterChanged (const juce::String& paramID, float newValue) override;
    void updateStatus();
    void renderBackground (float scale);
    void setupScreens();
    void rollDice (int face);
    void registerControl (const juce::String& paramID, juce::Component& c, bool isButton);

    JuanigatorProcessor& proc;
    UI::LookAndFeel lnf;

    UI::ModulePanel rrPanel, dlPanel, lfPanel, grPanel, uwPanel;
    UI::DiceButton dice;
    UI::Knob inKnob, outKnob;

    juce::TextButton captureButton, revealButton;
    UI::Toggle wetOnlyToggle;
    juce::Label statusLabel, latencyLabel;
    UI::DragZone dragZone;
    Mascot mascot;
    PixelWorld world { 286, 152 };
    double worldStart = juce::Time::getMillisecondCounterHiRes() * 0.001;
    std::unique_ptr<FlipIntro> intro;
    std::vector<juce::Component*> hiddenForIntro;
    bool introRevealed = false;
    WindowGhost ghost;
    HorrorOverlay horror;
    WaterOverlay water;
    int curseStage = 0;

    juce::Image background;
    float backgroundScale = 0.0f;

    // Parámetro tocado -> control al que va la cocodrila.
    struct Target { juce::Component* comp; bool isButton; };
    juce::StringArray paramIDs;
    std::vector<Target> targets;
    std::atomic<int> lastChanged { -1 };
    std::atomic<int> changeCount { 0 };
    int pendingTarget = -1;

    JuanigatorProcessor::PrintState lastPrintState = JuanigatorProcessor::PrintState::idle;
    int tick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JuanigatorEditor)
};
