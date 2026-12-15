# Checklist Ufficiale di Consegna — Progetto 02 Computer Graphics

Verifica completa di **tutti i requisiti della consegna ufficiale**, con il riferimento esatto ai file/righe nel codice, lo stato finale e come dimostrarli dal vivo.

> **Esito verifica globale:** **TUTTI I PUNTI OBBLIGATORI SONO COMPLETATI.**  
> **Verifica percorsi assoluti:** eseguito controllo su `include/`, `src/`, `shaders/`, `CMakeLists.txt` → **0 percorsi assoluti** (tutti i percorsi sono relativi a `shaders/`, `models/`, `textures/`).  
> **Librerie esterne:** solo **Assimp** (oltre a GLAD, GLFW, GLM, Dear ImGui, `stb_image` già incluse in `dependencies_GL_GLFW/`), tutte documentate in [README.md](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/README.md).

---

## §1. Ambiente percorribile e organizzazione della scena
- **Pavimento e ostacoli fisici:** `MarciapiedeEsterno` + `GradinoPorta` + `PavimentoMuseo` + muri perimetrali + porta + divisori bassi + panchina + piedistalli + sculture ([MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp)).
- **Soffitto in vetro semitrasparente a mattonelle (`SoffittoVetro`):** copertura completa a `y = 6.02` con texture `textures/vetro_mattonelle.png`, `opacity = 0.34`, alpha blending in `Renderer.cpp` e collisioni bidirezionali da sopra e da sotto attivabili/disattivabili da GUI (`Collisione soffitto`).
- **Più oggetti `.obj + .mtl`:** caricati tramite `ObjLoader::loadInto()` (Assimp) nelle 3 sale (Smithsonian, Sketchfab, PolyPizza, `models/base/raptor_01/`).
- **Almeno 1 oggetto composto da più parti:** piedistalli (3 `Instance`), quadri con cornice (5 `Instance`), e tutte le 4 sculture procedurali in [MuseumSculptures.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumSculptures.cpp).
- **Uso di `Geometry` / `Instance` (`Scene`):** grafo a 2 livelli `Object → Instance` su `Geometry` condivise in VRAM ([Scene.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Scene.h), [Scene.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Scene.cpp)).

