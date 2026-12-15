// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: MuseumSculptures.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Costruisce 5 sculture procedurali composte assemblando primitive base
//      (sfere, coni, cubi, cilindri, tori) con trasformazioni TRS locali.
// 2. A CHI È COLLEGATA:
//    - Opera su Scene::addObject() e Scene::addPart(); chiamata da MuseumBuilder.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Trasformazioni gerarchiche per parte (setTRS), shadingMode mirato
//      (es. Flat shading sul MonoliteCubista) e shininess elevata per speculare.
// ============================================================================
#include "MuseumSculptures.h"
#include "Scene.h"

#include <cmath>
#include <string>

// std::size_t MuseumSculptures::creaBalloonDog(Scene& scene, std::size_t sphereGeometry) {
//     const std::size_t dogId = scene.addObject("BalloonDog");

//     auto addBalloonPart = [&](const char* name,
//                               glm::vec3 pos, glm::vec3 rot, glm::vec3 scale) {
//         const std::size_t partId = scene.addPart(dogId, sphereGeometry, name);
//         auto& p = scene.object(dogId).instances[partId];
//         p.setTRS(pos, rot, scale);
//         p.useUniformColor = true;
//         p.color = glm::vec3(0.92f, 0.12f, 0.55f);
//         p.material.lighting = true;
//         p.material.shadingMode = 2;
//         p.material.specularColor = glm::vec3(1.0f);
//         p.material.shininess = 128.0f;
//     };

//     addBalloonPart("Corpo",       { 0.00f, 0.78f,  0.00f}, {  0, 0,   0}, {0.62f, 0.21f, 0.21f});
//     addBalloonPart("Collo",       { 0.52f, 1.18f,  0.00f}, {  0, 0,  -8}, {0.19f, 0.42f, 0.19f});
//     addBalloonPart("Muso",        { 0.76f, 1.50f,  0.00f}, {  0, 0, -10}, {0.36f, 0.20f, 0.20f});
//     addBalloonPart("Naso",        { 1.12f, 1.46f,  0.00f}, {  0, 0,   0}, {0.06f, 0.06f, 0.06f});
//     addBalloonPart("OrecchioDx",  { 0.48f, 1.86f,  0.14f}, { 12, 0,  10}, {0.15f, 0.38f, 0.15f});
//     addBalloonPart("OrecchioSx",  { 0.48f, 1.86f, -0.14f}, {-12, 0,  10}, {0.15f, 0.38f, 0.15f});
//     addBalloonPart("ZampaAntDx",  { 0.46f, 0.40f,  0.15f}, { 10, 0, -10}, {0.17f, 0.42f, 0.17f});
//     addBalloonPart("ZampaAntSx",  { 0.46f, 0.40f, -0.15f}, {-10, 0, -10}, {0.17f, 0.42f, 0.17f});
//     addBalloonPart("ZampaPostDx", {-0.46f, 0.40f,  0.15f}, { 10, 0,  10}, {0.17f, 0.42f, 0.17f});
//     addBalloonPart("ZampaPostSx", {-0.46f, 0.40f, -0.15f}, {-10, 0,  10}, {0.17f, 0.42f, 0.17f});
//     addBalloonPart("Coda",        {-0.60f, 1.12f,  0.00f}, {  0, 0,  18}, {0.12f, 0.34f, 0.12f});
//     addBalloonPart("Codino",      {-0.72f, 1.46f,  0.00f}, {  0, 0,   0}, {0.05f, 0.05f, 0.05f});

//     return dogId;
// }

std::size_t MuseumSculptures::creaConiInEquilibrio(Scene& scene, std::size_t coneGeometry, const glm::vec3& basePos) {
    const std::size_t sid = scene.addObject("Scultura_ConiInEquilibrio");
    Object& sobj = scene.object(sid);
    sobj.collidable = true;
    sobj.anchorAtPivot = true;

    auto addConePart = [&](const std::string& pName, float y, float rotX, float r, float halfH, const glm::vec3& col) {
        const std::size_t pid = scene.addPart(sid, coneGeometry, pName);
        auto& inst = sobj.instances[pid];
        inst.setTRS(glm::vec3(0.0f, y, 0.0f), glm::vec3(rotX, 0.0f, 0.0f), glm::vec3(r, halfH, r));
        inst.material.diffuseColor = col;
        inst.material.specularColor = glm::vec3(0.95f);
        inst.material.shininess = 96.0f;
        inst.material.shadingMode = 2;
    };

    addConePart("Cono1_Giu", 0.30f, 180.0f, 0.42f, 0.28f, glm::vec3(0.78f, 0.80f, 0.84f));
    addConePart("Cono2_Su",  0.86f,   0.0f, 0.36f, 0.28f, glm::vec3(0.84f, 0.86f, 0.90f));
    addConePart("Cono3_Giu", 1.42f, 180.0f, 0.30f, 0.28f, glm::vec3(0.78f, 0.80f, 0.84f));
    addConePart("Cono4_Su",  1.98f,   0.0f, 0.24f, 0.28f, glm::vec3(0.88f, 0.90f, 0.94f));
    sobj.setTRS(basePos);
    return sid;
}

