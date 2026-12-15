// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: GuiLayer.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa l'interfaccia Dear ImGui per l'editor 3D (inizializzazione,
//      frame lifecycle, pannelli "Scena", "Oggetti" e "Materiali").
//    - Scansiona dinamicamente le cartelle models/ e textures/ su disco per
//      popolare gli elenchi di importazione OBJ e applicazione texture con anteprima.
// 2. A CHI È COLLEGATA:
//    - Dichiarata in GuiLayer.h; invocata da main.cpp ad ogni frame.
//    - Modifica Scene, Renderer, TextureLibrary; collabora con ObjLoader e
//      GeneraAmbiente.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Editing interattivo della trasformazione M = T * R * S tramite DragFloat3,
//      con visualizzazione diretta delle colonne della matrice 4x4.
//    - Selezione a runtime del modello di shading (0=Flat, 1=Gouraud, 2=Phong),
//      dei parametri di Phong (diffuse, specular, shininess) e del tiling UV.
// ============================================================================

// Header della classe GuiLayer e dei moduli collaboratori.
#include "GuiLayer.h"
#include "Renderer.h"
#include "ObjLoader.h"
#include "Texture2D.h"
#include "GeneraAmbiente.h"
// Header GLFW e backend Dear ImGui per GLFW + OpenGL 3.
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
// Funzioni GLM per clamp/max e matrici di trasformazione.
#include <glm/common.hpp>
#include <glm/gtc/matrix_transform.hpp>
// Libreria standard C++ per ordinamento, caratteri, matematica, filesystem e stringhe.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
// ============================================================================
// Helper Interni per Ricerca Risorse su Disco
// ============================================================================
// Cerca una cartella di risorse risalendo dalla working directory corrente.
std::filesystem::path findAssetFolder(const std::string& folderName) {
    // Parte dalla directory di lavoro corrente del processo.
    std::filesystem::path base = std::filesystem::current_path();
    // Risale fino a 6 livelli genitori per trovare la cartella richiesta (es. models/ o textures/).
    for (int level = 0; level < 6; ++level) {
        const auto candidate = base / folderName;
        // Se il percorso candidato esiste ed è una directory, lo restituisce.
        if (std::filesystem::is_directory(candidate))
            return candidate;
        // Interrompe se ha raggiunto la radice del filesystem.
        if (!base.has_parent_path() || base == base.parent_path()) break;
        base = base.parent_path();
    }
    // Ritorna un path vuoto se la cartella non è stata trovata.
    return {};
}

// Restituisce una copia della stringa convertita in minuscolo (per confronti case-insensitive).
std::string toLowerCopy(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

// Verifica se l'estensione del file p rientra nella lista di estensioni consentite exts.
bool hasExtension(const std::filesystem::path& p, const std::vector<std::string>& exts) {
    const std::string ext = toLowerCopy(p.extension().string());
    return std::find(exts.begin(), exts.end(), ext) != exts.end();
}
} // namespace

// ============================================================================
// Costruttore e Distruttore (Ciclo di Vita Dear ImGui)
// ============================================================================
GuiLayer::GuiLayer(GLFWwindow* window, Scene& scene,
                   const std::array<std::size_t,7>& geometryIds, TextureLibrary& textures)
    : scene_(scene), textures_(textures), geometryIds_(geometryIds) {
    // Verifica compatibilità binaria degli header ImGui.
    IMGUI_CHECKVERSION();
    // Crea il contesto globale di Dear ImGui e imposta il tema scuro predefinito.
    ImGui::CreateContext();
    // Disabilita il salvataggio su imgui.ini così ad ogni riapertura la finestra torna in alto a sinistra.
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::StyleColorsDark();
#ifdef _WIN32
    // Su Windows carica il font Segoe UI per una migliore leggibilità ad alta risoluzione.
    ImGui::GetIO().Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf", 19.0f);
#endif
    // Collega ImGui alle callback GLFW (tastiera/mouse) e al backend OpenGL 3.3 Core.
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    // Popola gli elenchi dei modelli .obj e delle texture disponibili e carica la prima anteprima.
    refreshAssetLists();
    updateTexturePreview();
}

