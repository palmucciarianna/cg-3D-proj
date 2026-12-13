// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: GeneraAmbiente (Builder Oggetti Procedurali)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Factory statica che assembla oggetti 3D composti (Albero, Strada, VialeAlberato,
//      Palazzo) combinando più primitive geometriche (`cube`, `cylinder`, `sphere`)
//      in un unico `Object` gerarchico con più `Instance`.
//    - Ogni parte viene posizionata nel riferimento locale dell'oggetto tramite `setTRS()`.
//
// 2. A CHI È COLLEGATA:
//    - Invocata da: GuiLayer (su richiesta dell'utente tramite pulsanti ImGui).
//    - Opera su: Scene (`addObject`, `addPart`).
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Modellazione Gerarchica: le trasformazioni locali di ogni parte (`Instance::modelMatrix`)
//      si moltiplicano per la trasformazione globale del contenitore (`Object::modelMatrix`),
//      consentendo di spostare/ruotare l'intero albero o palazzo come un'unica entità.
// ============================================================================

#pragma once

#include <array>
#include <cstddef>

class Scene;
class TextureLibrary;

// Costruisce oggetti composti nel loro riferimento locale.
// La posizione nella scena viene scelta dal chiamante tramite Object::setTRS().
class GeneraAmbiente {
public:
    // Crea un Object "Albero" composto da tronco (cilindro) e chioma (sfera); restituisce l'indice dell'Object.
    static std::size_t creaAlbero(
        Scene& scene,
        std::size_t cylinderGeometry,
        std::size_t sphereGeometry
    );
    // Crea un Object "Strada" rettangolare (cubo appiattito) con dimensioni date; restituisce l'indice dell'Object.
    static std::size_t creaStrada(
        Scene& scene,
        std::size_t cubeGeometry,
        float larghezza,
        float lunghezza
    );

    // Crea un viale alberato completo affiancando alberi lungo una strada (dichiarazione per composizioni di scena).
    static void creaVialeAlberato(
        Scene& scene,
        std::size_t cubeGeometry,
        std::size_t cylinderGeometry,
        std::size_t sphereGeometry,
        int numeroPerLato = 6,
        float passo = 5.0f
    );

    // Crea un Object "Palazzo" composto da corpo, tetto, porta e 6 finestre; restituisce l'indice dell'Object.
    static std::size_t creaPalazzo(
        Scene& scene,
        std::size_t cubeGeometry
    );

    // Costruisce il Museo 3D diviso in 3 sale con divisori temporanei, porta d'ingresso, pavimento con tiling,
    // muri perimetrali (lucernario aperto verso la Skybox), quadri con cornici, piedistalli, sculture procedurali e modelli OBJ.
    static void creaMuseo(
        Scene& scene,
        TextureLibrary& textures,
        const std::array<std::size_t, 7>& geometryIds
    );
};
