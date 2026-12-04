// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Geometry.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Carica i dati di una mesh (MeshData) dalla memoria CPU alla memoria GPU
//      tramite 1 VAO, 4 VBO separati (posizione, colore, normale, UV) e 1 EBO.
//    - Calcola bounding box locale (AABB) e punto di ancoraggio locale.
//    - Espone i metodi di disegno `draw()` e `drawAnchor()`, e rilascia le
//      risorse OpenGL nel distruttore (pattern RAII).
// 2. A CHI È COLLEGATO:
//    - Riceve `MeshData` generati da `ShapeGenerator` o `ObjLoader`.
//    - Gestita da `Scene` e disegnata da `Renderer`.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Separazione degli attributi (SoA su GPU): ogni attributo del vertice ha
//      il proprio VBO associato a una `layout(location = k)` nel Vertex Shader.
//    - Disegno indicizzato (`glDrawElements`): evita di duplicare i vertici
//      condivisi tra più triangoli.
//    - AABB (Axis-Aligned Bounding Box): calcolato prendendo min/max componente
//      per componente su tutti i vertici.
// ============================================================================

#include "Geometry.h"
#include <vector>

// ============================================================================
// GEOMETRY - 1 VAO + 4 VBO SEPARATI + 1 EBO
//
// MeshData mantiene l'array di Vertex usato da ShapeGenerator e ObjLoader.
// Prima dell'invio alla GPU separiamo i quattro attributi in array distinti:
//
//   VBO posizione -> [vec3, vec3, ...] -> layout(location = 0)
//   VBO colore   -> [vec4, vec4, ...] -> layout(location = 1)
//   VBO normale  -> [vec3, vec3, ...] -> layout(location = 2)
//   VBO UV       -> [vec2, vec2, ...] -> layout(location = 3)
//   EBO indici   -> [unsigned int, ...]
//
// Il VAO conserva i collegamenti ai quattro VBO e all'EBO.
// ============================================================================
Geometry::Geometry(const MeshData& data) {
    // Salva il numero totale di indici convertendolo nel tipo richiesto da OpenGL (GLsizei).
    indexCount_ = static_cast<GLsizei>(data.indices.size());

    // 1. DATI LOCALI PER PICKING E SCENE GRAPH 
    // Il primo indice dell'EBO individua il vertice usato da drawAnchor().
    if (!data.indices.empty() && data.indices.front() < data.vertices.size()) {
        // Memorizza la posizione del primo vertice indicizzato come ancora locale.
        localAnchor_ = data.vertices[data.indices.front()].position;
        // Segnala che la geometria dispone di un'ancora valida.
        hasAnchor_ = true;
    }

    // Se la mesh contiene almeno un vertice, calcola l'AABB locale.
    if (!data.vertices.empty()) {
        // Inizializza entrambi gli estremi del bounding box con la posizione del primo vertice.
        boundsMin_ = boundsMax_ = data.vertices.front().position;
        // Scorre tutti i vertici per espandere gli estremi minimo e massimo lungo X, Y, Z.
        for (const Vertex& vertex : data.vertices) {
            // Aggiorna il minimo componente per componente.
            boundsMin_ = glm::min(boundsMin_, vertex.position);
            // Aggiorna il massimo componente per componente.
            boundsMax_ = glm::max(boundsMax_, vertex.position);
        }
    }

    // 2. SEPARAZIONE DEGLI ATTRIBUTI (CPU).
    // Dichiara quattro vettori contigui distinti per preparare il caricamento nei rispettivi VBO.
    std::vector<glm::vec3> positions;
    std::vector<glm::vec4> colors;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> texCoords;

    // Prealloca la memoria esatta per evitare riallocazioni durante i push_back.
    positions.reserve(data.vertices.size());
    colors.reserve(data.vertices.size());
    normals.reserve(data.vertices.size());
    texCoords.reserve(data.vertices.size());

    // Estrae i singoli attributi da ciascun Vertex (struttura AoS) verso i 4 array (SoA).
    for (const Vertex& vertex : data.vertices) {
        positions.push_back(vertex.position);
        colors.push_back(vertex.color);
        normals.push_back(vertex.normal);
        texCoords.push_back(vertex.texCoord);
    }

    // 3. VAO: raccoglie la configurazione degli attributi e dell'EBO.
    // Genera 1 ID per il Vertex Array Object.
    glGenVertexArrays(1, &vao_);
    // Attiva il VAO: tutte le chiamate successive a VBO/EBO/VertexAttrib si registrano qui dentro.
    glBindVertexArray(vao_);

    // 4. VBO POSIZIONI -> location 0: aPosition (vec3).
    // Genera il buffer per le posizioni.
    glGenBuffers(1, &vboPosition_);
    // Collega il buffer al target GL_ARRAY_BUFFER.
    glBindBuffer(GL_ARRAY_BUFFER, vboPosition_);
    // Copia l'array delle posizioni nella VRAM della GPU (uso statico: dati caricati una sola volta).
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(glm::vec3),
                 positions.data(), GL_STATIC_DRAW);
    // Descrive il formato dell'attributo 0: 3 float per vertice, non normalizzati, stride = sizeof(vec3), offset 0.
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          sizeof(glm::vec3), nullptr);
    // Abilita l'attributo di vertice alla location 0 nel Vertex Shader.
    glEnableVertexAttribArray(0);

    // 5. VBO COLORI -> location 1: aColor (vec4).
    // Genera il buffer per i colori RGBA.
    glGenBuffers(1, &vboColor_);
    // Collega il buffer al target GL_ARRAY_BUFFER.
    glBindBuffer(GL_ARRAY_BUFFER, vboColor_);
    // Carica i colori sulla GPU.
    glBufferData(GL_ARRAY_BUFFER, colors.size() * sizeof(glm::vec4),
                 colors.data(), GL_STATIC_DRAW);
    // Descrive il formato dell'attributo 1: 4 float per vertice (R, G, B, A).
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE,
                          sizeof(glm::vec4), nullptr);
    // Abilita l'attributo di vertice alla location 1.
    glEnableVertexAttribArray(1);

    // 6. VBO NORMALI -> location 2: aNormal (vec3).
    // Genera il buffer per i vettori normali.
    glGenBuffers(1, &vboNormal_);
    // Collega il buffer al target GL_ARRAY_BUFFER.
    glBindBuffer(GL_ARRAY_BUFFER, vboNormal_);
    // Carica le normali sulla GPU.
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(glm::vec3),
                 normals.data(), GL_STATIC_DRAW);
    // Descrive il formato dell'attributo 2: 3 float per vertice (nx, ny, nz).
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE,
                          sizeof(glm::vec3), nullptr);
    // Abilita l'attributo di vertice alla location 2.
    glEnableVertexAttribArray(2);

    // 7. VBO COORDINATE UV -> location 3: aTexCoord (vec2).
    // Genera il buffer per le coordinate texture.
    glGenBuffers(1, &vboTexCoord_);
    // Collega il buffer al target GL_ARRAY_BUFFER.
    glBindBuffer(GL_ARRAY_BUFFER, vboTexCoord_);
    // Carica le coordinate UV sulla GPU.
    glBufferData(GL_ARRAY_BUFFER, texCoords.size() * sizeof(glm::vec2),
                 texCoords.data(), GL_STATIC_DRAW);
    // Descrive il formato dell'attributo 3: 2 float per vertice (u, v).
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE,
                          sizeof(glm::vec2), nullptr);
    // Abilita l'attributo di vertice alla location 3.
    glEnableVertexAttribArray(3);

    // 8. EBO: gli indici dei triangoli, collegati al VAO attivo.
    // Genera il buffer per gli indici.
    glGenBuffers(1, &ebo_);
    // Collega l'EBO al target GL_ELEMENT_ARRAY_BUFFER (l'associazione resta salvata nel VAO).
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    // Carica gli indici dei triangoli sulla GPU.
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 data.indices.size() * sizeof(unsigned int),
                 data.indices.data(), GL_STATIC_DRAW);

    // Il VAO ha memorizzato tutte le associazioni.
    // Scollega il VAO corrente per evitare modifiche accidentali dall'esterno.
    glBindVertexArray(0);
    // Scollega l'ultimo VBO dal target GL_ARRAY_BUFFER.
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// ============================================================================
// Distruttore RAII
// ============================================================================
Geometry::~Geometry() {
    // I quattro VBO sono indipendenti e vanno tutti rilasciati insieme a EBO e VAO.
    glDeleteBuffers(1, &ebo_);
    glDeleteBuffers(1, &vboTexCoord_);
    glDeleteBuffers(1, &vboNormal_);
    glDeleteBuffers(1, &vboColor_);
    glDeleteBuffers(1, &vboPosition_);
    glDeleteVertexArrays(1, &vao_);
}

// ============================================================================
// Disegno della Mesh
// ============================================================================
void Geometry::draw() const {
    // Attiva il VAO con tutti gli attributi e l'EBO configurati.
    glBindVertexArray(vao_);
    // Esegue la draw call indicizzata disegnando `indexCount_` vertici come triangoli.
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    // Ripristina il VAO a 0 (nessun VAO attivo) al termine del disegno.
    glBindVertexArray(0);
}

// ============================================================================
// Disegno del Punto di Ancoraggio
// ============================================================================
void Geometry::drawAnchor(float pointSize) const {
    // Se non ci sono indici nella mesh, non c'è alcun vertice da disegnare.
    if (indexCount_ == 0) return;
    // Attiva il VAO della geometria.
    glBindVertexArray(vao_);
    // Imposta la dimensione in pixel del punto renderizzato.
    glPointSize(pointSize);
    // Disegna solo il primo elemento dell'EBO (1 indice) come primitiva GL_POINTS.
    glDrawElements(GL_POINTS, 1, GL_UNSIGNED_INT, nullptr);
    // Scollega il VAO.
    glBindVertexArray(0);
}
