// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: ObjLoader.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Carica modelli 3D esterni (`.obj` + materiali `.mtl` e texture) usando
//      la libreria Assimp (`Assimp::Importer`).
//    - Attraversa ricorsivamente il grafo dei nodi Assimp (`visit`), converte
//      mesh e materiali nel formato interno (`MeshData`, `Material`) e popola
//      la `Scene` creando un `Object` con più `Instance` e `Geometry` condivise.
//    - Se `normalize = true`, calcola la `normalizationMatrix` per centrare il
//      modello nell'origine e scalare il suo lato maggiore a 2 unità (`[-1, 1]`).
// 2. A CHI È COLLEGATO:
//    - Invocata da `GuiLayer` alla selezione di un file modello.
//    - Collabora con `Scene` (`addGeometry`, `addObject`, `addPart`, `centerObjectPivot`)
//      e `TextureLibrary` (`load`).
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Post-processing Assimp: triangolazione (`aiProcess_Triangulate`),
//      generazione normali smooth e fusione vertici identici per ottimizzare l'EBO.
//    - Conversione matrici Row-Major (Assimp `aiMatrix4x4`) -> Column-Major (GLM `mat4`).
//    - Normalizzazione AABB: `S(2 / maxExtent) * T(-center)`.
// ============================================================================

#include "ObjLoader.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/material.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
// Converte una matrice 4x4 di Assimp (memorizzata per righe, row-major)
// in una glm::mat4 (memorizzata per colonne, column-major come in OpenGL).
glm::mat4 toGlm(const aiMatrix4x4& a) {
    // Ogni glm::vec4 rappresenta una colonna della matrice risultante.
    return glm::mat4(glm::vec4(a.a1,a.b1,a.c1,a.d1),
                     glm::vec4(a.a2,a.b2,a.c2,a.d2),
                     glm::vec4(a.a3,a.b3,a.c3,a.d3),
                     glm::vec4(a.a4,a.b4,a.c4,a.d4));
}

// Rappresenta un riferimento a una mesh incontrata durante la visita dell'albero dei nodi Assimp.
struct NodePart {
    // Indice della aiMesh nell'array imported->mMeshes.
    unsigned int meshIndex;
    // Trasformazione accumulata dalla radice fino al nodo corrente.
    glm::mat4 transform;
    // Nome della mesh (o del nodo se la mesh non ha nome).
    std::string name;
};

// Visita ricorsivamente l'albero dei nodi Assimp raccogliendo ogni mesh con la sua trasformazione globale.
void visit(const aiNode* node, const glm::mat4& parent,
           const aiScene* imported, std::vector<NodePart>& out) {
    // Compone la trasformazione del genitore con quella locale del nodo corrente.
    const glm::mat4 world = parent * toGlm(node->mTransformation);
    // Registra tutte le mesh referenziate da questo nodo.
    for (unsigned int i=0; i<node->mNumMeshes; ++i) {
        // Indice della mesh nell'elenco globale della scena Assimp.
        const unsigned int meshId=node->mMeshes[i];
        // Controllo di sicurezza contro indici non validi.
        if (meshId >= imported->mNumMeshes) continue;
        // Puntatore alla mesh Assimp corrispondente.
        const aiMesh* mesh=imported->mMeshes[meshId];
        // Salva indice mesh, matrice accumulata e nome (preferendo il nome della mesh se presente).
        out.push_back({meshId, world,
            mesh->mName.length ? mesh->mName.C_Str() : node->mName.C_Str()});
    }
    // Scende ricorsivamente in tutti i nodi figli passando `world` come nuova matrice genitore.
    for (unsigned int k=0; k<node->mNumChildren; ++k)
        visit(node->mChildren[k],world,imported,out);
}

// Converte una singola aiMesh di Assimp nella struttura MeshData del progetto.
MeshData convertMesh(const aiMesh* mesh) {
    // Struttura MeshData di destinazione.
    MeshData out;
    // Prealloca lo spazio per tutti i vertici della mesh.
    out.vertices.reserve(mesh->mNumVertices);
    // Copia gli attributi di ciascun vertice.
    for (unsigned int i=0; i<mesh->mNumVertices; ++i) {
        Vertex v;
        // Posizione 3D del vertice.
        const aiVector3D p=mesh->mVertices[i];
        v.position=glm::vec3(p.x,p.y,p.z);
        // Colore per-vertice impostato a bianco di default (il colore reale arriva dal materiale/texture).
        v.color=glm::vec4(1.0f);
        // Se la mesh dispone di normali, copia il vettore normale.
        if (mesh->HasNormals()) {
            const aiVector3D n=mesh->mNormals[i];
            v.normal=glm::vec3(n.x,n.y,n.z);
        }
        // Se la mesh dispone del canale UV 0, copia le coordinate texture (u, v).
        if (mesh->HasTextureCoords(0)) {
            const aiVector3D t=mesh->mTextureCoords[0][i];
            v.texCoord=glm::vec2(t.x,t.y);
        }
        // Aggiunge il vertice convertito al vettore.
        out.vertices.push_back(v);
    }
    // Estrae gli indici di tutte le facce triangolari.
    for (unsigned int f=0; f<mesh->mNumFaces; ++f) {
        const aiFace& face=mesh->mFaces[f];
        // Scarta eventuali primitive non triangolari (punti o linee) residue.
        if (face.mNumIndices != 3) continue;
        // Inserisce i 3 indici del triangolo nell'EBO.
        for (unsigned int k=0;k<3;++k) out.indices.push_back(face.mIndices[k]);
    }
    // Restituisce la mesh convertita.
    return out;
}

