// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: main.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Entry point dell'editor 3D: inizializza GLFW, contesto OpenGL 3.3 Core e GLAD.
//    - Costruisce i sottosistemi principali: Shader, Renderer, Picker, Scene,
//      TextureLibrary, Camera, GuiLayer, InputController e ViewportManager.
//    - Esegue il game/render loop principale calcolando delta-time, gestendo GUI,
//      input utente, ray picking e rendering multi-viewport.
// 2. A CHI È COLLEGATA:
//    - Coordina tutti i moduli del progetto: ShapeGenerator, Scene, Shader, Camera,
//      Renderer, GuiLayer, TextureLibrary, Picker, ViewportManager, InputController.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Pipeline OpenGL 3.3 Core con Z-Buffer (GL_DEPTH_TEST) per la rimozione
//      delle superfici nascoste (Hidden Surface Removal).
//    - Ciclo di rendering frame-by-frame: calcolo dt -> poll eventi -> GUI ->
//      aggiornamento input/camera -> clear framebuffer -> picking/hover -> draw
//      viewport -> overlay ImGui -> swap buffers (double buffering).
// ============================================================================

// GLAD carica dinamicamente le funzioni OpenGL 3.3 Core; va incluso prima di GLFW.
#include <glad/glad.h>
// GLFW gestisce finestra, contesto OpenGL, input da tastiera/mouse e timing.
#include <GLFW/glfw3.h>
// Funzioni GLM per trasformazioni matriciali e costanti matematiche.
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
// Libreria standard C++ per utility, contenitori a dimensione fissa, matematica e I/O.
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
// Moduli del progetto: generatori geometrici, scena, shader, camera e renderer.
#include "ShapeGenerator.h"
#include "Scene.h"
#include "Shader.h"
#include "Camera.h"
#include "Renderer.h"
// Interfaccia grafica, libreria texture, ray picking, gestione 4 viewport e ambiente procedurale.
#include "GuiLayer.h"
#include "TextureLibrary.h"
#include "Picker.h"
#include "ViewportManager.h"
#include "GeneraAmbiente.h"
// Header Dear ImGui, caricatore modelli .obj e controller interazione utente.
#include <imgui.h>
#include "ObjLoader.h"
#include "InputController.h"

// ============================================================================
// Helper Impostazione Materiale Base
// ============================================================================
void setMaterial(    Scene& scene, std::size_t index, const glm::vec3& diffuse, float shine)
{
    // Recuperiamo l'istanza dalla scena.
    Instance& obj = scene.instance(index);

    // Colore diffuso del materiale.
    obj.material.diffuseColor = diffuse;

    // Colore della riflessione speculare.
    obj.material.specularColor = glm::vec3(0.65f);

    // Esponente della riflessione speculare.
    obj.material.shininess = shine;

    // Attiviamo l'illuminazione.
    obj.material.lighting = true;

    // Modalità di shading: 2 = Phong.
    obj.material.shadingMode = 2;
}

