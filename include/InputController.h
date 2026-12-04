// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: InputController (Logica Interazione Scena)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Gestisce tutta l'interazione ad alto livello dell'utente nella scena 3D:
//      * Navigazione camera (orbit, zoom, WASD, Free Look con TAB).
//      * Selezione oggetti tramite Ray Picking (`updateSelectionAndHover`).
//      * Trascinamento interattivo sugli assi/piani (tasto G + mouse, 1/2/3, T/R/H).
//      * Commutazione vista multipla a 4 viewport (`F5`) e label hover.
//
// 2. A CHI È COLLEGATA:
//    - Invocata da: main.cpp ad ogni frame (`update`, `updateSelectionAndHover`, `drawHoveredLabel`).
//    - Coordina: Camera, Scene, GuiLayer, Picker, ViewportManager.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Unprojection & Dragging su Piano: proietta il raggio del cursore sul piano di
//      spostamento (`planeNormal`) e converte lo spostamento dal World Space allo spazio
//      del nodo padre (`parentToWorld`) per aggiornare `Transform::position`.
// ============================================================================

// Evita inclusioni multiple di questo header durante la compilazione.
#pragma once

// Tipi matematici GLM (vec3, mat3) usati nello stato di trascinamento su piano.
#include <glm/glm.hpp>

// Dichiarazioni anticipate (forward declarations) per ridurre le dipendenze di compilazione.
struct GLFWwindow;
struct Transform;
class Camera;
class Scene;
class GuiLayer;
class Picker;
class ViewportManager;

// Gestisce l'interazione utente; non possiede Scene, Camera o GuiLayer.
// Il main gestisce il ciclo OpenGL e la costruzione della scena.
class InputController {
public:
    // Aggiorna ogni frame tutta la logica di input: tastiera, Free Look (F6), TRS,
    // navigazione camera/orbit/pan e trascinamento interattivo (G + mouse).
    void update(GLFWwindow* window, Camera& camera, Scene& scene,
                GuiLayer& gui, const Picker& picker,
                ViewportManager& viewportManager, float dt);

    // Dopo update() e prima del disegno delle viewport:
    // applica la selezione pendente e restituisce l'indice dell'Object sotto il mouse (-1 se nessuno).
    int updateSelectionAndHover(GLFWwindow* window, Scene& scene,
                                Camera& camera, GuiLayer& gui,
                                const Picker& picker,
                                ViewportManager& viewportManager);

    // Disegna in overlay (ForegroundDrawList di ImGui) il nome dell'Object sotto il puntatore.
    static void drawHoveredLabel(const Scene& scene, int hoveredIndex);

    // Restituisce true se la modalità spostamento interattivo (tasto G) è attiva.
    bool moveMode() const { return state_.moveMode; }
    // Restituisce true mentre l'utente sta trascinando un oggetto con il mouse.
    bool moving() const { return state_.moving; }
    // Restituisce true se la camera è in modalità Free Look (tasto F6, cursore catturato).
    bool freeLook() const { return state_.freeLook; }

private:
    // Stato interno persistente tra un frame e il successivo per gestire click, drag e edge-trigger dei tasti.
    struct InputState {
        bool mouseDown = false;          // Stato del tasto sinistro del mouse al frame precedente.
        bool pickPending = false;        // True se un click breve ha richiesto un ray picking al prossimo passo.
        double pickX=0,pickY=0;          // Coordinate cursore memorizzate per il ray picking pendente.
        double pressedX=0,pressedY=0;    // Coordinate cursore al momento della pressione del tasto sinistro.
        bool canPick=false;              // True se il gesto corrente può ancora risolversi in un click di selezione (< 4 px).
        bool draggingScene = false;      // True se il tasto sinistro è stato premuto fuori dalla GUI per orbit/pan.
        int navigationRegionKind = -1;   // Viewport in cui è iniziato il drag (0=XY, 1=XZ, 2=YZ, 3=Prospettica, -1=nessuna).
        bool previousTab = false;        // Stato precedente del tasto TAB (edge detection per toggle navigazione).
        bool previousSpace = false;      // Stato precedente di SPACE (edge detection per toggle wireframe).
        bool previousDelete = false;     // Stato precedente di DELETE (edge detection per eliminazione oggetto).
        bool previousF5 = false;         // Stato precedente di F5 (edge detection per toggle 4 viewport).
        bool previousF6 = false;         // Stato precedente di F6 (edge detection per toggle Free Look).
        bool freeLook = false;           // True quando la camera è in modalità Free Look FPS.
        bool freeLookMouseReady = false; // True dopo la prima lettura del cursore in Free Look (evita salti iniziali).
        double freeLookLastX = 0.0;      // Ultima posizione X del cursore in modalità Free Look.
        double freeLookLastY = 0.0;      // Ultima posizione Y del cursore in modalità Free Look.
        bool previousG = false;          // Stato precedente del tasto G (edge detection per moveMode).
        bool previousEscape = false;     // Stato precedente di ESC (edge detection per annulla/chiudi).
        bool moveMode = false;           // True quando la modalità spostamento G è abilitata.
        bool moving = false;             // True durante il trascinamento attivo di un oggetto selezionato.
        Transform* moveTarget = nullptr; // Puntatore alla Transform dell'Object attualmente trascinato.
        glm::vec3 originalPosition{0.0f};        // Posizione locale iniziale al mouse-down (usata anche per annullare con ESC).
        glm::vec3 anchorAtPress{0.0f};           // Posizione world dell'anchor al momento della pressione del mouse.
        glm::vec3 grabPoint{0.0f};               // Punto di intersezione iniziale raggio-piano al mouse-down.
        glm::vec3 planeNormal{0.0f,1.0f,0.0f};   // Normale del piano di trascinamento (dipende dalla viewport attiva).
        glm::mat3 parentToWorld{1.0f};           // Parte lineare della matrice del nodo padre per convertire delta world -> locale.
        int dragRegionKind = 3;          // Tipo di viewport in cui è iniziato il drag dell'oggetto.
        double lastX = 0.0;              // Posizione X del cursore al frame precedente (per delta orbit/pan).
        double lastY = 0.0;              // Posizione Y del cursore al frame precedente (per delta orbit/pan).
    };

    // Istanza dello stato di input associata al controller.
    InputState state_;
};
