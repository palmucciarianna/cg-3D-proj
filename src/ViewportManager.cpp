// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: ViewportManager.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa la gestione delle viste (singola prospettica vs 4 quadranti CAD):
//      calcolo dell'AABB della scena (`updateSceneBounds`), auto-fit della camera
//      prospettica e delle scale ortografiche, pan ortografico, ray picking
//      coerente per quadrante (`cursorRay`, `pickAtCursor`) e rendering multi-viewport.
//
// 2. A CHI È COLLEGATA:
//    - Dichiarata in `ViewportManager.h`; invocata da `main.cpp` e `InputController`.
//    - Collabora con `Scene`, `Renderer`, `Camera`, `Picker`, `ImGui` (overlay).
//
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Multi-Viewport OpenGL: `glViewport(x, y, w, h)` + `glScissor(x, y, w, h)`
//      con `glClear(GL_DEPTH_BUFFER_BIT)` per isolare disegno e Z-buffer di ciascun quadrante.
//    - Proiezione Ortografica (`glm::ortho`): mantiene invariate le dimensioni degli
//      oggetti con la distanza, calcolando `halfHeight` dall'AABB proiettato sui piani XY/XZ/YZ.
//    - Proiezione di Indicatori 3D su Overlay 2D: proietta la camera prospettica F5
//      nelle 3 viste ortografiche tramite `projection * view` per disegnare posizione e direzione.
// ============================================================================

#include "ViewportManager.h"
#include "Scene.h"
#include "Renderer.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
// Margine del 12%: evita che i palazzi tocchino i bordi del viewport.
constexpr float FIT_MARGIN = 1.12f;

// Calcola il rapporto d'aspetto (width / height) evitando divisioni per zero.
float safeAspect(int width, int height) {
    return static_cast<float>(std::max(width, 1)) / std::max(height, 1);
}
} // namespace

// -----------------------------------------------------------------------------
// 1. CALCOLO DEL BOUNDING BOX DELLA SCENA
// -----------------------------------------------------------------------------
void ViewportManager::updateSceneBounds(const Scene& scene) {
    // Il box completo comprende TUTTI gli oggetti visibili; quello di fit
    // comprende solo gli Object con excludeFromAutoFit == false.
    // Inizializza gli estremi minimi al massimo float e i massimi al minimo float.
    glm::vec3 completeMin(std::numeric_limits<float>::max());
    glm::vec3 completeMax(std::numeric_limits<float>::lowest());
    glm::vec3 fitMin(std::numeric_limits<float>::max());
    glm::vec3 fitMax(std::numeric_limits<float>::lowest());
    bool hasComplete = false;
    bool hasFit = false;

    // Scorre tutti gli Object della scena.
    for (std::size_t oi = 0; oi < scene.objectCount(); ++oi) {
        const Object& owner = scene.object(oi);
        // Ignora gli Object invisibili.
        if (!owner.visible) continue;

        // Scorre tutte le Instance appartenenti all'Object.
        for (const Instance& part : owner.instances) {
            if (!part.visible) continue;
            // Recupera la geometria e il suo bounding box locale (AABB).
            const Geometry& geometry = scene.geometry(part.geometryIndex);
            const glm::vec3 localMin = geometry.boundsMin();
            const glm::vec3 localMax = geometry.boundsMax();
            // Matrice di trasformazione dal spazio locale allo spazio mondo.
            const glm::mat4 world = scene.worldMatrix(oi, part);

            // Trasforma tutti gli 8 vertici dell'AABB locale in World Space per espandere il box globale.
            for (int x = 0; x < 2; ++x) {
                for (int y = 0; y < 2; ++y) {
                    for (int z = 0; z < 2; ++z) {
                        const glm::vec3 local(
                            x ? localMax.x : localMin.x,
                            y ? localMax.y : localMin.y,
                            z ? localMax.z : localMin.z);
                        // Applica la matrice mondo al singolo vertice del box.
                        const glm::vec3 point = glm::vec3(world * glm::vec4(local, 1.0f));
                        // Ignora eventuali coordinate non finite.
                        if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
                            !std::isfinite(point.z)) continue;

                        // Aggiorna gli estremi del bounding box completo.
                        completeMin = glm::min(completeMin, point);
                        completeMax = glm::max(completeMax, point);
                        hasComplete = true;
                        // Se l'Object partecipa all'auto-fit, aggiorna anche `fitMin`/`fitMax`.
                        if (!owner.excludeFromAutoFit) {
                            fitMin = glm::min(fitMin, point);
                            fitMax = glm::max(fitMax, point);
                            hasFit = true;
                        }
                    }
                }
            }
        }
    }

    if (!hasComplete) {
        // Scena vuota: inquadratura di riferimento centrata nell'origine.
        fullBoundsMin_ = boundsMin_ = glm::vec3(-5.0f);
        fullBoundsMax_ = boundsMax_ = glm::vec3(5.0f);
    } else {
        // Salva il box completo per il calcolo di far plane e distanze di sicurezza.
        fullBoundsMin_ = completeMin;
        fullBoundsMax_ = completeMax;
        // Se tutti gli oggetti visibili sono esclusi, usa il box completo.
        boundsMin_ = hasFit ? fitMin : completeMin;
        boundsMax_ = hasFit ? fitMax : completeMax;
    }
    // Segna i bounds come validi e calcola il centro della scena di fit.
    hasBounds_ = true;
    sceneCenter_ = (boundsMin_ + boundsMax_) * 0.5f;
}

