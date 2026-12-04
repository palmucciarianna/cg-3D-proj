// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Geometry (Gestione VAO / VBO / EBO su GPU)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Incapsula i buffer OpenGL di una mesh 3D (`vao_`, `vboPosition_`, `vboColor_`,
//      `vboNormal_`, `vboTexCoord_`, `ebo_`) a partire da un `MeshData`.
//    - Esegue il disegno indicizzato (`glDrawElements` in `draw()`) e disegna il punto
//      di ancoraggio (`drawAnchor()`).
//    - Calcola e memorizza il bounding box locale (`boundsMin_`, `boundsMax_`) e
//      l'ancora locale (`localAnchor_`).
//
// 2. A CHI È COLLEGATA:
//    - Creata e posseduta da: Scene (`geometries_`), condivisa da più `Instance`.
//    - Invocata da: Renderer durante il ciclo di rendering e da Scene/Picker per bounds/anchor.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - VAO (Vertex Array Object) + VBO (Vertex Buffer Object) + EBO (Element Buffer Object):
//      riduce la duplicazione dei vertici condivisi tra triangoli adiacenti.
//    - Gestione RAII: il distruttore libera automaticamente VAO, VBO ed EBO sulla GPU.
// ============================================================================

#pragma once
#include "MeshData.h"
#include <glad/glad.h>

class Geometry {
public:
    // Costruttore: carica i dati della mesh (MeshData) nei buffer OpenGL su GPU.
    explicit Geometry(const MeshData& data);
    // Distruttore RAII: libera VAO, VBO ed EBO allocati sulla GPU.
    ~Geometry();
    // Disabilita la copia per evitare doppie deallocazioni degli ID OpenGL.
    Geometry(const Geometry&) = delete;
    Geometry& operator=(const Geometry&) = delete;

    // Esegue il rendering indicizzato dei triangoli della mesh tramite VAO/EBO.
    void draw() const;
    // Disegna il punto di ancoraggio locale (primo vertice dell'EBO) come GL_POINTS.
    void drawAnchor(float pointSize = 10.0f) const;

    // L'ancora coincide con il primo vertice indicizzato dell'EBO.
    const glm::vec3& localAnchor() const { return localAnchor_; }
    // Indica se la mesh possiede un punto di ancoraggio valido.
    bool hasAnchor() const { return hasAnchor_; }
    // Restituisce il vertice minimo dell'AABB (Axis-Aligned Bounding Box) locale.
    const glm::vec3& boundsMin() const { return boundsMin_; }
    // Restituisce il vertice massimo dell'AABB (Axis-Aligned Bounding Box) locale.
    const glm::vec3& boundsMax() const { return boundsMax_; }

private:
    // Identificativo OpenGL del Vertex Array Object (stato degli attributi ed EBO).
    GLuint vao_ = 0;
    // Identificativo del VBO per le posizioni dei vertici (location 0, vec3).
    GLuint vboPosition_ = 0;
    // Identificativo del VBO per i colori dei vertici (location 1, vec4).
    GLuint vboColor_ = 0;
    // Identificativo del VBO per le normali dei vertici (location 2, vec3).
    GLuint vboNormal_ = 0;
    // Identificativo del VBO per le coordinate texture UV (location 3, vec2).
    GLuint vboTexCoord_ = 0;
    // Identificativo dell'Element Buffer Object contenente gli indici dei triangoli.
    GLuint ebo_ = 0;
    // Numero totale di indici da disegnare con glDrawElements.
    GLsizei indexCount_ = 0;
    // Posizione locale del vertice usato come ancora della geometria.
    glm::vec3 localAnchor_{0.0f};
    // Flag che segnala se localAnchor_ è stato inizializzato correttamente.
    bool hasAnchor_ = false;
    // Estremo inferiore (min x, y, z) del bounding box locale della mesh.
    glm::vec3 boundsMin_{0.0f};
    // Estremo superiore (max x, y, z) del bounding box locale della mesh.
    glm::vec3 boundsMax_{0.0f};
};
