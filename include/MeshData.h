// ============================================================================
// GUIDA RAPIDA PER L'ORALE - STRUCT: Vertex & MeshData (Dati Geometrici CPU)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Rappresenta la geometria grezza lato CPU prima del caricamento su GPU:
//      `Vertex` contiene posizione, colore RGBA, normale e coordinate texture UV;
//      `MeshData` raccoglie il vettore di vertici e gli indici dei triangoli.
//
// 2. A CHI È COLLEGATA:
//    - Prodotta da: `ShapeGenerator` (primitive procedurali) e `ObjLoader` (file `.obj`).
//    - Consumata da: `Geometry::Geometry(const MeshData&)` per creare VAO/VBO/EBO.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Indexed Face Set: memorizza vertici unici e una lista di indici (`indices`)
//      che formano i triangoli, ottimizzando memoria e vertex shader cache.
// ============================================================================

#pragma once
#include <vector>
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec4 color{1.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoord{0.0f};
};
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
};
