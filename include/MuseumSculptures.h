// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: MuseumSculptures.h
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Dichiara i metodi factory delle sculture procedurali composte del museo:
//      BalloonDog, ConiInEquilibrio, TotemCubi, MonoliteCubista, SferaInGabbia.
// 2. A CHI È COLLEGATA:
//    - Usata da MuseumBuilder::build() (e opzionalmente dalla GUI) per popolare
//      Scene con oggetti composti da più Instance sotto un unico Object.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Modellazione gerarchica per parti (Object -> Instance) e configurazione
//      mirata di materiale/shading per mostrare Flat, Phong e Blinn-Phong.
// ============================================================================
#pragma once

#include <array>
#include <cstddef>
#include <glm/glm.hpp>

class Scene;

// Raccoglie le sculture procedurali composte della Sala 3 (ispirate a Pinterest).
class MuseumSculptures {
public:
    // // Cagnolino stile Jeff Koons (12 ellissoidi lucidi).
    // static std::size_t creaBalloonDog(Scene& scene, std::size_t sphereGeometry);

    // 4 coni impilati punta-su-punta su piedistallo (ideale per Phong vs Blinn-Phong).
    static std::size_t creaConiInEquilibrio(Scene& scene, std::size_t coneGeometry, const glm::vec3& basePos);

    // 2 cubi ruotati sugli spigoli con giunti sfera/toro (effetto bronzo).
    static std::size_t creaTotemCubi(Scene& scene, const std::array<std::size_t, 7>& geometryIds, const glm::vec3& basePos);

    // Pila asimmetrica di parallelepipedi in Flat shading (ideale per Flat/Gouraud/Phong).
    static std::size_t creaMonoliteCubista(Scene& scene, std::size_t cubeGeometry, const glm::vec3& basePos);

    // Sfera luminosa racchiusa da aste dorate e anello (ospita la 2a luce regolabile).
    static std::size_t creaSferaInGabbia(Scene& scene, const std::array<std::size_t, 7>& geometryIds, const glm::vec3& basePos);
};
