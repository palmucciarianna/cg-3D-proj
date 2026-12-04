// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Texture2D (Wrapper RAII Texture 2D GPU)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Carica un'immagine `.png`/`.jpg` da disco tramite `stb_image`, crea l'oggetto
//      texture OpenGL (`GL_TEXTURE_2D`), genera le mipmap e imposta i parametri di
//      wrapping (`GL_REPEAT`) e filtering (`GL_LINEAR_MIPMAP_LINEAR`).
//    - Espone `bind(unit)` per associarla a una Texture Unit e `id()` per ImGui.
//
// 2. A CHI È COLLEGATA:
//    - Gestita e condivisa tramite `std::shared_ptr` da: `TextureLibrary`.
//    - Associata a: `Material::diffuseTexture` e usata da `Renderer` e `GuiLayer`.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Texture Mapping & Mipmapping: campiona i texel alle coordinate `(u, v)`
//      interpolate dal rasterizzatore, riducendo l'aliasing a distanza tramite mipmap.
// ============================================================================

#pragma once
#include <glad/glad.h>
#include <string>

class Texture2D {
public:
    explicit Texture2D(const std::string& filename);
    ~Texture2D();
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    void bind(unsigned int unit=0) const;
    const std::string& path() const { return path_; }
    GLuint id() const { return id_; } // Solo per ImGui::Image()
private:
    GLuint id_ = 0;
    std::string path_;
};