// Converte un aiMaterial di Assimp (letto dal file .mtl, Material Template Library) in un Material del progetto.
// Il file .mtl contiene i parametri visivi del materiale: colore diffuso (Kd), colore speculare (Ks),
// lucentezza/shininess (Ns) ed eventuale texture diffusa (map_Kd), che Renderer invierà poi agli shader.
Material convertMaterial(const aiMaterial* source, TextureLibrary& textures,
                         const std::filesystem::path& directory,
                         std::string& materialName) {
    // Inizializza il materiale con valori di default e illuminazione attiva.
    Material result;
    result.lighting=true;
    // Modalità shading 2 (Blinn-Phong / Phong per frammento).
    result.shadingMode=2;
    // Se non c'è alcun materiale sorgente, restituisce i valori di default.
    if (!source) return result;
    // Legge il nome del materiale dal .mtl se presente.
    aiString name;
    if (source->Get(AI_MATKEY_NAME,name)==AI_SUCCESS)
        materialName=name.C_Str();
    // Legge il colore diffuso (Kd).
    aiColor3D diffuse(1.0f,1.0f,1.0f);
    if (source->Get(AI_MATKEY_COLOR_DIFFUSE,diffuse)==AI_SUCCESS)
        result.diffuseColor=glm::vec3(diffuse.r,diffuse.g,diffuse.b);
    // Legge il colore speculare (Ks).
    aiColor3D specular(0.5f,0.5f,0.5f);
    if (source->Get(AI_MATKEY_COLOR_SPECULAR,specular)==AI_SUCCESS)
        result.specularColor=glm::vec3(specular.r,specular.g,specular.b);
    // Legge l'esponente di lucentezza (Ns / shininess), garantendo almeno 1.0.
    float shine=32.0f;
    if (source->Get(AI_MATKEY_SHININESS,shine)==AI_SUCCESS)
        result.shininess=std::max(1.0f,shine);
    // Controlla se il materiale ha almeno una texture diffusa (map_Kd).
    if (source->GetTextureCount(aiTextureType_DIFFUSE)>0) {
        aiString path;
        // Recupera il percorso della prima texture diffusa.
        if (source->GetTexture(aiTextureType_DIFFUSE,0,&path)==AI_SUCCESS) {
            const std::string uri=path.C_Str();
            // Texture embedded (*0) richiedono un loader dedicato.
            if (!uri.empty() && uri.front()!='*') {
                // Risolve il percorso della texture relativamente alla cartella del file .obj.
                const std::filesystem::path tex=directory / std::filesystem::path(uri);
                try {
                    // Carica (o riusa dalla cache) la texture tramite TextureLibrary.
                    result.diffuseTexture=textures.load(tex.lexically_normal().string());
                    // Attiva l'uso della texture nello shader solo se il caricamento è riuscito.
                    result.useTexture=static_cast<bool>(result.diffuseTexture);
                } catch (const std::exception&) {
                    // Se la texture non e' disponibile, conserviamo il colore MTL.
                }
            }
        }
    }
    // Restituisce il materiale configurato.
    return result;
}
} // namespace

