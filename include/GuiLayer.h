// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: GuiLayer (Interfaccia Utente Dear ImGui)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Inizializza e gestisce il ciclo di vita di Dear ImGui (contesto GLFW + OpenGL3).
//    - Fornisce i pannelli interattivi per controllare l'intera scena 3D senza
//      istanziare oggetti hardcoded nel main:
//      * Pannello "Scena": colore sfondo, wireframe, anchor, skybox, navigazione, luce.
//      * Pannello "Oggetti": creazione primitive, elementi procedurali (GeneraAmbiente),
//        importazione modelli .obj da elenco automatico (cartella models/) e
//        modifica delle trasformazioni TRS (Traslazione, Rotazione, Scala) e pivot.
//      * Pannello "Materiali": scelta modalità di shading (Flat, Gouraud, Phong),
//        parametri di illuminazione, colori e selezione texture da elenco automatico
//        (cartella textures/) con anteprima live.
//
// 2. A CHI È COLLEGATA:
//    - Creata e invocata da: main.cpp (beginFrame, draw, render).
//    - Legge e modifica: Scene (oggetti, istanze, materiali), Renderer (luce, skybox,
//      dimensione anchor), TextureLibrary (caricamento e caching texture).
//    - Collabora con: ObjLoader (importazione mesh .obj/.mtl) e GeneraAmbiente.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Modifica interattiva della Matrice di Modellazione M = T * R * S:
//      ogni variazione dei controlli DragFloat3 ricalcola modelMatrix sull'Object
//      o sulla singola Instance (gerarchia locale rispetto al nodo padre).
//    - Selezione Shading & Materiale: permette di commutare a runtime tra
//      Flat (0), Gouraud (1) e Phong (2) agendo sui uniform dello shader.
// ============================================================================

#pragma once
#include "Scene.h"
#include "TextureLibrary.h"
#include <array>
#include <memory>
#include <string>
#include <vector>
#include <glm/glm.hpp>

struct GLFWwindow;
class Renderer;

// GUI semplificata: seleziona sempre un Object, non livelli gerarchici diversi.
class GuiLayer {
public:
    // Inizializza il contesto Dear ImGui, scansiona models/ e textures/ disponibili.
    GuiLayer(GLFWwindow* window, Scene& scene,
             const std::array<std::size_t,7>& geometryIds, TextureLibrary& textures);
    // Rilascia i backend OpenGL3/GLFW e distrugge il contesto ImGui.
    ~GuiLayer();

    // Avvia un nuovo frame ImGui prima di disegnare i pannelli.
    void beginFrame();
    // Disegna l'interfaccia completa (Scena, Oggetti, Materiali) e aggiorna lo stato.
    void draw(Renderer& renderer, bool moveMode, bool moving);
    // Invia i dati di disegno ImGui alla GPU tramite il backend OpenGL3.
    void render();