// Dichiarazione anticipata dell'helper che inquadra la camera prospettica 4-viste sul bounding box.
void fitFourPerspectiveCamera(Camera& result, const glm::vec3& center,
                              const std::array<glm::vec3, 8>& corners,
                              int width, int height);

// ============================================================================
// Attivazione / Disattivazione Modalità 4 Viste (F5) e Navigazione Dedicata
// ============================================================================
void ViewportManager::toggleFourViews(const Scene& scene) {
    if (!fourViews_) {
        // F5: rifacciamo il fit una sola volta, senza cancellare le modifiche
        // che l'utente fara' successivamente con mouse o tastiera.
        updateSceneBounds(scene);
        // Centra tutte e 3 le viste ortografiche sul centro della scena.
        for (glm::vec3& center : orthoCenters_) center = sceneCenter_;
        // Imposta il FOV standard a 45° e posiziona la camera prospettica 4-viste in modo da inquadrare tutto il box.
        perspectiveFourCamera_.fovDegrees = 45.0f;
        fitFourPerspectiveCamera(perspectiveFourCamera_, sceneCenter_,
                                 boundsCorners(), 1, 1);
    }
    // Commuta lo stato tra vista singola e 4 viste.
    fourViews_ = !fourViews_;
}

void ViewportManager::orbitPerspective(float horizontal, float vertical) {
    // Ruota la camera prospettica F5 solo se siamo in modalità 4 viste con bounds validi.
    if (fourViews_ && hasBounds_) perspectiveFourCamera_.orbit(horizontal, vertical);
}

void ViewportManager::movePerspective(float forward, float right, float vertical) {
    if (!fourViews_ || !hasBounds_) return;

    // Prima memorizziamo il centro della prospettica.
    const glm::vec3 previousTarget = perspectiveFourCamera_.target;

    // moveLocal() trasla insieme posizione e target della camera.
    perspectiveFourCamera_.moveLocal(forward, right, vertical);

    // Anche i centri delle viste ortografiche seguono la traslazione.
    // Non cambiamo pero' la loro orientazione: XY, XZ e YZ restano fissi.
    const glm::vec3 displacement = perspectiveFourCamera_.target - previousTarget;
    for (glm::vec3& center : orthoCenters_) {
        center += displacement;
    }
}

