// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Picker.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa il Ray Casting (`createRay`), l'intersezione analitica
//      raggio-sfera (`intersectSphere`) e la selezione 2D/3D degli anchor
//      (`pick`) proiettando il centro dell'Object sullo schermo.
//
// 2. A CHI È COLLEGATA:
//    - Dichiarata in `Picker.h`; invocata da `ViewportManager` (`cursorRay`,
//      `pickAtCursor`) e `InputController`.
//    - Usa `Scene` (ancore degli oggetti) e `Camera` (matrici View/Projection).
//
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Unprojection (`createRay`): converte il pixel `(x, y)` in NDC `[-1, 1]`,
//      moltiplica i punti sul piano near (`z = -1`) e far (`z = +1`) per
//      `(Projection * View)^-1` e divide per `w` (divisione prospettica inversa).
//    - Intersezione Raggio-Sfera (`intersectSphere`): risolve `t^2 + 2bt + c = 0`
//      con `b = dot(O - C, D)` e `c = |O - C|^2 - r^2`.
//    - Screen-Space Anchor Picking (`considerScreenAnchor`): proietta l'anchor in
//      pixel e sceglie l'Object più vicino al click (a parità, il più vicino in `ndc.z`).
// ============================================================================

#include "Picker.h"
#include "Scene.h"
#include "Camera.h"

#include <glm/gtc/matrix_inverse.hpp>
#include <cmath>
#include <algorithm>
#include <limits>
#include <stdexcept>

// ============================================================================
// Costruttore e Setter di Configurazione
// ============================================================================
Picker::Picker(float radius) {
    // Valida e memorizza il raggio di picking iniziale.
    setPickingRadius(radius);
}

void Picker::setPickingRadius(float radius) {
    // Rifiuta raggi non finiti, nulli o negativi.
    if (!std::isfinite(radius) || radius <= 0.0f)
        throw std::invalid_argument("Il raggio di picking deve essere positivo");
    // Aggiorna il raggio 3D.
    radius_ = radius;
}

float Picker::pickingRadius() const {
    // Restituisce il raggio 3D corrente.
    return radius_;
}

void Picker::setAnchorPickRadiusPixels(float pixels) {
    // Rifiuta tolleranze in pixel non finite, nulle o negative.
    if (!std::isfinite(pixels) || pixels <= 0.0f)
        throw std::invalid_argument("Il raggio di picking in pixel deve essere positivo");
    // Aggiorna la tolleranza in pixel.
    anchorPickRadiusPixels_ = pixels;
}

// ============================================================================
// Generazione del Raggio 3D (Unprojection da Pixel Schermo a World Space)
// ============================================================================
PickingRay Picker::createRay(const Camera& camera,
                             int width, int height, int x, int y,
                             const glm::mat4* projectionOverride) {
    // 1. Dal centro del pixel alle coordinate normalizzate NDC.
    // Aggiunge 0.5f per campionare il centro del pixel; X mappa [0, width] -> [-1, 1].
    const float xNdc = 2.0f * (static_cast<float>(x) + 0.5f) / width - 1.0f;
    // Y inverte l'asse perché in schermo Y=0 è in alto mentre in NDC Y=+1 è in alto.
    const float yNdc = 1.0f - 2.0f * (static_cast<float>(y) + 0.5f) / height;

    // 2. Invertiamo la trasformazione vista-proiezione.
    const glm::mat4 view = camera.view();
    // Usa la proiezione esterna (es. ortografica in vista CAD) se presente, altrimenti prospettica.
    const glm::mat4 projection = projectionOverride
        ? *projectionOverride : camera.projection(float(width) / height);
    // Calcola la matrice inversa per passare da Clip/NDC Space a World Space.
    const glm::mat4 inverseVP = glm::inverse(projection * view);

    // 3. Ricostruiamo due punti world sul raggio: piano near e far.
    // Trasforma il punto sul piano near (z_ndc = -1) e sul piano far (z_ndc = +1).
    glm::vec4 nearWorld = inverseVP * glm::vec4(xNdc, yNdc, -1.0f, 1.0f);
    glm::vec4 farWorld  = inverseVP * glm::vec4(xNdc, yNdc,  1.0f, 1.0f);
    // Normalizzazione omogenea (divide per w per ottenere coordinate 3D cartesiane).
    nearWorld /= nearWorld.w;
    farWorld  /= farWorld.w;

    // Estrae la posizione dell'occhio della camera in World Space invertendo la View Matrix.
    const glm::vec3 cameraPosition = glm::vec3(
        glm::inverse(view) * glm::vec4(0, 0, 0, 1));

    PickingRay ray;
    // In prospettiva tutti i raggi partono dalla camera.
    // In ortografia hanno origini diverse sul piano near e sono paralleli.
    ray.origin = projectionOverride ? glm::vec3(nearWorld) : cameraPosition;
    // Calcola la direzione normalizzata dal punto iniziale verso il punto sul piano far.
    ray.direction = glm::normalize(
        glm::vec3(farWorld) - (projectionOverride ? glm::vec3(nearWorld) : cameraPosition));
    return ray;
}

