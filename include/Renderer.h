// modificato per progetto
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
    // Costruttore: salva lo shader, genera il marcatore luce e crea la texture 1x1 di fallback.
    explicit Renderer(const Shader& shader);
    // Distruttore: rilascia la texture 1x1 di fallback dalla GPU.
    ~Renderer();

    // Esegue il rendering completo della scena per una vista (skybox, oggetti, luce, ancore).
    void draw(const Scene& scene, const Camera& camera, float aspect,
              bool wireframe, bool showAnchor, int selected,
              const glm::mat4* projectionOverride = nullptr,
              int hovered = -1, int selectedPart = -1) const;

    // Imposta la dimensione in pixel dei punti anchor (clamped tra 3 e 35 pixel).
    void setAnchorSizePixels(float pixels) {
        anchorSizePixels_ = glm::clamp(pixels, 3.0f, 35.0f);
    }
    // Restituisce la dimensione corrente in pixel degli anchor.
    float anchorSizePixels() const { return anchorSizePixels_; }

    // Attiva o disattiva il rendering dello sfondo cubemap (Skybox).
    void setSkyboxEnabled(bool value) { skyboxEnabled_ = value; }
    // Restituisce true se lo Skybox è attualmente abilitato.
    bool skyboxEnabled() const { return skyboxEnabled_; }
    // Cambia a runtime la cartella della cubemap Skybox e aggiorna il colore nebbia all'orizzonte.
    bool setSkyboxDirectory(const std::string& directory) {
        if (!skybox_.load(directory)) return false;
        if (directory.find("industrial_sunset") != std::string::npos) {
            horizonColor_ = glm::vec3(0.74f, 0.55f, 0.46f);
        } else if (directory.find("kloofendal_43d_clear") != std::string::npos) {
            horizonColor_ = glm::vec3(0.68f, 0.78f, 0.88f);
        } else {
            horizonColor_ = glm::vec3(0.56f, 0.48f, 0.68f);
        }
        return true;
    }
    // Restituisce la cartella Skybox attualmente caricata.
    const std::string& skyboxDirectory() const { return skybox_.directory(); }

    // Imposta la posizione 3D della prima sorgente luminosa puntiforme nello spazio del mondo.
    void setLightPosition(const glm::vec3& position) { lightPosition_ = position; }
    // Restituisce la posizione corrente della prima luce.
    const glm::vec3& lightPosition() const { return lightPosition_; }

    // Seconda luce
    // Imposta la posizione 3D della seconda sorgente luminosa puntiforme nello spazio del mondo.
    void setLightPosition2(const glm::vec3& position) { lightPosition2_ = position; }
    // Restituisce la posizione corrente della seconda luce.
    const glm::vec3& lightPosition2() const { return lightPosition2_; }

    // Attiva o disattiva la visualizzazione della sferetta gialla segnaposto della luce.
    void setShowLightMarker(bool value) { showLightMarker_ = value; }
    // Restituisce true se il marcatore della luce è visibile.
    bool showLightMarker() const { return showLightMarker_; }

    // Imposta il raggio della sferetta segnaposto della luce (solo se positivo).
    void setLightMarkerRadius(float value) {
        if (value > 0.0f) lightMarkerRadius_ = value;
    }
    // Restituisce il raggio del marcatore luminoso.
    float lightMarkerRadius() const { return lightMarkerRadius_; }

private:
    // Riferimento allo shader program principale usato per disegnare la scena.
    const Shader& shader_;
    // Geometria sferica usata esclusivamente per visualizzare la posizione della luce.
    Geometry lightMarker_;
    // Oggetto Skybox per lo sfondo cubemap ambientale.
    Skybox skybox_;
    // Flag che abilita/disabilita il disegno dello Skybox.
    bool skyboxEnabled_ = false;
    // Dimensione in pixel con cui vengono disegnati gli anchor di selezione.
    float anchorSizePixels_ = 10.0f;
    // Posizione 3D della prima sorgente luminosa nella scena (World Space).
    glm::vec3 lightPosition_{3.0f, 5.0f, 6.0f};
    // Posizione 3D della seconda sorgente luminosa nella scena (World Space).
    glm::vec3 lightPosition2_{-4.0f, 4.0f, -3.0f};
    // Flag che controlla la visibilità del marcatore sferico della luce.
    bool showLightMarker_ = true;
    // Raggio di scala applicato al marcatore della luce.
    float lightMarkerRadius_ = 0.25f;
    // Colore dell'orizzonte per la nebbia atmosferica distante (sincronizzato con la skybox).
    glm::vec3 horizonColor_{0.56f, 0.48f, 0.68f};
    // Texture 2D 1x1 bianca usata su GL_TEXTURE0 quando un materiale non usa texture (evita warning driver macOS).
    GLuint fallbackTexture_ = 0;
};
