// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Camera (Camera 3D Prospettica & Navigazione)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Rappresenta l'osservatore nella scena 3D tramite posizione (`position`),
//      punto osservato (`target`), vettore verticale (`up`) e campo visivo (`fovDegrees`).
//    - Calcola la View Matrix (`view()`) e la Projection Matrix (`projection(aspect)`).
//    - Supporta navigazione orbitale (`orbit`, `zoom`), spostamento locale (`moveLocal`)
//      e modalità Free Look (`rotateFreeLook`, `moveFreeLook`).
//
// 2. A CHI È COLLEGATA:
//    - Creata in: main.cpp (`camera`), e istanziata internamente da ViewportManager
//      per la vista prospettica in modalità 4-view (`perspectiveFourCamera_`).
//    - Usata da: Renderer, Picker, InputController, ViewportManager.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Matrice di Vista (LookAt): trasforma le coordinate dal World Space al Camera/View Space
//      costruendo la base ortonormale (forward, right, up) tramite prodotto vettoriale.
//    - Proiezione Prospettica (`glm::perspective`): mappa il frustum 3D nello spazio NDC
//      applicando la divisione prospettica (oggetti lontani appaiono più piccoli).
// ============================================================================

#pragma once
#include <glm/glm.hpp>

// Rappresenta la camera prospettica 3D e gestisce le matrici di vista/proiezione e i movimenti.
class Camera {
public:
    // Posizione corrente dell'occhio/camera nello spazio del mondo (World Space).
    glm::vec3 position{0,4,18};
    // Punto nello spazio 3D verso cui la camera sta guardando (Look-At target).
    glm::vec3 target{0,0,0};
    // Vettore "verso l'alto" (Up vector) usato per definire l'orientamento verticale della camera.
    glm::vec3 up{0,1,0};
    // Campo visivo verticale (Field of View) espresso in gradi.
    float fovDegrees=45.0f;

    // Calcola e restituisce la View Matrix (trasformazione World Space -> View Space).
    glm::mat4 view() const;
    // Calcola e restituisce la Projection Matrix prospettica dato l'aspect ratio (width / height).
    glm::mat4 projection(float aspect) const;
    // Ruota la camera in orbita sferica attorno al punto `target` (angoli in radianti).
    void orbit(float horizontal,float vertical);
    // Avvicina o allontana `position` dal `target` lungo la direzione di vista (clamped).
    void zoom(float amount);
    // Trasla contemporaneamente `position` e `target` lungo gli assi locali della camera.
    void moveLocal(float forward, float right, float vertical);
    // Calcola il vettore spostamento locale senza applicarlo (per verifica collisioni).
    glm::vec3 localMoveDelta(float forward, float right, float vertical) const;
    // Free Look: rotazione dello sguardo e movimento sul piano XZ.
    // Non modificano le funzioni preesistenti.
    // Ruota il `target` attorno a `position` (stile FPS) in base agli spostamenti del mouse.
    void rotateFreeLook(float deltaX, float deltaY, float sensitivity);
    // Muove `position` e `target` parallelamente al piano orizzontale XZ (e verticalmente lungo Y).
    void moveFreeLook(float forward, float right, float vertical);
    // Calcola il vettore spostamento Free Look sul piano XZ senza applicarlo (per verifica collisioni).
    glm::vec3 freeLookMoveDelta(float forward, float right, float vertical) const;
    // Applica uno spostamento già risolto dalle collisioni sia a `position` sia a `target`.
    void applyResolvedMove(const glm::vec3& delta);
};
