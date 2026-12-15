// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Renderer.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa `Renderer::draw()`, il cuore della pipeline di rendering 3D:
//      1) Disegna opzionalmente la `Skybox` come sfondo.
//      2) Imposta le uniform globali (View, Projection, camera, luce).
//      3) Itera su ogni `Object` e `Instance` visibile inviando `uModel` e materiale,
//         con eventuale evidenziamento hover (mix giallo) o wireframe di selezione.
//      4) Disegna la sfera segnaposto della luce (`lightMarker_`).
//      5) Disegna gli anchor degli oggetti in overlay senza depth test (`showAnchor`).
//
// 2. A CHI È COLLEGATA:
//    - Dichiarata in `Renderer.h`; invocata da `ViewportManager::draw()`.
//    - Usa `Scene`, `Camera`, `Shader`, `Skybox`, `Texture2D`, `Geometry`.
//
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Pipeline MVP: `uModel`, `uView`, `uProjection` portano i vertici da Local -> World -> View -> Clip Space.
//    - Z-Fighting Prevention: nel secondo passaggio wireframe di evidenziazione usa
//      `glEnable(GL_POLYGON_OFFSET_LINE)` con `glPolygonOffset(-1, -1)` e `GL_LEQUAL`
//      per disegnare i bordi leggermente davanti alle facce senza artefatti di profondità.
//    - Overlay degli Anchor: disabilita temporaneamente `GL_DEPTH_TEST` e scrittura su
//      depth buffer (`glDepthMask(GL_FALSE)`) per rendere i punti di presa sempre visibili.
// ============================================================================

#include "Renderer.h"
#include "Texture2D.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

// ============================================================================
// Costruttore e Distruttore (Texture 1x1 di Fallback)
// ============================================================================
Renderer::Renderer(const Shader& shader)
    // Salva il riferimento allo shader principale e genera la sfera 16x10 per il marcatore della luce.
    : shader_(shader), lightMarker_(ShapeGenerator::sphere(16, 10)) {
    // Definisce in RAM 1 pixel RGBA bianco opaco (R=255, G=255, B=255, A=255).
    const unsigned char whitePixel[4] = {255, 255, 255, 255};
    // Genera un nuovo identificatore texture su GPU e lo memorizza in fallbackTexture_.
    glGenTextures(1, &fallbackTexture_);
    // Collega fallbackTexture_ al target GL_TEXTURE_2D per configurarla.
    glBindTexture(GL_TEXTURE_2D, fallbackTexture_);
    // Carica il singolo pixel 1x1 sulla GPU con formato interno GL_RGBA8.
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixel);
    // Imposta il filtro di minificazione lineare (evita che la texture risulti incompleta senza mipmap).
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    // Imposta il filtro di magnifica lineare quando la texture viene ingrandita.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // Scollega la texture 2D per lasciare pulito lo stato OpenGL.
    glBindTexture(GL_TEXTURE_2D, 0);
}

Renderer::~Renderer() {
    // Se l'handle GPU è valido, libera la texture 1x1 di fallback dalla memoria video.
    if (fallbackTexture_ != 0) glDeleteTextures(1, &fallbackTexture_);
}

