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

// Guard per evitare inclusioni multiple dello stesso header durante la compilazione.
#pragma once
// Carica le dichiarazioni delle funzioni e dei tipi OpenGL (GLuint, glUseProgram, ecc.).
#include <glad/glad.h>
// Tipi matematici GLM (vec2, vec3, mat4) compatibili con i vettori e le matrici GLSL.
#include <glm/glm.hpp>

// Classe wrapper RAII per gestire un programma shader OpenGL compilato e linkato.
class Shader {
public:
    // Costruttore: riceve i percorsi dei file GLSL (vertex e fragment), non il loro contenuto,
    // li legge da disco, li compila e li linka in un programma OpenGL.
    Shader(const char* vertexFile, const char* fragmentFile);
    // Distruttore: rilascia il programma shader sulla GPU tramite glDeleteProgram.
    ~Shader();

    // Disabilita la copia per evitare la doppia deallocazione dello stesso handle OpenGL (RAII).
    Shader(const Shader&) = delete;
    // Disabilita l'operatore di assegnamento per lo stesso motivo (unicità dell'handle GPU).
    Shader& operator=(const Shader&) = delete;

    // Attiva questo programma shader nella pipeline grafica per le draw call successive.
    void use() const;
    // Invia una matrice 4x4 (uniform mat4) alla variabile uniform `name` nello shader attivo.
    void setMatrix(const char* name, const glm::mat4& matrix) const;
    // Invia un vettore 3D (uniform vec3) alla variabile uniform `name` nello shader attivo.
    void setVec3(const char* name, const glm::vec3& value) const;
    // Invia un vettore 2D (uniform vec2) alla variabile uniform `name` nello shader attivo.
    void setVec2(const char* name, const glm::vec2& value) const;
    // Invia un intero (uniform int / sampler2D / bool) alla variabile uniform `name`.
    void setInt(const char* name, int value) const;
    // Invia uno scalare in virgola mobile (uniform float) alla variabile uniform `name`.
    void setFloat(const char* name, float value) const;

private:
    // Handle (identificativo numerico) del Shader Program sulla GPU; 0 indica programma non valido.
    GLuint program_ = 0;
};
