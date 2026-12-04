// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Renderer (Pipeline di Disegno 3D)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Esegue il rendering completo di una vista 3D: opzionalmente disegna la
//      `Skybox`, poi itera su `Object` e `Instance` visibili della `Scene`,
//      configura le matrici MVP e gli uniform del materiale sullo `Shader`, e
//      disegna la geometria (piena o wireframe) più eventuali anchor e marcatore luce.
//
// 2. A CHI È COLLEGATA:
//    - Creata in: `main.cpp`.
//    - Invocata da: `ViewportManager::draw()` (1 volta in vista singola, 4 volte con F5).
//    - Collabora con: `Shader`, `Scene`, `Camera`, `Skybox`, `GuiLayer` (parametri luce/skybox).
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Pipeline MVP & Normal Matrix: per ogni `Instance` invia `uModel`, `uView`,
//      `uProjection` e la matrice normale `(M^-1)^T` per trasformare correttamente
//      le normali anche in presenza di scale non uniformi.
// ============================================================================

#pragma once

#include "Scene.h"
#include "Shader.h"
#include "Camera.h"
#include "Geometry.h"
#include "ShapeGenerator.h"
#include "Skybox.h"

// Renderer didattico: la sfera gialla indica la posizione della luce.
// La geometria del marcatore non viene inserita nella Scene:
// non e' selezionabile e non altera gli indici delle istanze.
class Renderer {
public:
    explicit Renderer(const Shader& shader)
        : shader_(shader), lightMarker_(ShapeGenerator::sphere(16, 10)) {}

    void draw(const Scene& scene, const Camera& camera, float aspect,
              bool wireframe, bool showAnchor, int selected,
              const glm::mat4* projectionOverride = nullptr,
              int hovered = -1, int selectedPart = -1) const;

    void setAnchorSizePixels(float pixels) {
        anchorSizePixels_ = glm::clamp(pixels, 3.0f, 35.0f);
    }
    float anchorSizePixels() const { return anchorSizePixels_; }

    void setSkyboxEnabled(bool value) { skyboxEnabled_ = value; }
    bool skyboxEnabled() const { return skyboxEnabled_; }

    void setLightPosition(const glm::vec3& position) { lightPosition_ = position; }
    const glm::vec3& lightPosition() const { return lightPosition_; }

    void setShowLightMarker(bool value) { showLightMarker_ = value; }
    bool showLightMarker() const { return showLightMarker_; }

    void setLightMarkerRadius(float value) {
        if (value > 0.0f) lightMarkerRadius_ = value;
    }
    float lightMarkerRadius() const { return lightMarkerRadius_; }

private:
    const Shader& shader_;
    Geometry lightMarker_;
    Skybox skybox_;
    bool skyboxEnabled_ = false;
    float anchorSizePixels_ = 10.0f;
    glm::vec3 lightPosition_{3.0f, 5.0f, 6.0f};
    bool showLightMarker_ = true;
    float lightMarkerRadius_ = 0.25f;
};
