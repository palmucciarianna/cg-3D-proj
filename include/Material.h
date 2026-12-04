// ============================================================================
// GUIDA RAPIDA PER L'ORALE - STRUCT: Material (Proprietà Ottiche e Shading)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Definisce i parametri di superficie di una `Instance`: colore diffuso,
//      colore speculare, esponente di lucentezza (`shininess`), texture diffusa
//      opzionale con tiling UV (`uvTiling`), flag `lighting` e modalità `shadingMode`.
//
// 2. A CHI È COLLEGATA:
//    - Contenuta in: `Instance` (`material`, `importedMaterial`, `originalProceduralMaterial`).
//    - Letta da: `Renderer` per impostare gli uniform di `objects.vert` / `objects.frag`.
//    - Modificata da: `GuiLayer` (pannello Materiali) e `ObjLoader` (da file `.mtl`).
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Modello di Illuminazione di Phong: I = I_ambient + I_diffuse + I_specular,
//      con I_diffuse ~ max(dot(N, L), 0) e I_specular ~ pow(max(dot(R, V), 0), shininess).
//    - Modalità di Shading (`shadingMode`): 0 = Flat, 1 = Gouraud (per vertice), 2 = Phong (per frammento).
// ============================================================================

#pragma once
#include <glm/glm.hpp>
#include <memory>
class Texture2D;

// Materiale Phong con texture, ripetizione UV e modalita di shading.
// Tutti i campi sono modificabili dalla GuiLayer.
struct Material {
    glm::vec3 diffuseColor{1.0f};
    glm::vec3 specularColor{1.0f};
    float shininess=32.0f;
    bool useTexture=false;
    // Fattori di ripetizione UV per l'istanza (GL_REPEAT).
    glm::vec2 uvTiling{1.0f, 1.0f};
    bool lighting=true; // Illuminazione abilitata per primitive e OBJ.
    // 0 = Flat (normale di faccia), 1 = Gouraud (luce ai vertici),
    // 2 = Phong (luce per frammento con normali interpolate).
    int shadingMode=2;
    std::shared_ptr<Texture2D> diffuseTexture;
};
