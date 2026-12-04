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

// Guard per evitare inclusioni multiple dell'header in fase di compilazione.
#pragma once
// Carica le definizioni OpenGL tramite GLAD (GLuint, ecc.).
#include <glad/glad.h>
// Include GLFW per il contesto e le definizioni di piattaforma OpenGL.
#include <GLFW/glfw3.h>

// Classe di utilità puramente statica per leggere, compilare e linkare shader GLSL.
class ShaderMaker
{
    public:
		// Legge da disco i file vertex e fragment, li compila, li linka e restituisce l'ID del programma.
		static GLuint createProgram(char* vertexfilename, char *fragmentfilename);
		// Legge l'intero contenuto di un file shader da disco allocando un buffer C-string.
		static char* readShaderSource(const char* shaderFile);
	
    private:
		// Costruttore privato: impedisce l'istanziazione della classe (solo metodi statici).
		ShaderMaker() { }	
};