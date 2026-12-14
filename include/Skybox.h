// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Skybox (Cubemap Ambientale a Infinito)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Carica 6 immagini PNG (`px`, `nx`, `py`, `ny`, `pz`, `nz`) in una
//      texture `GL_TEXTURE_CUBE_MAP` e disegna un cubo unitario attorno alla camera
//      come sfondo panoramico della scena 3D.
//
// 2. A CHI È COLLEGATA:
//    - Posseduta e invocata da: `Renderer` quando `skyboxEnabled_` è attivo
//      (controllato dal checkbox Skybox in `GuiLayer`).
//    - Usa: `Shader` (`shaders/skybox.vert` e `shaders/skybox.frag`) e `stb_image`.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Rimozione della Traslazione dalla View Matrix: `mat4(mat3(view))` azzera
//      la traslazione mantenendo solo la rotazione della camera, così il cielo
//      rimane sempre centrato sull'osservatore a distanza apparente infinita.
//    - Depth Test: usa `glDepthMask(GL_FALSE)` e `GL_LEQUAL` per non coprire la scena.
// ============================================================================

#pragma once

// Skybox didattico: cubemap OpenGL caricata da sei immagini PNG.
// Implementazione header-only: non occorre aggiungere uno .cpp al progetto VS.
// Richiede un unico stb_impl.cpp gia' presente nel progetto.

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>
#include "Shader.h"
#include <array>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

