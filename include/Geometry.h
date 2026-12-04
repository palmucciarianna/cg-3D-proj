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
    explicit Geometry(const MeshData& data);
    ~Geometry();
    Geometry(const Geometry&) = delete;
    Geometry& operator=(const Geometry&) = delete;

    void draw() const;
    void drawAnchor(float pointSize = 10.0f) const;

    // L'ancora coincide con il primo vertice indicizzato dell'EBO.
    const glm::vec3& localAnchor() const { return localAnchor_; }
    bool hasAnchor() const { return hasAnchor_; }
    const glm::vec3& boundsMin() const { return boundsMin_; }
    const glm::vec3& boundsMax() const { return boundsMax_; }

private:
    GLuint vao_ = 0;
    GLuint vboPosition_ = 0;
    GLuint vboColor_ = 0;
    GLuint vboNormal_ = 0;
    GLuint vboTexCoord_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
    glm::vec3 localAnchor_{0.0f};
    bool hasAnchor_ = false;
    glm::vec3 boundsMin_{0.0f};
    glm::vec3 boundsMax_{0.0f};
};
