// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: InputController.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa tutta la logica di input dell'editor 3D: gestione ESC,
//      Free Look (F6 + WASDQE + mouse), viste multiple (F5), trasformazioni TRS
//      da tastiera (T/R/H su asse 1/2/3), eliminazione oggetti (DELETE),
//      navigazione camera (orbit/pan) e trascinamento interattivo (G + mouse).
//    - Gestisce la risoluzione del ray picking su click breve e il calcolo
//      dell'oggetto sotto il cursore (hover) con tooltip in overlay.
// 2. A CHI È COLLEGATA:
//    - Dichiarata in InputController.h; invocata ad ogni frame da main.cpp.
//    - Coordina Camera, Scene, GuiLayer, Picker e ViewportManager.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Intersezione Raggio-Piano: t = dot(P0 - O, N) / dot(D, N), punto P = O + t*D;
//      esclude raggi quasi paralleli (|dot(D, N)| < 1e-5) e intersezioni dietro
//      la camera (t < 0).
//    - Spostamento in coordinate locali del padre: deltaLocal = inverse(parentToWorld) * deltaWorld.
//    - Distinzione click vs drag con soglia quadratica di 4 pixel (dx^2 + dy^2 >= 16).
// ============================================================================

// Header della classe InputController.
#include "InputController.h"

// GLAD e GLFW per lettura tasti, mouse e dimensioni framebuffer.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
// Funzioni GLM per trasformazioni e costanti matematiche.
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
// ImGui per verificare cattura input GUI e disegnare il tooltip hover.
#include <imgui.h>

// Utility standard C++ (min/max, abs, stringhe).
#include <algorithm>
#include <cmath>
#include <string>

// Moduli collaboratori del progetto.
#include "Camera.h"
#include "Scene.h"
#include "GuiLayer.h"
#include "Picker.h"
#include "ViewportManager.h"



// ============================================================================
// Helper Interni (Stateless)
// ============================================================================
// Restituisce la trasformazione selezionata e la matrice del suo sistema padre.
// La matrice serve a convertire gli spostamenti world in coordinate locali.
static bool selectedTransform(Scene& scene, const GuiLayer& gui,
                              Transform*& target, glm::mat3& parentLinear,
                              glm::vec3& anchor) {
    // Inizializza i parametri di output a valori sicuri di default.
    target=nullptr;
    parentLinear=glm::mat3(1.0f);
    // Verifica che esista un Object valido attualmente selezionato nella GUI.
    if (gui.selected()<0 ||
        static_cast<std::size_t>(gui.selected())>=scene.objectCount()) return false;
    // Converte l'indice selezionato in std::size_t.
    const std::size_t index=static_cast<std::size_t>(gui.selected());
    // Ottiene il puntatore alla Transform dell'Object selezionato.
    target=&scene.object(index);
    // Calcola la posizione world dell'anchor dell'Object; ritorna false se non disponibile.
    return scene.objectAnchorWorld(index,anchor);
}

// Intersezione con il piano scelto, escludendo raggi quasi paralleli.
static bool rayPlanePoint(const PickingRay& ray, const glm::vec3& point,
                          const glm::vec3& normal, glm::vec3& result) {
    // Calcola il prodotto scalare tra direzione del raggio e normale del piano.
    const float denominator = glm::dot(ray.direction, normal);
    // Se il denominatore è prossimo a zero, il raggio è parallelo al piano: nessuna intersezione stabile.
    if (std::abs(denominator) < 1e-5f) return false;
    // Risolve l'equazione parametrica del piano: t = dot(P0 - O, N) / dot(D, N).
    const float t = glm::dot(point - ray.origin, normal) / denominator;
    // Se t < 0 il piano si trova dietro l'origine del raggio.
    if (t < 0.0f) return false;
    // Calcola il punto 3D di intersezione lungo il raggio.
    result = ray.origin + t * ray.direction;
    return true;
}