// ============================================================================
// Intersezione Analitica Raggio-Sfera
// ============================================================================
bool Picker::intersectSphere(const PickingRay& ray,
                             const glm::vec3& center, float radius,
                             float& hitDistance) {
    // |O + tD - C|^2 = r^2. Poiche' |D| = 1:
    // t^2 + 2bt + c = 0, con b = (O-C).D, c = |O-C|^2-r^2.
    // Vettore dal centro della sfera all'origine del raggio.
    const glm::vec3 m = ray.origin - center;
    // Coefficiente b ridotto della formula quadratica.
    const float b = glm::dot(m, ray.direction);
    // Termine noto c: negativo se l'origine è dentro la sfera.
    const float c = glm::dot(m, m) - radius * radius;
    // Discriminante ridotto (delta / 4 = b^2 - c).
    const float delta = b * b - c;

    // Se delta < 0 il raggio non interseca la sfera.
    if (delta < 0.0f)
        return false;

    // Radice quadrata del discriminante.
    const float root = std::sqrt(delta);
    // Prima intersezione (ingresso nella sfera).
    const float entry = -b - root;
    // Seconda intersezione (uscita dalla sfera).
    const float exit = -b + root;

    // Se l'ingresso è davanti all'origine (t >= 0), restituisce quella distanza.
    if (entry >= 0.0f) {
        hitDistance = entry;
        return true;
    }
    // Se solo l'uscita è davanti (camera interna alla sfera), restituisce exit.
    if (exit >= 0.0f) {
        hitDistance = exit;  // Camera dentro la sfera.
        return true;
    }
    // Entrambe le intersezioni sono dietro l'origine del raggio.
    return false;
}