GuiLayer::~GuiLayer() {
    // Rilascia in ordine inverso: prima il backend OpenGL3, poi GLFW, infine il contesto ImGui.
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

// ============================================================================
// Scansione Asset su Disco e Anteprima Texture
// ============================================================================
void GuiLayer::refreshAssetLists() {
    // Svuota gli elenchi precedenti prima della nuova scansione.
    availableModels_.clear();
    availableTextures_.clear();

    // Cerca la cartella models/ e raccoglie tutti i file con estensione .obj.
    const std::filesystem::path modelsDir = findAssetFolder("models");
    if (!modelsDir.empty()) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(modelsDir)) {
            if (entry.is_regular_file() && hasExtension(entry.path(), {".obj"})) {
                const auto rel = std::filesystem::relative(entry.path(), modelsDir);
                availableModels_.push_back((std::filesystem::path("models") / rel).generic_string());
            }
        }
        // Ordina alfabeticamente i percorsi dei modelli trovati.
        std::sort(availableModels_.begin(), availableModels_.end());
    }

    // Cerca la cartella textures/ e raccoglie le immagini PNG/JPG/JPEG.
    const std::filesystem::path texturesDir = findAssetFolder("textures");
    if (!texturesDir.empty()) {
        for (const auto& entry : std::filesystem::directory_iterator(texturesDir)) {
            // Movimento della imgui (TRS)
            if (entry.is_regular_file() && hasExtension(entry.path(), {".png", ".jpg", ".jpeg"})) {
                availableTextures_.push_back((std::filesystem::path("textures") / entry.path().filename()).generic_string());
            }
        }
        // Ordina alfabeticamente i percorsi delle texture trovate.
        std::sort(availableTextures_.begin(), availableTextures_.end());
    }

    // Riporta gli indici selezionati a 0 se eccedono la nuova dimensione delle liste.
    if (selectedModelIdx_ >= static_cast<int>(availableModels_.size())) selectedModelIdx_ = 0;
    if (selectedTextureIdx_ >= static_cast<int>(availableTextures_.size())) selectedTextureIdx_ = 0;
}

void GuiLayer::updateTexturePreview() {
    // Se non ci sono texture disponibili, rilascia l'eventuale miniatura precedente.
    if (availableTextures_.empty()) {
        previewTexture_.reset();
        return;
    }
    try {
        // Carica (o recupera dalla cache TextureLibrary) la texture selezionata per mostrarla in anteprima.
        previewTexture_ = textures_.load(availableTextures_[static_cast<std::size_t>(selectedTextureIdx_)]);
    } catch (const std::exception&) {
        // In caso di file corrotto o non leggibile, azzera l'anteprima senza crashare.
        previewTexture_.reset();
    }
}