// Verifica che il punto cliccato appartenga all'oggetto attualmente selezionato.
// Per gli OBJ il Picker restituisce una sotto-mesh rappresentativa del modello.
static bool isCurrentSelection(const Scene&, const GuiLayer& gui, int hit) {
    // Vero se il picking ha colpito un oggetto valido e il suo indice coincide con gui.selected().
    return hit >= 0 && gui.selected() == hit;
}

// ============================================================================
// Aggiornamento Input per Frame
// ============================================================================
void InputController::update(GLFWwindow* window, Camera& camera, Scene& scene,
                             GuiLayer& gui, const Picker& picker,
                             ViewportManager& viewportManager, float dt) {
    // Alias locale allo stato interno del controller.
    InputState& input = state_;
    // Attiva/disattiva le collisioni soffitto da sopra e da sotto sul soffitto in vetro (`SoffittoVetro`).
    for (std::size_t i = 0; i < scene.objectCount(); ++i) {
        // Individua l'oggetto `SoffittoVetro` nella scena.
        if (scene.object(i).name == "SoffittoVetro") {
            // Sincronizza il flag `collidable` con la spunta GUI (impedisce attraversamento sia da sotto che da sopra).
            scene.object(i).collidable = gui.ceilingCollisionEnabled();
            break;
        }
    }
    // Helper condiviso per applicare collisioni sfera-AABB 
    // (incluse collisioni soffitto da sopra e da sotto) e pavimento (y >= 0.55).
    auto clampAndCollide = [&](glm::vec3& pos) {
        // Se le collisioni sono attive da GUI, respinge la sfera-camera (raggio 0.45) fuori da tutti gli AABB collidibili (2 iterazioni).
        if (gui.collisionsEnabled()) {
            Scene::resolveSphereCollision(pos, 0.45f, scene.collidableAABBs());
        }
        // Impedisce SEMPRE alla camera di scendere sotto il pavimento/terreno (anche a collisioni disattivate).
        if (pos.y < 0.55f) pos.y = 0.55f;
    };
    // Applica uno spostamento `delta` alla camera risolvendo prima le eventuali collisioni e il vincolo sul pavimento.
    auto applyResolvedDelta = [&](glm::vec3 delta) {
        // Calcola la posizione candidata dopo lo spostamento desiderato.
        glm::vec3 candidate = camera.position + delta;
        // Corregge `candidate` contro pavimento (sempre) e contro ostacoli/soffitto (se attivi).
        clampAndCollide(candidate);
        // Ricava il solo delta valido dopo la risoluzione.
        delta = candidate - camera.position;
        // Sposta effettivamente la camera (aggiornando posizione e target) col delta valido.
        camera.applyResolvedMove(delta);
    };

    // === ESC: esce da Free Look / annulla drag G / disattiva G / chiude l'app ===
    // Legge lo stato corrente del tasto ESC.
    const bool escapePressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    // Edge trigger su ESC: agisce una sola volta al momento della pressione.
    if (escapePressed && !input.previousEscape) {
        if (input.freeLook) {
            // Se siamo in Free Look, esce dalla modalità FPS e ripristina il cursore normale.
            input.freeLook = false;
            input.freeLookMouseReady = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        } else if (input.moving && input.moveTarget) {
            // Se stiamo trascinando un oggetto, annulla il drag ripristinando la posizione originale.
            input.moveTarget->position = input.originalPosition;
            input.moveTarget->updateModelMatrix();
            input.moving = false;
            input.moveTarget = nullptr;
            input.moveMode = false;
            input.canPick = false;
        } else if (input.moveMode) {
            // Se la modalità G è attiva senza drag in corso, la disattiva.
            input.moveMode = false;
        } else {
            // Altrimenti richiede la chiusura della finestra dell'applicazione.
            glfwSetWindowShouldClose(window, true);
        }
    }
    // Salva lo stato di ESC per il frame successivo.
    input.previousEscape = escapePressed;
    // Mentre ESC è premuto interrompe l'elaborazione di altri input in questo frame.
    if (escapePressed) return;

    // === F6: attiva/disattiva modalità Prima Persona (Free Look: mouse guarda + WASDQE muove) ===
    // Legge il tasto F6 per attivare/disattivare la modalità Free Look.
    const bool f6 = glfwGetKey(window, GLFW_KEY_F6) == GLFW_PRESS;
    if (f6 && !input.previousF6 && !ImGui::GetIO().WantCaptureKeyboard) {
        // F6 e' disponibile soltanto nella vista singola.
        if (input.freeLook || !viewportManager.fourViews()) {
            // Commuta lo stato Free Look e resetta gli stati pendenti di mouse/drag.
            input.freeLook = !input.freeLook;
            input.freeLookMouseReady = false;
            input.mouseDown = false;
            input.draggingScene = false;
            input.canPick = false;
            // Nasconde e blocca il cursore in Free Look, oppure lo ripristina normale.
            glfwSetInputMode(window, GLFW_CURSOR,
                             input.freeLook ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        }
    }
    // Memorizza lo stato di F6 per l'edge detection al frame successivo.
    input.previousF6 = f6;

    // Se la modalità Free Look è attiva, gestisce esclusivamente il movimento FPS della camera.
    if (input.freeLook) {
        // Legge la posizione corrente del cursore per calcolare il delta di rotazione.
        double x = 0.0, y = 0.0;
        glfwGetCursorPos(window, &x, &y);
        // Dalla seconda lettura in poi applica yaw e pitch proporzionali allo spostamento del mouse.
        if (input.freeLookMouseReady) {
            camera.rotateFreeLook(static_cast<float>(x - input.freeLookLastX),
                                  static_cast<float>(y - input.freeLookLastY), 0.003f);
        }
        // Aggiorna l'ultima posizione nota del cursore e marca il mouse come pronto.
        input.freeLookLastX = x;
        input.freeLookLastY = y;
        input.freeLookMouseReady = true; // F6 - movimento con mouse
        // Legge la velocità WASD+QE impostata dallo slider GUI (`moveSpeed_`, in m/s) e la moltiplica per `dt`.
        const float step = gui.moveSpeed() * dt;
        float forward = 0.0f, right = 0.0f, vertical = 0.0f;
        // Accumula gli spostamenti lungo gli assi locali della camera (WASD + QE).
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forward += step;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forward -= step;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) right += step;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) right -= step;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) vertical += step;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) vertical -= step;
        // Calcola lo spostamento desiderato e risolve le collisioni sfera-AABB se abilitate.
        applyResolvedDelta(camera.freeLookMoveDelta(forward, right, vertical));
        // F5 esce dal Free Look e attiva le quattro viste.
        const bool f5 = glfwGetKey(window, GLFW_KEY_F5) == GLFW_PRESS;
        if (f5 && !input.previousF5) {
            input.freeLook = false;
            input.freeLookMouseReady = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            viewportManager.toggleFourViews(scene);
        }
        // Aggiorna lo stato precedente di F5 ed esce (in Free Look non si usano altri comandi).
        input.previousF5 = f5;
        return;
    }
    // ImGui gestisce i click sui propri controlli e sui popup.

    // Verifica se il mouse è utilizzato da ImGui o si trova sopra una sua finestra.

    bool mouseOnGui = ImGui::GetIO().WantCaptureMouse ||
                      ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow);

    // Verifica se ImGui richiede di gestire gli input da tastiera,
    // ad esempio quando l'utente sta scrivendo in un campo di testo
    bool keyboardOnGui = ImGui::GetIO().WantCaptureKeyboard;

    //quando ImGui non richiede di gestire gli input da tastiera
    if (!keyboardOnGui) {
        // === TAB: attiva/disattiva la navigazione mouse (Orbit con trascinamento sinistro) ===
        bool tab = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
        if (tab && !input.previousTab) gui.toggleNavigationMode();
        input.previousTab = tab;

        // === F5: attiva/disattiva la griglia a 4 viewport (Frontale, Dall'alto, Laterale, Prospettica) ===
        const bool f5 = glfwGetKey(window, GLFW_KEY_F5) == GLFW_PRESS;
        if (f5 && !input.previousF5) viewportManager.toggleFourViews(scene);
        input.previousF5 = f5;

        // === G: attiva/disattiva modalità spostamento oggetti col mouse (trascina dall'anchor) ===
        const bool g = glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;
        if (g && !input.previousG && !input.moving) input.moveMode = !input.moveMode;
        input.previousG = g;

        // === SPACE: attiva/disattiva modalità Wireframe (mesh a fil di ferro) ===
        bool space = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (space && !input.previousSpace) gui.toggleWireframe();
        input.previousSpace = space;

        // === 1 / 2 / 3: sceglie l'asse attivo (X / Y / Z) per le trasformazioni T/R/H ===
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) gui.setAxis("X");
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) gui.setAxis("Y");
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) gui.setAxis("Z");
        // Nelle quattro viste, la tastiera muove SOLO la camera panoramica F5.
        // Nella vista singola, il comportamento originale resta invariato.
        if (viewportManager.fourViews()) {
            // Frecce direzionali: orbitano la camera prospettica della griglia 4-viste.
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                viewportManager.orbitPerspective(-dt, 0);
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                viewportManager.orbitPerspective(dt, 0);
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                viewportManager.orbitPerspective(0, dt);
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                viewportManager.orbitPerspective(0, -dt);
            // La citta e' ampia: nella panoramica F5 usiamo una velocita' maggiore.
            const float step = 25.0f * dt;
            // WASD + QE: traslano localmente la camera prospettica delle 4 viste.
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
                viewportManager.movePerspective(step, 0, 0);
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
                viewportManager.movePerspective(-step, 0, 0);
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
                viewportManager.movePerspective(0, -step, 0);
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
                viewportManager.movePerspective(0, step, 0);
            if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
                viewportManager.movePerspective(0, 0, step);
            if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
                viewportManager.movePerspective(0, 0, -step);
        } else {
        // Vista singola: frecce orbitano e WASD+QE muovono la camera principale (con collisioni AABB).
        const bool hadOrbit =
            glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) camera.orbit(-dt, 0);
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) camera.orbit(dt, 0);
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) camera.orbit(0, dt);
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) camera.orbit(0, -dt);
        if (hadOrbit) clampAndCollide(camera.position);
        // Legge la velocità WASD+QE impostata dallo slider GUI (`moveSpeed_`, in m/s) e la moltiplica per `dt`.
        const float step = gui.moveSpeed() * dt;
        float fwd = 0.0f, rgt = 0.0f, vrt = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) fwd += step;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) fwd -= step;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) rgt += step;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) rgt -= step;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) vrt += step;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) vrt -= step;
        if (fwd != 0.0f || rgt != 0.0f || vrt != 0.0f) {
            applyResolvedDelta(camera.localMoveDelta(fwd, rgt, vrt));
        }
        }


