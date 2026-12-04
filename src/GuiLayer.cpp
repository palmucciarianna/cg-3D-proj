#include "GuiLayer.h"
#include "Renderer.h"
#include "ObjLoader.h"
#include "Texture2D.h"
#include "GeneraAmbiente.h"
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/common.hpp>
#include <glm/gtc/matrix_transform.hpp>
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
// Cerca una cartella di risorse risalendo dalla working directory corrente.
std::filesystem::path findAssetFolder(const std::string& folderName) {
    std::filesystem::path base = std::filesystem::current_path();
    for (int level = 0; level < 6; ++level) {
        const auto candidate = base / folderName;
        if (std::filesystem::is_directory(candidate))
            return candidate;
        if (!base.has_parent_path() || base == base.parent_path()) break;
        base = base.parent_path();
    }
    return {};
}

std::string toLowerCopy(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

bool hasExtension(const std::filesystem::path& p, const std::vector<std::string>& exts) {
    const std::string ext = toLowerCopy(p.extension().string());
    return std::find(exts.begin(), exts.end(), ext) != exts.end();
}
} // namespace

GuiLayer::GuiLayer(GLFWwindow* window, Scene& scene,
                   const std::array<std::size_t,7>& geometryIds, TextureLibrary& textures)
    : scene_(scene), textures_(textures), geometryIds_(geometryIds) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
#ifdef _WIN32
    ImGui::GetIO().Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf", 19.0f);
#endif
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    refreshAssetLists();
    updateTexturePreview();
}

GuiLayer::~GuiLayer() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void GuiLayer::refreshAssetLists() {
    availableModels_.clear();
    availableTextures_.clear();

    const std::filesystem::path modelsDir = findAssetFolder("models");
    if (!modelsDir.empty()) {
        for (const auto& entry : std::filesystem::directory_iterator(modelsDir)) {
            if (entry.is_regular_file() && hasExtension(entry.path(), {".obj"})) {
                availableModels_.push_back((std::filesystem::path("models") / entry.path().filename()).generic_string());
            }
        }
        std::sort(availableModels_.begin(), availableModels_.end());
    }

    const std::filesystem::path texturesDir = findAssetFolder("textures");
    if (!texturesDir.empty()) {
        for (const auto& entry : std::filesystem::directory_iterator(texturesDir)) {
            if (entry.is_regular_file() && hasExtension(entry.path(), {".png", ".jpg", ".jpeg"})) {
                availableTextures_.push_back((std::filesystem::path("textures") / entry.path().filename()).generic_string());
            }
        }
        std::sort(availableTextures_.begin(), availableTextures_.end());
    }

    if (selectedModelIdx_ >= static_cast<int>(availableModels_.size())) selectedModelIdx_ = 0;
    if (selectedTextureIdx_ >= static_cast<int>(availableTextures_.size())) selectedTextureIdx_ = 0;
}

void GuiLayer::updateTexturePreview() {
    if (availableTextures_.empty()) {
        previewTexture_.reset();
        return;
    }
    try {
        previewTexture_ = textures_.load(availableTextures_[static_cast<std::size_t>(selectedTextureIdx_)]);
    } catch (const std::exception&) {
        previewTexture_.reset();
    }
}

void GuiLayer::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void GuiLayer::render() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool GuiLayer::editTransform(Transform& t) {
    bool changed = ImGui::DragFloat3("Traslazione (X,Y,Z)", &t.position.x, 0.05f);
    changed |= ImGui::DragFloat3("Rotazione XYZ (gradi)", &t.rotation.x, 0.5f);
    if (ImGui::DragFloat3("Scala (X,Y,Z)", &t.scale.x, 0.02f)) {
        t.scale = glm::max(t.scale, glm::vec3(0.001f));
        changed = true;
    }
    if (changed) t.updateModelMatrix();

    if (ImGui::TreeNode("Matrice di modellazione 4x4")) {
        for (int r = 0; r < 4; ++r)
            ImGui::Text("% .3f  % .3f  % .3f  % .3f",
                        t.modelMatrix[0][r], t.modelMatrix[1][r],
                        t.modelMatrix[2][r], t.modelMatrix[3][r]);
        ImGui::TreePop();
    }
    return changed;
}

