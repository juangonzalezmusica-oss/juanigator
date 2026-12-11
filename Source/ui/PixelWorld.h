#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/*  Mundo pixel-art de 8 bits que avanza (paralaje), con 6 escenarios que se van turnando.

    Se dibuja en una imagen pequeña (resolución "de consola") y el editor la amplía sin
    suavizado, así queda pixelado de verdad y cuesta muy poca CPU.
*/
class PixelWorld
{
public:
    static constexpr int numScenes = 6;
    static constexpr double sceneSeconds = 25.0;
    static constexpr double transitionSeconds = 1.2;
    static constexpr int sceneHaunted = 100, sceneCemetery = 101;   // solo modo terror

    /** Fuerza un escenario (modo terror); -1 vuelve a la rotación normal. */
    void setOverride (int sceneIndex) noexcept { overrideScene = sceneIndex; }

    PixelWorld (int width, int height);

    // Avanza el tiempo y vuelve a pintar la imagen.
    void update (double timeSeconds);

    const juce::Image& getImage() const noexcept { return image; }
    int getScene() const noexcept                { return scene; }
    bool isTransitioning() const noexcept        { return transition < 1.0; }
    bool sceneJustChanged() noexcept             { return std::exchange (changedFlag, false); }

    static juce::String sceneName (int index);
    static juce::String sceneGreeting (int index);

    // Fila (en píxeles del mundo) donde está la superficie del suelo.
    int groundRow = 0;

    struct Canvas;

private:
    void drawScene (Canvas&, int sceneIndex, double t) const;

    int w, h;
    juce::Image image;
    std::vector<uint32_t> bufA, bufB;
    int scene = 0, previousScene = 0;
    double transition = 1.0, sceneStart = 0.0;
    bool changedFlag = false;
    int overrideScene = -1;
};