// TRS sul solo Object selezionato: tutte le sue Instance seguono il movimento.
Transform* target=nullptr;
// Recupera il puntatore all'Object selezionato se l'indice è valido.
if (gui.selected()>=0 &&
    static_cast<std::size_t>(gui.selected())<scene.objectCount())
    target=&scene.object(static_cast<std::size_t>(gui.selected()));
// Applica le trasformazioni T/R/H solo se c'è un oggetto selezionato e non è in corso un drag col mouse.
if (target && !input.moving) {
    // Costruisce il versore dell'asse attivo scelto tramite i tasti 1/2/3.
    glm::vec3 axis(0.0f);
    if (gui.axis()=="X") axis.x=1;
    else if (gui.axis()=="Z") axis.z=1;
    else axis.y=1;
    bool changed=false;
    // TRS -> update della posizione
    // Tasto T: traslazione continua lungo l'asse selezionato.
    if (glfwGetKey(window,GLFW_KEY_T)==GLFW_PRESS) {
        target->position += axis*(3.0f*dt);
        gui.setOperation("Traslazione"); changed=true;
    }
    // Tasto R: rotazione continua attorno all'asse selezionato (in gradi).
    if (glfwGetKey(window,GLFW_KEY_R)==GLFW_PRESS) {
        target->rotation += axis*glm::degrees(dt);
        gui.setOperation("Rotazione"); changed=true;
    }
    // Tasto H: scalatura uniforme proporzionale al delta-time.
    if (glfwGetKey(window,GLFW_KEY_H)==GLFW_PRESS) { // scalatura (S)
        target->scale *= 1.0f+dt*0.5f;
        gui.setOperation("Scalatura"); changed=true;
    }
    // Se almeno una componente TRS è cambiata, ricalcola la modelMatrix dell'Object.
    if (changed) target->updateModelMatrix(); // UPDATE
}
// Tasto DELETE: rimuove dalla scena l'Object selezionato (una sola volta per pressione).
const bool del=glfwGetKey(window,GLFW_KEY_DELETE)==GLFW_PRESS;
if (del && !input.previousDelete) {
    if (gui.selected()>=0) {
        scene.removeObject(static_cast<std::size_t>(gui.selected()));
        gui.clearSelection();
    }
}
        // Aggiorna lo stato precedente del tasto DELETE.
        input.previousDelete = del;
    }

    // === MOUSE: Click breve (<4 px) = Ray Picking | Drag (>=4 px) = Sposta oggetto (G) o Orbit/Pan camera ===
    // Mouse: click breve seleziona, trascinamento con G sposta l'oggetto.
    // Legge posizione corrente del cursore e stato del tasto sinistro del mouse.
    double x = 0.0, y = 0.0;
    glfwGetCursorPos(window, &x, &y);
    const bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

    // Transizione mouse-down (fronte di salita del tasto sinistro).
    if (left && !input.mouseDown) {
        // Abilita drag scena e possibilità di picking solo se il click non è sopra ImGui.
        input.draggingScene = !mouseOnGui;
        input.canPick = !mouseOnGui;
        // Salva le coordinate iniziali del click per distinguere click breve vs trascinamento.
        input.pressedX = x;
        input.pressedY = y;
        // Memorizza la vista in cui e' iniziato il gesto del mouse.
        input.navigationRegionKind = !mouseOnGui
            ? viewportManager.regionAtCursor(window, x, y) : -1;

        // La trasformazione si legge dalla stessa selezione usata dalla GUI.
        const int pressedHit = !mouseOnGui
            ? viewportManager.pickAtCursor(window, scene, camera, picker, x, y)
            : -1;
        // In modalita' G si trascina SOLO l'anchor della selezione corrente.
        // Cliccando un altro anchor si potra' selezionare il nuovo oggetto.
        if (input.moveMode && !mouseOnGui &&
            isCurrentSelection(scene, gui, pressedHit)) {
            Transform* target = nullptr;
            glm::mat3 parentLinear(1.0f);
            glm::vec3 anchor(0.0f);
            MouseRegionRay mouseRay;
            // Ottiene Transform, anchor world e raggio 3D del cursore nella viewport attiva.
            if (selectedTransform(scene, gui, target, parentLinear, anchor) &&
                target && viewportManager.cursorRay(window, camera, x, y, mouseRay)) {
                // Controllo di invertibilita' della trasformazione del padre.
                if (std::abs(glm::determinant(parentLinear)) > 1e-15f) {
                    // Sceglie la normale del piano di trascinamento in base alla viewport cliccata.
                    glm::vec3 normal(0.0f, 1.0f, 0.0f); // Prospettica = XZ
                    if (mouseRay.kind == 0) normal = glm::vec3(0, 0, 1); // XY
                    if (mouseRay.kind == 1) normal = glm::vec3(0, 1, 0); // XZ
                    if (mouseRay.kind == 2) normal = glm::vec3(1, 0, 0); // YZ
                    glm::vec3 hit;
                    // Se in prospettiva il raggio e' parallelo a XZ,
                    // non iniziamo il drag anziche' produrre coordinate instabili.
                    if (rayPlanePoint(mouseRay.ray, anchor, normal, hit)) {
                        // Inizializza tutti i parametri del trascinamento su piano.
                        input.moving = true;
                        input.moveTarget = target;
                        input.originalPosition = target->position;
                        input.anchorAtPress = anchor;
                        input.grabPoint = hit;
                        input.planeNormal = normal;
                        input.parentToWorld = parentLinear;
                        input.dragRegionKind = mouseRay.kind;
                        input.canPick = false;
                        gui.setOperation("Traslazione mouse");
                    }
                }
            }
        }
    }

    // Aggiornamento continuo durante il trascinamento di un oggetto con il tasto sinistro premuto.
    if (input.moving && left && input.moveTarget) {
        MouseRegionRay mouseRay;
        // Calcola il nuovo raggio sotto il cursore e verifica di essere nella stessa viewport di partenza.
        if (viewportManager.cursorRay(window, camera, x, y, mouseRay) &&
            mouseRay.kind == input.dragRegionKind) {
            glm::vec3 hit;
            // Interseca il raggio con il piano passante per l'anchor iniziale.
            if (rayPlanePoint(mouseRay.ray, input.anchorAtPress,
                              input.planeNormal, hit)) {
                // TRS -> spostamento con G
                // Calcola lo spostamento in World Space rispetto al punto di presa iniziale.
                const glm::vec3 deltaWorld = hit - input.grabPoint;
                // Converte la traslazione nel sistema di riferimento del padre.
                const glm::vec3 deltaLocal =
                    glm::inverse(input.parentToWorld) * deltaWorld;
                // Lo spostamento e' relativo al mouse-down.
                // Aggiorniamo i parametri TRS come nel progetto originale.
                input.moveTarget->position = input.originalPosition + deltaLocal;
                input.moveTarget->updateModelMatrix(); // UPDATE
            }
        }
    }

    // Transizione mouse-up (fronte di discesa del tasto sinistro).
    if (!left && input.mouseDown) {
        if (input.moving) {
            // Termina il trascinamento dell'oggetto.
            input.moving = false;
            input.moveTarget = nullptr;
            input.canPick = false;
        } else if (input.canPick && !mouseOnGui &&
                   std::abs(x - input.pressedX) < 4.0 &&
                   std::abs(y - input.pressedY) < 4.0) {
            // Se lo spostamento è inferiore a 4 pixel, registra una richiesta di picking al prossimo passo.
            input.pickPending = true;
            input.pickX = x;
            input.pickY = y;
        }
    }

    // Orbita della camera anche quando G (moveMode) e' attivo.
    // Se il drag e' iniziato sull'anchor selezionato, input.moving e' true:
    // in tal caso si sposta l'oggetto e NON si orbita la camera.
    // Un piccolo movimento (< 4 pixel) resta un click per il picking.
    const double dxFromPress = x - input.pressedX;
    const double dyFromPress = y - input.pressedY;
    // Soglia quadratica (4^2 = 16 pixel^2) per distinguere un trascinamento intenzionale da un click.
    const bool isMouseDrag =
        dxFromPress * dxFromPress + dyFromPress * dyFromPress >= 16.0;

    // Se si trascina la scena fuori dalla GUI (e non si sta spostando un oggetto), orbita o fa pan.
    // controllo trascinamento soglia quadratica (4 pixel radice)
    if (left && input.mouseDown && input.draggingScene &&
        !input.moving && !mouseOnGui &&
        (gui.navigationMode() || viewportManager.fourViews()) && isMouseDrag) {
        // Annulla il picking pendente perché il gesto è diventato un trascinamento camera.
        input.canPick = false;
        // Delta incrementale del mouse rispetto al frame precedente.
        const float dx = float(x - input.lastX);
        const float dy = float(y - input.lastY);
        if (!viewportManager.fourViews()) {
            // Vista singola: orbita la camera principale attorno al target.
            // TRS mouse
            camera.orbit(dx * 0.007f, -dy * 0.007f);
        } else if (viewportManager.regionAtCursor(window, x, y) ==
                   input.navigationRegionKind) {
            if (input.navigationRegionKind == 3) {
                // Prospettica F5: orbita la sua camera, non quella principale.
                viewportManager.orbitPerspective(dx * 0.007f, -dy * 0.007f);
            } else if (input.navigationRegionKind >= 0 &&
                       input.navigationRegionKind <= 2) {
                // Ortografiche: trascinando la scena eseguiamo un pan.
                int fw = 0, fh = 0;
                glfwGetFramebufferSize(window, &fw, &fh);
                viewportManager.panOrthographic(input.navigationRegionKind,
                                                dx, dy, fh / 2, fw / 2);
            }
        }
    }

    // Al rilascio del tasto sinistro termina il trascinamento della scena.
    if (!left) input.draggingScene = false;
    // Salva stato del mouse e coordinate correnti per il frame successivo.
    input.mouseDown = left;
    input.lastX = x;
    input.lastY = y;

}