// Classe RAII che gestisce la geometria del cubo, la cubemap OpenGL e il relativo shader.
class Skybox {
public:
    // Costruttore: compila lo shader skybox, crea VAO/VBO del cubo unitario e carica le 6 facce PNG.
    explicit Skybox(const std::string& directory = "textures/skybox")
        : shader_("shaders/skybox.vert", "shaders/skybox.frag") {
        // Solo coordinate XYZ: un cubo centrato nell'origine (36 vertici = 6 facce * 2 triangoli * 3 vertici).
        static const float vertices[] = {
            -1,-1,-1,  1, 1,-1,  1,-1,-1,  1, 1,-1, -1,-1,-1, -1, 1,-1,
            -1,-1, 1,  1,-1, 1,  1, 1, 1,  1, 1, 1, -1, 1, 1, -1,-1, 1,
            -1, 1, 1, -1, 1,-1, -1,-1,-1, -1,-1,-1, -1,-1, 1, -1, 1, 1,
             1, 1, 1,  1,-1,-1,  1, 1,-1,  1,-1,-1,  1, 1, 1,  1,-1, 1,
            -1,-1,-1,  1,-1,-1,  1,-1, 1,  1,-1, 1, -1,-1, 1, -1,-1,-1,
            -1, 1,-1,  1, 1, 1,  1, 1,-1,  1, 1, 1, -1, 1,-1, -1, 1, 1
        };
        // Genera 1 Vertex Array Object (VAO) per memorizzare la configurazione degli attributi di vertice.
        glGenVertexArrays(1, &vao_);
        // Genera 1 Vertex Buffer Object (VBO) per contenere i dati dei vertici sulla GPU.
        glGenBuffers(1, &vbo_);
        // Collega il VAO appena creato come attivo.
        glBindVertexArray(vao_);
        // Collega il VBO al target GL_ARRAY_BUFFER.
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        // Copia l'array dei 36 vertici dalla RAM alla memoria della GPU (uso statico).
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        // Abilita l'attributo di vertice 0 (corrispondente a `layout(location = 0) in vec3` nello shader).
        glEnableVertexAttribArray(0);
        // Specifica il formato dell'attributo 0: 3 float per vertice, non normalizzati, stride = 3*sizeof(float), offset = 0.
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        // Scollega il VAO per evitare modifiche accidentali dall'esterno.
        glBindVertexArray(0);

        // Genera l'ID della texture cubemap.
        glGenTextures(1, &cubemap_);
        load(directory);
        // // Codice originale della prof spostato in load(directory) per supportare il cambio sfondo a runtime:
        // // glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap_);
        // // std::vector<std::string> names = { "px.png", "nx.png", "py.png", "ny.png", "pz.png", "nz.png" };
        // // stbi_set_flip_vertically_on_load(0);
        // // for (unsigned i = 0; i < 6; ++i) { ... stbi_load(...) ... glTexImage2D(...) ... }
        // // glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        // // glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // // glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S/T/R, GL_CLAMP_TO_EDGE);
        // // glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    }

    // Carica (o ricarica a runtime) le 6 facce della cubemap da `directory`.
    // Supporta sia px/nx/py/ny/pz/nz (.png/.jpg) sia posx/negx/... (.jpg/.png, stile Humus).
    bool load(const std::string& directory) {
        if (!cubemap_) glGenTextures(1, &cubemap_);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap_);

        static const std::array<std::array<const char*, 4>, 6> candidates = {{
            {"px.png", "px.jpg", "posx.jpg", "posx.png"},
            {"nx.png", "nx.jpg", "negx.jpg", "negx.png"},
            {"py.png", "py.jpg", "posy.jpg", "posy.png"},
            {"ny.png", "ny.jpg", "negy.jpg", "negy.png"},
            {"pz.png", "pz.jpg", "posz.jpg", "posz.png"},
            {"nz.png", "nz.jpg", "negz.jpg", "negz.png"}
        }};

        // La lettura avviene senza flip verticale: importante per una cubemap.
        stbi_set_flip_vertically_on_load(0);
        bool allLoaded = true;
        for (unsigned i = 0; i < 6; ++i) {
            std::string chosenPath;
            for (const char* name : candidates[i]) {
                const std::string candidate = directory + "/" + name;
                if (std::filesystem::exists(candidate)) {
                    chosenPath = candidate;
                    break;
                }
            }
            int w = 0, h = 0, components = 0;
            unsigned char* pixels = chosenPath.empty()
                ? nullptr
                : stbi_load(chosenPath.c_str(), &w, &h, &components, 3);
            if (pixels && w > 0 && h > 0) {
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
                             GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
            } else {
                allLoaded = false;
                const unsigned char fallback[3] = { 75, 122, 180 };
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
                             GL_RGB8, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, fallback);
                std::cerr << "Skybox: immagine non trovata in: " << directory << '\n';
            }
            stbi_image_free(pixels);
        }
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
        currentDirectory_ = directory;
        return allLoaded;
    }

    const std::string& directory() const { return currentDirectory_; }

    // Distruttore RAII: rilascia texture, VBO e VAO dalla memoria GPU.
    ~Skybox() {
        if (cubemap_) glDeleteTextures(1, &cubemap_);
        if (vbo_) glDeleteBuffers(1, &vbo_);
        if (vao_) glDeleteVertexArrays(1, &vao_);
    }

    // Disabilita copia e assegnazione per evitare doppie deallocazioni delle risorse OpenGL.
    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;

    // Disegna lo Skybox preservando e poi ripristinando lo stato OpenGL corrente.
    void draw(const glm::mat4& view, const glm::mat4& projection) const {
        // Variabili di salvataggio dello stato OpenGL prima di disegnare la skybox.
        GLint oldDepthFunc = GL_LESS;
        GLint oldPolygonMode[2] = {GL_FILL, GL_FILL};
        GLint oldActiveTexture = GL_TEXTURE0;
        GLint oldVao = 0;
        GLint oldProgram = 0;
        GLint oldCubemap = 0;
        GLboolean oldDepthMask = GL_TRUE;
        const GLboolean oldCull = glIsEnabled(GL_CULL_FACE);
        const GLboolean oldBlend = glIsEnabled(GL_BLEND);
        // Legge i valori correnti dalla macchina a stati OpenGL.
        glGetIntegerv(GL_DEPTH_FUNC, &oldDepthFunc);
        glGetIntegerv(GL_POLYGON_MODE, oldPolygonMode);
        glGetBooleanv(GL_DEPTH_WRITEMASK, &oldDepthMask);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &oldActiveTexture);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &oldVao);
        glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);

        // Configura lo stato per lo sfondo: niente scrittura sul depth buffer e test <= 1.0.
        glDepthMask(GL_FALSE); // Lo sfondo non modifica il depth buffer.
        glDepthFunc(GL_LEQUAL);
        // Forza il riempimento pieno anche se la scena è in modalità wireframe.
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        // Disabilita face culling (siamo dentro il cubo) e blending.
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        // Attiva lo shader della skybox.
        shader_.use();
        // Si elimina la traslazione: il cielo rimane a distanza infinita.
        shader_.setMatrix("uViewRotation", glm::mat4(glm::mat3(view)));
        // Invia la matrice di proiezione della vista corrente.
        shader_.setMatrix("uProjection", projection);
        // Associa il sampler cubemap allo slot texture 1.
        shader_.setInt("uSkybox", 1);
        // Seleziona la texture unit 1, salva l'eventuale cubemap legata e collega `cubemap_`.
        glActiveTexture(GL_TEXTURE1);
        glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &oldCubemap);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap_);
        // Collega il VAO del cubo e disegna i 36 vertici (12 triangoli).
        glBindVertexArray(vao_);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // Ripristina tutti gli stati OpenGL salvati all'inizio del metodo.
        glBindVertexArray(static_cast<GLuint>(oldVao));
        glBindTexture(GL_TEXTURE_CUBE_MAP, static_cast<GLuint>(oldCubemap));
        glActiveTexture(static_cast<GLenum>(oldActiveTexture));
        glUseProgram(static_cast<GLuint>(oldProgram));
        glDepthMask(oldDepthMask);
        glDepthFunc(static_cast<GLenum>(oldDepthFunc));
        glPolygonMode(GL_FRONT, static_cast<GLenum>(oldPolygonMode[0]));
        glPolygonMode(GL_BACK, static_cast<GLenum>(oldPolygonMode[1]));
        if (oldCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        if (oldBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    }

private:
    // Shader dedicato al rendering della cubemap (vertex + fragment).
    Shader shader_;
    // ID del Vertex Array Object del cubo unitario.
    GLuint vao_ = 0;
    // ID del Vertex Buffer Object con i 36 vertici del cubo.
    GLuint vbo_ = 0;
    // ID della texture OpenGL di tipo GL_TEXTURE_CUBE_MAP.
    GLuint cubemap_ = 0;
    // Cartella attualmente caricata per la skybox.
    std::string currentDirectory_;
};
