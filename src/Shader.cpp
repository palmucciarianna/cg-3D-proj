// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Shader.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa il wrapper RAII per lo Shader Program OpenGL: legge da disco i
//      sorgenti GLSL, li compila, li linka in un programma GPU e ne gestisce
//      attivazione (`use()`) e deallocazione (`~Shader()`).
//    - Fornisce i metodi helper per il passaggio di variabili Uniform dalla CPU
//      alla GPU (`setMatrix`, `setVec3`, `setVec2`, `setInt`, `setFloat`).
// 2. A CHI È COLLEGATA:
//    - Utilizzata da `main.cpp`, `Renderer` e `Skybox` per caricare e configurare
//      gli shader `objects.vert`/`objects.frag` e `skybox.vert`/`skybox.frag`.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Build GLSL: `glCreateShader` -> `glShaderSource` -> `glCompileShader` ->
//      `glCreateProgram` -> `glAttachShader` -> `glLinkProgram`.
//    - Passaggio Uniform CPU -> GPU: `glUniformMatrix4fv`, `glUniform3fv`,
//      `glUniform2fv`, `glUniform1i`, `glUniform1f` con `glm::value_ptr`.
//    - Matrici in formato column-major (`GL_FALSE`) compatibile con GLSL.
//    - Deallocazione RAII tramite `glDeleteProgram` nel distruttore.
// ============================================================================

// Include la dichiarazione della classe Shader.
#include "Shader.h"
// Include glm::value_ptr per ottenere il puntatore grezzo ai float di matrici e vettori GLM.
#include <glm/gtc/type_ptr.hpp>
// Include std::ifstream per leggere i file sorgente GLSL da disco.
#include <fstream>
// Include std::stringstream per riversare rapidamente il contenuto del file in una stringa.
#include <sstream>
// Include std::runtime_error per segnalare errori di I/O, compilazione o linking.
#include <stdexcept>
// Include std::string per manipolare il codice sorgente e i messaggi di errore.
#include <string>

// ============================================================================
// Funzione Helper Interna: Lettura di un File GLSL da Disco
// ============================================================================
// Legge tutto il testo di un file (il codice sorgente GLSL) e lo restituisce come std::string.
static std::string readFile(const char* filename) {
    // Apre il file in modalità lettura al percorso specificato.
    std::ifstream file(filename);
    // Verifica che il file sia stato aperto correttamente; in caso contrario lancia un'eccezione.
    if (!file.is_open()) {
        // Segnala il percorso mancante e suggerisce di verificare la working directory.
        throw std::runtime_error(std::string("File shader non trovato: ") + filename +
            ". Controllare la cartella di lavoro dell'eseguibile.");
    }
    // Crea uno stream in memoria per accumulare l'intero contenuto del file.
    std::stringstream buffer;
    // Copia tutto il buffer di lettura del file nello stringstream.
    buffer << file.rdbuf();
    // Converte lo stream in std::string e lo restituisce al chiamante.
    return buffer.str();
}

// ============================================================================
// Funzione Helper Interna: Compilazione di un Singolo Stage Shader
// ============================================================================
// Compila un singolo shader (Vertex o Fragment) e segnala eventuali errori di sintassi GLSL.
static GLuint compileShader(GLenum type, const std::string& source) {
    // Crea un oggetto shader vuoto sulla GPU del tipo richiesto (GL_VERTEX_SHADER o GL_FRAGMENT_SHADER).
    GLuint shader = glCreateShader(type);
    // Estrae il puntatore C-style alla stringa del codice sorgente GLSL.
    const char* text = source.c_str();
    // Carica il codice sorgente dentro l'oggetto shader OpenGL (1 stringa terminata da null).
    glShaderSource(shader, 1, &text, nullptr);
    // Compila il codice GLSL sulla GPU.
    glCompileShader(shader);

    // Variabile per memorizzare lo stato della compilazione.
    GLint success = GL_FALSE;
    // Interroga OpenGL per sapere se la compilazione è riuscita (GL_TRUE) o fallita (GL_FALSE).
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    // Se la compilazione è fallita, recupera il log degli errori, libera lo shader e lancia eccezione.
    if (success == GL_FALSE) {
        // Buffer fisso per ospitare il messaggio di errore del compilatore GLSL.
        char log[2048] = {};
        // Legge il log diagnostico prodotto dal driver OpenGL.
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        // Elimina lo shader fallito per evitare memory leak sulla GPU.
        glDeleteShader(shader);
        // Propaga l'errore con i dettagli del compilatore GLSL.
        throw std::runtime_error(std::string("Errore compilazione shader: ") + log);
    }
    // Restituisce l'ID dello shader compilato con successo.
    return shader;
}

