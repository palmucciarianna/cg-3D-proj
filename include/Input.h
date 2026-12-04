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

// Evita inclusioni multiple di questo header durante la compilazione.
#pragma once

// Impedisce a GLFW di includere automaticamente gli header OpenGL di sistema (usiamo GLAD).
#define GLFW_INCLUDE_NONE
// Header principale di GLFW per tipi finestra, codici tasti e firme delle callback.
#include <GLFW/glfw3.h>

// Namespace che raccoglie lo stato globale del cursore e le callback GLFW di basso livello.
namespace Input
{
    // Coordinate correnti del cursore in spazio schermo con origine in basso a sinistra (asse Y invertito).
    extern double mouseX;
    extern double mouseY;

    // Callback invocata da GLFW alla pressione/rilascio/ripetizione di un tasto della tastiera.
    void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    // Callback invocata da GLFW ad ogni spostamento del cursore nella finestra.
    void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos);
    // Callback invocata da GLFW quando la dimensione del framebuffer cambia (resize finestra / DPI).
    void framebufferSizeCallback(GLFWwindow* window, int width, int height);
}
