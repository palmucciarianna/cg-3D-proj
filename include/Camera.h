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
class Camera {
public:
    glm::vec3 position{0,4,18};
    glm::vec3 target{0,0,0};
    glm::vec3 up{0,1,0};
    float fovDegrees=45.0f;
    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;
    void orbit(float horizontal,float vertical);
    void zoom(float amount);
    void moveLocal(float forward, float right, float vertical);
    // Free Look: rotazione dello sguardo e movimento sul piano XZ.
    // Non modificano le funzioni preesistenti.
    void rotateFreeLook(float deltaX, float deltaY, float sensitivity);
    void moveFreeLook(float forward, float right, float vertical);
};
