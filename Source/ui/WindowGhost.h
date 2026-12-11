#pragma once

#include "Theme.h"

/*  Durante la animacion de apertura deja la ventana de la DAW "fantasma": fondo
    transparente, sin sombra y sin barra de titulo visible, para que solo se vea el movil.
    Al terminar lo restaura todo. Solo hace algo en macOS; en el resto no hace nada. */
class WindowGhost
{
public:
    WindowGhost() = default;
    ~WindowGhost() { leave(); }

    void enter (juce::Component& editor);
    void leave();
    bool isActive() const { return window != nullptr; }

private:
    void* window = nullptr;
    bool wasOpaque = true, hadShadow = true, titleWasHidden = false, titlebarWasTransparent = false;
    float bgR = 0.97f, bgG = 0.97f, bgB = 0.97f, bgA = 1.0f;
};
