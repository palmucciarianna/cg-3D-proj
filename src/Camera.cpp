// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Camera.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa il calcolo delle matrici View (`glm::lookAt`) e Projection (`glm::perspective`).
//    - Implementa i modelli di navigazione 3D: orbita sferica attorno al target,
//      zoom radiale, spostamento locale e modalità Free Look (yaw/pitch FPS).
//
// 2. A CHI È COLLEGATA:
//    - Dichiarata in `Camera.h`; invocata da `Renderer`, `Picker`, `InputController`
//      e `ViewportManager`.
//
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - View Matrix (`glm::lookAt`): costruisce la base ortonormale della camera
//      (forward, right, up) per portare i vertici dal World Space al Camera Space.
//    - Coordinate Sferiche (`orbit`): converte l'offset `(x, y, z)` in `(radius, theta, phi)`
//      con clamp su `phi` (`[-1.45, 1.45]` rad) per evitare il Gimbal Lock ai poli.
//    - Free Look (`rotateFreeLook`): aggiorna `yaw` e `pitch` mantenendo fissa `position`
//      e ruotando `target` alla stessa distanza per transizioni fluide con l'orbita.
// ============================================================================

#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

// ============================================================================
// Calcolo della View Matrix
// ============================================================================
glm::mat4 Camera::view() const {
    // glm::lookAt costruisce la matrice di vista dato il punto di osservazione (position),
    // il punto osservato (target) e il vettore verticale di riferimento (up).
    return glm::lookAt(position,target,up);}

// ============================================================================
// Calcolo della Projection Matrix Prospettica
// ============================================================================
glm::mat4 Camera::projection(float aspect) const {
    // glm::perspective crea il frustum prospettico:
    // - fovDegrees convertito in radianti
    // - aspect: rapporto larghezza/altezza del viewport
    // - 0.1f: piano near (distanza minima visibile)
    // - 600.0f: piano far (distanza massima visibile)
    return glm::perspective(glm::radians(fovDegrees),aspect,0.1f,600.0f);}

// ============================================================================
// Navigazione Orbitale (Coordinate Sferiche attorno al Target)
// ============================================================================
void Camera::orbit(float horizontal,float vertical) {
    // Calcola il vettore spostamento dal target alla posizione della camera.
    glm::vec3 offset=position-target;
    // Calcola il raggio (distanza euclidea tra camera e target).
    float radius=glm::length(offset);
    // Calcola l'angolo azimutale corrente (theta) sul piano XZ e somma l'incremento orizzontale.
    float theta=std::atan2(offset.z,offset.x)+horizontal;
    // Calcola l'angolo di elevazione corrente (phi) rispetto al piano XZ e somma l'incremento verticale.
    float phi=std::asin(offset.y/radius)+vertical;
    // Limita phi tra -1.45 e +1.45 radianti (~±83°) per evitare il ribaltamento ai poli (Gimbal Lock).
    phi=std::clamp(phi,-1.45f,1.45f);
    // Riconverte le coordinate sferiche (radius, theta, phi) in coordinate cartesiane rispetto al target.
    position=target+radius*glm::vec3(std::cos(phi)*std::cos(theta),std::sin(phi),std::cos(phi)*std::sin(theta));
}

// ============================================================================
// Zoom Radiale verso/dal Target
// ============================================================================
void Camera::zoom(float amount) {
    // Vettore dal target alla camera.
    glm::vec3 offset=position-target;
    // Calcola la nuova distanza sommando `amount` e la vincola nell'intervallo [3.0, 80.0].
    float distance=std::clamp(glm::length(offset)+amount,3.0f,80.0f);
    // Riposiziona la camera lungo la stessa direzione normalizzata alla nuova distanza.
    position=target+glm::normalize(offset)*distance;
}

