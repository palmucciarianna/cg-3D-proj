
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: ShaderMaker.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa la classe di utilità statica `ShaderMaker` (derivata dai
//      laboratori del corso) per leggere i file `.vert` e `.frag` da disco,
//      compilare i due stage shader e linkarli in un Shader Program OpenGL.
// 2. A CHI È COLLEGATA:
//    - Dichiara i propri metodi in `ShaderMaker.h` (affiancata al wrapper RAII
//      più moderno `Shader`).
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Pipeline di build GLSL: `glCreateShader` -> `glShaderSource` ->
//      `glCompileShader` -> `glCreateProgram` -> `glAttachShader` -> `glLinkProgram`.
//    - Controllo errori di compilazione tramite `glGetShaderiv` e `glGetShaderInfoLog`.
// ============================================================================

// Include le definizioni OpenGL (glCreateShader, glCompileShader, glLinkProgram, ecc.).
#include <glad/glad.h>
// Include GLFW per la gestione del contesto finestra OpenGL.
#include <GLFW/glfw3.h>
// Include std::cout per stampare su console eventuali errori di compilazione GLSL.
#include <iostream>
// Include la dichiarazione della classe ShaderMaker.
#include "ShaderMaker.h"
 

// Disabilita il warning MSVC C4996 sull'uso della funzione C standard fopen.
#pragma warning(disable:4996)

// ============================================================================
// Lettura del Codice Sorgente Shader da File
// ============================================================================
char* ShaderMaker::readShaderSource(const char* shaderFile)
{
	// Apre il file in modalità binaria di sola lettura ("rb").
	FILE* fp = fopen(shaderFile, "rb");

	// Se il file non esiste o non è apribile, restituisce puntatore nullo.
	if (fp == NULL) { return NULL; }

	// Sposta il cursore di lettura alla fine del file per determinarne la dimensione.
	fseek(fp, 0L, SEEK_END);
	// Legge la posizione corrente in byte, che corrisponde alla lunghezza totale del file.
	long size = ftell(fp);

	// Riporta il cursore di lettura all'inizio del file.
	fseek(fp, 0L, SEEK_SET);
	// Alloca dinamicamente un array di caratteri di dimensione size + 1 (per il terminatore '\0').
	char* buf = new char[size + 1];
	// Legge `size` byte dal file e li copia nel buffer allocato.
	fread(buf, 1, size, fp);

	// Inserisce il terminatore null C-string alla fine del testo letto.
	buf[size] = '\0';
	// Chiude lo stream del file.
	fclose(fp);

	// Restituisce il puntatore al buffer contenente il sorgente GLSL.
	return buf;
}

// ============================================================================
// Creazione, Compilazione e Linking del Shader Program
// ============================================================================
GLuint ShaderMaker::createProgram(char* vertexfilename, char *fragmentfilename)
{
 
	// Flag intero per verificare il successo della compilazione dei singoli shader.
	int success;
	// Buffer di caratteri per raccogliere eventuali messaggi di errore dal driver GLSL.
	char infoLog[512];

 
	// Creiamo gli eseguibili degli shader
	// Leggiamo il codice del Vertex Shader da file.
	GLchar* VertexShader = readShaderSource(vertexfilename);
	//Visualizzo sulla console il CODICE VERTEX SHADER
	//cout << VertexShader;

	// Generiamo un identificativo (handle) per il Vertex Shader sulla GPU.
	GLuint vertexShaderId = glCreateShader(GL_VERTEX_SHADER);
	// Associamo all'identificativo il codice sorgente del Vertex Shader (1 stringa).
	glShaderSource(vertexShaderId, 1, (const char**)&VertexShader, NULL);
	// Compiliamo il Vertex Shader sulla GPU.
	glCompileShader(vertexShaderId); 
	
	// Interroga OpenGL per sapere se la compilazione del Vertex Shader è andata a buon fine.
	glGetShaderiv(vertexShaderId, GL_COMPILE_STATUS, &success);
	// Se la compilazione è fallita, stampa il log di errore su console.
	if (!success) {
		// Recupera il testo diagnostico prodotto dal compilatore GLSL.
		glGetShaderInfoLog(vertexShaderId, 512, NULL, infoLog);
		// Stampa l'errore sullo standard output.
		std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
	}



	// Leggiamo il codice del Fragment Shader da file.
	const GLchar* FragmentShader = readShaderSource(fragmentfilename);
	//Visualizzo sulla console il CODICE FRAGMENT SHADER
	//cout << FragmentShader;

	// Generiamo un identificativo (handle) per il Fragment Shader sulla GPU.
	GLuint fragmentShaderId = glCreateShader(GL_FRAGMENT_SHADER);
	// Associamo il codice sorgente al Fragment Shader.
	glShaderSource(fragmentShaderId, 1, (const char**)&FragmentShader, NULL);
	// Compiliamo il Fragment Shader sulla GPU.
	glCompileShader(fragmentShaderId);

	 
	// Verifica lo stato di compilazione del Fragment Shader.
	glGetShaderiv(fragmentShaderId, GL_COMPILE_STATUS, &success);
	// Se la compilazione è fallita, stampa il log di errore su console.
	if (!success) {
		// Recupera i dettagli dell'errore dal driver OpenGL.
		glGetShaderInfoLog(fragmentShaderId, 512, NULL, infoLog);
		// Stampa il messaggio diagnostico su standard output.
		std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
	}

 
	// Creiamo un identificativo di un programma eseguibile e vi colleghiamo i due shader compilati.
	GLuint programId = glCreateProgram();

	// Collega il Vertex Shader compilato al programma.
	glAttachShader(programId, vertexShaderId);
	// Collega il Fragment Shader compilato al programma.
	glAttachShader(programId, fragmentShaderId);
	// Esegue il linking tra Vertex Shader e Fragment Shader formando il programma GPU finale.
	glLinkProgram(programId);
	
	// Restituisce l'ID del Shader Program appena linkato.
	return programId;
}
