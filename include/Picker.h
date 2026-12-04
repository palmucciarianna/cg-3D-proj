// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Picker (Selezione 3D via Ray Picking)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Converte un click 2D del mouse (in pixel schermo) in un raggio 3D nello
//      spazio del mondo (`PickingRay`) e individua l'oggetto più vicino colpito.
//
// 2. A CHI È COLLEGATA:
//    - Creata in: `main.cpp` (`Picker picker(0.20f)`).
//    - Usata da: `InputController` e `ViewportManager` (`pickAtCursor`).
//    - Interroga: `Scene` (ancore degli oggetti) e `Camera` (matrici View/Projection).
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Ray Casting / Unprojection: trasforma `(x, y)` da viewport pixel a NDC `[-1, 1]`,
//      poi applica `(Projection * View)^-1` per ottenere il raggio 3D.
//    - Intersezione Raggio-Sfera: risolve l'equazione quadratica `|O + tD - C|^2 = r^2`
//      sul centro dell'anchor di ciascun `Object`, scegliendo la `t` minima positiva.
// ============================================================================

#pragma once

#include <glm/glm.hpp>

class Scene;
class Camera;

// Raggio nello spazio del mondo, con direzione normalizzata.
struct PickingRay {
    // Punto di origine del raggio nello spazio del mondo (World Space).
    glm::vec3 origin{0.0f};
    // Versore di direzione del raggio nello spazio del mondo (normalizzato).
    glm::vec3 direction{0.0f, 0.0f, -1.0f};
};

// Selezione degli oggetti tramite intersezione raggio-sfera.
// Ogni sfera e' centrata nel vertice-anchor realmente disegnato da Geometry::drawAnchor().
class Picker {
public:
    // Costruttore: imposta il raggio di picking 3D iniziale (validato positivo).
    explicit Picker(float radius = 0.20f);

    // Le coordinate del mouse sono espresse in pixel del framebuffer,
    // con origine nell'angolo superiore sinistro.
    // Restituisce l'indice dell'istanza selezionata, oppure -1.
    int pick(const Scene& scene, const Camera& camera,
             int width, int height, int x, int y,
             const glm::mat4* projectionOverride = nullptr) const;

    // Genera un raggio 3D nello spazio del mondo a partire dalle coordinate 2D del cursore.
    static PickingRay createRay(const Camera& camera,
                                int width, int height, int x, int y,
                                const glm::mat4* projectionOverride);
    // Imposta il raggio 3D di picking (lancia std::invalid_argument se <= 0 o non finito).
    void setPickingRadius(float radius);
    // Restituisce il raggio 3D di picking corrente.
    float pickingRadius() const;
    // Imposta la tolleranza di selezione in pixel attorno all'anchor proiettato su schermo.
    void setAnchorPickRadiusPixels(float pixels);
    // Restituisce la tolleranza corrente di selezione in pixel.
    float anchorPickRadiusPixels() const { return anchorPickRadiusPixels_; }

private:
    // Raggio di tolleranza nello spazio 3D per eventuali test sferici.
    float radius_ = 0.20f;
    // Raggio di tolleranza in pixel dello schermo attorno al punto anchor proiettato.
    float anchorPickRadiusPixels_ = 7.0f;

    // Calcola l'intersezione analitica tra un raggio 3D e una sfera (restituisce la distanza `hitDistance`).
    static bool intersectSphere(const PickingRay& ray,
                                const glm::vec3& center, float radius,
                                float& hitDistance);
};
