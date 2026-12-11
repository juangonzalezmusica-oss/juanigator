#pragma once

#include "Theme.h"

/*  La cocodrila de Juanigator.

    Vive en una capa transparente encima de todo el plugin (no intercepta el ratón).
    - Respira, parpadea y mueve la cola cuando está quieta.
    - Cuando se toca un parámetro, camina hasta el control y lo mueve con la patita.
    - De vez en cuando dice frases motivacionales en un bocadillo.

    Solo se repintan las zonas que cambian para no gastar CPU.
*/
class Mascot : public juce::Component, private juce::Timer
{
public:
    Mascot();

    // Punto (pies) donde descansa cuando no hay nada que hacer.
    void setHome (juce::Point<float> feet);
    /** Vuelve a casa al instante (p. ej. tras la intro, cuando la ventana ya tiene su tamaño). */
    void resetToHome() { pos = target = home; mode = Mode::idle; repaint(); }

    // Ir a un control (coordenadas de este componente). isButton = pulsar en vez de girar.
    void goTo (juce::Rectangle<float> control, bool isButton);

    // Decir algo ahora mismo.
    void say (const juce::String& text, double seconds = 4.5);
    bool isTalking() const noexcept { return time < bubbleUntil; }

    // En su sitio de descanso "corre" sin moverse (el mundo avanza por debajo).
    void setRunsAtHome (bool shouldRun) { runsAtHome = shouldRun; }

    // Maldicion (0 = cute, 1 = poseida): se va transformando poco a poco.
    void setCurse (float amount) { curse = juce::jlimit (0.0f, 1.0f, amount); }
    // Con el modulo "bajo el mar" lleva gafas de buceo y tubo.
    void setDiving (bool shouldDive) { diving = shouldDive; }

    // Destellos que parpadean en puntos fijos (p. ej. la carcasa del móvil).
    void setTwinkles (std::vector<juce::Point<float>> points) { twinkles = std::move (points); }

    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override { return false; }

    // Dibujo de la cocodrila (también sirve para otros sitios, p. ej. el logo).
    struct Pose
    {
        float facing = 1.0f;     // 1 = mira a la derecha
        float bob = 0.0f;        // desplazamiento vertical
        float walkPhase = 0.0f;
        bool walking = false;
        float blink = 0.0f;      // 0 abierto, 1 cerrado
        float armReach = 0.0f;   // 0..1
        float armAngle = 0.0f;   // radianes, en espacio local
        float tail = 0.0f;       // radianes
        float squash = 1.0f;
        float talk = 0.0f;       // boca abierta 0..1
        float curse = 0.0f;      // 0 cute .. 1 demonio
        bool diving = false;     // gafas de buceo
        float time = 0.0f;
    };
    static void drawGator (juce::Graphics&, juce::Point<float> feet, float scale, const Pose&);

private:
    void timerCallback() override;
    juce::Rectangle<int> currentDirtyArea() const;
    juce::Rectangle<float> bubbleArea() const;
    void scheduleNextPhrase();

    enum class Mode { idle, walking, acting };

    Mode mode = Mode::idle;
    juce::Point<float> pos, home, target;
    juce::Point<float> controlCentre;
    bool targetIsButton = false;
    float facing = 1.0f;
    double time = 0, modeTime = 0, idleTime = 0, actTimeLeft = 0;
    float walkPhase = 0, armReach = 0, hop = 0;
    double nextBlink = 2.0, blinkUntil = -1;

    juce::String bubbleText;
    double bubbleUntil = -1, nextPhraseAt = 8.0;
    int lastPhrase = -1;

    struct Particle { juce::Point<float> p; float size, speed, age, life, sway; bool isHeart; };
    std::vector<Particle> particles;
    std::vector<juce::Rectangle<int>> lastParticleAreas;

    std::vector<juce::Point<float>> twinkles;
    bool runsAtHome = false;
    float curse = 0.0f;
    bool diving = false;
    bool isRunningAtHome() const noexcept { return runsAtHome && mode == Mode::idle && pos.getDistanceFrom (home) < 3.0f; }

    juce::Rectangle<int> lastDirty;
    juce::Random rng;
    double lastTick = 0;

    static constexpr float scale = 1.0f;
};
