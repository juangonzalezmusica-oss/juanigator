#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace UI
{
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Palette
    {
        static inline const juce::Colour background { 0xff17191d };
        static inline const juce::Colour panel      { 0xff23262c };
        static inline const juce::Colour panelEdge  { 0xff33373f };
        static inline const juce::Colour text       { 0xffe8e8ea };
        static inline const juce::Colour dimText    { 0xff9096a0 };
    };

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float start, float end, juce::Slider&) override;
    };

    // Potenciómetro con nombre encima y valor debajo.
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

    // Botón conmutador ligado a un parámetro booleano.
    class Toggle : public juce::TextButton
    {
    public:
        Toggle (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& buttonText, juce::Colour accent);

    private:
        std::unique_ptr<ButtonAttachment> attachment;
    };

    // Panel de un módulo: cabecera con nombre + ON, y cuadrícula de controles.
    class ModulePanel : public juce::Component
    {
    public:
        ModulePanel (juce::AudioProcessorValueTreeState&, const juce::String& title, const juce::String& subtitle,
                     const juce::String& powerParamID, juce::Colour accent);

        Knob& addKnob (const juce::String& paramID, const juce::String& name, int col, int row);
        Toggle& addToggle (const juce::String& paramID, const juce::String& buttonText, int col, int row);
        juce::ComboBox& addCombo (const juce::String& paramID, const juce::String& name, int col, int row);

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        struct Cell { juce::Component* comp; int col, row; bool compact; };

        juce::AudioProcessorValueTreeState& state;
        juce::String title, subtitle;
        juce::Colour accent;
        Toggle power;
        std::vector<std::unique_ptr<juce::Component>> owned;
        std::vector<std::unique_ptr<ComboAttachment>> comboAttachments;
        std::vector<Cell> cells;
    };

    // Zona desde la que se arrastra el WAV renderizado a Ableton.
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

class JuanigatorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit JuanigatorEditor (JuanigatorProcessor&);
    ~JuanigatorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    JuanigatorProcessor& proc;
    UI::LookAndFeel lnf;

    UI::ModulePanel rrPanel, dlPanel, lfPanel, grPanel;
    UI::Knob inKnob, outKnob;

    juce::TextButton captureButton, revealButton;
    UI::Toggle wetOnlyToggle;
    juce::Label statusLabel, latencyLabel;
    UI::DragZone dragZone;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JuanigatorEditor)
};