// ============================================================================
// Risoluzione Selezione Pendente e Hover
// ============================================================================
int InputController::updateSelectionAndHover(GLFWwindow* window, Scene& scene,
                                              Camera& camera, GuiLayer& gui,
                                              const Picker& picker,
                                              ViewportManager& viewportManager) {
    InputState& input = state_;

    // Conserva il comportamento del main originale: il click breve
    // viene risolto prima del rendering della scena.
    if (!input.freeLook && input.pickPending) {
        // Esegue il ray picking alle coordinate del click e aggiorna l'Object selezionato nella GUI.
        const int selectedIndex = viewportManager.pickAtCursor(
            window, scene, camera, picker, input.pickX, input.pickY);
        gui.setSelected(selectedIndex);
        input.pickPending = false;
    }

    // Calcola l'indice dell'oggetto attualmente sotto il cursore (hover), -1 se nessuno.
    int hoveredIndex = -1;
    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    // Non calcola l'hover se il puntatore è sopra una finestra ImGui.
    const bool mouseOnGui = ImGui::GetIO().WantCaptureMouse ||
        ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow);
    // Esegue il picking di hover solo con anchor visibili, fuori da Free Look e senza drag in corso.
    if (!input.freeLook && gui.showAnchor() && !mouseOnGui &&
        !input.moving && !input.mouseDown) {
        hoveredIndex = viewportManager.pickAtCursor(
            window, scene, camera, picker, mouseX, mouseY);
    }
    return hoveredIndex;
}

