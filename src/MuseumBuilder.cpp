// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: MuseumBuilder.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa la costruzione delle 3 sale del museo: pavimento esteso con
//      tiling UV, muri perimetrali e divisori con AABB collidable, porta
//      d'ingresso, piedistalli, panchina, quadri con texture e opere .obj/.mtl.
//    - Posiziona le sculture procedurali delegate a MuseumSculptures.
// 2. A CHI È COLLEGATA:
//    - Usa Scene (addObject, addPart), ObjLoader::loadInto(), TextureLibrary
//      e MuseumSculptures; è richiamata da GeneraAmbiente::creaMuseo().
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Materiali, UV tiling (uvTiling) su superfici ampie e flag collidable
//      per abilitare le collisioni sfera-AABB della camera su pareti e opere.
// ============================================================================
#include "MuseumBuilder.h"
#include "MuseumSculptures.h"
#include "Scene.h"
#include "TextureLibrary.h"
#include "ObjLoader.h"

#include <glm/glm.hpp>
#include <exception>
#include <string>

void MuseumBuilder::build(
    Scene& scene,
    TextureLibrary& textures,
    const std::array<std::size_t, 7>& geometryIds)
{
    const std::size_t cubeGeometry  = geometryIds[0];
    const std::size_t planeGeometry = geometryIds[1];

    auto tryTex = [&](const std::string& path) -> std::shared_ptr<Texture2D> {
        try {
            return textures.load(path);
        } catch (const std::exception&) {
            return nullptr;
        }
    };

    const auto texFloor = tryTex("textures/grey-cement.jpg");
    const auto texBrick = tryTex("textures/muromattoni.jpg");

    auto addBox = [&](const std::string& name,
                      const glm::vec3& pos,
                      const glm::vec3& scale,
                      const glm::vec3& color,
                      const std::shared_ptr<Texture2D>& tex,
                      const glm::vec2& tiling,
                      bool collidable,
                      bool excludeAutoFit = true) -> std::size_t {
        const std::size_t id = scene.addObject(name);
        Object& obj = scene.object(id);
        obj.collidable = collidable;
        obj.excludeFromAutoFit = excludeAutoFit;
        const std::size_t partId = scene.addPart(id, cubeGeometry, name);
        Instance& inst = obj.instances[partId];
        inst.setTRS(pos, glm::vec3(0.0f), scale);
        inst.useUniformColor = false;
        inst.material.lighting = true;
        inst.material.shadingMode = 2;
        inst.material.diffuseColor = color;
        inst.material.specularColor = glm::vec3(0.18f);
        inst.material.shininess = 16.0f;
        if (tex) {
            inst.material.diffuseTexture = tex;
            inst.material.useTexture = true;
            inst.material.uvTiling = tiling;
        }
        return id;
    };

    auto addPedestal = [&](const std::string& name, float x, float z,
                           float halfW = 0.75f, float height = 1.0f, float halfD = 0.75f) -> float {
        const std::size_t id = scene.addObject(name);
        Object& obj = scene.object(id);
        obj.collidable = true;
        obj.anchorAtPivot = true;

        const std::size_t pBase = scene.addPart(id, cubeGeometry, "Base");
        auto& b = obj.instances[pBase];
        b.setTRS(glm::vec3(0.0f, 0.08f, 0.0f), glm::vec3(0.0f), glm::vec3(halfW * 1.08f, 0.08f, halfD * 1.08f));
        b.material.diffuseColor = glm::vec3(0.22f, 0.22f, 0.24f);
        b.material.specularColor = glm::vec3(0.30f);
        b.material.shininess = 24.0f;
        b.material.shadingMode = 2;

        // Termina esattamente sotto il Piano (y = height - 0.08) per evitare z-fighting.
        const float bodyH = height - 0.24f;
        const std::size_t pBody = scene.addPart(id, cubeGeometry, "Colonna");
        auto& c = obj.instances[pBody];
        c.setTRS(glm::vec3(0.0f, 0.16f + bodyH * 0.5f, 0.0f), glm::vec3(0.0f), glm::vec3(halfW, bodyH * 0.5f, halfD));
        c.material.diffuseColor = glm::vec3(0.84f, 0.82f, 0.78f);
        c.material.specularColor = glm::vec3(0.45f);
        c.material.shininess = 48.0f;
        c.material.shadingMode = 2;

        const std::size_t pTop = scene.addPart(id, cubeGeometry, "Piano");
        auto& t = obj.instances[pTop];
        t.setTRS(glm::vec3(0.0f, height - 0.04f, 0.0f), glm::vec3(0.0f), glm::vec3(halfW * 1.05f, 0.04f, halfD * 1.05f));
        t.material.diffuseColor = glm::vec3(0.28f, 0.26f, 0.24f);
        t.material.specularColor = glm::vec3(0.35f);
        t.material.shininess = 32.0f;
        t.material.shadingMode = 2;

        obj.setTRS(glm::vec3(x, 0.0f, z));
        return height;
    };

    auto addPainting = [&](const std::string& name, const glm::vec3& pos, float rotY,
                           float width, float height, const std::string& texPath) {
        const std::size_t id = scene.addObject(name);
        Object& obj = scene.object(id);
        obj.anchorAtPivot = true;

        const float hw = width * 0.5f;
        const float hh = height * 0.5f;
        const float border = 0.08f;

        auto addBar = [&](const std::string& partName, const glm::vec3& p, const glm::vec3& s) {
            const std::size_t pid = scene.addPart(id, cubeGeometry, partName);
            auto& inst = obj.instances[pid];
            inst.setTRS(p, glm::vec3(0.0f), s);
            inst.material.diffuseColor = glm::vec3(0.38f, 0.24f, 0.12f);
            inst.material.specularColor = glm::vec3(0.45f);
            inst.material.shininess = 40.0f;
            inst.material.shadingMode = 2;
        };
        addBar("CorniceSopra",    glm::vec3(0.0f,  hh + border * 0.5f, 0.0f), glm::vec3(hw + border, border * 0.5f, 0.05f));
        addBar("CorniceSotto",    glm::vec3(0.0f, -hh - border * 0.5f, 0.0f), glm::vec3(hw + border, border * 0.5f, 0.05f));
        addBar("CorniceSinistra", glm::vec3(-hw - border * 0.5f, 0.0f, 0.0f), glm::vec3(border * 0.5f, hh, 0.05f));
        addBar("CorniceDestra",   glm::vec3( hw + border * 0.5f, 0.0f, 0.0f), glm::vec3(border * 0.5f, hh, 0.05f));

        const std::size_t canvasId = scene.addPart(id, planeGeometry, "Tela");
        auto& canvas = obj.instances[canvasId];
        canvas.setTRS(glm::vec3(0.0f, 0.0f, 0.02f), glm::vec3(90.0f, 0.0f, 0.0f), glm::vec3(width, 1.0f, height));
        canvas.material.diffuseColor = glm::vec3(1.0f);
        canvas.material.specularColor = glm::vec3(0.10f);
        canvas.material.shininess = 8.0f;
        canvas.material.shadingMode = 2;
        if (const auto tex = tryTex(texPath)) {
            canvas.material.diffuseTexture = tex;
            canvas.material.useTexture = true;
        }

        obj.setTRS(pos, glm::vec3(0.0f, rotY, 0.0f));
    };

    // lambda helper che evita di duplicare codice 
    // ad ogni caricamento di un modello .obj nel museo
    auto placeObj = [&](const std::string& path, const glm::vec3& pos,
                        float rotY, float scale, bool collidable = true) {
        // salva quanti oggetti nella scena prima del caricamento
        const std::size_t before = scene.objectCount();
        try {
            // true finale indica la normalizzazione automatica
            ObjLoader::loadInto(scene, textures, path, true);
            if (scene.objectCount() > before) {
                Object& obj = scene.object(before);
                obj.setTRS(pos, glm::vec3(0.0f, rotY, 0.0f), glm::vec3(scale));
                obj.collidable = collidable;
            }
        } catch (const std::exception&) {
        }
    };

    // Helper condiviso: crea un piedistallo con addPedestal() e vi posiziona sopra il modello .obj.
    auto placeOnPedestal = [&](const std::string& pedName, float x, float z,
                               float hw, float height, float hd,
                               const std::string& objPath, float yOff,
                               float rotY, float scale) {
        // Crea il piedistallo alle coordinate (x, z) e ottiene la sua altezza superiore `h`.
        const float h = addPedestal(pedName, x, z, hw, height, hd);
        // Carica e posiziona il modello .obj esattamente sopra il piano del piedistallo (`h + yOff`).
        placeObj(objPath, glm::vec3(x, h + yOff, z), rotY, scale, true);
    };

    // ========================================================================
    // 1. STRUTTURA DI FONDO DEL MUSEO (Pavimento con Tiling + Muri + Porta)
    // ========================================================================
    // Terreno/asfalto esterno esteso fino al far plane (500x500 m, raggio 250 m = far della camera) così sotto non c'è mai il vuoto.
    // Centro a y = -0.24f con semi-altezza 0.05f -> faccia superiore a y = -0.19f (esattamente sotto MarciapiedeEsterno, niente z-fighting).
    addBox("TerrenoEsterno", glm::vec3(0.0f, -0.24f, 0.0f), glm::vec3(250.0f, 0.05f, 250.0f),
           // Grigio scuro con texture cemento a quadrati (tiling UV 100x100), collidabile ed escluso dall'auto-fit F5.
           glm::vec3(0.42f, 0.43f, 0.44f), texFloor, glm::vec2(100.0f, 100.0f), true, true);
    // Marciapiede esterno in pietra chiara (55x31 m: sporge di 3.5 m attorno al museo, rialzato di 16 cm sull'asfalto).
    // Centro a y = -0.11f con semi-altezza 0.08f -> appoggia a y = -0.19f su TerrenoEsterno e arriva a y = -0.03f.
    addBox("MarciapiedeEsterno", glm::vec3(0.0f, -0.11f, 0.0f), glm::vec3(27.5f, 0.08f, 15.5f),
           // Pietra chiara/travertino a tinta unita per staccare nettamente dall'asfalto scuro e dal cemento interno.
           glm::vec3(0.76f, 0.73f, 0.68f), nullptr, glm::vec2(1.0f), true, true);
    // Gradino/soglia d'ingresso davanti alla porta Sud (x = -16.0, z = 12.65), largo 3.70 m e profondo 0.90 m.
    // Centro a y = -0.0175f con semi-altezza 0.0125f -> appoggia sul marciapiede (-0.03f) e arriva a filo pavimento (-0.005f).
    addBox("GradinoPorta", glm::vec3(-16.0f, -0.0175f, 12.65f), glm::vec3(1.85f, 0.0125f, 0.45f),
           // Pietra scura a tinta unita senza texture, non collidabile per salire/scendere dal varco in modo fluido.
           glm::vec3(0.42f, 0.40f, 0.37f), nullptr, glm::vec2(1.0f), false);
    // Pavimento interno del museo (48x24 m): cima a y = -0.005f per evitare z-fighting con le basi poggiate a y = 0.
    addBox("PavimentoMuseo", glm::vec3(0.0f, -0.055f, 0.0f), glm::vec3(24.0f, 0.05f, 12.0f),
           // Tinta chiara neutra, texture cemento con tiling UV 12x6, collidabile.
           glm::vec3(0.92f), texFloor, glm::vec2(12.0f, 6.0f), true);

    // Pareti perimetrali e stipiti porta estesi fino a y = -0.03f così poggiano a filo su SagratoEsterno senza fessure.
    addBox("PareteNord", glm::vec3(0.0f, 2.985f, -12.0f), glm::vec3(24.0f, 3.015f, 0.3f), glm::vec3(0.95f), texBrick, glm::vec2(12.0f, 3.0f), true);
    addBox("PareteSud_Ovest", glm::vec3(-20.75f, 2.985f, 12.0f), glm::vec3(3.25f, 3.015f, 0.3f), glm::vec3(0.95f), texBrick, glm::vec2(2.0f, 3.0f), true);
    addBox("PareteSud_Est", glm::vec3(4.75f, 2.985f, 12.0f), glm::vec3(19.25f, 3.015f, 0.3f), glm::vec3(0.95f), texBrick, glm::vec2(10.0f, 3.0f), true);
    addBox("PareteSud_SopraPorta", glm::vec3(-16.0f, 4.8f, 12.0f), glm::vec3(1.5f, 1.2f, 0.3f), glm::vec3(0.95f), texBrick, glm::vec2(1.0f, 1.0f), true);
    addBox("Porta_StipiteSx", glm::vec3(-17.42f, 1.785f, 12.0f), glm::vec3(0.10f, 1.815f, 0.36f), glm::vec3(0.32f, 0.20f, 0.10f), nullptr, glm::vec2(1.0f), true);
    addBox("Porta_StipiteDx", glm::vec3(-14.58f, 1.785f, 12.0f), glm::vec3(0.10f, 1.815f, 0.36f), glm::vec3(0.32f, 0.20f, 0.10f), nullptr, glm::vec2(1.0f), true);
    addBox("Porta_Architrave", glm::vec3(-16.0f, 3.68f, 12.0f), glm::vec3(1.52f, 0.12f, 0.36f), glm::vec3(0.32f, 0.20f, 0.10f), nullptr, glm::vec2(1.0f), true);
    addBox("PareteOvest", glm::vec3(-24.0f, 2.985f, 0.0f), glm::vec3(0.3f, 3.015f, 12.0f), glm::vec3(0.95f), texBrick, glm::vec2(6.0f, 3.0f), true);
    addBox("PareteEst", glm::vec3(24.0f, 2.985f, 0.0f), glm::vec3(0.3f, 3.015f, 12.0f), glm::vec3(0.95f), texBrick, glm::vec2(6.0f, 3.0f), true);

    // ========================================================================
    // 2. MURI DIVISORI TEMPORANEI TRA LE 3 SALE (bassi, facilmente rimovibili)
    // ========================================================================
    // TEMPORANEO: muretti divisori bassi (h = 1.1m) con ampio passaggio centrale (z in [-3.5, +3.5]).
    addBox("DivisorioTemp_Sala1_2_Nord", glm::vec3(-8.0f, 0.55f, -7.75f), glm::vec3(0.18f, 0.55f, 4.25f), glm::vec3(0.75f, 0.72f, 0.68f), nullptr, glm::vec2(1.0f), true);
    addBox("DivisorioTemp_Sala1_2_Sud", glm::vec3(-8.0f, 0.55f, 7.75f), glm::vec3(0.18f, 0.55f, 4.25f), glm::vec3(0.75f, 0.72f, 0.68f), nullptr, glm::vec2(1.0f), true);
    addBox("DivisorioTemp_Sala2_3_Nord", glm::vec3(8.0f, 0.55f, -7.75f), glm::vec3(0.18f, 0.55f, 4.25f), glm::vec3(0.75f, 0.72f, 0.68f), nullptr, glm::vec2(1.0f), true);
    addBox("DivisorioTemp_Sala2_3_Sud", glm::vec3(8.0f, 0.55f, 7.75f), glm::vec3(0.18f, 0.55f, 4.25f), glm::vec3(0.75f, 0.72f, 0.68f), nullptr, glm::vec2(1.0f), true);

    // ========================================================================
    // 3. SALA 1 (OVEST, x in [-24, -8]) - STORIA NATURALE & ACCOGLIENZA
    // ========================================================================
    placeObj("models/sketchfab/meeting-table/meeting 2.obj", glm::vec3(-20.5f, 0.55f, 8.5f), 0.0f, 1.40f, true);
    placeObj("models/sketchfab/side_chair/side_chair.obj", glm::vec3(-20.5f, 0.50f, 10.2f), 180.0f, 0.55f, true);
    placeObj("models/polypizza/cardboard_boxes/polypizza_zt2wlyypml.obj", glm::vec3(-22.5f, 0.50f, 9.5f), 25.0f, 0.65f, true);

    placeOnPedestal("Piedistallo_Triceratopo", -19.0f, -4.5f, 0.95f, 1.00f, 0.95f, "models/smithsonian/triceratops/Triceratops_horridus_Marsh_1889-150k.obj", 0.75f, 30.0f, 0.95f);
    placeOnPedestal("Piedistallo_Raptor", -13.0f, -4.5f, 0.85f, 1.00f, 0.85f, "models/base/raptor_01/raptor_01.obj", 0.75f, -30.0f, 0.95f);
    placeOnPedestal("Piedistallo_Granchio", -19.0f, 4.2f, 0.70f, 1.05f, 0.70f, "models/smithsonian/potamon/Potamon_-Acanthothelphusa-_niloticum-150k.obj", 0.45f, 15.0f, 0.65f);
    placeOnPedestal("Piedistallo_Madrepora", -13.0f, 4.2f, 0.70f, 1.05f, 0.70f, "models/smithsonian/madrepora_turgida/madrepora_turgida-150k.obj", 0.55f, -20.0f, 0.70f);

    addPainting("Quadro_Mare", glm::vec3(-16.0f, 2.8f, -11.65f), 0.0f, 3.2f, 2.2f, "textures/texture_mare.jpg");
    addPainting("Quadro_Bandiera", glm::vec3(-23.65f, 2.8f, 0.0f), 90.0f, 2.6f, 1.8f, "textures/bandiera_italiana.jpg");

    // ========================================================================
    // 4. SALA 2 (CENTRO, x in [-8, +8]) - RITRATTI STORICI & ARTE ORIENTALE
    // ========================================================================
    placeOnPedestal("Piedistallo_HelenKeller", -4.5f, -7.8f, 0.70f, 1.15f, 0.70f, "models/smithsonian/helen_keller/HK_NPG_75_16-150k.obj", 0.70f, 0.0f, 0.75f);
    placeOnPedestal("Piedistallo_Capitello", 0.0f, -7.8f, 0.70f, 1.05f, 0.70f, "models/sketchfab/auzon_chapiteau_1/auzon_chapiteau_1.obj", 0.65f, 0.0f, 0.70f);
    placeOnPedestal("Piedistallo_Lincoln", 4.5f, -7.8f, 0.70f, 1.15f, 0.70f, "models/smithsonian/abraham_lincoln/abraham-lincoln-mills-life-mask-150k.obj", 0.70f, 0.0f, 0.75f);

    placeOnPedestal("Piedistallo_Buddha", -4.5f, 7.8f, 0.75f, 1.10f, 0.75f, "models/smithsonian/cosmic_buddha/cosmic-buddha-laser-scan-150k.obj", 0.85f, 180.0f, 0.90f);
    placeOnPedestal("Piedistallo_ElefanteZun", 0.0f, 7.8f, 0.75f, 1.10f, 0.75f, "models/smithsonian/elephant_zun/elephant_zun-150k.obj", 0.60f, 180.0f, 0.75f);
    placeOnPedestal("Piedistallo_Vaso", 4.5f, 7.8f, 0.70f, 1.10f, 0.70f, "models/smithsonian/f1980_194/f1980_194-150k.obj", 0.75f, 180.0f, 0.80f);

    addBox("PanchinaSala2", glm::vec3(0.0f, 0.25f, 0.0f), glm::vec3(1.6f, 0.25f, 0.55f),
           glm::vec3(0.45f, 0.28f, 0.14f), nullptr, glm::vec2(1.0f), true, false);
    addPainting("Quadro_NotteOro", glm::vec3(-3.0f, 2.8f, -11.65f), 0.0f, 3.0f, 2.1f, "textures/quadro_notte_oro.jpg");
    addPainting("Quadro_Mondrian", glm::vec3(3.0f, 2.8f, -11.65f), 0.0f, 3.0f, 2.1f, "textures/quadro_mondrian.png");

    // ========================================================================
    // 5. SALA 3 (EST, x in [+8, +24]) - ARTE MODERNA & SCULTURE PROCEDURALI
    // ========================================================================
    placeOnPedestal("Piedistallo_Hug", 12.0f, -7.8f, 0.75f, 1.05f, 0.75f, "models/sketchfab/hug-sculpture-photoscan/hug.obj", 0.75f, 0.0f, 0.80f);
    placeOnPedestal("Piedistallo_Figure8", 19.5f, -7.8f, 0.75f, 1.05f, 0.75f, "models/sketchfab/figure_8_sculpture/figure_8_sculpture.obj", 0.75f, -25.0f, 0.80f);
    placeOnPedestal("Piedistallo_Abstract", 12.0f, 7.8f, 0.75f, 1.05f, 0.75f, "models/sketchfab/abstract_sculpture/abstract_sculpture.obj", 0.75f, 180.0f, 0.80f);
    placeOnPedestal("Piedistallo_Mandelbox", 19.5f, 7.8f, 0.75f, 1.05f, 0.75f, "models/sketchfab/mandelbox_core_1_3__procedural_3d_fractal/mandelbox_core_1_3__procedural_3d_fractal.obj", 0.75f, 145.0f, 0.80f);
    placeOnPedestal("Piedistallo_SpiralCube", 21.5f, 0.0f, 0.75f, 1.05f, 0.75f, "models/sketchfab/coffetable-sculpture/SpiralCube_2b.obj", 0.70f, -90.0f, 0.75f);

    // 4 sculture procedurali su piedistallo al centro della Sala 3 (via MuseumSculptures).
    {
        const float h = addPedestal("Piedistallo_ConiEquilibrio", 13.5f, -2.5f, 0.70f, 0.90f, 0.70f);
        MuseumSculptures::creaConiInEquilibrio(scene, geometryIds[6], glm::vec3(13.5f, h, -2.5f));
    }
    {
        const float h = addPedestal("Piedistallo_TotemCubi", 13.5f, 2.5f, 0.70f, 0.90f, 0.70f);
        MuseumSculptures::creaTotemCubi(scene, geometryIds, glm::vec3(13.5f, h, 2.5f));
    }
    {
        const float h = addPedestal("Piedistallo_Monolite", 17.5f, -2.5f, 0.70f, 0.90f, 0.70f);
        MuseumSculptures::creaMonoliteCubista(scene, cubeGeometry, glm::vec3(17.5f, h, -2.5f));
    }
    {
        const float h = addPedestal("Piedistallo_SferaGabbia", 17.5f, 2.5f, 0.70f, 0.90f, 0.70f);
        MuseumSculptures::creaSferaInGabbia(scene, geometryIds, glm::vec3(17.5f, h, 2.5f));
    }

    addPainting("Quadro_Topolino", glm::vec3( 16.0f, 2.8f, -11.65f),   0.0f, 2.4f, 2.4f, "textures/topolino.jpg");
    addPainting("Quadro_Steve",    glm::vec3( 23.65f, 2.8f,  0.0f),  -90.0f, 2.4f, 2.4f, "textures/steve.jpg");

    // Lampioni CC0 posizionati sotto Luce 1 (-4.0, 5.5, 0.0) e Luce 2 (10.0, 5.5, 0.0).
    placeObj("models/vari/street_lamp/street_lamp.obj", glm::vec3(-4.0f, 2.75f, 0.0f), 0.0f, 2.75f, true);
    placeObj("models/vari/street_lamp/street_lamp.obj", glm::vec3(10.0f, 2.75f, 0.0f), 0.0f, 2.75f, true);

    // === SOFFITTO IN VETRO SEMITRASPARE A MATTONELLE ===
    // Carica la texture procedurale a riquadri di vetro (bordi scuri + pannello azzurro).
    const auto texGlass = tryTex("textures/vetro_mattonelle.png");
    // Crea il piano superiore trasparente a y = 6.02 (disegnato per ultimo per il blending alpha sopra gli oggetti opachi).
    const std::size_t glassId = addBox("SoffittoVetro", glm::vec3(0.0f, 6.02f, 0.0f), glm::vec3(24.0f, 0.03f, 12.0f),
                                       glm::vec3(0.85f, 0.94f, 1.0f), texGlass ? texGlass : texFloor, glm::vec2(24.0f, 12.0f), false);
    // Recupera il materiale del soffitto per configurare trasparenza e riflessi speculari da vetro.
    auto& glassMat = scene.object(glassId).instances[0].material;
    // Imposta l'opacità al 34% così la vetrata resta semitrasparente lasciando vedere la Skybox.
    glassMat.opacity = 0.34f;
    // Riflesso speculare molto alto per simulare la superficie lucida del vetro.
    glassMat.specularColor = glm::vec3(0.95f);
    // Esponente shininess alto per riflessi netti sul vetro.
    glassMat.shininess = 96.0f;
}
