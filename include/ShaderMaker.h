// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: ShaderMaker (Compilatore Shader GLSL)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Classe di utilità statica che legge i file `.vert` e `.frag` da disco,
//      compila i due stage shader, verifica eventuali errori di compilazione e
//      li collega in un Shader Program OpenGL (`createProgram`).
//
// 2. A CHI È COLLEGATA:
//    - Invocata da: `Shader::Shader()` durante l'inizializzazione dei programmi GLSL.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Fasi di Build GLSL: `glCreateShader` -> `glShaderSource` -> `glCompileShader`
//      -> `glCreateProgram` -> `glAttachShader` -> `glLinkProgram`.
// ============================================================================

#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

class ShaderMaker
{
    public:
		static GLuint createProgram(char* vertexfilename, char *fragmentfilename);
		static char* readShaderSource(const char* shaderFile);
	
    private:
		ShaderMaker() { }	
};