void ViewportManager::panOrthographic(int kind, float dx, float dy,
                                      int viewportHeight, int viewportWidth) {
    // Esegue il pan solo per viste ortografiche valide (kind 0, 1, 2) e dimensioni positive.
    if (!fourViews_ || !hasBounds_ || kind < 0 || kind > 2 || viewportHeight <= 0)
        return;
    // Ricostruisce la camera ortografica del quadrante per estrarne la base locale (right, up).
    const Camera c = cameraForRegion(Camera{}, kind, viewportWidth, viewportHeight);
    const glm::vec3 forward = glm::normalize(c.target - c.position);
    const glm::vec3 right = glm::normalize(glm::cross(forward, c.up));
    const glm::vec3 up = glm::normalize(glm::cross(right, forward));
    // Fattore di conversione da pixel schermo a unità del mondo in proiezione ortografica.
    const float worldPerPixel = 2.0f * orthoHalfHeight(kind, viewportWidth,
                                                      viewportHeight) / viewportHeight;
    // Il trascinamento muove la scena nella direzione del mouse.
    orthoCenters_[kind] -= right * (dx * worldPerPixel);
    orthoCenters_[kind] += up * (dy * worldPerPixel);
}

int ViewportManager::regionAtCursor(GLFWwindow* window, double x, double y) const {
    ViewRegion region;
    int localX = 0, localY = 0;
    // Restituisce il tipo di quadrante sotto il cursore (0..3) oppure -1 se fuori finestra.
    return findMouseRegion(window, x, y, region, localX, localY) ? region.kind : -1;
}

std::array<glm::vec3, 8> ViewportManager::boundsCorners() const {
    // Genera gli 8 vertici combinando le componenti min/max tramite bitmask (i da 0 a 7).
    std::array<glm::vec3, 8> points{};
    for (int i = 0; i < 8; ++i) {
        points[i] = glm::vec3(
            (i & 1) ? boundsMax_.x : boundsMin_.x,
            (i & 2) ? boundsMax_.y : boundsMin_.y,
            (i & 4) ? boundsMax_.z : boundsMin_.z);
    }
    return points;
}

// -----------------------------------------------------------------------------
// 2. CAMERA DELLE QUATTRO VISTE
// -----------------------------------------------------------------------------
Camera ViewportManager::cameraForRegion(const Camera& mainCamera, int kind,
                                        int width, int height) const {
    Camera result = mainCamera;
    // In modalità vista singola restituisce direttamente la camera principale.
    if (!fourViews_ || !hasBounds_) return result;

    // La prospettiva F5 e' una camera PERSISTENTE: i comandi dell'utente
    // agiscono su questa, non su una nuova camera ricreata ogni frame.
    if (kind == 3) return perspectiveFourCamera_;

    // Calcola la distanza di posizionamento delle camere ortografiche in base alla diagonale completa.
    const float diagonal = glm::length(fullBoundsMax_ - fullBoundsMin_);
    const float distance = std::max(35.0f, diagonal * 1.30f);
    // Usa il centro specifico del quadrante ortografico (modificabile dal pan).
    const glm::vec3 center = orthoCenters_[kind];
    result.target = center;
    if (kind == 0) { // Frontale XY (guarda verso -Z, su +Y)
        result.position = center + glm::vec3(0, 0, distance);
        result.up = glm::vec3(0, 1, 0);
    } else if (kind == 1) { // Alto XZ (guarda dall'alto verso -Y, su -Z)
        result.position = center + glm::vec3(0, distance, 0);
        result.up = glm::vec3(0, 0, -1);
    } else { // Laterale YZ (guarda da +X verso -X, su +Y)
        result.position = center + glm::vec3(distance, 0, 0);
        result.up = glm::vec3(0, 1, 0);
    }
    return result;
}

// Calcolo della scala ORTOGRAFICA a partire dall'ingombro della scena.
// Il pan non modifica lo zoom: il riquadro puo' muoversi liberamente.
float ViewportManager::orthoHalfHeight(int kind, int width, int height) const {
    const float aspect = safeAspect(width, height);
    float halfWidth = 0.0f;
    float halfHeight = 0.0f;
    // Proietta ciascuno degli 8 vertici dell'AABB rispetto al centro sul piano della vista.
    for (const glm::vec3& corner : boundsCorners()) {
        const glm::vec3 p = corner - sceneCenter_;
        if (kind == 0) { // XY
            halfWidth = std::max(halfWidth, std::abs(p.x));
            halfHeight = std::max(halfHeight, std::abs(p.y));
        } else if (kind == 1) { // XZ (l'asse verticale e' Z)
            halfWidth = std::max(halfWidth, std::abs(p.x));
            halfHeight = std::max(halfHeight, std::abs(p.z));
        } else { // YZ (l'asse orizzontale e' Z)
            halfWidth = std::max(halfWidth, std::abs(p.z));
            halfHeight = std::max(halfHeight, std::abs(p.y));
        }
    }
    // Garantisce che l'intera larghezza rientri nell'aspect ratio e applica il margine del 12%.
    return std::max(1.0f, std::max(halfHeight, halfWidth / aspect)) * FIT_MARGIN;
}