// ============================================================================
// Disegno Etichetta Overlay su Hover
// ============================================================================
void InputController::drawHoveredLabel(const Scene& scene, int hoveredIndex) {
    // Esce se nessun oggetto valido è sotto il cursore.
    if (hoveredIndex < 0 ||
        static_cast<std::size_t>(hoveredIndex) >= scene.objectCount()) return;

    // Recupera il nome dell'Object puntato.
    const std::string label = scene.object(
        static_cast<std::size_t>(hoveredIndex)).name;
    // Calcola dimensioni del testo, area schermo e posizione del cursore ImGui.
    const ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const ImVec2 cursor = ImGui::GetMousePos();
    // Dimensioni del riquadro con padding interno.
    const float labelWidth = textSize.x + 18.0f;
    const float labelHeight = textSize.y + 12.0f;
    // Posiziona il tooltip vicino al cursore mantenendolo entro i bordi della finestra.
    const float x = std::max(0.0f,
        std::min(cursor.x + 18.0f, display.x - labelWidth));
    const float y = std::max(0.0f,
        std::min(cursor.y + 18.0f, display.y - labelHeight));
    // Disegna sfondo arrotondato e testo giallo nella ForegroundDrawList sopra tutto il resto.
    ImDrawList* overlay = ImGui::GetForegroundDrawList();
    overlay->AddRectFilled(ImVec2(x, y),
        ImVec2(x + labelWidth, y + labelHeight),
        IM_COL32(24, 34, 48, 235), 4.0f);
    overlay->AddText(ImVec2(x + 9.0f, y + 6.0f),
        IM_COL32(255, 242, 125, 255), label.c_str());
}
