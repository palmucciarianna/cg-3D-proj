// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Input.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa le callback GLFW di basso livello per tastiera (chiusura su ESC),
//      tracciamento della posizione del mouse e aggiornamento del viewport OpenGL.
// 2. A CHI È COLLEGATA:
//    - Dichiarata in Input.h; registrabile su GLFWwindow* tramite glfwSet*Callback.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Conversione coordinate finestra (origine top-left) -> coordinate OpenGL (bottom-left):
//      mouseY = height - ypos.
//    - Aggiornamento della trasformazione da NDC a coordinate finestra tramite glViewport.
// ============================================================================

// GLAD va incluso prima di qualsiasi header OpenGL/GLFW per caricare i puntatori a funzione.
#include <glad/glad.h>
// Dichiarazioni del namespace Input.
#include "Input.h"

namespace Input
{
    // Inizializzazione delle coordinate globali del cursore a (0, 0).
    double mouseX = 0.0;
    double mouseY = 0.0;

    // ========================================================================
    // Callback Tastiera
    // ========================================================================
    void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
    {
        // Parametri non utilizzati in questa callback minima; cast a void per evitare warning.
        (void)scancode;
        (void)mods;

        // Se viene premuto il tasto ESC, segnala a GLFW di chiudere la finestra al prossimo ciclo.
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    // ========================================================================
    // Callback Posizione Cursore
    // ========================================================================
    void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos)
    {
        // Dimensioni correnti del framebuffer in pixel.
        int width = 0;
        int height = 0;
        // Legge larghezza e altezza reali del framebuffer per supportare schermi HiDPI/Retina.
        glfwGetFramebufferSize(window, &width, &height);

        // La coordinata X in spazio finestra coincide con quella OpenGL (da sinistra verso destra).
        mouseX = xpos;
        // Inverte l'asse Y: GLFW usa origine in alto a sinistra, OpenGL in basso a sinistra.
        mouseY = static_cast<double>(height) - ypos;
    }

    // ========================================================================
    // Callback Ridimensionamento Framebuffer
    // ========================================================================
    void framebufferSizeCallback(GLFWwindow* window, int width, int height)
    {
        // Puntatore alla finestra non necessario per glViewport.
        (void)window;
        // Aggiorna il rettangolo di rendering OpenGL (origine 0,0, larghezza width, altezza height)
        // così il mapping da NDC [-1, 1] a pixel schermo rimane proporzionato.
        glViewport(0, 0, width, height);
    }
}
