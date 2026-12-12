#pragma once

#include <array>
#include <cstddef>

class Scene;
class TextureLibrary;

// Costruisce l'intero allestimento del Museo 3D (3 sale, porta, divisori temporanei,
// pavimento con tiling, quadri con cornici, piedistalli, modelli OBJ e sculture procedurali).
class MuseoBuilder {
public:
    static void build(
        Scene& scene,
        TextureLibrary& textures,
        const std::array<std::size_t, 7>& geometryIds
    );
};