std::size_t MuseumSculptures::creaTotemCubi(Scene& scene, const std::array<std::size_t, 7>& geometryIds, const glm::vec3& basePos) {
    const std::size_t sid = scene.addObject("Scultura_TotemCubi");
    Object& sobj = scene.object(sid);
    sobj.collidable = true;
    sobj.anchorAtPivot = true;

    auto addPart = [&](std::size_t geom, const std::string& pName, const glm::vec3& p, const glm::vec3& r, const glm::vec3& s, const glm::vec3& col) {
        const std::size_t pid = scene.addPart(sid, geom, pName);
        auto& inst = sobj.instances[pid];
        inst.setTRS(p, r, s);
        inst.material.diffuseColor = col;
        inst.material.specularColor = glm::vec3(0.65f, 0.48f, 0.32f);
        inst.material.shininess = 42.0f;
        inst.material.shadingMode = 2;
    };

    addPart(geometryIds[4], "GiuntoBase", glm::vec3(0.0f, 0.12f, 0.0f), glm::vec3(90.0f, 0.0f, 0.0f), glm::vec3(0.28f, 0.28f, 0.22f), glm::vec3(0.82f, 0.80f, 0.76f));
    addPart(geometryIds[0], "CuboInferiore", glm::vec3(0.0f, 0.62f, 0.0f), glm::vec3(35.0f, 25.0f, 45.0f), glm::vec3(0.32f), glm::vec3(0.55f, 0.28f, 0.14f));
    addPart(geometryIds[3], "GiuntoCentro", glm::vec3(0.0f, 1.15f, 0.0f), glm::vec3(0.0f), glm::vec3(0.16f), glm::vec3(0.82f, 0.80f, 0.76f));
    addPart(geometryIds[0], "CuboSuperiore", glm::vec3(0.0f, 1.68f, 0.0f), glm::vec3(-30.0f, 40.0f, 45.0f), glm::vec3(0.28f), glm::vec3(0.62f, 0.34f, 0.18f));
    sobj.setTRS(basePos);
    return sid;
}

std::size_t MuseumSculptures::creaMonoliteCubista(Scene& scene, std::size_t cubeGeometry, const glm::vec3& basePos) {
    const std::size_t sid = scene.addObject("Scultura_MonoliteCubista");
    Object& sobj = scene.object(sid);
    sobj.collidable = true;
    sobj.anchorAtPivot = true;

    auto addBlock = [&](const std::string& pName, const glm::vec3& p, const glm::vec3& s, const glm::vec3& col) {
        const std::size_t pid = scene.addPart(sid, cubeGeometry, pName);
        auto& inst = sobj.instances[pid];
        inst.setTRS(p, glm::vec3(0.0f), s);
        inst.material.diffuseColor = col;
        inst.material.specularColor = glm::vec3(0.35f);
        inst.material.shininess = 24.0f;
        inst.material.shadingMode = 0; // Flat shading per evidenziare gli spigoli
    };

    addBlock("Blocco1", glm::vec3( 0.00f, 0.25f,  0.00f), glm::vec3(0.45f, 0.25f, 0.35f), glm::vec3(0.90f, 0.90f, 0.88f));
    addBlock("Blocco2", glm::vec3(-0.14f, 0.72f,  0.06f), glm::vec3(0.28f, 0.32f, 0.26f), glm::vec3(0.26f, 0.28f, 0.32f));
    addBlock("Blocco3", glm::vec3( 0.18f, 0.92f, -0.05f), glm::vec3(0.24f, 0.38f, 0.24f), glm::vec3(0.82f, 0.82f, 0.80f));
    addBlock("Blocco4", glm::vec3(-0.04f, 1.45f,  0.00f), glm::vec3(0.34f, 0.22f, 0.28f), glm::vec3(0.75f, 0.75f, 0.73f));
    addBlock("Blocco5", glm::vec3( 0.10f, 1.85f,  0.05f), glm::vec3(0.18f, 0.26f, 0.18f), glm::vec3(0.22f, 0.24f, 0.28f));
    sobj.setTRS(basePos);
    return sid;
}

std::size_t MuseumSculptures::creaSferaInGabbia(Scene& scene, const std::array<std::size_t, 7>& geometryIds, const glm::vec3& basePos) {
    const std::size_t sid = scene.addObject("Scultura_SferaInGabbia");
    Object& sobj = scene.object(sid);
    sobj.collidable = true;
    sobj.anchorAtPivot = true;

    const std::size_t coreId = scene.addPart(sid, geometryIds[3], "SferaLuminosa");
    auto& core = sobj.instances[coreId];
    core.setTRS(glm::vec3(0.0f, 1.05f, 0.0f), glm::vec3(0.0f), glm::vec3(0.34f));
    core.material.diffuseColor = glm::vec3(1.0f, 0.92f, 0.65f);
    core.material.lighting = false;

    for (int i = 0; i < 6; ++i) {
        const float ang = glm::radians(i * 60.0f);
        const float r = 0.44f;
        const std::size_t barId = scene.addPart(sid, geometryIds[5], "Asta_" + std::to_string(i));
        auto& bar = sobj.instances[barId];
        bar.setTRS(glm::vec3(r * std::cos(ang), 0.95f, r * std::sin(ang)), glm::vec3(0.0f), glm::vec3(0.03f, 0.95f, 0.03f));
        bar.material.diffuseColor = glm::vec3(0.85f, 0.68f, 0.22f);
        bar.material.specularColor = glm::vec3(0.95f, 0.85f, 0.45f);
        bar.material.shininess = 80.0f;
        bar.material.shadingMode = 2;
    }

    const std::size_t ringId = scene.addPart(sid, geometryIds[4], "Anello");
    auto& ring = sobj.instances[ringId];
    ring.setTRS(glm::vec3(0.0f, 1.55f, 0.0f), glm::vec3(90.0f, 0.0f, 0.0f), glm::vec3(0.45f, 0.45f, 0.16f));
    ring.material.diffuseColor = glm::vec3(0.85f, 0.68f, 0.22f);
    ring.material.specularColor = glm::vec3(0.95f, 0.85f, 0.45f);
    ring.material.shininess = 80.0f;
    ring.material.shadingMode = 2;

    sobj.setTRS(basePos);
    return sid;
}
