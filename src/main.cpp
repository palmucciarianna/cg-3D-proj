#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include "ShapeGenerator.h"
#include "Scene.h"
#include "Shader.h"
#include "Camera.h"
#include "Renderer.h"
#include "GuiLayer.h"
#include "TextureLibrary.h"
#include "Picker.h"
#include "ViewportManager.h"
#include "GeneraAmbiente.h"
#include <imgui.h>
#include "ObjLoader.h"
#include "InputController.h"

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

int main() {
    // 1. Inizializzazione della finestra e del contesto OpenGL.
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1100,750,"EDITOR 3D",nullptr,nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);

    // Lo scope distrugge le risorse OpenGL prima del contesto GLFW.
    {
        Shader shader("shaders/objects.vert", "shaders/objects.frag");
        Renderer renderer(shader);

        // Ray picking: sfera di raggio 0.20 centrata nell'anchor di ogni istanza.
        Picker picker(0.20f);

        Scene scene;
        TextureLibrary textures;
        Camera camera;

        // 2. GEOMETRIE: le forme sono definite nel riferimento locale.
        std::size_t cubeGeometry = scene.addGeometry(ShapeGenerator::cube());
        std::size_t planeGeometry = scene.addGeometry(ShapeGenerator::plane());
        std::size_t pyramidGeometry = scene.addGeometry(ShapeGenerator::pyramid());
        std::size_t sphereGeometry = scene.addGeometry(ShapeGenerator::sphere());
        std::size_t torusGeometry = scene.addGeometry(ShapeGenerator::torus());
        std::size_t cylinderGeometry = scene.addGeometry(ShapeGenerator::cylinder());
        std::size_t coneGeometry = scene.addGeometry(ShapeGenerator::cone());

        std::array<std::size_t,7> geometryIds = {
            cubeGeometry,planeGeometry,pyramidGeometry,sphereGeometry,torusGeometry,
            cylinderGeometry,coneGeometry
        };

        // Scena inizialmente vuota: gli oggetti, i modelli OBJ, le texture e gli shader
        // vengono selezionati e istanziati interamente tramite l'interfaccia Dear ImGui.

        // 3. CAMERA E ILLUMINAZIONE.
        camera.position = glm::vec3(6.0f, 4.5f, 9.0f);
        camera.target = glm::vec3(0.0f, 0.5f, 0.0f);
        camera.fovDegrees = 55.0f;
        
        renderer.setLightPosition(glm::vec3(5.0f, 10.0f, 7.0f));
        
        GuiLayer gui(window,scene,geometryIds,textures);
        
        //La classe InputController di interessa di gestire le interazioni con l'utente con la scena: Input da tastiera e mouse, Navigazione della camera, 
        //Selezione degli oggetti mediante picking, trascinamento degli oggetti, Riconoscimento degli oggetti sotto il cursore (hover)

        InputController input;  

        //La classe ViewportManager si occupa della gestione delle quattro viewport del  progetto: Vista prospettica, Vista frontale, Vista laterale,  Vista dall'alto.
        ViewportManager viewportManager;
        
        double lastTime = glfwGetTime();

        // 5. CICLO DI RENDERING.
        while (!glfwWindowShouldClose(window)) {
            double time = glfwGetTime();
            float dt = std::min(float(time-lastTime),0.05f);
            lastTime = time;
            glfwPollEvents();
            
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            if (width < 2 || height < 2) continue;

            gui.beginFrame();
            gui.draw(renderer, input.moveMode(), input.moving());

            // Il raggio cliccabile segue il diametro visivo dell'anchor.
            picker.setAnchorPickRadiusPixels(renderer.anchorSizePixels() * 0.5f + 2.0f);

            //Abilita la skybox
            renderer.setSkyboxEnabled(gui.showCubemap());

            input.update(window, camera, scene, gui, picker,
                         viewportManager, dt);

            
            glViewport(0, 0, width, height);
            glClearColor(gui.background().r, gui.background().g,
                         gui.background().b, gui.background().a);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            //updateSelectionAndHover() serve a gestire l'interazione del mouse con gli oggetti della scena, occupandosi di due operazioni distinte:
            // 1. Click: individuare e selezionare un oggetto.
            //    2. Hover : individuare l'oggetto sul quale si trova il cursore, senza selezionarlo.
            
            const int hoveredIndex = input.updateSelectionAndHover(
                window, scene, camera, gui, picker, viewportManager);
         
            // Il manager si occupa di viewport, camere, proiezioni e overlay.
            viewportManager.draw(
                scene, renderer, camera, width, height,
                gui.wireframe(),
                gui.showAnchor(),
                gui.selected(), //gui.selected() restituisce l'indice dell'oggetto selezionato, oppure -1 se non è selezionato alcun oggetto.
                hoveredIndex, //indice dell'Object sotto il cursore
                gui.selectedPart()  //Indice locale della Instance selezionata nell'Object
            ); 
            input.drawHoveredLabel(scene, hoveredIndex); //per visualizzare il nome dell'oggetto sul quale si trova il cursore del mouse, senza che sia necessario selezionarlo con un click.
            gui.render();
            glfwSwapBuffers(window);
        }
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