// ============================================================================
// Funzione Principale (Entry Point)
// ============================================================================
int main() {
    // 1. Inizializzazione della finestra e del contesto OpenGL.
    // Inizializza la libreria GLFW; se fallisce, termina il programma con codice di errore.
    if (!glfwInit()) return -1;
    // Richiede la versione OpenGL 3.3.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    // Seleziona il profilo Core (senza pipeline fissa deprecata).
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

    // Crea la finestra principale 1100x750 con titolo "EDITOR 3D".
    GLFWwindow* window = glfwCreateWindow(1100,750,"EDITOR 3D",nullptr,nullptr);
    // Se la creazione della finestra fallisce, libera GLFW ed esce.
    if (!window) { glfwTerminate(); return -1; }
    // Rende corrente il contesto OpenGL associato alla finestra appena creata.
    glfwMakeContextCurrent(window);
    // Carica tramite GLAD tutti i puntatori alle funzioni OpenGL usando il loader di GLFW.
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        // In caso di errore, distrugge finestra e contesto GLFW prima di uscire.
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }
    // Abilita il V-Sync (sincronizzazione con il refresh del monitor per evitare tearing).
    glfwSwapInterval(1);
    // Abilita il Depth Test (Z-buffer) per disegnare correttamente le superfici più vicine alla camera.
    glEnable(GL_DEPTH_TEST);

    // Lo scope distrugge le risorse OpenGL prima del contesto GLFW.
    {
        // Compila e linka il programma shader principale (vertex + fragment shader) per gli oggetti 3D.
        Shader shader("shaders/objects.vert", "shaders/objects.frag");
        // Crea il renderer che userà questo shader per disegnare mesh, luce, anchor e skybox.
        Renderer renderer(shader);

        // Ray picking: sfera di raggio 0.20 centrata nell'anchor di ogni istanza.
        Picker picker(0.20f);

        // Istanzia il grafo/contenitore della scena, la cache texture e la camera principale.
        Scene scene;
        TextureLibrary textures;
        Camera camera;

        // 2. GEOMETRIE: le forme sono definite nel riferimento locale.
        // Genera le 7 mesh primitive procedurali e le registra nella Scene ottenendone gli ID.
        std::size_t cubeGeometry = scene.addGeometry(ShapeGenerator::cube());
        std::size_t planeGeometry = scene.addGeometry(ShapeGenerator::plane());
        std::size_t pyramidGeometry = scene.addGeometry(ShapeGenerator::pyramid());
        std::size_t sphereGeometry = scene.addGeometry(ShapeGenerator::sphere());
        std::size_t torusGeometry = scene.addGeometry(ShapeGenerator::torus());
        std::size_t cylinderGeometry = scene.addGeometry(ShapeGenerator::cylinder());
        std::size_t coneGeometry = scene.addGeometry(ShapeGenerator::cone());

        // Raggruppa gli ID delle 7 primitive in un array ordinato da passare alla GUI.
        std::array<std::size_t,7> geometryIds = {
            cubeGeometry,planeGeometry,pyramidGeometry,sphereGeometry,torusGeometry,
            cylinderGeometry,coneGeometry
        };

        // Scena inizialmente vuota: gli oggetti, i modelli OBJ, le texture e gli shader
        // vengono selezionati e istanziati interamente tramite l'interfaccia Dear ImGui.

        // [TEMPORANEO] Showcase di tutti gli oggetti creabili (uno per tipo) - da rimuovere dopo l'anteprima.
        {
            const float spacing = 5.0f;
            int idx = 0;
            auto nextGridPos = [&](float yOffset) -> glm::vec3 {
                const int col = idx % 5;
                const int row = idx / 5;
                ++idx;
                return glm::vec3((col - 2.0f) * spacing, yOffset, (row - 2.0f) * spacing);
            };

            // 1. Le 7 primitive geometriche di base.
            const char* primNames[] = {"Cubo", "Piano", "Piramide", "Sfera", "Toro", "Cilindro", "Cono"};
            for (int p = 0; p < 7; ++p) {
                const std::size_t instId = scene.addInstance(geometryIds[p], primNames[p]);
                const std::size_t objId = scene.ownerOf(instId);
                scene.object(objId).setTRS(nextGridPos(1.0f), glm::vec3(0.0f), glm::vec3(1.0f));
                scene.centerObjectPivot(objId);
                setMaterial(scene, instId, glm::vec3(0.75f, 0.80f, 0.90f), 32.0f);
            }

            // 2. I 3 oggetti procedurali di GeneraAmbiente.
            const std::size_t alberoId = GeneraAmbiente::creaAlbero(scene, cylinderGeometry, sphereGeometry);
            scene.object(alberoId).setTRS(nextGridPos(0.0f), glm::vec3(0.0f), glm::vec3(0.8f));

            const std::size_t palazzoId = GeneraAmbiente::creaPalazzo(scene, cubeGeometry);
            scene.object(palazzoId).setTRS(nextGridPos(0.0f), glm::vec3(0.0f), glm::vec3(0.7f));

            const std::size_t stradaId = GeneraAmbiente::creaStrada(scene, cubeGeometry, 3.5f, 3.5f);
            scene.object(stradaId).setTRS(nextGridPos(0.2f), glm::vec3(0.0f), glm::vec3(1.0f));

            // 3. Tutti i 13 modelli OBJ disponibili in models/.
            const char* modelFiles[] = {
                "models/Anime_charcter.obj",
                "models/Cartoon_House.obj",
                "models/Cartoon_boy.obj",
                "models/CharizardMegaY.obj",
                "models/Dog.obj",
                "models/Low_poly_car.obj",
                "models/Shine_Sprite.obj",
                "models/cat.obj",
                "models/guitar.obj",
                "models/lotus_esprit_s1.obj",
                "models/nissan.obj",
                "models/raptor_01.obj",
                "models/seahorse_n_average.obj"
            };
            for (const char* path : modelFiles) {
                const std::size_t before = scene.objectCount();
                ObjLoader::loadInto(scene, textures, path, true);
                if (scene.objectCount() > before) {
                    scene.object(before).setTRS(nextGridPos(1.0f), glm::vec3(0.0f), glm::vec3(2.2f));
                }
            }
        }
        // [FINE TEMPORANEO]

        // 3. CAMERA E ILLUMINAZIONE.
        // Imposta posizione iniziale della camera, punto osservato (target) e campo visivo verticale (FOV).
        camera.position = glm::vec3(0.0f, 16.0f, 26.0f);
        camera.target = glm::vec3(0.0f, 1.0f, 0.0f);
        camera.fovDegrees = 55.0f;
        
        // Posiziona la sorgente luminosa puntiforme principale nello spazio world.
        renderer.setLightPosition(glm::vec3(5.0f, 10.0f, 7.0f));
        
        // Inizializza il layer ImGui collegandolo a finestra, scena, primitive e libreria texture.
        GuiLayer gui(window,scene,geometryIds,textures);
        
        //La classe InputController di interessa di gestire le interazioni con l'utente con la scena: Input da tastiera e mouse, Navigazione della camera, 
        //Selezione degli oggetti mediante picking, trascinamento degli oggetti, Riconoscimento degli oggetti sotto il cursore (hover)

        // Istanzia il controller che gestisce tutta l'interazione tastiera/mouse dell'utente.
        InputController input;  

        //La classe ViewportManager si occupa della gestione delle quattro viewport del  progetto: Vista prospettica, Vista frontale, Vista laterale,  Vista dall'alto.
        // Istanzia il gestore delle viste (singola prospettica o griglia 4 viewport con F5).
        ViewportManager viewportManager;
        
        // Memorizza il timestamp iniziale per calcolare il delta-time (dt) tra frame consecutivi.
        double lastTime = glfwGetTime();

        // 5. CICLO DI RENDERING.
        // Continua finché l'utente o il codice non richiedono la chiusura della finestra.
        while (!glfwWindowShouldClose(window)) {
            // Legge il tempo corrente in secondi dall'avvio di GLFW.
            double time = glfwGetTime();
            // Calcola il tempo trascorso dall'ultimo frame, limitandolo a 0.05s per evitare salti fisici/camera.
            float dt = std::min(float(time-lastTime),0.05f);
            // Aggiorna il timestamp di riferimento per il frame successivo.
            lastTime = time;
            // Elabora tutti gli eventi pendenti di tastiera, mouse e finestra.
            glfwPollEvents();
            
            // Legge le dimensioni correnti del framebuffer in pixel.
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            // Se la finestra è minimizzata o ha dimensioni nulle, salta il rendering di questo frame.
            if (width < 2 || height < 2) continue;

            // Avvia un nuovo frame ImGui e costruisce i pannelli dell'interfaccia utente.
            gui.beginFrame();
            gui.draw(renderer, input.moveMode(), input.moving());

            // Il raggio cliccabile segue il diametro visivo dell'anchor.
            picker.setAnchorPickRadiusPixels(renderer.anchorSizePixels() * 0.5f + 2.0f);

            //Abilita la skybox
            // Sincronizza lo stato della skybox nel renderer con il checkbox nella GUI.
            renderer.setSkyboxEnabled(gui.showCubemap());

            // Aggiorna input da tastiera/mouse, movimenti camera/viewport e trascinamento oggetti.
            input.update(window, camera, scene, gui, picker,
                         viewportManager, dt);

            
            // Ripristina il viewport sull'intera finestra e pulisce color buffer e depth buffer.
            glViewport(0, 0, width, height);
            glClearColor(gui.background().r, gui.background().g,
                         gui.background().b, gui.background().a);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            //updateSelectionAndHover() serve a gestire l'interazione del mouse con gli oggetti della scena, occupandosi di due operazioni distinte:
            // 1. Click: individuare e selezionare un oggetto.
            //    2. Hover : individuare l'oggetto sul quale si trova il cursore, senza selezionarlo.
            
            // Risolve l'eventuale click pendente e determina quale oggetto si trova sotto il cursore.
            const int hoveredIndex = input.updateSelectionAndHover(
                window, scene, camera, gui, picker, viewportManager);
         
            // Il manager si occupa di viewport, camere, proiezioni e overlay.
            // Disegna la scena nella vista singola oppure nelle 4 viewport (prospettica + 3 ortografiche).
            viewportManager.draw(
                scene, renderer, camera, width, height,
                gui.wireframe(),
                gui.showAnchor(),
                gui.selected(), //gui.selected() restituisce l'indice dell'oggetto selezionato, oppure -1 se non è selezionato alcun oggetto.
                hoveredIndex, //indice dell'Object sotto il cursore
                gui.selectedPart()  //Indice locale della Instance selezionata nell'Object
            ); 
            // Disegna il tooltip flottante con il nome dell'oggetto attualmente puntato dal mouse.
            input.drawHoveredLabel(scene, hoveredIndex); //per visualizzare il nome dell'oggetto sul quale si trova il cursore del mouse, senza che sia necessario selezionarlo con un click.
            // Finalizza e invia alla GPU i comandi di disegno dell'interfaccia ImGui sopra la scena 3D.
            gui.render();
            // Scambia il back buffer con il front buffer rendendo visibile il frame appena disegnato.
            glfwSwapBuffers(window);
        }
    }
    // Distrugge la finestra GLFW dopo che tutte le risorse OpenGL nello scope sono state rilasciate.
    glfwDestroyWindow(window);
    // Termina GLFW liberando le risorse di sistema allocate.
    glfwTerminate();
    // Ritorna 0 al sistema operativo indicando terminazione corretta.
    return 0;
}
