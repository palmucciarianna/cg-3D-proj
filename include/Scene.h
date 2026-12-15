// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Scene (Grafo di Scena a 2 Livelli & TRS)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Mantiene l'archivio centrale delle geometrie condivise (`geometries_`) e
//      degli oggetti della scena (`objects_`).
//    - Implementa la gerarchia a 2 livelli `Object` -> `Instance` (parti), entrambe
//      derivate da `Transform` (posizione, rotazione Euler XYZ, scala, pivot).
//    - Fornisce utilità per aggiungere, duplicare (`duplicateObject`), rimuovere
//      oggetti/parti, calcolare `worldMatrix` e centrare il pivot (`centerObjectPivot`).
//
// 2. A CHI È COLLEGATA:
//    - Creata in: `main.cpp`.
//    - Popolata da: `GuiLayer`, `ObjLoader`, `GeneraAmbiente`.
//    - Letta da: `Renderer`, `Picker`, `ViewportManager`, `InputController`.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Composizione Gerarchica della Model Matrix:
//      `M_world = M_object * normalizationMatrix * M_part * sourceTransform`.
//    - Rotazione attorno al Pivot: `T(pos) * T(pivot) * Rz * Ry * Rx * S * T(-pivot)`.
// ============================================================================

#pragma once
#include "Geometry.h"
#include "Material.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <memory>
#include <string>
#include <vector>
#include <cstddef>

// Trasformazione come nel progetto precedente: parametri TRS persistenti.
// La matrice e' derivata da position, rotation (gradi) e scale.
// Nessuna decomposizione di matrici e' necessaria nella GUI.
struct Transform {
    // Traslazione locale (x, y, z).
    glm::vec3 position{0.0f};
    // Angoli di Eulero in gradi attorno agli assi X, Y, Z.
    glm::vec3 rotation{0.0f}; // gradi attorno agli assi X, Y, Z
    // Fattori di scala lungo i tre assi locali (1.0 = nessuna deformazione).
    glm::vec3 scale{1.0f};
    // Pivot espresso nel sistema locale di questa trasformazione.
    glm::vec3 pivot{0.0f};
    // Matrice 4x4 risultante dalla composizione TRS attorno al pivot.
    glm::mat4 modelMatrix{1.0f};

    // Ricalcola modelMatrix = T(position) * T(pivot) * Rz * Ry * Rx * S * T(-pivot).
    void updateModelMatrix() {
        // Parte dalla matrice identità 4x4.
        glm::mat4 m(1.0f);
        // Applica la traslazione globale della posizione.
        m = glm::translate(m, position);
        // Sposta l'origine sul punto di pivot prima di ruotare/scalare.
        m = glm::translate(m, pivot);
        // Applica la rotazione attorno all'asse Z (in radianti).
        m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0,0,1));
        // Applica la rotazione attorno all'asse Y (in radianti).
        m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0,1,0));
        // Applica la rotazione attorno all'asse X (in radianti).
        m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1,0,0));
        // Applica la scalatura lungo gli assi locali.
        m = glm::scale(m, scale);
        // Riporta indietro il pivot all'origine locale e salva in modelMatrix.
        modelMatrix = glm::translate(m, -pivot);
    }

    // Imposta posizione, rotazione e scala in un solo colpo e aggiorna la matrice.
    // Setup iniziale della matrice per TRS
    void setTRS(const glm::vec3& p,
                const glm::vec3& r = glm::vec3(0.0f),
                const glm::vec3& s = glm::vec3(1.0f)) {
        // Memorizza i nuovi parametri TRS.
        position = p;
        rotation = r;
        scale = s;
        // Rigenera subito modelMatrix in modo coerente.
        updateModelMatrix();
    }
};

// Singola parte renderizzabile di un Object, dotata di propria trasformazione e materiale.
struct Instance : Transform {
    // Indice della Geometry condivisa nell'archivio Scene::geometries_.
    std::size_t geometryIndex = 0;
    // Nome visualizzato nell'outliner della GUI per questa parte.
    std::string name;
    // Nome del materiale associato (es. letto dal file .mtl).
    std::string materialName;
    // Colore uniforme di fallback/override per rendering piatto o colorato.
    glm::vec3 color{1.0f};
    // Se true, usa `color` uniforme ignorando il colore per-vertice o materiale.
    bool useUniformColor = false;
    // Materiale attivo corrente (Phong/Blinn-Phong + eventuale texture diffusa).
    Material material;
    // Copia di backup del materiale importato dal file .obj/.mtl per eventuale ripristino.
    Material importedMaterial;
    // Flag che indica se la parte possiede un materiale importato da file.
    bool hasImportedMaterial = false;
    // Copia di backup del materiale procedurale originale (es. prima di applicare preset).
    Material originalProceduralMaterial;
    // Copia di backup del colore uniforme procedurale originale.
    glm::vec3 originalProceduralColor{1.0f};
    // Copia di backup del flag useUniformColor procedurale originale.
    bool originalProceduralUseUniformColor = false;
    // Flag che indica se è stato salvato lo stato procedurale originale.
    bool hasOriginalProceduralMaterial = false;
    // Controlla se la singola parte viene disegnata dal Renderer.
    bool visible = true;
    // Controlla se la singola parte può essere selezionata tramite Picker.
    bool selectable = true;
    // Trasformazione del nodo Assimp, identita' per primitive procedurali.
    glm::mat4 sourceTransform{1.0f};
};

