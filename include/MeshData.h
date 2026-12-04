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

// Guard per evitare inclusioni multiple dell'header.
#pragma once
// Include std::vector per memorizzare in modo contiguo vertici e indici in RAM.
#include <vector>
// Include i tipi vettoriali GLM (vec2, vec3, vec4) per gli attributi del vertice.
#include <glm/glm.hpp>

// Struttura che descrive un singolo vertice nello spazio locale dell'oggetto (layout interleaved per VBO).
struct Vertex {
    // Posizione 3D del vertice in Object Space (x, y, z) -> layout location 0 nello shader.
    glm::vec3 position{0.0f};
    // Colore RGBA del vertice (r, g, b, a), default bianco opaco -> layout location 1 nello shader.
    glm::vec4 color{1.0f};
    // Vettore normale unitario usato per il calcolo dell'illuminazione -> layout location 2 nello shader.
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    // Coordinate texture bidimensionali (u, v) per il texture mapping -> layout location 3 nello shader.
    glm::vec2 texCoord{0.0f};
};
// Contenitore CPU per una mesh indicizzata (Indexed Face Set) pronta per il caricamento su GPU.
struct MeshData {
    // Elenco dei vertici unici della mesh (caricati nel Vertex Buffer Object - VBO).
    std::vector<Vertex> vertices;
    // Elenco degli indici a terne che formano i triangoli (caricati nell'Element Buffer Object - EBO).
    std::vector<unsigned int> indices;
};
