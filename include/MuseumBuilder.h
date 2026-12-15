// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: MuseumBuilder.h
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Dichiara MuseumBuilder::build() per generare l'intero allestimento del
//      Museo 3D (pavimento infinito, 3 sale, porta, divisori, piedistalli,
//      quadri con cornice, modelli .obj e sculture procedurali).
// 2. A CHI È COLLEGATA:
//    - Invocata da GeneraAmbiente::creaMuseo(); popola Scene e carica texture
//      tramite TextureLibrary usando le geometrie condivise (geometryIds).
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Istanziazione su GPU (Object -> Instance): pareti, piedistalli e cornici
//      riutilizzano la stessa Geometry cubo/piano con trasformazioni TRS diverse.
// ============================================================================
#pragma once

#include <array>
#include <cstddef>

class Scene;
class TextureLibrary;

// Costruisce l'intero allestimento del Museo 3D (3 sale, porta, divisori temporanei,
// pavimento con tiling, quadri con cornici, piedistalli, modelli OBJ e sculture procedurali).
class MuseumBuilder {
public:
    static void build(
        Scene& scene,
        TextureLibrary& textures,
        const std::array<std::size_t, 7>& geometryIds
    );
};