// ============================================================================
// Costruttore: Caricamento, Compilazione e Linking del Programma Shader
// ============================================================================
Shader::Shader(const char* vertexFile, const char* fragmentFile) {
    // Legge da disco il codice sorgente del Vertex Shader.
    std::string vertexCode = readFile(vertexFile);
    // Legge da disco il codice sorgente del Fragment Shader.
    std::string fragmentCode = readFile(fragmentFile);

    // Compila il Vertex Shader e ne ottiene l'handle GPU.
    GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexCode);
    // Inizializza a 0 l'handle del Fragment Shader per gestire in sicurezza eventuali eccezioni.
    GLuint fragment = 0;
    try {
        // Compila il Fragment Shader.
        fragment = compileShader(GL_FRAGMENT_SHADER, fragmentCode);
    } catch (...) {
        // Se il Fragment Shader fallisce, elimina il Vertex Shader già compilato prima di rilanciare.
        glDeleteShader(vertex);
        // Rilancia l'eccezione originale al chiamante.
        throw;
    }

    // Crea il Shader Program vuoto sulla GPU che unirà i due stage.
    program_ = glCreateProgram();
    // Collega il Vertex Shader compilato al programma.
    glAttachShader(program_, vertex);
    // Collega il Fragment Shader compilato al programma.
    glAttachShader(program_, fragment);
    // Esegue il linking finale tra gli output del Vertex Shader e gli input del Fragment Shader.
    glLinkProgram(program_);
    // Una volta linkato il programma, gli oggetti shader intermedi possono essere eliminati dalla GPU.
    glDeleteShader(vertex);
    // Elimina anche l'oggetto Fragment Shader intermedio.
    glDeleteShader(fragment);

    // Variabile per verificare l'esito del linking.
    GLint success = GL_FALSE;
    // Interroga OpenGL sullo stato di linking del programma.
    glGetProgramiv(program_, GL_LINK_STATUS, &success);
    // Se il linking è fallito, recupera il log, libera il programma e lancia un'eccezione.
    if (success == GL_FALSE) {
        // Buffer per il log di errore del linker GLSL.
        char log[2048] = {};
        // Legge i dettagli dell'errore di linking dal driver OpenGL.
        glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
        // Distrugge il programma non valido sulla GPU.
        glDeleteProgram(program_);
        // Azzera l'handle membro per sicurezza.
        program_ = 0;
        // Lancia un'eccezione descrittiva con il log di linking.
        throw std::runtime_error(std::string("Errore linking programma GLSL: ") + log);
    }
}

// ============================================================================
// Distruttore: Deallocazione RAII del Programma Shader
// ============================================================================
// Rilascia le risorse GPU quando l'oggetto Shader esce dallo scope (se valido).
Shader::~Shader() { if (program_ != 0) glDeleteProgram(program_); }

// ============================================================================
// Attivazione del Programma Shader nella Pipeline
// ============================================================================
// Imposta questo programma shader come attivo per tutte le successive draw call OpenGL.
void Shader::use() const { glUseProgram(program_); }

// ============================================================================
// Metodi Helper per l'Invio di Variabili Uniform (CPU -> GPU)
// ============================================================================
// Invia una matrice 4x4 (uniform mat4) alla GPU; GL_FALSE indica formato column-major (GLM = GLSL).
void Shader::setMatrix(const char* name, const glm::mat4& matrix) const {
    // Recupera la location della uniform `name` e carica 1 matrice 4x4 non trasposta.
    glUniformMatrix4fv(glGetUniformLocation(program_, name), 1, GL_FALSE, glm::value_ptr(matrix));
}

// Invia un vettore 3D di float (uniform vec3) alla GPU tramite puntatore ai 3 componenti.
void Shader::setVec3(const char* name, const glm::vec3& value) const {
    // Recupera la location della uniform `name` e carica 1 vec3.
    glUniform3fv(glGetUniformLocation(program_, name), 1, glm::value_ptr(value));
}

// Invia un vettore 2D di float (uniform vec2) alla GPU tramite puntatore ai 2 componenti.
void Shader::setVec2(const char* name, const glm::vec2& value) const {
    // Recupera la location della uniform `name` e carica 1 vec2.
    glUniform2fv(glGetUniformLocation(program_, name), 1, glm::value_ptr(value));
}

// Invia un valore intero (uniform int, bool o sampler2D texture unit) alla GPU.
void Shader::setInt(const char* name, int value) const {
    // Recupera la location della uniform `name` e carica lo scalare intero.
    glUniform1i(glGetUniformLocation(program_, name), value);
}

// Invia un valore scalare in virgola mobile (uniform float) alla GPU.
void Shader::setFloat(const char* name, float value) const {
    // Recupera la location della uniform `name` e carica il float a 32 bit.
    glUniform1f(glGetUniformLocation(program_,name),value);
}
