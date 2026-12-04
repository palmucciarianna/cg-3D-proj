// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: ObjLoader (Importazione Modelli Assimp)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Carica modelli 3D in formato `.obj` (e relativi materiali `.mtl` / texture)
//      tramite la libreria Assimp, convertendoli in un `Object` della `Scene`
//      composto da una o più `Instance` e relative `Geometry`.
//    - Supporta la normalizzazione automatica (`normalize = true`) per centrare
//      e scalare il modello in un ingombro unitario uniforme.
//
// 2. A CHI È COLLEGATA:
//    - Invocata da: `GuiLayer` (quando l'utente sceglie un modello dall'elenco).
//    - Popola: `Scene` (`addGeometry`, `addObject`, `addPart`) e `TextureLibrary`.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Normalizzazione del Bounding Box: calcola AABB (min, max) di tutte le mesh,
//      trasla il centro nell'origine e scala per `1 / maxExtent` tramite `normalizationMatrix`.
// ============================================================================

#pragma once
#include "Scene.h"
#include "TextureLibrary.h"
#include <string>
#include <vector>

class ObjLoader {
public:
    // Importa un OBJ come un Object con piu' Instance e Geometry condivise.
    // Parametri:
    // - scene: grafo di scena in cui registrare Geometry, Object e Instance.
    // - textures: libreria condivisa per caricare e cachare le texture diffuse (.mtl).
    // - filename: percorso del file .obj da importare tramite Assimp.
    // - normalize: se true, centra il modello nell'origine e lo scala nell'ingombro [-1, 1].
    // Ritorna gli indici locali delle parti del nuovo Object.
    static std::vector<std::size_t> loadInto(Scene& scene, TextureLibrary& textures,
                                              const std::string& filename, bool normalize=true);
};