## §2. Telecamera e navigazione
- **Modalità `F6` (Free Look FPS):** rotazione libera col mouse + movimento sul pavimento ([InputController.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/InputController.cpp)).
- **Movimento indipendente dal framerate (`dt`) + `WASD/QE`:** tutti gli spostamenti in `InputController.cpp` moltiplicano velocità per `dt`.
- **Proiezione prospettica (§2.4):** `Camera::projection(aspect)` usa `glm::perspective` con resize automatico in `ViewportManager` ([Camera.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Camera.cpp), [ViewportManager.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/ViewportManager.cpp)).
- **Altezza osservatore:** ingresso iniziale a `y = 2.2` ([main.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/main.cpp#L134)), pavimento vincolato a `y >= 0.55` in [InputController.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/InputController.cpp).

## §3. Collisioni (§3.3, §3.4)
- **AABB dinamiche degli ostacoli:** `Scene::collidableAABBs()` trasforma gli 8 vertici locali di ogni parte visibile e `collidable` tramite `worldMatrix()` ([Scene.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Scene.cpp)).
- **Camera con volume (Sfera `r = 0.45`):** `Scene::resolveSphereCollision()` calcola `q = clamp(p', bmin, bmax)` e se `‖p' - q‖² < r²` respinge lungo la normale su **2 iterazioni** (scorrimento fluido lungo pareti e spigoli).
- **Attivabile/disattivabile da GUI:** checkbox `Collisioni camera` + `Collisione soffitto` (che attiva/disattiva `SoffittoVetro.collidable` da sopra e da sotto) in [GuiLayer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/GuiLayer.cpp).

## §4. Illuminazione (due sorgenti), Materiali e Texture
- **Due sorgenti luminose:** `uLightPosition` (gialla, `(-4, 5.5, 0)`) e `uLightPosition2` (ciano, `(10, 5.5, 0)`, sopra al lampioncino `models/vari/street_lamp/street_lamp.obj` così è subito individuabile) in [main.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/main.cpp#L142-L143), [MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp), [Renderer.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Renderer.h), [Renderer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Renderer.cpp).
- **Ambientale + Diffuso + Speculare:** implementati in `evalLight()` in [objects.vert](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/objects.vert) e [objects.frag](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/objects.frag).
- **Phong vs Blinn–Phong:** selezionabili da GUI tramite `Modello Speculare` (`uSpecularModel`: `0 = Phong R·V`, `1 = Blinn–Phong N·H`).
- **Materiali e Texture:** `Material.h` + `Texture2D` + `TextureLibrary`.

## §5. Shading & Normal Matrix
- **Vertex e Fragment Shader:** [objects.vert](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/objects.vert) e [objects.frag](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/objects.frag).
- **Flat (`0`), Gouraud (`1`), Phong (`2`):** selezionabili per ogni parte dalla GUI (`Shading / Shader` → `uShadingMode`).
- **Normal Matrix (scale non uniformi):** `mat3 normalMatrix = transpose(inverse(mat3(uModel)));` in `objects.vert`.

## §6. Texture 2D e Cubemapping
- **Texture 2D + `uUvTiling`:** campionamento `texture(uDiffuseTexture, vUV * uUvTiling)` con `GL_REPEAT` e mipmap.
- **Skybox Cubemap:** [Skybox.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Skybox.h), [skybox.vert](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/skybox.vert), [skybox.frag](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/skybox.frag) con `mat4(mat3(view))` e `GL_LEQUAL`, più selettore e tasto **`Cambia sfondo`** in GUI.

## §7. Controlli e Robustezza
- **Comandi documentati a schermo + README:** riquadro riepilogo in fondo alla tab `Scena` di `GuiLayer.cpp` + [README.md](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/README.md).
- **Controlli GUI richiesti:**
  - `Shading / Shader` (`Flat`, `Gouraud`, `Phong`) in [GuiLayer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/GuiLayer.cpp#L383-L384)
  - `Modello Speculare` (`Phong`, `Blinn-Phong`) in [GuiLayer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/GuiLayer.cpp#L386-L387)
  - **3 controlli distinti X, Y, Z per Luce 2** in [GuiLayer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/GuiLayer.cpp)
  - **Attivazione/disattivazione Illuminazione e Texture:** `ImGui::Checkbox("Illuminazione", &m.lighting)` (riga 382) e `ImGui::Checkbox("Usa texture", &m.useTexture)` (riga 397) in `GuiLayer.cpp`
- **Gestione errori caricamento senza crash:** `try/catch` in `MuseumBuilder.cpp`, `ObjLoader.cpp`, `GuiLayer.cpp`; `fallbackTexture_` 1×1 bianca in `Renderer.cpp`; facce fallback in `Skybox.h`.
- **Chiusura regolare e ripristino stato iniziale:** `ESC`/chiusura finestra GLFW, `Reset visita` (camera) e `Ripristina scena` (snapshot completo).

---

## §8. Le 10 Verifiche Richieste alla Dimostrazione Finale

1. **Navigazione fluida + rotazione indipendente dal movimento:** attiva `F6`, muovi il mouse (ruoti lo sguardo anche da fermo) e usa `WASD+QE`.
2. **Impossibilità di attraversare parete e oggetto d'arredo:** in `F6`, prova a camminare contro una parete in mattoni o un piedistallo → la camera si ferma/scivola; disattivando `Collisioni camera` (o `Collisione soffitto`) verifichi la differenza.
3. **Corretto movimento quando urta un ostacolo e quando se ne allontana:**
   - *Cosa significa:* quando urti un muro non compenetri e non ti incastri (scivoli lateralmente grazie alle 2 iterazioni); appena premi `S` o ti giri allontanandoti dall'ostacolo, la camera si stacca subito in modo fluido senza "effetto calamita" o scatti.
4. **Oggetto composto da parti con trasformazioni e materiali distinti:** seleziona un piedistallo (`Base`/`Colonna`/`Piano`), un quadro (`Cornice*`/`Tela`) o una scultura della Sala 3 (`Scultura_TotemCubi` / `Scultura_SferaInGabbia`) e mostra le sotto-parti in ImGui (`Parti dell'oggetto`).
5. **Variazione visibile tra Flat, Gouraud e Phong:** aggiungi o seleziona una **Sfera** (o `Scultura_ConiInEquilibrio`) e cambia `Shading / Shader` tra `Flat`, `Gouraud`, `Phong`.
6. **Confronto risposta speculare Phong vs Blinn–Phong:** sulla stessa Sfera (con `Shading = Phong` e `Shininess` ~24), alterna `Modello Speculare` tra `Phong` e `Blinn-Phong`.
7. **Almeno due sorgenti luminose:** visibili sia la sfera gialla (**Luce 1** a `(-4, 5.5, 0)`) sia la sfera ciano (**Luce 2** a `(10, 5.5, 0)`), entrambe spostabili in tempo reale da ImGui.
8. **Applicazione corretta delle texture e coordinate UV:** pavimento e pareti in mattoni con `uUvTiling` (`12×6`, `12×3`), quadri alle pareti e possibilità di cambiare texture/tiling da ImGui.
9. **Skybox stabile durante la traslazione:** muoviti con `WASD` guardando il cielo attraverso il soffitto in vetro `SoffittoVetro` → la Skybox non trasla con te (resta all'infinito dietro le pareti) e puoi cambiarla con **`Cambia sfondo`**.
10. **Importazione e visualizzazione di almeno una mesh `.obj` con trasformazioni e materiali:** tutte le opere nelle 3 sale (es. Triceratopo, Raptor, Helen Keller, Buddha) + importazione live dal tab `Oggetti` (`Importa OBJ selezionato`) con trasformazioni `T/R/H` e `G+mouse`.

---

## §9. Materiale da Consegnare (per la cartella finale `consegna/`)
1. **Codice sorgente + CMake + launcher:** `include/`, `src/`, `dependencies_GL_GLFW/`, `CMakeLists.txt`, `Avvia_Museo3D.command`, `Avvia_Museo3D.bat` *(ricordati di NON copiare `build/`, `.git/`, `README_STUDIO.md` o `doc/` se non richiesti, tranne la relazione se la alleghi)*.
2. **Risorse:** `shaders/`, `textures/`, `models/` con provenienza e licenze indicate in [README.md](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/README.md).
3. **`README.md`:** essenziale, con requisiti, istruzioni di compilazione/esecuzione e comandi ([README.md](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/README.md)).
4. **Relazione tecnica + Presentazione:** [relazione.pdf](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/doc/relazionetex/relazione.pdf) (con tutte le immagini rappresentative) e presentazione Canva in `doc/presentazionecanva/canva-made/`.
