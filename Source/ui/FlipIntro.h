#pragma once

#include "Theme.h"

/*  Animación de apertura: un móvil de tapa cerrado se abre, la pantalla se enciende y
    la cámara hace zoom hasta que el plugin ocupa la pantalla. Un clic la salta.
*/
class FlipIntro : public juce::Component, private juce::Timer
{
public:
    // finalScreen: rectángulo de la pantalla del plugin (coordenadas de este componente).
    // world: imagen del mundo pixelado que se ve en la pantalla al encenderse.
    FlipIntro (juce::Rectangle<float> finalScreen, const juce::Image* world, std::function<void()> onFinished);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { finish(); }

    static constexpr double duration = 1.9;

private:
    void timerCallback() override;
    void finish();

    void drawBase (juce::Graphics&, juce::Rectangle<float> base) const;
    void drawLidOuter (juce::Graphics&, juce::Rectangle<float> lid) const;
    void drawLidInner (juce::Graphics&, juce::Rectangle<float> lid, float flash) const;

    juce::Rectangle<float> finalScreen;
    const juce::Image* world;
    std::function<void()> onFinished;
    double startTime = 0, t = 0;
    bool finished = false;
};
