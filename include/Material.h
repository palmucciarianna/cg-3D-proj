// modificato per progetto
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

// Guard per evitare inclusioni multiple dell'header.
#pragma once
// Include i tipi vettoriali GLM (vec2, vec3) per colori e tiling UV.
#include <glm/glm.hpp>
// Include std::shared_ptr per la condivisione sicura della texture diffusa.
#include <memory>
// Forward declaration di Texture2D per evitare dipendenze circolari e velocizzare la compilazione.
class Texture2D;

// Materiale Phong con texture, ripetizione UV e modalita di shading.
// Tutti i campi sono modificabili dalla GuiLayer.
struct Material {
    // Colore diffuso base (albedo) usato nel modello di illuminazione di Phong (RGB in [0, 1]).
    glm::vec3 diffuseColor{1.0f};
    // Colore della componente speculare (riflessi lucidi) nel modello di Phong (RGB in [0, 1]).
    glm::vec3 specularColor{1.0f};
    // Esponente di lucentezza (shininess): valori alti generano riflessi speculari più piccoli e netti.
    float shininess=32.0f;
    // Flag che abilita il campionamento di `diffuseTexture` al posto/in aggiunta al colore diffuso.
    bool useTexture=false;
    // Fattori di ripetizione UV (scala orizzontale e verticale) per l'istanza (GL_REPEAT).
    glm::vec2 uvTiling{1.0f, 1.0f};
    // Flag per abilitare o disabilitare il calcolo dell'illuminazione (se false usa solo il colore base).
    bool lighting=true; // Illuminazione abilitata per primitive e OBJ.
    // Opacità del materiale (1.0 = opaco, < 1.0 = semitrasparente come il vetro).
    // Semitrasparenza di SoffittoVetro
    float opacity=1.0f;
    // Seleziona il modello di shading nello shader:
    // 0 = Flat (normale di faccia), 1 = Gouraud (luce ai vertici),
    // 2 = Phong (luce per frammento con normali interpolate).
    int shadingMode=2;
    // Seleziona il modello speculare separatamente dallo shading:
    // 0 = Phong (vettore riflesso R), 1 = Blinn-Phong (vettore halfway H).
    int specularModel=0;
    // Puntatore condiviso alla texture diffusa 2D opzionale (nullptr se assente).
    std::shared_ptr<Texture2D> diffuseTexture;
};
