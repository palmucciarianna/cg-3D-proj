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

// Guard per evitare inclusioni multiple dell'header.
#pragma once
// Carica le dichiarazioni OpenGL (GLuint, glBindTexture, ecc.).
#include <glad/glad.h>
// Include std::string per memorizzare il percorso del file immagine.
#include <string>

// Classe wrapper RAII che incapsula una texture bidimensionale OpenGL (GL_TEXTURE_2D).
class Texture2D {
public:
    // Costruttore esplicito: carica l'immagine da disco, crea la texture GPU e genera le mipmap.
    explicit Texture2D(const std::string& filename);
    // Distruttore: rilascia la texture sulla GPU tramite glDeleteTextures.
    ~Texture2D();
    // Disabilita il costruttore di copia per garantire l'unicità dell'handle GPU (RAII).
    Texture2D(const Texture2D&) = delete;
    // Disabilita l'operatore di assegnamento per lo stesso motivo (evita doppie glDeleteTextures).
    Texture2D& operator=(const Texture2D&) = delete;
    // Attiva la Texture Unit `unit` (es. GL_TEXTURE0 + unit) e associa questa texture.
    void bind(unsigned int unit=0) const;
    // Restituisce il percorso normalizzato su disco dell'immagine caricata.
    const std::string& path() const { return path_; }
    // Restituisce l'ID OpenGL della texture (usato principalmente da ImGui::Image()).
    GLuint id() const { return id_; } // Solo per ImGui::Image()
private:
    // Handle OpenGL della texture 2D sulla GPU (0 se non inizializzata).
    GLuint id_ = 0;
    // Percorso del file immagine sorgente associato a questa texture.
    std::string path_;
};