// ============================================================================
// Helper Privato per Valutare un Anchor Proiettato sullo Schermo
// ============================================================================
// Seleziona un anchor nello spazio dello schermo.
// La dimensione dell'anchor viene regolata dalla GUI; il raggio di picking
// in pixel e' aggiornato dal main per seguire la dimensione visibile.
// Lavorare in pixel evita che una sfera di picking 3D intercetti
// un altro oggetto in prospettiva, specialmente a grande distanza.
namespace {
// Soglia quadratica di distanza in pixel entro cui due anchor sono considerati sovrapposti.
constexpr float DISTANCE_EPSILON = 0.01f;

// Valuta se l'anchor 3D `worldCenter` proiettato su schermo cade entro `pickRadiusPixels` dal click del mouse
// e aggiorna l'indice migliore (`selectedIndex`) privilegiando la distanza in pixel e poi la profondità Z.
void considerScreenAnchor(const glm::vec3& worldCenter, int instanceIndex,
                          float pickRadiusPixels,
                          const glm::mat4& viewProjection,
                          int width, int height, int mouseX, int mouseY,
                          int& selectedIndex, float& bestPixelDistance2,
                          float& bestDepth) {
    // Trasforma il centro 3D dell'anchor in Clip Space.
    const glm::vec4 clip = viewProjection * glm::vec4(worldCenter, 1.0f);
    // Prospettiva: clip.w <= 0 indica un punto dietro la camera.
    if (!std::isfinite(clip.w) || clip.w <= 0.00001f) return;

    // Divisione prospettica per ottenere le coordinate normalizzate NDC [-1, 1].
    const glm::vec3 ndc = glm::vec3(clip) / clip.w;
    // Scarta eventuali valori non finiti (NaN/Inf).
    if (!std::isfinite(ndc.x) || !std::isfinite(ndc.y) || !std::isfinite(ndc.z))
        return;
    // I punti fuori dal volume di clipping non possono essere cliccati.
    if (ndc.x < -1.0f || ndc.x > 1.0f ||
        ndc.y < -1.0f || ndc.y > 1.0f ||
        ndc.z < -1.0f || ndc.z > 1.0f) return;

    // Il mouse usa origine in alto a sinistra, come le coordinate GLFW.
    // Converte da NDC [-1, 1] a coordinate pixel del viewport.
    const float screenX = (ndc.x + 1.0f) * 0.5f * width - 0.5f;
    const float screenY = (1.0f - ndc.y) * 0.5f * height - 0.5f;
    // Scarto orizzontale e verticale rispetto alla posizione del click.
    const float dx = screenX - mouseX;
    const float dy = screenY - mouseY;
    // Distanza euclidea al quadrato in pixel (evita la radice quadrata).
    const float distance2 = dx * dx + dy * dy;
    // Se il cursore è fuori dal raggio di tolleranza in pixel, ignora questo anchor.
    if (distance2 > pickRadiusPixels * pickRadiusPixels)
        return;

    // Prima scegliamo il punto piu' vicino al click; in caso di
    // sovrapposizione quasi perfetta, quello piu' vicino alla camera.
    if (selectedIndex < 0 ||
        distance2 < bestPixelDistance2 - DISTANCE_EPSILON ||
        (std::abs(distance2 - bestPixelDistance2) <= DISTANCE_EPSILON &&
         ndc.z < bestDepth)) {
        selectedIndex = instanceIndex;
        bestPixelDistance2 = distance2;
        bestDepth = ndc.z;
    }
}
} // namespace

// ============================================================================
// Selezione dell'Oggetto sotto il Cursore
// ============================================================================
int Picker::pick(const Scene& scene, const Camera& camera,
                 int width, int height, int x, int y,
                 const glm::mat4* projectionOverride) const {
    // Controlla che dimensioni viewport e coordinate del cursore siano valide.
    if (width <= 0 || height <= 0 ||
        x < 0 || x >= width || y < 0 || y >= height)
        return -1;

    // Calcola la matrice di proiezione (override se presente, altrimenti prospettiva della camera).
    const glm::mat4 projection = projectionOverride
        ? *projectionOverride
        : camera.projection(static_cast<float>(width) / height);
    // Combina proiezione e vista in un'unica matrice View-Projection.
    const glm::mat4 viewProjection = projection * camera.view();

    // Inizializza i tracker del miglior candidato trovato finora.
    int selectedIndex = -1;
    float bestPixelDistance2 = std::numeric_limits<float>::max();
    float bestDepth = std::numeric_limits<float>::max();

    // Stesso anchor unico disegnato dal Renderer: indice di Object.
    for (std::size_t o=0; o<scene.objectCount(); ++o) {
        // Recupera la posizione mondo dell'anchor dell'Object; salta se non disponibile/visibile.
        glm::vec3 center;
        if (!scene.objectAnchorWorld(o, center)) continue;
        // Verifica se il cursore cade entro `anchorPickRadiusPixels_` dall'anchor proiettato.
        considerScreenAnchor(center, static_cast<int>(o), anchorPickRadiusPixels_, viewProjection,
                             width, height, x, y, selectedIndex,
                             bestPixelDistance2, bestDepth);
    }
    // Restituisce l'indice dell'Object selezionato oppure -1 se nessuno è stato colpito.
    return selectedIndex;
}
