#pragma once

#include "Theme.h"

/*  Capa "bajo el mar" (modulo 5). Al encenderlo el agua sube desde abajo y cubre todo el
    plugin: tinte azul, rayos de luz, reflejos (causticas), burbujas y peces que pasan.
    Al apagarlo el agua baja. No intercepta el raton.
*/
class WaterOverlay : public juce::Component
{
public:
    WaterOverlay();

    void setActive (bool shouldBeActive) { active = shouldBeActive; }
    void setDepth (float depth01) { depth = juce::jlimit (0.0f, 1.0f, depth01); }
    void update (double now);

    float getAmount() const noexcept { return amount; }
    bool isSubmerged() const noexcept { return amount > 0.6f; }

    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override { return false; }

private:
    bool active = false;
    float amount = 0.0f, depth = 0.5f;
    double now = 0, lastNow = 0;
};
