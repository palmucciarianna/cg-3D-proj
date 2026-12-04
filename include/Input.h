// ============================================================================
// GUIDA RAPIDA PER L'ORALE - NAMESPACE: Input (Callback GLFW di Basso Livello)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Raccoglie le callback standard di GLFW per tastiera (`keyCallback`),
//      posizione del cursore (`cursorPositionCallback`) e ridimensionamento del
//      framebuffer (`framebufferSizeCallback`).
//
// 2. A CHI È COLLEGATA:
//    - Registrabile su `GLFWwindow*` e complementare a `InputController`.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Aggiornamento del `glViewport(0, 0, width, height)` al resize della finestra
//      per mantenere corretto il mapping da NDC a coordinate schermo.
// ============================================================================

#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace Input
{
    extern double mouseX;
    extern double mouseY;

    void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos);
    void framebufferSizeCallback(GLFWwindow* window, int width, int height);
}