// Al primo F5 inizializziamo la camera panoramica con il fit del bounding box.
// Questa funzione non viene richiamata per ogni frame.
void fitFourPerspectiveCamera(Camera& result, const glm::vec3& center,
                              const std::array<glm::vec3, 8>& corners,
                              int width, int height) {
    // Imposta target e vettore up standard della camera panoramica.
    result.target = center;
    result.up = glm::vec3(0, 1, 0);
    // Direzione angolata (isometrica) da cui osservare la scena.
    const glm::vec3 direction = glm::normalize(glm::vec3(1.0f, 0.95f, 1.25f));
    // Costruisce la base ortonormale della camera (forward, right, vertical).
    const glm::vec3 forward = -direction;
    const glm::vec3 right = glm::normalize(glm::cross(forward, result.up));
    const glm::vec3 vertical = glm::normalize(glm::cross(right, forward));
    // Tangenti del semi-angolo di apertura verticale (tanY) e orizzontale (tanX).
    const float tanY = std::tan(glm::radians(result.fovDegrees) * 0.5f);
    const float tanX = tanY * safeAspect(width, height);
    float requiredDistance = 1.0f;
    // Per ogni vertice del box, calcola la distanza minima affinché entri nel frustum con margine.
    for (const glm::vec3& corner : corners) {
        const glm::vec3 relative = corner - center;
        const float horizontal = std::abs(glm::dot(relative, right));
        const float verticalExtent = std::abs(glm::dot(relative, vertical));
        const float depth = glm::dot(relative, direction);
        const float projectedRadius = std::max(horizontal / tanX,
                                                verticalExtent / tanY);
        requiredDistance = std::max(requiredDistance,
                                    depth + projectedRadius * FIT_MARGIN);
    }
    // Posiziona la camera lungo `direction` alla distanza calcolata.
    result.position = center + direction * requiredDistance;
}

// La proiezione e' la stessa per disegno, picking e trascinamento.
glm::mat4 ViewportManager::projectionForRegion(const Camera& viewCamera,
                                               int kind, int width, int height) const {
    const float aspect = safeAspect(width, height);
    // In vista singola usa la proiezione standard della camera.
    if (!fourViews_ || !hasBounds_) return viewCamera.projection(aspect);

    // Calcola dinamicamente il piano far in base alla distanza dalla scena e alla sua diagonale.
    const float diagonal = glm::length(fullBoundsMax_ - fullBoundsMin_);
    const float eyeDistance = glm::length(viewCamera.position - sceneCenter_);
    const float farPlane = std::max(200.0f, eyeDistance + diagonal * 2.0f + 10.0f);

    // Quadrante 3: proiezione prospettica.
    if (kind == 3) {
        return glm::perspective(glm::radians(viewCamera.fovDegrees), aspect,
                                0.1f, farPlane);
    }

    // Quadranti 0, 1, 2: proiezione ortografica simmetrica centrata.
    const float halfHeight = orthoHalfHeight(kind, width, height);
    return glm::ortho(-halfHeight * aspect, halfHeight * aspect,
                      -halfHeight, halfHeight, 0.1f, farPlane);
}

// -----------------------------------------------------------------------------
// 3. SUDDIVISIONE E CONVERSIONE DELLE COORDINATE
// -----------------------------------------------------------------------------
std::array<ViewRegion, 4> ViewportManager::makeFourRegions(int width, int height) {
    // Divide il framebuffer in 4 quadranti (in coordinate OpenGL: Y=0 in basso).
    // Alto-sinistra: 0 (Frontale), Alto-destra: 1 (Dall'alto), Basso-sinistra: 2 (Laterale), Basso-destra: 3 (Prospettica).
    const int leftW = width / 2;
    const int bottomH = height / 2;
    return {{{0, bottomH, leftW, height - bottomH, 0},
             {leftW, bottomH, width - leftW, height - bottomH, 1},
             {0, 0, leftW, bottomH, 2},
             {leftW, 0, width - leftW, bottomH, 3}}};
}

