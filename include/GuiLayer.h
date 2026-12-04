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

    // Getter e setter per stato visualizzazione, selezione e operazioni correnti.
    const glm::vec4& background() const { return background_; }
    bool wireframe() const { return wireframe_; }
    bool showAnchor() const { return showAnchor_; }
    bool showCubemap() const { return showCubemap_; }
    bool navigationMode() const { return navigationMode_; }
    int selected() const { return selected_; } // indice di Object
    void setSelected(int id) {
        if (selected_ != id) {
            highlightedPart_ = -1;
            partIndex_ = 0;
            selectionTabPending_ = true;
        }
        selected_ = id;
    }
    void clearSelection() {
        selected_ = -1;
        highlightedPart_ = -1;
        partIndex_ = 0;
    }
    // Indice LOCALE dell'Instance evidenziata; -1 = nessuna parte.
    int selectedPart() const { return highlightedPart_; }
    void toggleWireframe() { wireframe_ = !wireframe_; }
    void toggleNavigationMode() { navigationMode_ = !navigationMode_; }
    void setAxis(const std::string& value) { axis_ = value; }
    const std::string& axis() const { return axis_; }
    void setOperation(const std::string& value) { operation_ = value; }
    const std::string& operation() const { return operation_; }

private:
    Scene& scene_;
    TextureLibrary& textures_;
    std::array<std::size_t,7> geometryIds_;
    std::array<int,7> counters_{};
    glm::vec4 background_{0.12f,0.16f,0.22f,1.0f};
    bool wireframe_=false, showAnchor_=true, showCubemap_=false, navigationMode_=false;
    int selected_=-1;
    int type_=0;
    int partIndex_=0;
    int highlightedPart_=-1;
    bool selectionTabPending_=false; // Mostra le parti dopo un click nella scena.
    std::string axis_="Y", operation_="Nessuna";

    // Elenchi automatici dei file disponibili in models/ e textures/.
    std::vector<std::string> availableModels_;
    std::vector<std::string> availableTextures_;
    int selectedModelIdx_ = 0;
    int selectedTextureIdx_ = 0;

    std::shared_ptr<Texture2D> previewTexture_; // Tiene valida la texture della miniatura
    std::string message_;
    bool normalizeObj_=true;

    // Aggiorna gli elenchi dei file .obj e delle texture disponibili su disco.
    void refreshAssetLists();
    // Aggiorna la miniatura di anteprima per la texture attualmente selezionata nell'elenco.
    void updateTexturePreview();
    bool editTransform(Transform& transform);
    void drawObjectEditor();
    void drawMaterials();
};
