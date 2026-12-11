#pragma once

#include "Theme.h"

/*  Modo terror (se activa con la DISTORSIÓN).

    Capa que va por encima de todo el editor:
      - oscurece y tiñe de rojo el plugin, sangre que gotea, ruido VHS, parpadeos y viñeta;
      - todo llega poco a poco, como una maldicion (unos 12 s);
      - una cara de cocodrila demoníaca te mira (los ojos siguen al ratón) y se acerca poco a poco;
      - si le das un clic en la cabeza, recibe el golpe y retrocede;
      - si la distorsión sigue encendida más de 30 s, se marcha y queda todo en un cementerio.

    Solo intercepta el ratón sobre la cabeza: el resto de controles siguen funcionando debajo.

    Imágenes propias opcionales (no se distribuyen con el plugin), en ~/Music/Juanigator Skins:
      demonio.png / .jpg     -> sustituye a la cara dibujada
      cementerio.png / .jpg  -> fondo de la pantalla en la fase del cementerio
*/
class HorrorOverlay : public juce::Component
{
public:
    HorrorOverlay();

    /** screen: rectángulo de la pantalla del móvil (coordenadas del editor). */
    void setScreenArea (juce::Rectangle<float> screen) { screenArea = screen; }

    void setActive (bool shouldBeActive);
    void update (double now, juce::Point<float> mouse);

    float getLevel() const noexcept     { return level; }
    /** true cuando la transformacion ha terminado y ya se ve la cara del demonio. */
    bool isFullyOn() const noexcept     { return level >= faceThreshold; }
    bool isCemetery() const noexcept    { return active && elapsed >= leaveAfter; }
    bool justTurnedOff() noexcept       { return std::exchange (turnedOffFlag, false); }

    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseDown (const juce::MouseEvent&) override;

    static constexpr double leaveAfter = 30.0;   // segundos hasta el cementerio
    static constexpr double curseSeconds = 12.0; // lo que tarda la maldicion en completarse
    static constexpr float faceThreshold = 0.8f; // a partir de aqui aparece la cara
    static juce::File skinsFolder();

private:
    juce::Rectangle<float> faceBounds() const;
    void drawDemonFace (juce::Graphics&, juce::Rectangle<float> head, float squint) const;
    void drawBlood (juce::Graphics&) const;
    void drawNoise (juce::Graphics&, float amount) const;
    float faceAlpha() const noexcept { return juce::jlimit (0.0f, 1.0f, (level - faceThreshold) / (1.0f - faceThreshold)); }
    void loadSkins();
    void say (const juce::String&);

    juce::Rectangle<float> screenArea;
    bool active = false, turnedOffFlag = false, skinsLoaded = false;
    float level = 0.0f;
    double now = 0, lastNow = 0, activatedAt = 0, elapsed = 0;

    // Cara
    float approach = 0.0f;     // 0 = lejos, 1 = encima de ti
    float recoil = 0.0f;       // empuje tras un golpe
    float shake = 0.0f, hitFlash = 0.0f, flinch = 0.0f, leave = 0.0f;
    juce::Point<float> look, mousePos;
    float blink = 0.0f;
    double nextBlink = 3.0, flickerUntil = 0, nextFlicker = 2.0, glitchUntil = 0;
    std::vector<juce::Point<float>> cracks;

    juce::String phrase;
    double phraseUntil = 0, nextPhrase = 4.0;
    int phraseIndex = 0;

    juce::Image customFace, customCemetery;
};