// Bounding box allineato agli assi (Axis-Aligned Bounding Box) in spazio mondo.
struct AABB {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
};

// Un solo livello di raggruppamento: un Object contiene una o piu' Instance.
struct Object : Transform {
    // Nome dell'oggetto visualizzato nella gerarchia della GUI.
    std::string name;
    // Visibilità complessiva dell'intero Object (nasconde tutte le sue parti).
    bool visible = true;
    // Selezionabilità complessiva dell'Object tramite Picker.
    bool selectable = true;
    // Se true, la camera non può attraversare le parti visibili di questo Object (collisione AABB).
    bool collidable = false;
    // Se true, l'Object e' disegnato ma non influenza lo zoom automatico F5.
    bool excludeFromAutoFit = false;
    // Matrice di normalizzazione (es. centraggio e scala unitaria applicata da ObjLoader).
    glm::mat4 normalizationMatrix{1.0f};
    // Mostra l'ancora esattamente sul pivot (per oggetti composti).
    bool anchorAtPivot = false;
    // Elenco delle parti (Instance) che compongono questo Object.
    std::vector<Instance> instances;
};

class Scene {
public:
    // Registra una nuova MeshData costruendo la Geometry su GPU e ne restituisce l'indice.
    std::size_t addGeometry(const MeshData& data);
    // Crea un nuovo Object vuoto nella scena con nome e matrice di normalizzazione opzionale.
    std::size_t addObject(const std::string& name,
                          const glm::mat4& normalization = glm::mat4(1.0f));
    // Primitiva indipendente: crea automaticamente un Object con una Instance.
    std::size_t addInstance(std::size_t geometryIndex, const std::string& name);
    // Parte di un Object composito; l'indice e' locale all'Object.
    std::size_t addPart(std::size_t objectIndex, std::size_t geometryIndex,
                        const std::string& name,
                        const glm::mat4& sourceTransform = glm::mat4(1.0f));
    // Accesso modificabile all'Object all'indice specificato (con bounds checking).
    Object& object(std::size_t index) { return objects_.at(index); }
    // Accesso in sola lettura all'Object all'indice specificato.
    const Object& object(std::size_t index) const { return objects_.at(index); }
    // Restituisce il vettore completo degli Object presenti nella scena.
    const std::vector<Object>& objects() const { return objects_; }
    // Sostituisce istantaneamente gli Object della scena (usato per "Ripristina scena" senza ricaricare da disco).
    void setObjects(const std::vector<Object>& objects) { objects_ = objects; }
    // Restituisce il numero totale di Object nella scena.
    std::size_t objectCount() const { return objects_.size(); }
    // Indici globali delle istanze: compatibilita' con utility e builder esistenti.
    // Restituisce il numero complessivo di Instance sommando tutte le parti di tutti gli Object.
    std::size_t instanceCount() const;
    // Accede in scrittura a un'Instance tramite indice lineare globale (flatIndex).
    Instance& instance(std::size_t flatIndex);
    // Accede in lettura a un'Instance tramite indice lineare globale (flatIndex).
    const Instance& instance(std::size_t flatIndex) const;
    // Ritorna l'Object che possiede l'istanza con indice globale.
    std::size_t ownerOf(std::size_t flatIndex) const;
    // Restituisce il riferimento in sola lettura alla Geometry corrispondente all'indice.
    const Geometry& geometry(std::size_t index) const { return *geometries_.at(index); }
    // Calcola la matrice Model mondiale completa di una parte dato l'indice del suo Object.
    glm::mat4 worldMatrix(std::size_t objectIndex, const Instance& part) const;
    // Calcola la matrice Model mondiale completa cercando l'Object proprietario della parte.
    glm::mat4 worldMatrix(const Instance& part) const;
    // Duplica un Object, riutilizzando le Geometry.
    std::size_t duplicateObject(std::size_t sourceObjectId);
    // Verifica se una parte è effettivamente visibile (sia part.visible sia obj.visible true).
    bool isVisible(const Instance& part) const;
    // Calcola in coordinate mondo il punto di ancoraggio/centro dell'Object per il gizmo/camera.
    bool objectAnchorWorld(std::size_t objectIndex, glm::vec3& center) const;
    // Imposta il pivot al centro del bounding box in coordinate LOCALI.
    bool centerObjectPivot(std::size_t objectIndex);
    // Rimuove un intero Object (e tutte le sue Instance) dalla scena.
    void removeObject(std::size_t objectIndex);
    // Rimuove una singola Instance tramite indice globale (eliminando l'Object se resta vuoto).
    void removeInstance(std::size_t flatIndex);
    // Restituisce gli AABB in spazio mondo di tutte le parti visibili degli Object collidibili.
    std::vector<AABB> collidableAABBs() const;
    // Risolve la collisione sfera-AABB spingendo `center` fuori da eventuali ostacoli (con scorrimento).
    static bool resolveSphereCollision(glm::vec3& center, float radius, const std::vector<AABB>& boxes);
private:
    // Archivio proprietario delle geometrie GPU condivise (unique_ptr per evitare copie/spostamenti invalidi).
    std::vector<std::unique_ptr<Geometry>> geometries_;
    // Elenco degli oggetti gerarchici presenti nella scena.
    std::vector<Object> objects_;
};
