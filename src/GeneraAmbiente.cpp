#include "GeneraAmbiente.h"
#include "Scene.h"

#include <glm/glm.hpp>

std::size_t GeneraAmbiente::creaAlbero(
    Scene& scene,
    std::size_t cylinderGeometry,
    std::size_t sphereGeometry)
{ 
    // 1. creo contenitori object
    // const perchè lo creo e non dovrò cambiarlo
    // size_t perchè è da usare in std::vectore
    // auto andrebbe bene perchè riconosce il tipo da solo
    const std::size_t alberoId = scene.addObject("Albero");

    // 2. aggiungo le parti (tronco e chioma)
    const std::size_t troncoId = scene.addPart(alberoId, cylinderGeometry, "Tronco");
    const std::size_t chiomaId = scene.addPart(alberoId, sphereGeometry, "Chioma");

    // 3. trasformazioni locali setTRS
    // tronco parte da terra 
    auto& tronco = scene.object(alberoId).instances[troncoId];
    tronco.setTRS(
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(0.25f, 1.0f, 0.25f));
    // chioma sta sopra
    auto& chioma = scene.object(alberoId).instances[chiomaId];
    chioma.setTRS(
        glm::vec3(0.0f, 3.0f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(1.0f));
    
    // 4. colori uniformi delle partire
    tronco.useUniformColor = true;
    tronco.color = glm::vec3(0.48f, 0.29f, 0.14f);
    chioma.useUniformColor = true;
    chioma.color = glm::vec3(0.12f, 0.53f, 0.25f);

    // 5. restituire l'id dell'albero
    // return size_t(-1);
    return alberoId;
 
}

std::size_t GeneraAmbiente::creaStrada(
    Scene& scene,
    std::size_t cubeGeometry,
    float larghezza,
    float lunghezza)
{
    // 1. creo contenitori object
    const std::size_t stradaId = scene.addObject("Strada");

    // 2. aggiungo le parti: trasformazioni e colori
    const auto pianoId = scene.addPart(stradaId, cubeGeometry, "Asfalto");
    auto& piano = scene.object(stradaId).instances[pianoId];
    piano.setTRS(
        glm::vec3(0.0f, -0.07f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(larghezza * 0.5f, 0.06f, lunghezza * 0.5f));
    piano.useUniformColor = true;
    piano.color = glm::vec3(0.25f, 0.25f, 0.28f);

    // 5. restituire stradaID, l'identificativo della strada
    // return size_t(-1);
    return stradaId;
}

 

std::size_t GeneraAmbiente::creaPalazzo(
    Scene& scene,
    std::size_t cubeGeometry)
{
    // 1. creo contenitori object
    const std::size_t palazzoId = scene.addObject("Palazzo");

    // 2. aggiungo le parti: parti, posizione, colore e trasformazioni
    // 1 corpo
    const std::size_t corpoId = scene.addPart(palazzoId, cubeGeometry, "Corpo");
    auto& corpo = scene.object(palazzoId).instances[corpoId];
    corpo.setTRS(
        glm::vec3(0.0f, 2.0f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(1.5f, 2.0f, 1.0f));
    corpo.color = glm::vec3(0.75f, 0.65f, 0.53f);
    corpo.useUniformColor = true;
    // 1 tetto
    const std::size_t tettoId = scene.addPart(palazzoId, cubeGeometry, "Tetto");
    auto& tetto = scene.object(palazzoId).instances[tettoId];
    tetto.setTRS(
        glm::vec3(0.0f, 4.15f, 0.0f), 
        glm::vec3(0.0f), 
        glm::vec3(1.65f, 0.15f, 1.15f));
    tetto.useUniformColor = true;
    tetto.color = glm::vec3(0.35f, 0.35f, 0.38f);
    // 1 porta
    const std::size_t portaId = scene.addPart(palazzoId, cubeGeometry, "Porta");
    auto& porta = scene.object(palazzoId).instances[portaId];
    porta.setTRS(
        glm::vec3(0.0f, 0.55f, 1.03f), 
        glm::vec3(0.0f), 
        glm::vec3(0.35f, 0.55f, 0.04f));
    porta.useUniformColor = true;
    porta.color = glm::vec3(0.45f, 0.25f, 0.12f);
    // 6 finestre
    for (int piano = 0; piano < 3; ++piano) {
        const float y = 1.45f + piano * 1.05f;
        for (int colonna = 0; colonna < 2; ++colonna) {
            const float x = (colonna == 0) ? -0.8f : 0.8f;
            const std::size_t finestraId = scene.addPart(palazzoId, cubeGeometry, "Finestra");
            auto& finestra = scene.object(palazzoId).instances[finestraId];
            finestra.setTRS(
                glm::vec3(x, y, 1.04f), 
                glm::vec3(0.0f), 
                glm::vec3(0.3f, 0.3f, 0.03f));
            finestra.useUniformColor = true;
            finestra.color = glm::vec3(0.35f, 0.60f, 0.85f);
        }
    }

    // 5. restituire l'id del palazzo 
    // return size_t(-1);
    return palazzoId;
}