// ============================================================================
// Gestione Frame ImGui (Begin / Render)
// ============================================================================
void GuiLayer::beginFrame() {
    // Avvia un nuovo frame nei backend OpenGL3 e GLFW, poi apre il frame ImGui.
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void GuiLayer::render() {
    // Compila le draw list ImGui e le invia alla GPU tramite il backend OpenGL3.
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// ============================================================================
// Editor Trasformazione TRS e Visualizzazione Matrice 4x4
// ============================================================================
bool GuiLayer::editTransform(Transform& t) {
    // Controlli trascinabili per posizione (X,Y,Z) e rotazione Euler (gradi).
    bool changed = ImGui::DragFloat3("Traslazione (X,Y,Z)", &t.position.x, 0.05f);
    changed |= ImGui::DragFloat3("Rotazione XYZ (gradi)", &t.rotation.x, 0.5f);
    // Controllo scala con limite inferiore positivo (0.001) per evitare matrici singolari.
    if (ImGui::DragFloat3("Scala (X,Y,Z)", &t.scale.x, 0.02f)) {
        t.scale = glm::max(t.scale, glm::vec3(0.001f));
        changed = true;
    }
    // Se almeno una componente TRS è variata, ricalcola M = T * R * S.
    if (changed) t.updateModelMatrix(); // UPDATE

    // Nodo espandibile che stampa per righe la matrice 4x4 column-major di GLM.
    if (ImGui::TreeNode("Matrice di modellazione 4x4")) {
        for (int r = 0; r < 4; ++r)
            ImGui::Text("% .3f  % .3f  % .3f  % .3f",
                        t.modelMatrix[0][r], t.modelMatrix[1][r],
                        t.modelMatrix[2][r], t.modelMatrix[3][r]);
        ImGui::TreePop();
    }
    return changed;
}

// ============================================================================
// Pannello "Oggetti" (Creazione, Import OBJ, Gerarchia Parti, TRS)
// ============================================================================
void GuiLayer::drawObjectEditor() {
    // Messaggio guida mostrato quando nessun Object è attualmente selezionato.
    if (selected_ < 0 ||
        static_cast<std::size_t>(selected_) >= scene_.objectCount()) {
        ImGui::TextWrapped("Scena pronta: crea un oggetto o importa un modello dall'elenco, poi cliccalo nella viewport per modificarlo.");
    }

    // Sezione espandibile (aperta di default) per aggiungere primitive, elementi procedurali o OBJ.
    if (ImGui::CollapsingHeader("Crea o importa nuovi oggetti", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SeparatorText("Aggiungi primitiva");
        // Nomi delle 7 geometrie primitive corrispondenti a geometryIds_[0..6].
        const char* names[] = {"Cubo", "Piano", "Piramide", "Sfera", "Toro", "Cilindro", "Cono"};
        ImGui::Combo("Geometria", &type_, names, 7);
        if (ImGui::Button("Aggiungi oggetto")) {
            // Genera un nome univoco incrementando il contatore della primitiva scelta.
            const std::string name = std::string(names[type_]) + " " + std::to_string(++counters_[type_]);
            // Crea una nuova Instance (e relativo Object contenitore) nella Scene.
            const std::size_t id = scene_.addInstance(geometryIds_[type_], name);
            // Posiziona l'Object appena creato sopra il piano base (y = 1.0) e aggiorna M.
            Object& createdObject = scene_.object(scene_.ownerOf(id));
            createdObject.position = glm::vec3(0.0f, 1.0f, 0.0f);
            createdObject.updateModelMatrix();
            // Centra il pivot locale sulla geometria dell'oggetto.
            scene_.centerObjectPivot(scene_.ownerOf(id));
            // Abilita illuminazione e shading Phong (2) sulla nuova istanza.
            Instance& part = scene_.instance(id);
            part.material.lighting = true;
            part.material.shadingMode = 2;
            // Seleziona automaticamente il nuovo Object nella GUI.
            setSelected(static_cast<int>(scene_.objectCount() - 1));
            partIndex_ = 0;
        }

        // Sezione per creare oggetti compositi procedurali tramite GeneraAmbiente.
        ImGui::SeparatorText("Elementi procedurali (Lab)");
        if (ImGui::Button("Albero")) {
            // Crea un albero usando cilindro (indice 5) per tronco e sfera (indice 3) per chioma.
            const std::size_t id = GeneraAmbiente::creaAlbero(scene_, geometryIds_[5], geometryIds_[3]);
            scene_.object(id).setTRS(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
            setSelected(static_cast<int>(id));
        }
        ImGui::SameLine();
        if (ImGui::Button("Palazzo")) {
            // Crea un palazzo procedurale usando la geometria cubo (indice 0).
            const std::size_t id = GeneraAmbiente::creaPalazzo(scene_, geometryIds_[0]);
            scene_.object(id).setTRS(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
            setSelected(static_cast<int>(id));
        }
        ImGui::SameLine();
        if (ImGui::Button("Strada")) {
            // Crea una strada procedurale 40x40 usando la geometria cubo (indice 0).
            const std::size_t id = GeneraAmbiente::creaStrada(scene_, geometryIds_[0], 40.0f, 40.0f);
            scene_.object(id).setTRS(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
            setSelected(static_cast<int>(id));
        }

        // Sezione per importare modelli Wavefront .obj dalla cartella models/.
        ImGui::SeparatorText("Importazione OBJ da elenco");
        if (availableModels_.empty()) {
            ImGui::TextWrapped("Nessun file .obj trovato nella cartella models/.");
        } else {
            // Lambda callback per estrarre il solo nome file da visualizzare nel ComboBox.
            auto getter = [](void* data, int idx, const char** outText) -> bool {
                const auto& list = *static_cast<const std::vector<std::string>*>(data);
                if (idx < 0 || idx >= static_cast<int>(list.size())) return false;
                *outText = std::filesystem::path(list[static_cast<std::size_t>(idx)]).filename().string().c_str();
                // Nota: usiamo una stringa statica temporanea per il nome breve nel combo.
                static std::string buf;
                buf = std::filesystem::path(list[static_cast<std::size_t>(idx)]).filename().string();
                *outText = buf.c_str();
                return true;
            };
            ImGui::Combo("Modello OBJ", &selectedModelIdx_, getter, &availableModels_,
                         static_cast<int>(availableModels_.size()));
        }
        // Opzione di normalizzazione dimensionale/centratura al caricamento e pulsante refresh cartelle.
        ImGui::Checkbox("Normalizza##obj", &normalizeObj_);
        ImGui::SameLine();
        if (ImGui::Button("Aggiorna##models")) {
            refreshAssetLists();
            updateTexturePreview();
        }
        // Carica nella scena il modello .obj selezionato e gestisce eventuali eccezioni di I/O.
        if (!availableModels_.empty() && ImGui::Button("Importa OBJ selezionato")) {
            try {
                const std::string& chosenModel = availableModels_[static_cast<std::size_t>(selectedModelIdx_)];
                const std::size_t before = scene_.objectCount();
                ObjLoader::loadInto(scene_, textures_, chosenModel, normalizeObj_);
                // Se è stato aggiunto almeno un Object, seleziona il primo appena importato.
                if (scene_.objectCount() > before) setSelected(static_cast<int>(before));
                message_ = "Importato: " + std::filesystem::path(chosenModel).filename().string();
            } catch (const std::exception& e) {
                message_ = e.what();
            }
        }
    }

    // Se non c'è un Object valido selezionato, termina qui il pannello Oggetti.
    if (selected_ < 0 || static_cast<std::size_t>(selected_) >= scene_.objectCount()) return;
    // Recupera il riferimento all'Object selezionato e ne mostra proprietà e TRS.
    Object& obj = scene_.object(static_cast<std::size_t>(selected_));
    ImGui::SeparatorText("Object selezionato");
    ImGui::Text("%s: %d mesh", obj.name.c_str(), static_cast<int>(obj.instances.size()));
    ImGui::Checkbox("Visibile##object", &obj.visible);
    ImGui::Checkbox("Selezionabile##object", &obj.selectable);
    editTransform(obj);
    // Mostra le coordinate correnti del pivot locale.
    ImGui::Text("Pivot locale: %.2f, %.2f, %.2f",
                obj.pivot.x, obj.pivot.y, obj.pivot.z);
    // Centra il pivot (centro di rotazione e scalatura) sul punto medio del bounding box
    // dell'Object, compensando `position` affinché la mesh resti ferma sullo schermo.
    if (ImGui::Button("Centra pivot sulla geometria")) {
        if (!scene_.centerObjectPivot(static_cast<std::size_t>(selected_)))
            message_ = "Impossibile calcolare il pivot: geometria non disponibile";
    }
    // Elenco cliccabile delle sotto-parti (Instance) che compongono l'Object.
    ImGui::SeparatorText("Parti dell'oggetto");
    for (std::size_t k = 0; k < obj.instances.size(); ++k) {
        ImGui::PushID(static_cast<int>(k));
        if (ImGui::Selectable(obj.instances[k].name.c_str(),
                              highlightedPart_ == static_cast<int>(k))) {
            partIndex_ = static_cast<int>(k);
            highlightedPart_ = static_cast<int>(k);
        }
        ImGui::PopID();
    }
    // Se l'Object contiene almeno una Instance, consente di modificarne la visibilità e la TRS locale.
    if (!obj.instances.empty()) {
        partIndex_ = std::min(partIndex_, static_cast<int>(obj.instances.size() - 1));
        ImGui::SeparatorText("Trasformazione della parte");
        Instance& part = obj.instances[static_cast<std::size_t>(partIndex_)];
        ImGui::PushID("PartTransform");
        ImGui::Checkbox("Visibile", &part.visible);
        editTransform(part);
        ImGui::PopID();
    }
    // Pulsante per eliminare l'intero Object (e tutte le sue Instance) dalla scena.
    if (ImGui::Button("Elimina Object completo")) {
        scene_.removeObject(static_cast<std::size_t>(selected_));
        clearSelection();
        partIndex_ = 0;
    }
}

// ============================================================================
// Pannello "Materiali" (Shading, Parametri Phong, Texture, Ripristino)
// ============================================================================
void GuiLayer::drawMaterials() {
    // Richiede un Object selezionato per poter modificare materiale e texture.
    if (selected_ < 0 || static_cast<std::size_t>(selected_) >= scene_.objectCount()) {
        ImGui::TextWrapped("Seleziona un oggetto nella scena per modificarne shader, materiale e texture.");
        return;
    }
    Object& obj = scene_.object(static_cast<std::size_t>(selected_));
    if (obj.instances.empty()) return;
    // Assicura che partIndex_ sia valido e ottiene la Instance attiva.
    partIndex_ = std::min(partIndex_, static_cast<int>(obj.instances.size() - 1));
    Instance& part = obj.instances[static_cast<std::size_t>(partIndex_)];

    // Controlli colore uniforme dell'istanza (override sul colore materiale/vertici).
    ImGui::Text("Materiale di %s", part.name.c_str());
    ImGui::Checkbox("Colore uniforme", &part.useUniformColor);
    ImGui::ColorEdit3("Colore istanza", &part.color.x);

    // Parametri del modello di illuminazione di Phong e modalità di shading.
    Material& m = part.material;
    ImGui::SeparatorText("Shader & Illuminazione");
    ImGui::Checkbox("Illuminazione", &m.lighting);
    const char* modes[] = {"Flat", "Gouraud", "Phong"};
    ImGui::Combo("Shading / Shader", &m.shadingMode, modes, 3);
    // Controllo separato per il modello speculare richiesto dalle specifiche (Phong vs Blinn-Phong).
    const char* specularModes[] = {"Phong", "Blinn-Phong"};
    ImGui::Combo("Modello Speculare", &m.specularModel, specularModes, 2);
    ImGui::ColorEdit3("Diffuso", &m.diffuseColor.x);
    ImGui::ColorEdit3("Speculare", &m.specularColor.x);
    ImGui::SliderFloat("Shininess", &m.shininess, 1.0f, 256.0f);
    // Fattore di ripetizione delle coordinate texture (UV tiling) limitato tra 0.1 e 40.0.
    ImGui::DragFloat2("Ripetizione UV", &m.uvTiling.x, 0.05f, 0.1f, 40.0f);
    m.uvTiling = glm::clamp(m.uvTiling, glm::vec2(0.1f), glm::vec2(40.0f));

    // Sezione selezione e applicazione texture 2D dalla cartella textures/.
    ImGui::SeparatorText("Texture da elenco");
    ImGui::Checkbox("Usa texture", &m.useTexture);
    if (availableTextures_.empty()) {
        ImGui::TextWrapped("Nessuna texture trovata nella cartella textures/.");
    } else {
        // Callback per mostrare il solo nome del file immagine nel ComboBox.
        auto texGetter = [](void* data, int idx, const char** outText) -> bool {
            const auto& list = *static_cast<const std::vector<std::string>*>(data);
            if (idx < 0 || idx >= static_cast<int>(list.size())) return false;
            static std::string buf;
            buf = std::filesystem::path(list[static_cast<std::size_t>(idx)]).filename().string();
            *outText = buf.c_str();
            return true;
        };
        // Quando cambia la texture scelta nel combo, aggiorna la miniatura di anteprima.
        if (ImGui::Combo("Scegli texture", &selectedTextureIdx_, texGetter, &availableTextures_,
                         static_cast<int>(availableTextures_.size()))) {
            updateTexturePreview();
        }
    }

    // Se l'anteprima è valida, disegna la miniatura 140x140 invertendo le coordinate V per OpenGL.
    if (previewTexture_) {
        ImGui::TextUnformatted("Anteprima texture:");
        ImGui::Image((ImTextureID)(intptr_t)previewTexture_->id(),
                     ImVec2(140.0f, 140.0f),
                     ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    }

    // Applica la texture selezionata al materiale corrente, abilitando useTexture e diffuseColor bianco.
    if (!availableTextures_.empty() && ImGui::Button("Applica texture")) {
        try {
            const std::string& chosenTex = availableTextures_[static_cast<std::size_t>(selectedTextureIdx_)];
            m.diffuseTexture = textures_.load(chosenTex);
            previewTexture_ = m.diffuseTexture;
            m.useTexture = true;
            m.diffuseColor = glm::vec3(1.0f);
            message_ = "Texture applicata: " + std::filesystem::path(chosenTex).filename().string();
        } catch (const std::exception& e) {
            message_ = e.what();
        }
    }
    ImGui::SameLine();
    // Rimuove la texture dal materiale corrente disabilitando il campionamento nello shader.
    if (ImGui::Button("Rimuovi texture")) {
        m.diffuseTexture.reset();
        m.useTexture = false;
    }
    // Se la parte proviene da un .obj/.mtl, consente di ripristinare il materiale originale del file .mtl.
    if (part.hasImportedMaterial && ImGui::Button("Ripristina MTL")) {
        m = part.importedMaterial;
        part.useUniformColor = false;
        part.color = glm::vec3(1.0f);
    }
    // Se la parte è procedurale, consente di ripristinare il materiale e colore originali del generatore.
    if (part.hasOriginalProceduralMaterial && ImGui::Button("Ripristina materiale originale")) {
        m = part.originalProceduralMaterial;
        part.color = part.originalProceduralColor;
        part.useUniformColor = part.originalProceduralUseUniformColor;
    }
    // Copia il materiale configurato su tutte le altre parti (Instance) dell'Object selezionato.
    if (ImGui::Button("Applica materiale a tutte le parti")) {
        for (auto& other : obj.instances) other.material = m;
    }
}

// ============================================================================
// Disegno Finestra Principale e Tab Bar
// ============================================================================
void GuiLayer::draw(Renderer& renderer, bool moveMode, bool moving) {
    // Posiziona la finestra in alto a sinistra al primo avvio, lasciandola poi liberamente spostabile.
    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_FirstUseEver);
    // Imposta la dimensione compatta della finestra principale (come in foto) all'apertura.
    ImGui::SetNextWindowSize(ImVec2(370, 440), ImGuiCond_FirstUseEver);
    ImGui::Begin("Scena 3D - Object e Instance");
    if (ImGui::BeginTabBar("Pannelli")) {
        // Tab 1: impostazioni globali di scena, camera, luce e legenda comandi.
        if (ImGui::BeginTabItem("Scena")) {
            // Disabilita il colore di sfondo solido quando la Skybox è attiva (si riattiva togliendo la spunta a Skybox).
            ImGui::BeginDisabled(showCubemap_);
            ImGui::ColorEdit4("Sfondo", &background_.x);
            ImGui::EndDisabled();
            ImGui::Checkbox("Wireframe", &wireframe_);
            ImGui::Checkbox("Mostra anchor", &showAnchor_);
            // Regola il raggio visivo (in pixel) degli anchor disegnati sugli oggetti.
            float anchorPixels = renderer.anchorSizePixels();
            if (ImGui::SliderFloat("Dimensione anchor (pixel)", &anchorPixels, 3.0f, 35.0f, "%.0f"))
                renderer.setAnchorSizePixels(anchorPixels);
            ImGui::Checkbox("Skybox", &showCubemap_);
            // Selettore e pulsante per cambiare la cubemap Skybox tra quelle disponibili in textures/.
            {
                struct SkyboxOption { std::string label; std::string dir; };
                // Per ora lasciamo attivo solo il primo sfondo ("textures/skybox"); gli altri restano commentati sotto.
                // auto skyboxLabel = [](const std::string& folderName) -> std::string {
                //     if (folderName == "skybox") return "Default (Tramonto)";
                //     if (folderName == "skybox_humus_127") return "Humus #127";
                //     if (folderName == "skybox_humus_124") return "Humus #124";
                //     if (folderName == "skybox_humus_117") return "Humus #117";
                //     if (folderName == "skybox_cedar_bridge_sunset_1") return "Cedar Bridge Sunset (PolyHaven)";
                //     if (folderName == "skybox_cobblestone_parish_road") return "Cobblestone Parish Road (PolyHaven)";
                //     if (folderName == "skybox_homecoming_center_rooftop") return "Homecoming Center Rooftop (PolyHaven)";
                //     return folderName;
                // };
                std::vector<SkyboxOption> skyboxes;
                std::error_code ec;
                if (std::filesystem::exists("textures/skybox", ec)) {
                    skyboxes.push_back({"Default (Tramonto)", "textures/skybox"});
                }
                if (std::filesystem::exists("textures/skybox_industrial_sunset_02_puresky", ec)) {
                    skyboxes.push_back({"Tramonto Caldo (Pure Sky)", "textures/skybox_industrial_sunset_02_puresky"});
                }
                if (std::filesystem::exists("textures/skybox_kloofendal_43d_clear_puresky", ec)) {
                    skyboxes.push_back({"Cielo Terso (Pure Sky)", "textures/skybox_kloofendal_43d_clear_puresky"});
                }
                // if (std::filesystem::exists("textures", ec)) {
                //     for (const auto& entry : std::filesystem::directory_iterator("textures", ec)) {
                //         if (!entry.is_directory()) continue;
                //         const std::string name = entry.path().filename().string();
                //         if (name.rfind("skybox", 0) != 0) continue;
                //         const std::string dir = entry.path().generic_string();
                //         if (std::filesystem::exists(dir + "/px.png", ec) ||
                //             std::filesystem::exists(dir + "/px.jpg", ec) ||
                //             std::filesystem::exists(dir + "/posx.jpg", ec) ||
                //             std::filesystem::exists(dir + "/posx.png", ec)) {
                //             skyboxes.push_back({skyboxLabel(name), dir});
                //         }
                //     }
                //     std::sort(skyboxes.begin(), skyboxes.end(),
                //               [](const SkyboxOption& a, const SkyboxOption& b) {
                //                   if (a.dir == "textures/skybox") return true;
                //                   if (b.dir == "textures/skybox") return false;
                //                   return a.label < b.label;
                //               });
                // }
                if (!skyboxes.empty()) {
                    int currentIdx = 0;
                    for (int i = 0; i < static_cast<int>(skyboxes.size()); ++i) {
                        if (skyboxes[i].dir == renderer.skyboxDirectory()) {
                            currentIdx = i;
                            break;
                        }
                    }
                    ImGui::SetNextItemWidth(210.0f);
                    if (ImGui::BeginCombo("##SkyboxSelect", skyboxes[currentIdx].label.c_str())) {
                        for (int i = 0; i < static_cast<int>(skyboxes.size()); ++i) {
                            const bool isSelected = (i == currentIdx);
                            if (ImGui::Selectable(skyboxes[i].label.c_str(), isSelected)) {
                                showCubemap_ = true;
                                renderer.setSkyboxDirectory(skyboxes[i].dir);
                                message_ = "Skybox caricata: " + skyboxes[i].label;
                            }
                            if (isSelected) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Cambia sfondo")) {
                        const int nextIdx = (currentIdx + 1) % static_cast<int>(skyboxes.size());
                        showCubemap_ = true;
                        renderer.setSkyboxDirectory(skyboxes[nextIdx].dir);
                        message_ = "Skybox caricata: " + skyboxes[nextIdx].label;
                    }
                }
            }
            // TRS mouse
            ImGui::Checkbox("Navigazione mouse", &navigationMode_);
            ImGui::Checkbox("Collisioni camera", &collisionsEnabled_);
            // Attiva/disattiva le collisioni soffitto da sopra e da sotto su SoffittoVetro.
            ImGui::Checkbox("Collisione soffitto vetro", &ceilingCollisionEnabled_);
            // Slider ImGui per regolare in tempo reale la velocità di spostamento WASD+QE della camera (m/s).
            // Legge e aggiorna direttamente `moveSpeed_` nell'intervallo [2.0, 12.0] mostrando il valore corrente ("%.1f m/s").
            ImGui::SliderFloat("Velocita WASD", &moveSpeed_, 2.0f, 12.0f, "%.1f m/s");
            // Ripristina la vista. 
            // Reset della scena alla situazione iniziale di lancio
            if (ImGui::Button("Reset visita")) {
                resetVisitRequested_ = true;
                message_ = "Visita ripristinata alla posizione iniziale";
            }
            // Sorgenti di luce
            ImGui::SeparatorText("Luci");
            // Controlli per posizione nello spazio world della Luce 1.
            glm::vec3 p = renderer.lightPosition();
            if (ImGui::DragFloat3("Luce 1 (X,Y,Z)", &p.x, 0.1f)) renderer.setLightPosition(p);
            // Controlli distinti per X, Y, Z della seconda sorgente luminosa sulla stessa riga (requisito GUI).
            glm::vec3 p2 = renderer.lightPosition2();
            bool l2Changed = false;
            const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
            const float itemW = (ImGui::CalcItemWidth() - 2.0f * spacing) / 3.0f;
            ImGui::SetNextItemWidth(itemW);
            l2Changed |= ImGui::DragFloat("##L2X", &p2.x, 0.1f);
            ImGui::SameLine(0.0f, spacing);
            ImGui::SetNextItemWidth(itemW);
            l2Changed |= ImGui::DragFloat("##L2Y", &p2.y, 0.1f);
            ImGui::SameLine(0.0f, spacing);
            ImGui::SetNextItemWidth(itemW);
            l2Changed |= ImGui::DragFloat("##L2Z", &p2.z, 0.1f);
            ImGui::SameLine(0.0f, spacing);
            ImGui::TextUnformatted("Luce 2 (X,Y,Z)");
            if (l2Changed) renderer.setLightPosition2(p2);
            bool marker = renderer.showLightMarker();
            if (ImGui::Checkbox("Mostra marcatore", &marker)) renderer.setShowLightMarker(marker);
            float radius = renderer.lightMarkerRadius();
            if (ImGui::SliderFloat("Raggio marcatore", &radius, 0.05f, 1.5f))
                renderer.setLightMarkerRadius(radius);
            ImGui::Separator();
            // Rimuove tutti gli Object dalla scena in ordine inverso e azzera la selezione.
            if (ImGui::Button("Svuota scena") && scene_.objectCount() > 0) {
                while (scene_.objectCount() > 0) {
                    scene_.removeObject(scene_.objectCount() - 1);
                }
                clearSelection();
                message_ = "Scena svuotata";
            }
            ImGui::SameLine();
            // Ripristina l'intera scena iniziale (museo + camera + luci come appena lanciata).
            if (ImGui::Button("Ripristina scena")) {
                resetSceneRequested_ = true;
                clearSelection();
                message_ = "Scena iniziale ripristinata";
            }
            ImGui::Separator();
            // Indicatori di stato per modalità spostamento (G) e riepilogo scorciatoie da tastiera.
            ImGui::Text("G: %s", moveMode ? "ATTIVO" : "spostamento");
            if (moving) ImGui::TextUnformatted("Trascinamento in corso");
            ImGui::TextWrapped("F5: quattro viste; TAB: navigazione; 1/2/3: assi; T/R/H: TRS; G + mouse: sposta; ESC: annulla.");
            ImGui::EndTabItem();
        }
        // Tab 2: editor oggetti; viene selezionata automaticamente dopo un click di picking.
        const ImGuiTabItemFlags objectTabFlags = selectionTabPending_
            ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
        if (ImGui::BeginTabItem("Oggetti", nullptr, objectTabFlags)) {
            drawObjectEditor();
            ImGui::EndTabItem();
        }
        // Resetta il flag di switch automatico alla tab Oggetti dopo averlo applicato.
        selectionTabPending_ = false;
        // Tab 3: editor materiali, shading e texture della parte selezionata.
        if (ImGui::BeginTabItem("Materiali")) {
            drawMaterials();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    // Stampa l'eventuale messaggio di stato/errore e la barra inferiore con operazione e asse correnti.
    if (!message_.empty()) ImGui::TextWrapped("%s", message_.c_str());
    ImGui::Text("Operazione: %s | asse %s", operation_.c_str(), axis_.c_str());
    ImGui::End();
}