    // Getter per il colore di sfondo corrente della scena (RGBA).
    const glm::vec4& background() const { return background_; }
    // Getter per lo stato della modalità wireframe (true = solo spigoli).
    bool wireframe() const { return wireframe_; }
    // Getter per la visibilità dei marcatori anchor degli oggetti.
    bool showAnchor() const { return showAnchor_; }
    // Getter per la visibilità della skybox cubemap.
    bool showCubemap() const { return showCubemap_; }
    // Getter per la modalità navigazione mouse (orbit su trascinamento).
    bool navigationMode() const { return navigationMode_; }
    // Restituisce true se il controllo collisioni camera-AABB è attivo.
    bool collisionsEnabled() const { return collisionsEnabled_; }
    // Restituisce true se sono attive le collisioni soffitto da sopra e da sotto su SoffittoVetro.
    bool ceilingCollisionEnabled() const { return ceilingCollisionEnabled_; }
    // RESET della scena a quella iniziale
    // Consuma l'eventuale richiesta di ripristino della visita iniziale dalla GUI.
    bool consumeResetVisit() {
        const bool requested = resetVisitRequested_;
        resetVisitRequested_ = false;
        return requested;
    }
    // Consuma l'eventuale richiesta di ripristino completo della scena iniziale (oggetti + camera + luci).
    bool consumeResetScene() {
        const bool requested = resetSceneRequested_;
        resetSceneRequested_ = false;
        return requested;
    }
    // Restituisce l'indice dell'Object attualmente selezionato (-1 se nessuna selezione).
    int selected() const { return selected_; } // indice di Object
    // Imposta l'Object selezionato e, se cambia, resetta la sotto-parte evidenziata attivando la tab "Oggetti".
    void setSelected(int id) {
        if (selected_ != id) {
            highlightedPart_ = -1;
            partIndex_ = 0;
            selectionTabPending_ = true;
        }
        selected_ = id;
    }
    // Annulla la selezione corrente dell'Object e della relativa Instance.
    void clearSelection() {
        selected_ = -1;
        highlightedPart_ = -1;
        partIndex_ = 0;
    }
    // Indice LOCALE dell'Instance evidenziata; -1 = nessuna parte.
    int selectedPart() const { return highlightedPart_; }
    // Commuta la modalità wireframe (richiamato anche dal tasto SPACE).
    void toggleWireframe() { wireframe_ = !wireframe_; }
    // Commuta la modalità navigazione mouse (richiamato anche dal tasto TAB).
    void toggleNavigationMode() { navigationMode_ = !navigationMode_; }
    // Imposta l'asse corrente ("X", "Y" o "Z") per le trasformazioni da tastiera (T/R/H).
    void setAxis(const std::string& value) { axis_ = value; }
    // Restituisce l'asse corrente selezionato per le trasformazioni.
    const std::string& axis() const { return axis_; }
    // Imposta la descrizione testuale dell'ultima operazione eseguita (mostrata in fondo alla GUI).
    void setOperation(const std::string& value) { operation_ = value; }
    // Restituisce la descrizione testuale dell'ultima operazione eseguita.
    const std::string& operation() const { return operation_; }
    // Restituisce la velocità di spostamento WASD+QE della camera impostata dallo slider (in m/s).
    float moveSpeed() const { return moveSpeed_; }

private:
    Scene& scene_;                            // Riferimento alla scena 3D su cui la GUI crea, modifica ed elimina oggetti.
    TextureLibrary& textures_;                // Riferimento alla libreria di caching e caricamento texture 2D.
    std::array<std::size_t,7> geometryIds_;   // ID delle 7 geometrie primitive registrate nella scena (Cubo..Cono).
    std::array<int,7> counters_{};            // Contatori progressivi per nominare automaticamente le primitive create.
    glm::vec4 background_{0.12f,0.16f,0.22f,1.0f}; // Colore di clear dello sfondo (RGBA normalizzato).
    bool wireframe_=false, showAnchor_=true, showCubemap_=true, navigationMode_=false; // Flag di visualizzazione e navigazione.
    bool collisionsEnabled_=true;             // Se true, impedisce alla camera di attraversare gli Object collidibili.
    bool ceilingCollisionEnabled_=false;      // Se true, attiva le collisioni da sopra e da sotto su SoffittoVetro; false = attraversabile.
    float moveSpeed_=7.0f;                    // Velocità di spostamento WASD+QE della camera (in m/s), regolabile da slider (2.0..12.0).
    bool resetVisitRequested_=false;          // Flag impostato dal pulsante "Reset visita" e consumato in main.cpp.
    bool resetSceneRequested_=false;          // Flag impostato dal pulsante "Ripristina scena" e consumato in main.cpp.
    int selected_=-1;                         // Indice dell'Object selezionato nella scena (-1 = nessuno).
    int type_=0;                              // Indice della primitiva selezionata nel combo box (0..6).
    int partIndex_=0;                         // Indice locale della Instance selezionata nell'editor parti/materiali.
    int highlightedPart_=-1;                  // Indice locale della Instance da evidenziare in viewport (-1 = nessuna).
    bool selectionTabPending_=false; // Mostra le parti dopo un click nella scena.
    std::string axis_="Y", operation_="Nessuna"; // Asse attivo e nome dell'ultima operazione TRS.

    // Elenchi automatici dei file disponibili in models/ e textures/.
    std::vector<std::string> availableModels_;   // Percorsi relativi dei file .obj trovati in models/.
    std::vector<std::string> availableTextures_; // Percorsi relativi delle immagini trovate in textures/.
    int selectedModelIdx_ = 0;                   // Indice del modello .obj selezionato nel combo box.
    int selectedTextureIdx_ = 0;                 // Indice della texture selezionata nel combo box.

    std::shared_ptr<Texture2D> previewTexture_; // Tiene valida la texture della miniatura
    std::string message_;                       // Messaggio di stato o errore mostrato nella parte bassa della finestra.
    bool normalizeObj_=true;                    // Se true, normalizza scala e posizione dei modelli .obj importati.

    // Aggiorna gli elenchi dei file .obj e delle texture disponibili su disco.
    void refreshAssetLists();
    // Aggiorna la miniatura di anteprima per la texture attualmente selezionata nell'elenco.
    void updateTexturePreview();
    // Disegna i controlli DragFloat3 per traslazione, rotazione, scala e la matrice 4x4 risultante.
    bool editTransform(Transform& transform);
    // Disegna il contenuto della tab "Oggetti" (creazione primitive, procedurali, import OBJ, editor TRS).
    void drawObjectEditor();
    // Disegna il contenuto della tab "Materiali" (shading Flat/Gouraud/Phong, colori, texture e MTL).
    void drawMaterials();
};