// ============================================================================
// Importazione di un Modello OBJ nella Scene
// ============================================================================
std::vector<std::size_t> ObjLoader::loadInto(Scene& scene, TextureLibrary& textures,
                                             const std::string& filename, bool normalize) {
    // Istanzia l'importer Assimp.
    Assimp::Importer importer;
    // Legge il file OBJ applicando i flag di post-processing:
    // - Triangulate: converte poligoni (quad, n-gon) in triangoli
    // - GenSmoothNormals: genera normali smooth se mancanti nel file
    // - JoinIdenticalVertices: fonde vertici duplicati per sfruttare l'EBO
    // - SortByPType: separa punti/linee/triangoli in mesh distinte
    // - ImproveCacheLocality: riordina i triangoli per ottimizzare la vertex cache GPU (disattivato per velocizzare l'avvio)
    const aiScene* imported=importer.ReadFile(filename,
        aiProcess_Triangulate | aiProcess_GenSmoothNormals |
        aiProcess_JoinIdenticalVertices | aiProcess_SortByPType /* | aiProcess_ImproveCacheLocality */ );
    // Verifica che il caricamento abbia prodotto una scena valida con almeno una mesh.
    if (!imported || !imported->mRootNode || !imported->HasMeshes())
        throw std::runtime_error(std::string("Impossibile leggere OBJ: ")+importer.GetErrorString());

    // Visita l'albero dei nodi Assimp per raccogliere tutte le istanze di mesh e relative matrici.
    std::vector<NodePart> nodes;
    visit(imported->mRootNode,glm::mat4(1.0f),imported,nodes);
    // Se nessun nodo contiene mesh valide, interrompe con errore.
    if (nodes.empty()) throw std::runtime_error("OBJ privo di triangoli");

    // Calcola il bounding box globale (AABB) dell'intero modello trasformato.
    glm::vec3 boundsMin(std::numeric_limits<float>::max());
    glm::vec3 boundsMax(std::numeric_limits<float>::lowest());
    bool found=false;
    for (const NodePart& node : nodes) {
        const aiMesh* mesh=imported->mMeshes[node.meshIndex];
        for (unsigned int v=0;v<mesh->mNumVertices;++v) {
            // Trasforma ciascun vertice con la matrice del nodo per ottenere la posizione nel modello.
            const aiVector3D p=mesh->mVertices[v];
            const glm::vec3 world=glm::vec3(node.transform*glm::vec4(p.x,p.y,p.z,1.0f));
            // Aggiorna gli estremi min e max del bounding box.
            boundsMin=glm::min(boundsMin,world);
            boundsMax=glm::max(boundsMax,world);
            found=true;
        }
    }
    // Se non è stato trovato alcun vertice, lancia eccezione.
    if (!found) throw std::runtime_error("OBJ senza vertici");

    // Calcola la matrice di normalizzazione (identità se normalize == false).
    glm::mat4 normalization(1.0f);
    if (normalize) {
        // Centro geometrico dell'AABB.
        const glm::vec3 center=0.5f*(boundsMin+boundsMax);
        // Dimensioni lungo X, Y, Z.
        const glm::vec3 size=boundsMax-boundsMin;
        // Estensione massima tra i tre assi.
        const float side=std::max(size.x,std::max(size.y,size.z));
        // Fattore di scala uniforme per portare il lato maggiore a 2.0 unità (cioè [-1, 1]).
        const float factor=side>1e-8f ? 2.0f/side : 1.0f;
        // Prima trasla il centro nell'origine, poi scala uniformemente.
        normalization=glm::scale(glm::mat4(1.0f),glm::vec3(factor)) *
                      glm::translate(glm::mat4(1.0f),-center);
    }

    // Converte tutte le aiMesh in MeshData su CPU.
    std::vector<MeshData> meshes(imported->mNumMeshes);
    for (unsigned int i=0;i<imported->mNumMeshes;++i)
        meshes[i]=convertMesh(imported->mMeshes[i]);

    // Le Geometry sono condivise anche quando una aiMesh compare in piu' nodi.
    // Carica ogni MeshData nella Scene (creando VAO/VBO/EBO su GPU) e salva gli ID.
    std::vector<std::size_t> geometryIds(imported->mNumMeshes);
    for (unsigned int i=0;i<imported->mNumMeshes;++i)
        geometryIds[i]=scene.addGeometry(meshes[i]);

    // Crea un unico Object contenitore nella Scene usando il nome del file .obj e la normalizationMatrix.
    const std::size_t objectId=scene.addObject(
        std::filesystem::path(filename).filename().string(), normalization);
    // Vettore degli indici locali delle parti effettivamente create.
    std::vector<std::size_t> created;
    created.reserve(nodes.size());
    // Directory del file .obj usata per risolvere i percorsi relativi delle texture.
    const std::filesystem::path directory=std::filesystem::path(filename).parent_path();

    // Crea una Instance (parte) nell'Object per ogni NodePart con triangoli validi.
    for (const NodePart& node : nodes) {
        const aiMesh* mesh=imported->mMeshes[node.meshIndex];
        // Salta eventuali mesh prive di facce triangolari.
        if (meshes[node.meshIndex].indices.empty()) continue;
        // Aggiunge la parte all'Object associando la Geometry condivisa e la matrice del nodo.
        const std::size_t index=scene.addPart(objectId,geometryIds[node.meshIndex],
                                               node.name,node.transform);
        // Recupera il riferimento modificabile alla parte appena aggiunta.
        Instance& part=scene.object(objectId).instances[index];
        // Se la mesh ha un indice materiale valido, converte il materiale Assimp e carica le texture.
        if (mesh->mMaterialIndex < imported->mNumMaterials)
            part.material=convertMaterial(imported->mMaterials[mesh->mMaterialIndex],
                                          textures,directory,part.materialName);
        // Salva una copia del materiale importato per consentire un eventuale ripristino da GUI.
        part.importedMaterial=part.material;
        part.hasImportedMaterial=true;
        // Rende la parte selezionabile tramite Picker.
        part.selectable=true;
        // Registra l'indice locale della parte creata.
        created.push_back(index);
    }

    // Se nessuna parte aveva triangoli validi, rimuove l'Object vuoto e segnala errore.
    if (created.empty()) {
        scene.removeObject(objectId);
        throw std::runtime_error("OBJ senza facce triangolari");
    }

    // Pivot unico per tutte le mesh importate, dopo la normalizzazione.
    scene.centerObjectPivot(objectId);
    // Restituisce gli indici delle parti locali all'Object appena creato.
    return created; // Indici delle parti LOCALI all'Object, non flat.
}
