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
    // finalSize: tamaño final del editor. onResize: pide a la ventana un tamaño nuevo
    // (la ventana empieza del tamaño del móvil cerrado y crece con la animación).
    FlipIntro (juce::Rectangle<float> finalScreen, juce::Point<int> finalSize, const juce::Image* world,
               std::function<void (int, int)> onResize, std::function<void()> onFinished);

    static juce::Point<int> initialSize();

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { finish(); }

    static constexpr double duration = 2.0;

private:
    void timerCallback() override;
    void finish();

    void drawBase (juce::Graphics&, juce::Rectangle<float> base) const;
    void drawLidOuter (juce::Graphics&, juce::Rectangle<float> lid) const;
    void drawLidInner (juce::Graphics&, juce::Rectangle<float> lid, float flash) const;

    juce::Point<int> windowSizeAt (double time) const;

    juce::Rectangle<float> finalScreen;
    juce::Point<int> finalSize;
    const juce::Image* world;
    std::function<void (int, int)> onResize;
    std::function<void()> onFinished;
    juce::Point<int> lastRequested;
    double startTime = 0, t = 0;
    bool finished = false;
};