void GuiLayer::drawObjectEditor() {
    if (selected_ < 0 ||
        static_cast<std::size_t>(selected_) >= scene_.objectCount()) {
        ImGui::TextWrapped("Scena pronta: crea un oggetto o importa un modello dall'elenco, poi cliccalo nella viewport per modificarlo.");
    }

    if (ImGui::CollapsingHeader("Crea o importa nuovi oggetti", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SeparatorText("Aggiungi primitiva");
        const char* names[] = {"Cubo", "Piano", "Piramide", "Sfera", "Toro", "Cilindro", "Cono"};
        ImGui::Combo("Geometria", &type_, names, 7);
        if (ImGui::Button("Aggiungi oggetto")) {
            const std::string name = std::string(names[type_]) + " " + std::to_string(++counters_[type_]);
            const std::size_t id = scene_.addInstance(geometryIds_[type_], name);
            Object& createdObject = scene_.object(scene_.ownerOf(id));
            createdObject.position = glm::vec3(0.0f, 1.0f, 0.0f);
            createdObject.updateModelMatrix();
            scene_.centerObjectPivot(scene_.ownerOf(id));
            Instance& part = scene_.instance(id);
            part.material.lighting = true;
            part.material.shadingMode = 2;
            setSelected(static_cast<int>(scene_.objectCount() - 1));
            partIndex_ = 0;
        }

        ImGui::SeparatorText("Elementi procedurali (Lab)");
        if (ImGui::Button("Albero")) {
            const std::size_t id = GeneraAmbiente::creaAlbero(scene_, geometryIds_[5], geometryIds_[3]);
            scene_.object(id).setTRS(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
            setSelected(static_cast<int>(id));
        }
        ImGui::SameLine();
        if (ImGui::Button("Palazzo")) {
            const std::size_t id = GeneraAmbiente::creaPalazzo(scene_, geometryIds_[0]);
            scene_.object(id).setTRS(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
            setSelected(static_cast<int>(id));
        }
        ImGui::SameLine();
        if (ImGui::Button("Strada")) {
            const std::size_t id = GeneraAmbiente::creaStrada(scene_, geometryIds_[0], 40.0f, 40.0f);
            scene_.object(id).setTRS(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
            setSelected(static_cast<int>(id));
        }

        ImGui::SeparatorText("Importazione OBJ da elenco");
        if (availableModels_.empty()) {
            ImGui::TextWrapped("Nessun file .obj trovato nella cartella models/.");
        } else {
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
        ImGui::Checkbox("Normalizza##obj", &normalizeObj_);
        ImGui::SameLine();
        if (ImGui::Button("Aggiorna##models")) {
            refreshAssetLists();
            updateTexturePreview();
        }
        if (!availableModels_.empty() && ImGui::Button("Importa OBJ selezionato")) {
            try {
                const std::string& chosenModel = availableModels_[static_cast<std::size_t>(selectedModelIdx_)];
                const std::size_t before = scene_.objectCount();
                ObjLoader::loadInto(scene_, textures_, chosenModel, normalizeObj_);
                if (scene_.objectCount() > before) setSelected(static_cast<int>(before));
                message_ = "Importato: " + std::filesystem::path(chosenModel).filename().string();
            } catch (const std::exception& e) {
                message_ = e.what();
            }
        }
    }

    if (selected_ < 0 || static_cast<std::size_t>(selected_) >= scene_.objectCount()) return;
    Object& obj = scene_.object(static_cast<std::size_t>(selected_));
    ImGui::SeparatorText("Object selezionato");
    ImGui::Text("%s: %d mesh", obj.name.c_str(), static_cast<int>(obj.instances.size()));
    ImGui::Checkbox("Visibile##object", &obj.visible);
    ImGui::Checkbox("Selezionabile##object", &obj.selectable);
    editTransform(obj);
    ImGui::Text("Pivot locale: %.2f, %.2f, %.2f",
                obj.pivot.x, obj.pivot.y, obj.pivot.z);
    if (ImGui::Button("Centra pivot sulla geometria")) {
        if (!scene_.centerObjectPivot(static_cast<std::size_t>(selected_)))
            message_ = "Impossibile calcolare il pivot: geometria non disponibile";
    }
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
    if (!obj.instances.empty()) {
        partIndex_ = std::min(partIndex_, static_cast<int>(obj.instances.size() - 1));
        ImGui::SeparatorText("Trasformazione della parte");
        Instance& part = obj.instances[static_cast<std::size_t>(partIndex_)];
        ImGui::PushID("PartTransform");
        ImGui::Checkbox("Visibile", &part.visible);
        editTransform(part);
        ImGui::PopID();
    }
    if (ImGui::Button("Elimina Object completo")) {
        scene_.removeObject(static_cast<std::size_t>(selected_));
        clearSelection();
        partIndex_ = 0;
    }
}

void GuiLayer::drawMaterials() {
    if (selected_ < 0 || static_cast<std::size_t>(selected_) >= scene_.objectCount()) {
        ImGui::TextWrapped("Seleziona un oggetto nella scena per modificarne shader, materiale e texture.");
        return;
    }
    Object& obj = scene_.object(static_cast<std::size_t>(selected_));
    if (obj.instances.empty()) return;
    partIndex_ = std::min(partIndex_, static_cast<int>(obj.instances.size() - 1));
    Instance& part = obj.instances[static_cast<std::size_t>(partIndex_)];

    ImGui::Text("Materiale di %s", part.name.c_str());
    ImGui::Checkbox("Colore uniforme", &part.useUniformColor);
    ImGui::ColorEdit3("Colore istanza", &part.color.x);

    Material& m = part.material;
    ImGui::SeparatorText("Shader & Illuminazione");
    ImGui::Checkbox("Illuminazione", &m.lighting);
    const char* modes[] = {"Flat", "Gouraud", "Phong"};
    ImGui::Combo("Shading / Shader", &m.shadingMode, modes, 3);
    ImGui::ColorEdit3("Diffuso", &m.diffuseColor.x);
    ImGui::ColorEdit3("Speculare", &m.specularColor.x);
    ImGui::SliderFloat("Shininess", &m.shininess, 1.0f, 256.0f);
    ImGui::DragFloat2("Ripetizione UV", &m.uvTiling.x, 0.05f, 0.1f, 40.0f);
    m.uvTiling = glm::clamp(m.uvTiling, glm::vec2(0.1f), glm::vec2(40.0f));

    ImGui::SeparatorText("Texture da elenco");
    ImGui::Checkbox("Usa texture", &m.useTexture);
    if (availableTextures_.empty()) {
        ImGui::TextWrapped("Nessuna texture trovata nella cartella textures/.");
    } else {
        auto texGetter = [](void* data, int idx, const char** outText) -> bool {
            const auto& list = *static_cast<const std::vector<std::string>*>(data);
            if (idx < 0 || idx >= static_cast<int>(list.size())) return false;
            static std::string buf;
            buf = std::filesystem::path(list[static_cast<std::size_t>(idx)]).filename().string();
            *outText = buf.c_str();
            return true;
        };
        if (ImGui::Combo("Scegli texture", &selectedTextureIdx_, texGetter, &availableTextures_,
                         static_cast<int>(availableTextures_.size()))) {
            updateTexturePreview();
        }
    }

    if (previewTexture_) {
        ImGui::TextUnformatted("Anteprima texture:");
        ImGui::Image((ImTextureID)(intptr_t)previewTexture_->id(),
                     ImVec2(140.0f, 140.0f),
                     ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    }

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
    if (ImGui::Button("Rimuovi texture")) {
        m.diffuseTexture.reset();
        m.useTexture = false;
    }
    if (part.hasImportedMaterial && ImGui::Button("Ripristina MTL")) {
        m = part.importedMaterial;
        part.useUniformColor = false;
        part.color = glm::vec3(1.0f);
    }
    if (part.hasOriginalProceduralMaterial && ImGui::Button("Ripristina materiale originale")) {
        m = part.originalProceduralMaterial;
        part.color = part.originalProceduralColor;
        part.useUniformColor = part.originalProceduralUseUniformColor;
    }
    if (ImGui::Button("Applica materiale a tutte le parti")) {
        for (auto& other : obj.instances) other.material = m;
    }
}

void GuiLayer::draw(Renderer& renderer, bool moveMode, bool moving) {
    ImGui::SetNextWindowSize(ImVec2(435, 700), ImGuiCond_FirstUseEver);
    ImGui::Begin("Scena 3D - Object e Instance");
    if (ImGui::BeginTabBar("Pannelli")) {
        if (ImGui::BeginTabItem("Scena")) {
            ImGui::ColorEdit4("Sfondo", &background_.x);
            ImGui::Checkbox("Wireframe", &wireframe_);
            ImGui::Checkbox("Mostra anchor", &showAnchor_);
            float anchorPixels = renderer.anchorSizePixels();
            if (ImGui::SliderFloat("Dimensione anchor (pixel)", &anchorPixels, 3.0f, 35.0f, "%.0f"))
                renderer.setAnchorSizePixels(anchorPixels);
            ImGui::Checkbox("Skybox", &showCubemap_);
            ImGui::Checkbox("Navigazione mouse", &navigationMode_);
            ImGui::SeparatorText("Luce");
            glm::vec3 p = renderer.lightPosition();
            if (ImGui::DragFloat3("Posizione luce", &p.x, 0.1f)) renderer.setLightPosition(p);
            bool marker = renderer.showLightMarker();
            if (ImGui::Checkbox("Mostra marcatore", &marker)) renderer.setShowLightMarker(marker);
            float radius = renderer.lightMarkerRadius();
            if (ImGui::SliderFloat("Raggio marcatore", &radius, 0.05f, 1.5f))
                renderer.setLightMarkerRadius(radius);
            ImGui::Separator();
            if (ImGui::Button("Svuota scena") && scene_.objectCount() > 0) {
                while (scene_.objectCount() > 0) {
                    scene_.removeObject(scene_.objectCount() - 1);
                }
                clearSelection();
                message_ = "Scena svuotata";
            }
            ImGui::Separator();
            ImGui::Text("G: %s", moveMode ? "ATTIVO" : "spostamento");
            if (moving) ImGui::TextUnformatted("Trascinamento in corso");
            ImGui::TextWrapped("F5: quattro viste; TAB: navigazione; 1/2/3: assi; T/R/H: TRS; G + mouse: sposta; ESC: annulla.");
            ImGui::EndTabItem();
        }
        const ImGuiTabItemFlags objectTabFlags = selectionTabPending_
            ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
        if (ImGui::BeginTabItem("Oggetti", nullptr, objectTabFlags)) {
            drawObjectEditor();
            ImGui::EndTabItem();
        }
        selectionTabPending_ = false;
        if (ImGui::BeginTabItem("Materiali")) {
            drawMaterials();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    if (!message_.empty()) ImGui::TextWrapped("%s", message_.c_str());
    ImGui::Text("Operazione: %s | asse %s", operation_.c_str(), axis_.c_str());
    ImGui::End();
}