// ============================================================================
// Pipeline Principale di Disegno della Scena 3D
// ============================================================================
void Renderer::draw(const Scene& scene, const Camera& camera, float aspect,
                    bool wireframe, bool showAnchor, int selected,
                    const glm::mat4* projectionOverride, int hovered,
                    int selectedPart) const {
    // Usa la matrice di proiezione esterna (es. ortografica in F5) se fornita,
    // altrimenti calcola la proiezione prospettica standard della camera.
    const glm::mat4 projection = projectionOverride
        ? *projectionOverride : camera.projection(aspect);
    // Se la Skybox è abilitata, la disegna per prima sullo sfondo.
    if (skyboxEnabled_) skybox_.draw(camera.view(), projection);

    // Attiva il programma shader principale sulla GPU.
    shader_.use();
    // Invia la View Matrix della camera corrente allo shader.
    shader_.setMatrix("uView", camera.view());
    // Invia la Projection Matrix scelta allo shader.
    shader_.setMatrix("uProjection", projection);
    // Invia la posizione dell'osservatore per il calcolo speculare (Blinn-Phong/Phong).
    shader_.setVec3("uCameraPosition", camera.position);
    // Nebbia atmosferica all'orizzonte attiva in vista prospettica quando la Skybox è visibile.
    shader_.setInt("uUseHorizonFog", (skyboxEnabled_ && !projectionOverride) ? 1 : 0);
    shader_.setVec3("uHorizonColor", horizonColor_);
    // Invia la posizione della prima sorgente luminosa puntiforme.
    shader_.setVec3("uLightPosition", lightPosition_);
    // Invia la posizione della seconda sorgente luminosa puntiforme.
    shader_.setVec3("uLightPosition2", lightPosition2_);
    // Associa il sampler 2D `uDiffuseTexture` alla texture unit 0 (`GL_TEXTURE0`) e lega subito il fallback.
    shader_.setInt("uDiffuseTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fallbackTexture_);
    // Imposta la modalità di rasterizzazione globale (linee per wireframe, riempimento per pieno).
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

    // Cicla su tutti gli Object presenti nella scena.
    for (std::size_t o=0; o<scene.objectCount(); ++o) {
        // Ottiene il riferimento costante all'Object corrente.
        const Object& object = scene.object(o);
        // Salta l'intero Object se è nascosto.
        if (!object.visible) continue;
        // Cicla su tutte le parti/istanze (`Instance`) che compongono l'Object.
        for (std::size_t p = 0; p < object.instances.size(); ++p) {
            // Ottiene il riferimento costante alla singola Instance.
            const Instance& part = object.instances[p];
            // Salta la parte se non è visibile.
            if (!part.visible) continue;
            // Determina se questa specifica parte è quella attualmente selezionata.
            const bool highlight = (static_cast<int>(o) == selected &&
                                    static_cast<int>(p) == selectedPart);
            // Le parti OBJ selezionate sono disegnate direttamente in wireframe.
            // Le parti procedurali mantengono il contorno giallo esistente.
            const bool objWireframe = highlight && part.hasImportedMaterial && !wireframe;
            // Riferimento al materiale della parte corrente.
            const Material& m = part.material;
            // Calcola e invia la Model Matrix globale (trasformazione Object * trasformazione Instance).
            shader_.setMatrix("uModel", scene.worldMatrix(o, part));
            // Primo passaggio: render normale, con i colori scelti nella GUI.
            // Invia il colore uniforme dell'istanza (usato quando `uUseUniformColor == 1`).
            shader_.setVec3("uObjectColor", part.color);
            // Indica allo shader se usare il colore uniforme o il materiale/colore per vertice.
            shader_.setInt("uUseUniformColor", part.useUniformColor ? 1 : 0);
            // Se l'Object è sotto il cursore (hovered), sfuma il colore diffuso verso il giallo (60%).
            const glm::vec3 diffuse = static_cast<int>(o) == hovered
                ? glm::mix(m.diffuseColor, glm::vec3(1.0f, 0.88f, 0.27f), 0.60f)
                : m.diffuseColor;
            // Invia il colore diffuso (eventualmente evidenziato dall'hover).
            shader_.setVec3("uDiffuseColor", diffuse);
            // Invia il colore speculare del materiale.
            shader_.setVec3("uSpecularColor", m.specularColor);
            // Invia l'esponente di lucentezza (shininess) per i riflessi speculari.
            shader_.setFloat("uShininess", m.shininess);
            // Invia l'opacità del materiale (1.0 = opaco, < 1.0 = vetro semitrasparente).
            shader_.setFloat("uOpacity", m.opacity);
            // Abilita o disabilita il calcolo dell'illuminazione nello shader.
            shader_.setInt("uLighting", m.lighting ? 1 : 0);
            // Seleziona la modalità di shading (0 = Flat, 1 = Gouraud, 2 = Phong).
            shader_.setInt("uShadingMode", m.shadingMode);
            // Seleziona il modello speculare (0 = Phong, 1 = Blinn-Phong).
            shader_.setInt("uSpecularModel", m.specularModel);
            // Invia il fattore di ripetizione (tiling) delle coordinate UV.
            shader_.setVec2("uUvTiling", m.uvTiling);
            // Verifica se la parte ha una texture attiva e caricata validamente.
            const bool textured = m.useTexture &&
                                  static_cast<bool>(m.diffuseTexture);
            // Comunica allo shader se campionare la texture diffusa.
            shader_.setInt("uUseTexture", textured ? 1 : 0);
            // Se la texture è attiva la collega alla unit 0, altrimenti associa la texture 1x1 bianca di fallback.
            if (textured) m.diffuseTexture->bind(0);
            else { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, fallbackTexture_); }
            // Verifica se la parte ha alpha < 1 (es. SoffittoVetro semitrasparente).
            const bool transparent = (m.opacity < 0.999f);
            if (transparent) {
                // Attiva l'alpha blending standard (src*alpha + dst*(1-alpha)).
                glEnable(GL_BLEND);
                // Imposta la funzione di blending per la trasparenza.
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                // Disabilita la scrittura nello Z-buffer per non occludere oggetti dietro al vetro.
                glDepthMask(GL_FALSE);
            }
            // Se è una parte OBJ selezionata, passa temporaneamente in modalità wireframe.
            if (objWireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            // Esegue la draw call della geometria associata alla parte.
            scene.geometry(part.geometryIndex).draw();
            // Ripristina il riempimento pieno dopo aver disegnato la parte OBJ in wireframe.
            if (objWireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            // Ripristina stato standard di depth mask e blending dopo la parte trasparente.
            if (transparent) {
                // Riabilita la scrittura nello Z-buffer per gli oggetti successivi.
                glDepthMask(GL_TRUE);
                // Disattiva il blending per tornare al rendering opaco.
                glDisable(GL_BLEND);
            }

            // Secondo passaggio: contorno wireframe della SOLA parte selezionata.
            // Il materiale della parte resta invariato e immediatamente modificabile.
            if (highlight && !wireframe && !objWireframe) {
                // Attiva la modalità wireframe per disegnare solo i bordi dei triangoli.
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                // Abilita l'offset di profondità per le linee per evitare z-fighting con le facce piene.
                glEnable(GL_POLYGON_OFFSET_LINE);
                // Spinge leggermente i frammenti delle linee verso la camera.
                glPolygonOffset(-1.0f, -1.0f);
                // Accetta frammenti con profondità minore o uguale a quella già presente.
                glDepthFunc(GL_LEQUAL);
                // Disabilita la scrittura nel depth buffer per non alterare la profondità della scena.
                glDepthMask(GL_FALSE);

                // Imposta un colore giallo brillante uniforme, senza texture né illuminazione.
                shader_.setVec3("uObjectColor", glm::vec3(1.0f, 0.95f, 0.12f));
                shader_.setVec3("uDiffuseColor", glm::vec3(1.0f));
                shader_.setInt("uUseUniformColor", 1);
                shader_.setInt("uUseTexture", 0);
                shader_.setInt("uLighting", 0);
                // Ridisegna la geometria in wireframe come contorno di selezione.
                scene.geometry(part.geometryIndex).draw();

                // Ripristina lo stato OpenGL standard (scrittura depth, depth func, offset e fill).
                glDepthMask(GL_TRUE);
                glDepthFunc(GL_LESS);
                glDisable(GL_POLYGON_OFFSET_LINE);
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            }
        }
    }
    // Assicura che il polygon mode torni a GL_FILL al termine del ciclo sugli oggetti.
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Se abilitato, disegna le sferette che indicano la posizione delle due luci.
    if (showLightMarker_) {
        // Parametri fissi dello shader per il marcatore (unlit, senza texture).
        shader_.setVec3("uDiffuseColor", glm::vec3(1.0f));
        shader_.setVec3("uSpecularColor", glm::vec3(0.0f));
        shader_.setFloat("uShininess", 1.0f);
        shader_.setInt("uUseUniformColor", 1);
        shader_.setInt("uUseTexture", 0);
        shader_.setInt("uLighting", 0);
        shader_.setInt("uShadingMode", 2);
        // Collega la texture 1x1 bianca di fallback sulla unit 0 (evita warning driver macOS).
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fallbackTexture_);

        // Helper locale per disegnare un marcatore sferico alla posizione e colore indicati.
        auto drawMarker = [&](const glm::vec3& pos, const glm::vec3& color) {
            glm::mat4 marker(1.0f);
            marker = glm::translate(marker, pos);
            marker = glm::scale(marker, glm::vec3(lightMarkerRadius_));
            shader_.setMatrix("uModel", marker);
            shader_.setVec3("uObjectColor", color);
            lightMarker_.draw();
        };

        // Luce 1 in giallo brillante, Luce 2 in ciano chiaro.
        drawMarker(lightPosition_,  glm::vec3(1.0f, 0.95f, 0.12f));
        drawMarker(lightPosition2_, glm::vec3(0.40f, 0.88f, 1.0f));
    }
    // Se la visualizzazione degli anchor è disattivata, termina qui.
    if (!showAnchor) return;

    // Salva lo stato corrente di GL_DEPTH_TEST e della maschera di scrittura del depth buffer.
    const GLboolean depthTest = glIsEnabled(GL_DEPTH_TEST);
    GLboolean depthWrite = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite);
    // Disattiva depth test e depth write affinché gli anchor siano sempre visibili sopra gli oggetti.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    // Configura lo shader per disegnare punti colorati uniformi senza luci né texture.
    shader_.setVec3("uDiffuseColor", glm::vec3(1.0f));
    shader_.setVec3("uSpecularColor", glm::vec3(0.0f));
    shader_.setInt("uUseUniformColor", 1);
    shader_.setInt("uUseTexture", 0);
    shader_.setInt("uLighting", 0);

    // Una sola ancora per Object, anche quando contiene molte Instance.
    for (std::size_t o=0; o<scene.objectCount(); ++o) {
        // Calcola la posizione mondo dell'anchor unico dell'Object; salta se assente.
        glm::vec3 center;
        if (!scene.objectAnchorWorld(o, center)) continue;
        const Object& obj = scene.object(o);
        // Cerca la prima Instance visibile e selezionabile con una geometria dotata di anchor.
        for (const Instance& part : obj.instances) {
            if (!part.visible || !part.selectable) continue;
            const Geometry& geometry = scene.geometry(part.geometryIndex);
            if (!geometry.hasAnchor()) continue;
            // Matrice mondo della parte trovata.
            const glm::mat4 M = scene.worldMatrix(o, part);
            // Posizione mondo dell'anchor locale della singola parte.
            const glm::vec3 original = glm::vec3(
                M * glm::vec4(geometry.localAnchor(), 1.0f));
            // Calcola la traslazione correttiva per spostare il punto disegnato esattamente su `center`.
            const glm::mat4 shift = glm::translate(glm::mat4(1.0f), center-original);
            // Invia la Model Matrix corretta allo shader.
            shader_.setMatrix("uModel", shift * M);
            // Colora l'anchor in base allo stato: giallo (hover), ciano (selected), arancione (normale).
            shader_.setVec3("uObjectColor",
                static_cast<int>(o) == hovered ? glm::vec3(1.0f,1.0f,0.1f) :
                static_cast<int>(o) == selected ? glm::vec3(0.1f,0.8f,1.0f) :
                glm::vec3(1.0f,0.55f,0.08f));
            // Disegna il punto anchor con la dimensione in pixel configurata.
            geometry.drawAnchor(anchorSizePixels_);
            // Esce dal ciclo interno: viene disegnato un solo anchor per Object.
            break;
        }
    }
    // Ripristina la maschera di scrittura e lo stato di GL_DEPTH_TEST precedenti.
    glDepthMask(depthWrite);
    if (depthTest) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
}