// ============================================================================
// Spostamento Locale della Camera (Pan / Traslazione Libera)
// ============================================================================
void Camera::moveLocal(float forward, float right, float vertical) {
    // Calcola il versore "avanti" (dal punto di vista della camera verso il target).
    glm::vec3 front=glm::normalize(target-position);
    // Calcola il versore "destra" tramite prodotto vettoriale tra front e up.
    glm::vec3 side=glm::normalize(glm::cross(front,up));
    // Combina gli spostamenti lungo i tre assi locali della camera.
    glm::vec3 movement=front*forward+side*right+up*vertical;
    // Trasla sia la posizione sia il target della stessa quantità per mantenere l'orientamento.
    position+=movement;
    target+=movement;
}

// ============================================================================
// Free Look: Rotazione dello Sguardo (Stile FPS)
// ============================================================================
// Free Look: yaw e pitch derivati dall'orientamento corrente.
// Conserviamo la distanza tra position e target, evitando salti quando
// si passa dalla navigazione orbitale a Free Look e viceversa.
void Camera::rotateFreeLook(float deltaX, float deltaY, float sensitivity) {
    // Vettore direzione dallo sguardo corrente (da position verso target).
    glm::vec3 direction = target - position;
    // Conserva la distanza attuale tra position e target.
    float distance = glm::length(direction);
    // Protezione contro vettore nullo: se position == target, usa -Z come default.
    if (distance < 1e-5f) { direction = glm::vec3(0, 0, -1); distance = 1.0f; }
    // Normalizza la direzione per estrarre gli angoli di Eulero.
    direction /= distance;
    // Estrae l'angolo orizzontale (yaw) sul piano XZ.
    float yaw = std::atan2(direction.z, direction.x);
    // Estrae l'angolo verticale (pitch), proteggendo asin con clamp in [-1, 1].
    float pitch = std::asin(std::clamp(direction.y, -1.0f, 1.0f));
    // Aggiorna yaw con il movimento orizzontale del mouse scalato per la sensibilità.
    yaw += deltaX * sensitivity;
    // Aggiorna pitch (segno meno perché in schermo Y cresce verso il basso) con clamp anti-ribaltamento.
    pitch = std::clamp(pitch - deltaY * sensitivity, -1.45f, 1.45f);
    // Ricostruisce il versore direzione dai nuovi angoli yaw e pitch.
    const glm::vec3 front(std::cos(pitch) * std::cos(yaw),
                          std::sin(pitch),
                          std::cos(pitch) * std::sin(yaw));
    // Aggiorna il target mantenendo fissa la posizione della camera e la distanza originale.
    target = position + distance * glm::normalize(front);
}

// ============================================================================
// Free Look: Locomozione sul Piano Orizzontale XZ
// ============================================================================
// La locomozione resta parallela al terreno; solo Q/E cambia quota.
void Camera::moveFreeLook(float forward, float right, float vertical) {
    // Direzione corrente dello sguardo.
    glm::vec3 direction = target - position;
    // Lunghezza della proiezione sul piano orizzontale XZ.
    float horizontalLength = glm::length(glm::vec2(direction.x, direction.z));
    // Versore "avanti" proiettato sul piano XZ (y = 0) se valido, altrimenti -Z di default.
    glm::vec3 flatFront = horizontalLength > 1e-5f
        ? glm::vec3(direction.x / horizontalLength, 0.0f,
                    direction.z / horizontalLength)
        : glm::vec3(0, 0, -1);
    // Versore "destra" sul piano orizzontale (prodotto vettoriale con l'asse Y globale).
    glm::vec3 side = glm::normalize(glm::cross(flatFront, glm::vec3(0,1,0)));
    // Calcola il vettore spostamento: avanti/indietro e destra/sinistra sul piano XZ, quota lungo Y.
    glm::vec3 movement = flatFront * forward + side * right
                       + glm::vec3(0,1,0) * vertical;
    // Applica lo spostamento a entrambi position e target.
    position += movement;
    target += movement;
}
