// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: GeneraAmbiente.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa i metodi statici di costruzione procedurale per creare oggetti
//      architettonici/naturalistici composti (`Albero`, `Strada`, `Palazzo`)
//      riutilizzando le primitive geometriche già caricate nella `Scene`.
// 2. A CHI È COLLEGATO:
//    - Invocata da `GuiLayer` quando l'utente aggiunge elementi ambientali.
//    - Opera su `Scene` (`addObject`, `addPart`, `object`) e `Instance::setTRS`.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Modellazione Gerarchica per Composizione: più `Instance` condividono le
//      stesse `Geometry` (es. un solo `cubeGeometry` per corpo, tetto, porta e
//      finestre del palazzo) differenziandosi solo per `modelMatrix` (TRS) e colore.
//    - Le dimensioni delle primitive base sono `[-1, 1]` (lato 2, raggio 1), quindi
//      una scala `s` produce un semiasse di lunghezza `s` (ingombro totale `2*s`).
// ============================================================================

#include "GeneraAmbiente.h"
#include "MuseumBuilder.h"
#include "Scene.h"

#include <glm/glm.hpp>

// ============================================================================
// Creazione Procedurale di un Albero (Tronco + Chioma)
// ============================================================================
std::size_t GeneraAmbiente::creaAlbero(
    Scene& scene,
    std::size_t cylinderGeometry,
    std::size_t sphereGeometry)
{ 
    // 1. Crea l'Object contenitore "Albero" nel grafo di scena.
    const std::size_t alberoId = scene.addObject("Albero");

    // 2. Aggiunge le due parti figlie: il tronco (cilindro) e la chioma (sfera).
    const std::size_t troncoId = scene.addPart(alberoId, cylinderGeometry, "Tronco");
    const std::size_t chiomaId = scene.addPart(alberoId, sphereGeometry, "Chioma");

    // 3. Imposta le trasformazioni locali (TRS) delle due parti rispetto all'origine dell'Albero.
    // Recupera il riferimento modificabile alla parte "Tronco".
    auto& tronco = scene.object(alberoId).instances[troncoId];
    // Il cilindro ha altezza [-1, 1]: traslando di y=+1.0 con scala y=1.0, la base poggia esattamente a y=0.
    tronco.setTRS(
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(0.25f, 1.0f, 0.25f));
    // Recupera il riferimento modificabile alla parte "Chioma".
    auto& chioma = scene.object(alberoId).instances[chiomaId];
    // Posiziona la sfera unitaria sopra il tronco (centro a y=3.0, raggio 1.0 -> copre y in [2.0, 4.0]).
    chioma.setTRS(
        glm::vec3(0.0f, 3.0f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(1.0f));
    
    // 4. Abilita il colore uniforme e assegna marrone al tronco e verde alla chioma.
    tronco.useUniformColor = true;
    tronco.color = glm::vec3(0.48f, 0.29f, 0.14f);
    chioma.useUniformColor = true;
    chioma.color = glm::vec3(0.12f, 0.53f, 0.25f);

    // 5. Restituisce l'indice dell'Object "Albero" creato nella Scene.
    return alberoId;
 
}

// ============================================================================
// Creazione Procedurale di una Strada (Asfalto Rettangolare)
// ============================================================================
std::size_t GeneraAmbiente::creaStrada(
    Scene& scene,
    std::size_t cubeGeometry,
    float larghezza,
    float lunghezza)
{
    // 1. Crea l'Object contenitore "Strada" nella Scene.
    const std::size_t stradaId = scene.addObject("Strada");

    // 2. Aggiunge l'unica parte "Asfalto" basata sulla geometria del cubo.
    const auto pianoId = scene.addPart(stradaId, cubeGeometry, "Asfalto");
    // Recupera il riferimento all'istanza "Asfalto".
    auto& piano = scene.object(stradaId).instances[pianoId];
    // Il cubo ha estensione [-1, 1] (lato 2), quindi si scala di 0.5 * larghezza/lunghezza e si abbassa leggermente sotto y=0.
    piano.setTRS(
        glm::vec3(0.0f, -0.07f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(larghezza * 0.5f, 0.06f, lunghezza * 0.5f));
    // Abilita il colore uniforme e imposta un grigio scuro tipo asfalto.
    piano.useUniformColor = true;
    piano.color = glm::vec3(0.25f, 0.25f, 0.28f);

    // 3. Restituisce l'indice dell'Object "Strada" appena creato.
    return stradaId;
}

// ============================================================================
// Creazione Procedurale di un Palazzo (Corpo, Tetto, Porta e 6 Finestre)
// ============================================================================
std::size_t GeneraAmbiente::creaPalazzo(
    Scene& scene,
    std::size_t cubeGeometry)
{
    // 1. Crea l'Object contenitore "Palazzo".
    const std::size_t palazzoId = scene.addObject("Palazzo");

    // 2. Aggiunge le parti componenti, tutte basate su cubeGeometry condivisa:
    // Parte 1: Corpo principale dell'edificio (larghezza 3.0, altezza 4.0, profondità 2.0).
    const std::size_t corpoId = scene.addPart(palazzoId, cubeGeometry, "Corpo");
    auto& corpo = scene.object(palazzoId).instances[corpoId];
    // Centro a y=2.0 con semialtezza 2.0 -> base poggiata a terra (y=0) e cima a y=4.0.
    corpo.setTRS(
        glm::vec3(0.0f, 2.0f, 0.0f),
        glm::vec3(0.0f),
        glm::vec3(1.5f, 2.0f, 1.0f));
    // Colore intonaco sabbia/beige uniforme.
    corpo.color = glm::vec3(0.75f, 0.65f, 0.53f);
    corpo.useUniformColor = true;

    // Parte 2: Tetto piatto sporgente sopra il corpo (y in [4.0, 4.30]).
    const std::size_t tettoId = scene.addPart(palazzoId, cubeGeometry, "Tetto");
    auto& tetto = scene.object(palazzoId).instances[tettoId];
    // Leggermente più largo e profondo del corpo (1.65 x 1.15) per creare il cornicione.
    tetto.setTRS(
        glm::vec3(0.0f, 4.15f, 0.0f), 
        glm::vec3(0.0f), 
        glm::vec3(1.65f, 0.15f, 1.15f));
    // Colore grigio ardesia uniforme.
    tetto.useUniformColor = true;
    tetto.color = glm::vec3(0.35f, 0.35f, 0.38f);

    // Parte 3: Porta d'ingresso centrata sulla facciata anteriore (+Z, a z=1.03).
    const std::size_t portaId = scene.addPart(palazzoId, cubeGeometry, "Porta");
    auto& porta = scene.object(palazzoId).instances[portaId];
    // Sottile pannello in rilievo rispetto alla facciata (z=1.0) poggiato a terra (y=0.55, semialtezza 0.55).
    porta.setTRS(
        glm::vec3(0.0f, 0.55f, 1.03f), 
        glm::vec3(0.0f), 
        glm::vec3(0.35f, 0.55f, 0.04f));
    // Colore legno marrone uniforme.
    porta.useUniformColor = true;
    porta.color = glm::vec3(0.45f, 0.25f, 0.12f);

    // Parte 4: 6 finestre disposte su una griglia 3 piani x 2 colonne sulla facciata +Z.
    for (int piano = 0; piano < 3; ++piano) {
        // Quota verticale del piano corrente (1.45, 2.50, 3.55).
        const float y = 1.45f + piano * 1.05f;
        for (int colonna = 0; colonna < 2; ++colonna) {
            // Posizione orizzontale sinistra (-0.8) o destra (+0.8).
            const float x = (colonna == 0) ? -0.8f : 0.8f;
            // Crea la singola parte "Finestra" nel palazzo.
            const std::size_t finestraId = scene.addPart(palazzoId, cubeGeometry, "Finestra");
            auto& finestra = scene.object(palazzoId).instances[finestraId];
            // Posiziona il riquadro finestra leggermente sporgente sulla facciata anteriore (z=1.04).
            finestra.setTRS(
                glm::vec3(x, y, 1.04f), 
                glm::vec3(0.0f), 
                glm::vec3(0.3f, 0.3f, 0.03f));
            // Colore azzurro vetro uniforme.
            finestra.useUniformColor = true;
            finestra.color = glm::vec3(0.35f, 0.60f, 0.85f);
        }
    }

    // 3. Restituisce l'indice dell'Object "Palazzo" completo.
    return palazzoId;
}

// ============================================================================
// Costruzione del Museo 3D (3 Sale + Divisori Temporanei + Opere)
// ============================================================================
void GeneraAmbiente::creaMuseo(
    Scene& scene,
    TextureLibrary& textures,
    const std::array<std::size_t, 7>& geometryIds)
{
    MuseumBuilder::build(scene, textures, geometryIds);
}
