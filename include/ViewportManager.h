// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: ViewportManager (Gestione 1 o 4 Viewport)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Coordina il rendering e l'interazione sia in modalità vista singola
//      prospettica sia in modalità multi-vista a 4 quadranti (tasto `F5`):
//      Frontale (+Z), Dall'alto (+Y), Laterale (+X) e Prospettica.
//    - Calcola il bounding box della scena (`updateSceneBounds`) per adattare
//      automaticamente le viste ortografiche e sincronizza il ray picking (`cursorRay`).
//
// 2. A CHI È COLLEGATA:
//    - Creata in: `main.cpp`.
//    - Invocata da: `main.cpp` (`draw`) e `InputController` (`toggleFourViews`,
//      `pickAtCursor`, `cursorRay`, `panOrthographic`, `orbitPerspective`).
//    - Collabora con: `Renderer`, `Scene`, `Camera`, `Picker`.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Proiezione Ortografica vs Prospettica: le 3 viste CAD usano `glm::ortho`
//      (raggi paralleli senza deformazione prospettica, ideale per allineamento);
//      la vista prospettica usa `glm::perspective`.
//    - Multi-Viewport (`glViewport` + `glScissor`): suddivide il framebuffer in
//      4 regioni rettangolari disegnando la scena una volta per ciascuna camera.
// ============================================================================

#pragma once

#include "Camera.h"
#include "Picker.h"
#include <array>
#include <glm/glm.hpp>

struct GLFWwindow;
class Scene;
class Renderer;

// Una porzione del framebuffer in pixel OpenGL (origine in basso a sinistra).
struct ViewRegion {
    // Coordinata X (in pixel OpenGL) dell'angolo inferiore sinistro del quadrante.
    int x = 0;
    // Coordinata Y (in pixel OpenGL) dell'angolo inferiore sinistro del quadrante.
    int y = 0;
    // Larghezza in pixel del quadrante.
    int w = 0;
    // Altezza in pixel del quadrante.
    int h = 0;
    // Tipo di vista associata al quadrante (0 = frontale, 1 = alto, 2 = laterale, 3 = prospettica).
    int kind = 3; // 0 = frontale, 1 = alto, 2 = laterale, 3 = prospettica
};

// Informazioni per lo spostamento di un oggetto nella vista sotto il mouse.
struct MouseRegionRay {
    // Camera attiva nel quadrante sotto il cursore.
    Camera camera;
    // Raggio 3D generato dal cursore nella vista del quadrante.
    PickingRay ray;
    // Tipo di vista del quadrante (0..2 ortografica, 3 prospettica).
    int kind = 3;
};

// Gestisce il passaggio tra vista singola prospettica e modalità CAD a 4 viewport (F5).
class ViewportManager {
public:
    // Restituisce true se è attiva la modalità a 4 viste (F5).
    bool fourViews() const { return fourViews_; }

    // F5: passa fra vista singola e quattro viste.
    // Quando attiviamo le quattro viste, misuriamo la scena (bounding box).
    // La camera principale non viene cambiata.
    void toggleFourViews(const Scene& scene);

    // In modalita' F5 la prospettiva ha una camera propria, modificabile.
    // Orbita la camera prospettica dedicata alla modalità 4 viste.
    void orbitPerspective(float horizontal, float vertical);
    // Trasla la camera prospettica 4-viste e aggiorna di conseguenza i centri ortografici.
    void movePerspective(float forward, float right, float vertical);

    // Sposta (pan) una vista ortografica lungo i suoi assi sullo schermo.
    // Il movimento e' espresso in pixel del mouse, non in coordinate 3D.
    void panOrthographic(int kind, float dx, float dy, int viewportHeight,
                         int viewportWidth);

    // Individua la vista sotto il cursore. -1 se fuori dal framebuffer.
    int regionAtCursor(GLFWwindow* window, double x, double y) const;

    // Rendering della scena con una oppure quattro viewport.
    void draw(const Scene& scene, Renderer& renderer,
              const Camera& camera, int width, int height,
              bool wireframe, bool showAnchor, int selected,
              int hovered = -1, int selectedPart = -1) const;

    // Picking e trascinamento usano ESATTAMENTE le stesse camere e
    // proiezioni utilizzate per il rendering.
    // Calcola il raggio 3D e la camera corrispondenti al quadrante sotto il cursore.
    bool cursorRay(GLFWwindow* window, const Camera& camera,
                   double cursorX, double cursorY,
                   MouseRegionRay& result) const;

    // Esegue il picking dell'oggetto nella vista esatta sotto il cursore.
    int pickAtCursor(GLFWwindow* window, const Scene& scene,
                     const Camera& camera, const Picker& picker,
                     double cursorX, double cursorY) const;

private:
    // Flag di stato: false = vista singola prospettica, true = 4 viste (F5).
    bool fourViews_ = false; // All'avvio: una sola vista prospettica.

    // Bounding box della scena, calcolato quando si preme F5.
    // Indica se il bounding box della scena è già stato calcolato.
    bool hasBounds_ = false;
    // Estremo minimo del bounding box usato per l'auto-fit delle viste.
    glm::vec3 boundsMin_{0.0f};
    // Estremo massimo del bounding box usato per l'auto-fit delle viste.
    glm::vec3 boundsMax_{0.0f};
    // Centro geometrico del bounding box di auto-fit.
    glm::vec3 sceneCenter_{0.0f};

    // Bounding box completo: usato solo per distanze e far plane.
    // Anche gli Object esclusi dall'auto-fit devono rimanere renderizzabili.
    // Estremo minimo dell'intera scena (inclusi oggetti esclusi dall'auto-fit).
    glm::vec3 fullBoundsMin_{0.0f};
    // Estremo massimo dell'intera scena (inclusi oggetti esclusi dall'auto-fit).
    glm::vec3 fullBoundsMax_{0.0f};

    // Stato di navigazione delle QUATTRO viste, indipendente dalla camera singola.
    // Camera persistente usata per il quadrante prospettico in modalità 4 viste.
    Camera perspectiveFourCamera_;
    // Centri di osservazione (target) indipendenti per le 3 viste ortografiche (XY, XZ, YZ).
    std::array<glm::vec3, 3> orthoCenters_{};

    // Calcola il bounding box completo e quello di auto-fit scorrendo la scena.
    void updateSceneBounds(const Scene& scene);
    // Restituisce gli 8 vertici del bounding box di auto-fit (`boundsMin_`..`boundsMax_`).
    std::array<glm::vec3, 8> boundsCorners() const;

    // Estensione ortografica iniziale: cambia solo con il bounding box.
    float orthoHalfHeight(int kind, int width, int height) const;

    // Camera e proiezione per ciascuna delle quattro viste.
    // Costruisce la Camera appropriata per il quadrante `kind` (0..3).
    Camera cameraForRegion(const Camera& mainCamera, int kind,
                           int width, int height) const;
    // Costruisce la matrice di proiezione (ortografica o prospettica) per il quadrante `kind`.
    glm::mat4 projectionForRegion(const Camera& viewCamera,
                                   int kind, int width, int height) const;

    // Suddivide il framebuffer (`width` x `height`) nei 4 rettangoli ViewRegion.
    static std::array<ViewRegion, 4> makeFourRegions(int width, int height);
    // Restituisce l'etichetta testuale da mostrare in overlay per il quadrante `kind`.
    static const char* regionName(int kind);

    // Da coordinate GLFW a coordinate locali del viewport sotto il cursore.
    bool findMouseRegion(GLFWwindow* window, double cursorX, double cursorY,
                         ViewRegion& region, int& localX, int& localY) const;
};