const char* ViewportManager::regionName(int kind) {
    // Restituisce il nome visualizzato in alto a sinistra di ciascun quadrante.
    switch (kind) {
        case 0: return "FRONTALE";
        case 1: return "DALL'ALTO";
        case 2: return "LATERALE";
        default: return "PROSPETTICA";
    }
}

bool ViewportManager::findMouseRegion(GLFWwindow* window,
                                      double cursorX, double cursorY,
                                      ViewRegion& region,
                                      int& localX, int& localY) const {
    int fw = 0, fh = 0, ww = 0, wh = 0;
    // Legge dimensioni del framebuffer (pixel fisici, es. Retina/HiDPI) e della finestra (coordinate logiche GLFW).
    glfwGetFramebufferSize(window, &fw, &fh);
    glfwGetWindowSize(window, &ww, &wh);
    if (fw <= 0 || fh <= 0 || ww <= 0 || wh <= 0) return false;

    // Converte le coordinate logiche del cursore in pixel del framebuffer.
    const int px = static_cast<int>(cursorX * fw / ww);
    const int py = static_cast<int>(cursorY * fh / wh);
    // Verifica che il cursore sia dentro i limiti del framebuffer.
    if (px < 0 || px >= fw || py < 0 || py >= fh) return false;

    // Default: intera finestra (vista singola prospettica).
    region = {0, 0, fw, fh, 3};
    if (fourViews_) {
        // Converte la Y da top-left (GLFW) a bottom-left (OpenGL) per confrontarla con ViewRegion.
        const int yGL = fh - 1 - py;
        bool found = false;
        // Cerca quale dei 4 quadranti contiene il punto (px, yGL).
        for (const ViewRegion& candidate : makeFourRegions(fw, fh)) {
            if (px >= candidate.x && px < candidate.x + candidate.w &&
                yGL >= candidate.y && yGL < candidate.y + candidate.h) {
                region = candidate;
                found = true;
                break;
            }
        }
        if (!found) return false;
    }

    // Calcola le coordinate locali al quadrante trovato (origine in alto a sinistra del quadrante).
    localX = px - region.x;
    localY = py - (fh - region.y - region.h);
    return localX >= 0 && localX < region.w &&
           localY >= 0 && localY < region.h;
}

// -----------------------------------------------------------------------------
// 4. RAGGI DI PICKING: STESSA VISTA E STESSA PROIEZIONE DEL RENDERING
// -----------------------------------------------------------------------------
bool ViewportManager::cursorRay(GLFWwindow* window, const Camera& mainCamera,
                                double cursorX, double cursorY,
                                MouseRegionRay& result) const {
    ViewRegion region;
    int x = 0, y = 0;
    // Trova il quadrante e le coordinate locali sotto il cursore.
    if (!findMouseRegion(window, cursorX, cursorY, region, x, y)) return false;

    // Popola `result` con tipo di vista, camera, proiezione e raggio 3D del quadrante.
    result.kind = region.kind;
    result.camera = cameraForRegion(mainCamera, region.kind, region.w, region.h);
    const glm::mat4 projection = projectionForRegion(result.camera, region.kind,
                                                     region.w, region.h);
    result.ray = Picker::createRay(result.camera, region.w, region.h,
                                   x, y, &projection);
    return true;
}

int ViewportManager::pickAtCursor(GLFWwindow* window, const Scene& scene,
                                  const Camera& mainCamera, const Picker& picker,
                                  double cursorX, double cursorY) const {
    ViewRegion region;
    int x = 0, y = 0;
    // Trova il quadrante e le coordinate locali del click.
    if (!findMouseRegion(window, cursorX, cursorY, region, x, y)) return -1;

    // Usa esattamente la stessa camera e matrice di proiezione del rendering di quel quadrante.
    const Camera viewCamera = cameraForRegion(mainCamera, region.kind,
                                               region.w, region.h);
    const glm::mat4 projection = projectionForRegion(viewCamera, region.kind,
                                                     region.w, region.h);
    // Esegue il picking degli anchor nella vista locale.
    return picker.pick(scene, viewCamera, region.w, region.h, x, y, &projection);
}

