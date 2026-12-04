// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: Shader (Wrapper RAII Programma GLSL)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Compila e linka una coppia di shader GLSL (Vertex + Fragment) tramite
//      `ShaderMaker` e gestisce il ciclo di vita dell'handle OpenGL `program_`.
//    - Espone metodi helper per inviare variabili `uniform` dalla CPU alla GPU
//      (`setMatrix`, `setVec3`, `setVec2`, `setInt`, `setFloat`).
//
// 2. A CHI È COLLEGATA:
//    - Istanziata in: `main.cpp` (shader principale `objects.vert`/`objects.frag`)
//      e in `Skybox` (`skybox.vert`/`skybox.frag`).
//    - Usata da: `Renderer` e `Skybox` durante ogni draw call.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Pipeline Programmabile OpenGL 3.3 Core: Vertex Shader trasforma posizioni e
//      normali; Fragment Shader calcola il colore finale (Flat, Gouraud o Phong)
//      combinando materiale, texture e luce.
// ============================================================================

#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

class Shader {
public:
    // I parametri sono percorsi di file GLSL, non il loro contenuto.
    Shader(const char* vertexFile, const char* fragmentFile);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    void setMatrix(const char* name, const glm::mat4& matrix) const;
    void setVec3(const char* name, const glm::vec3& value) const;
    void setVec2(const char* name, const glm::vec2& value) const;
    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;

private:
    GLuint program_ = 0;
};