// -----------------------------------------------------------------------------
// 5. DISEGNO: VISTA SINGOLA INVARIATA, 4 VISTE CON INQUADRATURA AUTOMATICA
// -----------------------------------------------------------------------------
void ViewportManager::draw(const Scene& scene, Renderer& renderer,
                           const Camera& camera, int width, int height,
                           bool wireframe, bool showAnchor,
                           int selected, int hovered, int selectedPart) const {
    // Evita di disegnare se la finestra è minimizzata o ha dimensioni nulle.
    if (width <= 0 || height <= 0) return;

    // Modalità vista singola: imposta il viewport sull'intero schermo e chiama renderer.draw().
    if (!fourViews_) {
        glViewport(0, 0, width, height);
        renderer.draw(scene, camera, safeAspect(width, height),
                      wireframe, showAnchor, selected, nullptr, hovered,
                      selectedPart);
        return;
    }

    // Modalità 4 viste: calcola i 4 rettangoli e abilita GL_SCISSOR_TEST per confinare disegno e clear.
    const auto regions = makeFourRegions(width, height);
    glEnable(GL_SCISSOR_TEST);
    for (const ViewRegion& region : regions) {
        // Imposta area di disegno e area di ritaglio (scissor) sul quadrante corrente.
        glViewport(region.x, region.y, region.w, region.h);
        glScissor(region.x, region.y, region.w, region.h);
        // Pulisce solo il depth buffer del quadrante corrente prima di disegnarlo.
        glClear(GL_DEPTH_BUFFER_BIT);

        // Ottiene camera e proiezione del quadrante e disegna l'intera scena al suo interno.
        const Camera viewCamera = cameraForRegion(camera, region.kind,
                                                  region.w, region.h);
        const glm::mat4 projection = projectionForRegion(viewCamera, region.kind,
                                                          region.w, region.h);
        renderer.draw(scene, viewCamera, safeAspect(region.w, region.h),
                      wireframe, showAnchor, selected, &projection, hovered,
                      selectedPart);
    }
    // Disabilita lo scissor test e ripristina il viewport sull'intero framebuffer.
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, width, height);

    // Titoli e linee divisorie in sovrapposizione ImGui, come nell'originale.
    // Recupera la DrawList in primo piano e le dimensioni logiche del viewport ImGui.
    ImDrawList* overlay = ImGui::GetForegroundDrawList();
    const ImGuiViewport* guiViewport = ImGui::GetMainViewport();
    const ImVec2 origin = guiViewport->Pos;
    const ImVec2 display = guiViewport->Size;
    // Fattori di scala per convertire da pixel framebuffer a coordinate logiche ImGui.
    const float scaleX = display.x / width;
    const float scaleY = display.y / height;
    // Disegna la linea divisoria verticale al centro dello schermo.
    overlay->AddLine(ImVec2(origin.x + display.x * 0.5f, origin.y),
                     ImVec2(origin.x + display.x * 0.5f, origin.y + display.y),
                     IM_COL32(225, 230, 240, 255), 2.0f);
    // Disegna la linea divisoria orizzontale al centro dello schermo.
    overlay->AddLine(ImVec2(origin.x, origin.y + display.y * 0.5f),
                     ImVec2(origin.x + display.x, origin.y + display.y * 0.5f),
                     IM_COL32(225, 230, 240, 255), 2.0f);
    // Cicla sui 4 quadranti per disegnare le etichette e gli indicatori della camera prospettica.
    for (const ViewRegion& region : regions) {
        // Posizione dell'etichetta in alto a sinistra del quadrante (con ombra scura per leggibilità).
        const float x = origin.x + (region.x + 8) * scaleX;
        const float y = origin.y + (height - region.y - region.h + 8) * scaleY;
        overlay->AddText(ImVec2(x + 1, y + 1),
                         IM_COL32(10, 16, 24, 255), regionName(region.kind));
        overlay->AddText(ImVec2(x, y),
                         IM_COL32(250, 252, 255, 255), regionName(region.kind));

        // Nelle tre viste ortografiche mostriamo la camera prospettica F5.
        // L'indicatore NON modifica le matrici: e' un semplice overlay ImGui.
        if (region.kind < 3) {
            const ImU32 markerColor = IM_COL32(255, 217, 72, 255);
            // Posizione e direzione di sguardo della camera prospettica F5.
            const glm::vec3 eye = perspectiveFourCamera_.position;
            const glm::vec3 front = glm::normalize(
                perspectiveFourCamera_.target - perspectiveFourCamera_.position);
            // Calcola la matrice View-Projection del quadrante ortografico corrente.
            const Camera orthoCamera = cameraForRegion(camera, region.kind,
                                                       region.w, region.h);
            const glm::mat4 view = orthoCamera.view();
            const glm::mat4 projection = projectionForRegion(
                orthoCamera, region.kind, region.w, region.h);
            const glm::mat4 viewProjection = projection * view;

            // Dal punto 3D della camera ai pixel della finestra ImGui.
            // Proietta la posizione `eye` nello spazio Clip/NDC del quadrante ortografico.
            const glm::vec4 clip = viewProjection * glm::vec4(eye, 1.0f);
            if (clip.w > 0.0001f) {
                const glm::vec3 ndc = glm::vec3(clip) / clip.w;
                // Se la camera prospettica cade dentro l'inquadratura ortografica, disegna un pallino giallo.
                if (std::abs(ndc.x) <= 1.0f && std::abs(ndc.y) <= 1.0f &&
                    ndc.z >= -1.0f && ndc.z <= 1.0f) {
                    const ImVec2 point(
                        origin.x + (region.x + (ndc.x + 1.0f) * 0.5f * region.w) * scaleX,
                        origin.y + (height - region.y -
                            (ndc.y + 1.0f) * 0.5f * region.h) * scaleY);
                    overlay->AddCircleFilled(point, 5.0f, markerColor);
                }
            }

            // Icona sempre visibile: la freccia indica la direzione
            // della prospettica PROIETTATA nel piano XY, XZ o YZ.
            const glm::vec3 orthoForward = glm::normalize(
                orthoCamera.target - orthoCamera.position);
            const glm::vec3 screenRight = glm::normalize(
                glm::cross(orthoForward, orthoCamera.up));
            const glm::vec3 screenUp = glm::normalize(
                glm::cross(screenRight, orthoForward));
            // Proietta `front` sugli assi dello schermo (Y invertita per ImGui).
            glm::vec2 direction(glm::dot(front, screenRight),
                                -glm::dot(front, screenUp));
            const float directionLength = glm::length(direction);
            // Normalizza la freccia 2D o usa una direzione verticale di ripiego se perpendicolare al piano.
            if (directionLength > 0.0001f)
                direction /= directionLength;
            else
                direction = glm::vec2(0.0f, -1.0f);

            // Centro e punta della bussola/freccia in alto a destra del quadrante.
            const ImVec2 iconCenter(
                origin.x + (region.x + region.w - 34) * scaleX,
                origin.y + (height - region.y - region.h + 28) * scaleY);
            const ImVec2 arrowEnd(iconCenter.x + direction.x * 15.0f,
                                  iconCenter.y + direction.y * 15.0f);
            // Disegna cerchio esterno, punto centrale, asta della freccia e le due alette della punta.
            overlay->AddCircle(iconCenter, 17.0f, markerColor, 24, 1.5f);
            overlay->AddCircleFilled(iconCenter, 3.0f, markerColor);
            overlay->AddLine(iconCenter, arrowEnd, markerColor, 2.5f);
            const ImVec2 wing(-direction.y, direction.x);
            overlay->AddLine(arrowEnd, ImVec2(
                arrowEnd.x - direction.x * 6.0f + wing.x * 4.0f,
                arrowEnd.y - direction.y * 6.0f + wing.y * 4.0f), markerColor, 2.0f);
            overlay->AddLine(arrowEnd, ImVec2(
                arrowEnd.x - direction.x * 6.0f - wing.x * 4.0f,
                arrowEnd.y - direction.y * 6.0f - wing.y * 4.0f), markerColor, 2.0f);
        }
    }
}
