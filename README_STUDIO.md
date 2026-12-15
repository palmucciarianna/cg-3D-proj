# Guida di Studio – Progetto 3D (Stato Attuale)

> **Nota:** Questo è un file personale di studio (non fa parte della consegna alla prof). Spiega l'architettura, le formule e le scelte implementative del progetto 3D così com'è finora.

---

## 1. Architettura Generale: i 3 Livelli della Scena

Il motore separa nettamente **dati GPU**, **gerarchia degli oggetti** e **rendering**:

1. **`Geometry` (`include/Geometry.h`, `src/Geometry.cpp`)**
   - Contiene i buffer OpenGL (`VAO`, `VBO` per posizione/colore/normali/UV, `EBO` per gli indici) caricati **una sola volta** sulla GPU a partire da `MeshData`.
   - Memorizza anche il bounding box locale (`boundsMin_`, `boundsMax_`) e il punto di ancoraggio (`localAnchor_`).
2. **`Instance` (`include/Scene.h`)**
   - Rappresenta una singola parte/occorrenza visibile nella scena.
   - Contiene `geometryIndex` (indice della `Geometry` condivisa in `Scene::geometries_`), `Material`, colore uniforme opzionale e la trasformazione locale `Transform` (`position`, `rotation`, `scale`, `pivot`, `modelMatrix`).
3. **`Object` (`include/Scene.h`)**
   - Raggruppa una o più `Instance` sotto una trasformazione comune (`Object::modelMatrix`, `normalizationMatrix`).
   - Esempio: un `Albero` o un `Palazzo` creato da `GeneraAmbiente` è un `Object` con più `Instance` (tronco + chiome, oppure corpo + tetto + porta + finestre).
   - La matrice mondiale di una parte è:
     $$M_{\text{world}} = M_{\text{object}} \cdot M_{\text{normalization}} \cdot M_{\text{source}} \cdot M_{\text{part}}$$

---

## 2. Pipeline di Rendering e Shader

- **`Renderer` (`include/Renderer.h`, `src/Renderer.cpp`):**
  1. Se `skyboxEnabled_` è attivo, disegna prima la `Skybox` (`GL_TEXTURE_CUBE_MAP` su unit `1`, con `glDepthMask(GL_FALSE)` e `GL_LEQUAL` e matrice `mat4(mat3(view))` per azzerare la traslazione).
  2. Attiva `Shader` (`shaders/objects.vert` + `shaders/objects.frag`), invia `uView`, `uProjection`, `uCameraPosition`, `uLightPosition` e `uDiffuseTexture` (unit `0`).
  3. Cicla su `Object` e `Instance` visibili, invia `uModel`, colori, parametri `Material` (`uShadingMode`, `uSpecularModel`, `uShininess`, `uUvTiling`, `uUseTexture`) e chiama `draw()`.
  4. Disegna il marcatore sferico della luce (`lightMarker_`) e, in overlay senza depth test, gli anchor (`drawAnchor()`).

### Modelli di Shading (`uShadingMode`) vs Modelli Speculari (`uSpecularModel`)
Nel codice sono **due controlli separati** (come richiesto dalle specifiche):
- **Shading (dove nella pipeline viene valutata l'illuminazione):**
  - `0 = Flat`: normale geometrica costante sul triangolo calcolata nel fragment shader con `cross(dFdx(vWorldPosition), dFdy(vWorldPosition))`.
  - `1 = Gouraud`: illuminazione calcolata per vertice nel vertex shader (`objects.vert`) e interpolata dal rasterizzatore.
  - `2 = Phong`: normali dei vertici interpolate e rinormalizzate (`normalize(vNormal)`), illuminazione calcolata per frammento in `objects.frag`.
- **Modello Speculare (`uSpecularModel`):**
  - `0 = Phong`: usa il vettore di riflessione $R = \text{reflect}(-L, N)$ e $\max(R \cdot V, 0)^{\text{shininess}}$.
  - `1 = Blinn-Phong`: usa il vettore *halfway* $H = \text{normalize}(L + V)$ e $\max(N \cdot H, 0)^{\text{shininess}}$.

### Perché alcuni modelli OBJ non mostrano le texture 2D?
- `ObjLoader` (`src/ObjLoader.cpp`) copia le coordinate UV (`texCoord`) solo se la mesh le possiede (`mesh->HasTextureCoords(0)`).
- Le primitive di `ShapeGenerator` generano sempre UV in `[0, 1]`, e **10 dei 13 `.obj`** in `models/` hanno righe `vt` (`Anime_charcter`, `Cartoon_House`, `Cartoon_boy`, `CharizardMegaY`, `Dog`, `Low_poly_car`, `cat`, `guitar`, `lotus_esprit_s1`, `nissan`).
- Solo **3 modelli** non hanno coordinate UV (`0` righe `vt`):
  - `Shine_Sprite.obj`
  - `raptor_01.obj`
  - `seahorse_n_average.obj`
- Anche su questi 3 modelli puoi comunque applicare **colori, materiale diffuso/speculare, shininess, Flat/Gouraud/Phong e Blinn–Phong**; semplicemente non avendo una mappa UV salvata nel file `.obj`, le texture 2D non possono essere mappate (`texture(uDiffuseTexture, vUV * uUvTiling)` campiona sempre il singolo pixel nell'angolo `(0, 0)`), a meno di fare un *UV unwrap* in Blender o generare delle UV automatiche in `ObjLoader.cpp`.

### Perché `Renderer` usa una texture 1×1 bianca di fallback?
- Su macOS il driver OpenGL controlla ad ogni draw call che la texture unit associata a `sampler2D uDiffuseTexture` (`GL_TEXTURE0`) abbia una texture valida; collegando `0` quando `uUseTexture == 0` stampava il warning `unit 0 GLD_TEXTURE_INDEX_2D is unloadable`.
- `Renderer` crea quindi una texture 2D fittizia 1×1 bianca (`fallbackTexture_`) e la collega a `GL_TEXTURE0` ogni volta che il materiale non usa texture.

---

## 3. Telecamera, Viewport e Interazione Mouse (`InputController` & `Camera`)

### Telecamera (`Camera.h`, `Camera.cpp`)
- `view()`: `glm::lookAt(position, target, up)`.
- `projection(aspect)`: `glm::perspective(glm::radians(fovDegrees), aspect, 0.1f, 600.0f)`.
- **Modalità di movimento:**
  - **Orbit (`orbit`)**: trasforma `position - target` in coordinate sferiche `(radius, theta, phi)` con `phi` limitato in `[-1.45, 1.45]` rad per evitare Gimbal Lock ai poli.
  - **Free Look / Prima Persona (`F6`)**: `rotateFreeLook` aggiorna `yaw` e `pitch` dal delta mouse mantenendo fissa `position` e ruotando `target`; `moveFreeLook` sposta `position` e `target` sul piano `XZ` (`WASD`) e in quota (`Q/E`) usando `dt`.

### Perché `dxFromPress * dxFromPress + dyFromPress * dyFromPress >= 16.0`?
In `src/InputController.cpp` (righe 399–418) il tasto sinistro del mouse viene usato per **due azioni diverse**:
1. **Click breve** → selezionare un oggetto (Ray Picking tramite `Picker`).
2. **Trascinamento (drag)** → orbitare/spostare la vista (con `TAB` o `F5`) oppure spostare un oggetto (con `G`).

- **Perché proprio `4` pixel:** è una *dead-zone* ergonomica. Quando fai click con il mouse, tra pressione e rilascio la mano si sposta quasi sempre di 1–3 pixel: sotto i `4` pixel (`std::abs(x - pressedX) < 4.0 && std::abs(y - pressedY) < 4.0`) l'azione resta un **click** (picking); da `4` pixel in su diventa un **drag**.
- **Perché si fa il quadrato (`>= 16.0`):** è il Teorema di Pitagora sulla distanza euclidea dal punto di click:
  $$\sqrt{\Delta x^2 + \Delta y^2} \ge 4 \quad \Longleftrightarrow \quad \Delta x^2 + \Delta y^2 \ge 16$$
  Confrontando i quadrati si **evita la chiamata a `std::sqrt()`** ad ogni frame, ottenendo lo stesso risultato matematico a costo computazionale minore.

### Altri moduli chiave
- **`Picker` (`include/Picker.h`, `src/Picker.cpp`):** trasforma `(x, y)` da pixel a NDC e poi a raggio 3D (`(Projection * View)^-1`), testando l'intersezione raggio–sfera sugli anchor degli oggetti.
- **`ViewportManager` (`include/ViewportManager.h`, `src/ViewportManager.cpp`):** gestisce la vista singola prospettica e la griglia a **4 viewport** (`F5`: Frontale, Dall'alto, Laterale ortografiche + Prospettica), sincronizzando rendering e picking.
- **`GuiLayer` (`include/GuiLayer.h`, `src/GuiLayer.cpp`):** gestisce l'interfaccia Dear ImGui con scansione automatica delle cartelle `models/` e `textures/` (menu a tendina + anteprima texture), creazione primitive/ambienti, modifica TRS e materiali.

---

## 3b. Come usare tutte le funzionalità e dove sono nel codice

| Comando | Come si usa | Dove si trova nel codice |
| :--- | :--- | :--- |
| **`F6`** *(Prima Persona / Free Look)* | Premilo in vista singola: nasconde il cursore, muovi il **mouse** per guardarti intorno e **`W/A/S/D`** (+ `Q/E`) per camminare. Ripremi `F6` o `ESC` per uscire. | `src/InputController.cpp` (blocco `=== F6 ===`) + `Camera::rotateFreeLook` / `moveFreeLook` in `src/Camera.cpp` |
| **`F5`** *(4 Viewport stile CAD)* | Alterna vista singola e griglia a 4 viste (**Frontale**, **Dall'alto**, **Laterale** ortografiche + **Prospettica** in basso a dx). Con `W/A/S/D` e frecce muovi solo la Prospettica in basso a dx; nelle 3 ortografiche trascini col mouse per fare **Pan**. | `src/InputController.cpp` (blocco `=== F5 ===`) + `src/ViewportManager.cpp` |
| **`TAB`** *(Navigazione Mouse Orbit)* | Attiva/disattiva la modalità navigazione mouse: tieni premuto il tasto sinistro nella scena e trascina per orbitare attorno al target. | `src/InputController.cpp` (blocco `=== TAB ===`) + `Camera::orbit` in `src/Camera.cpp` |
| **`G` + Mouse** *(Sposta Oggetto)* | 1) Clicca l'oggetto per selezionarlo; 2) Premi `G`; 3) Clicca e trascina **esattamente sul pallino dell'anchor**. `ESC` annulla. | `src/InputController.cpp` (blocco `=== G ===` e `rayPlanePoint`) |
| **`1 / 2 / 3` + `T / R / H`** *(TRS da tastiera)* | Seleziona l'asse (`1`=X, `2`=Y, `3`=Z), poi tieni premuto `T` (Trasla), `R` (Ruota) o `H` (Scala) sull'oggetto selezionato. | `src/InputController.cpp` (blocco `=== 1 / 2 / 3 ===` e TRS) |
| **`SPACE`** *(Wireframe)* | Mostra/nasconde la mesh in modalità fil di ferro (`GL_LINE`). | `src/InputController.cpp` (blocco `=== SPACE ===`) |
| **`DELETE`** *(Elimina)* | Elimina l'oggetto attualmente selezionato dalla scena. | `src/InputController.cpp` (`GLFW_KEY_DELETE`) |
| **Click sinistro** *(Picking & Hover)* | Passando sopra un oggetto appare il nome (hover); cliccando (< 4 px di movimento) lo selezioni. | `src/InputController.cpp` (`updateSelectionAndHover`) + `src/Picker.cpp` |
| **`ESC`** *(Annulla / Esci)* | Esce da `F6`, oppure annulla un trascinamento `G`, oppure disattiva `G`, oppure chiude la finestra. | `src/InputController.cpp` (blocco `=== ESC ===`) |

---

## 4. Stato Completamento Progetto 02 (Tutto Fatto)
1. **[FATTO] Ambiente navigabile definitivo:** museo su 3 sale con `MarciapiedeEsterno`, `TerrenoEsterno`, `GradinoPorta`, porta d'ingresso, `SoffittoVetro` e opere `.obj`/procedural (`src/MuseumBuilder.cpp`, `src/MuseumSculptures.cpp`).
2. **[FATTO] Seconda sorgente luminosa:** `uLightPosition2` in `objects.vert/.frag`, marcatore ciano in `Renderer`, controlli `X, Y, Z` separati in `GuiLayer.cpp` e lampione `street_lamp.obj` sotto entrambe le luci.
3. **[FATTO] Collisioni telecamera–ambiente:** AABB dinamiche (`Scene::collidableAABBs()`) + sfera `r = 0.45` (`Scene::resolveSphereCollision()`) su 2 iterazioni con scorrimento su pareti/spigoli, pavimento sempre bloccato (`y >= 0.55`) e toggle `Collisione soffitto vetro`.
4. **[FATTO] Reset visita, Ripristina scena e Relazione/Presentazione:** `Reset visita` + `Ripristina scena` (snapshot `initialObjects` in `main.cpp`), `doc/relazionetex/relazione.pdf` e `doc/presentazionecanva/presentazione.pdf` (12 slide).

---

## 5. Piano Museo 3D (Ispirazione Pinterest – Solo Studio)

Questa sezione raccoglie le idee tratte dalle foto Pinterest per il museo (file personale di studio, **non** da mettere in `consegna/`).

### A. Le 4 (+1) sculture procedurali ispirate a Pinterest
Oltre al **Balloon Dog** (`creaBalloonDog` già presente in `src/main.cpp`), realizzeremo 4 sculture geometriche composte tramite `Object` + `Mesh::create...` + `setTRS`:
1. **Coni in Equilibrio** — 4 doppi coni sovrapposti punta-su-punta su piedistallo circolare in legno, con materiale metallico molto lucido (`specular` alto): ideale per mostrare la differenza tra **Phong** e **Blinn-Phong**.
2. **Totem di Cubi Inclinati** — 2 cubi ruotati in equilibrio sugli spigoli, collegati da giunti a sfera/toro su base chiara, con materiale bronzo/ruggine.
3. **Monolite Cubista** — pila asimmetrica di parallelepipedi bianchi/grigi incastrati: perfetta per confrontare **Flat**, **Gouraud** e **Phong** sugli spigoli netti.
4. **Lampada / Scultura "Sfera in Gabbia"** — sfera luminosa racchiusa da aste verticali dorate: punto perfetto dove posizionare la **seconda sorgente luminosa** (`uLightPosition2`).

### B. Architettura, Quadri e Modelli `.obj`
- **Architettura del museo:** 3 sale tematiche collegate da passaggi aperti, muri in mattoni (`muromattoni.jpg`), pavimento in cemento (`grey-cement.jpg` con tiling UV), soffitto in vetro semitrasparente a mattonelle (`SoffittoVetro` con `vetro_mattonelle.png`, `opacity = 0.34`) verso lo **Skybox**, lampioncino `street_lamp.obj` sotto la Luce 2, panchina in legno e bancone reception.
- **Quadri con cornice:** tele con `texture_mare.jpg`, `bandiera_italiana.jpg`, `topolino.jpg`, `steve.jpg`.
- **Modelli `.obj` già pronti:** `raptor_01.obj`, `seahorse_n_average.obj`, `cat.obj`, `Dog.obj`.

### C. Promemoria rapido su `T / R / H`, `0.007f` e `F5`
- **Tasto `H` (`src/InputController.cpp`):** applica una scalatura uniforme proporzionale a `dt` (`target->scale *= 1.0f + dt * 0.5f;`) e aggiorna la `modelMatrix` con `target->updateModelMatrix()`.
- **`0.007f` in `camera.orbit(...)`:** fattore di sensibilità per convertire i pixel di trascinamento del mouse in radianti (circa `0.4°` per pixel, così la rotazione è fluida).
- **Modalità `F5` (4 viste):** i 3 quadranti ortografici (*Frontale*, *Dall'alto*, *Laterale*) hanno viste fisse per allineare gli oggetti sugli assi; solo il quadrante *Prospettica* (in basso a destra) usa la `Camera` interattiva controllabile da tastiera/mouse.

---

## 6. Siti e Link Modelli 3D Raccolti per il Museo

### Siti principali (CC0 / gratuiti)
- **Smithsonian 3D Voyager:** `https://3d.si.edu/explore`
- **Smithsonian su Sketchfab:** `https://sketchfab.com/Smithsonian/models`
- **Sketchfab (filtro Downloadable + CC0, formato OBJ):** `https://sketchfab.com/search?q=sculpture+bust&type=models`
- **Scan the World (MyMiniFactory):** `https://www.myminifactory.com/scantheworld/`
- **GitHub `pichiliani/ModelsOBJ`:** `https://github.com/pichiliani/ModelsOBJ`
- **Poly Pizza:** `https://poly.pizza/`

### Link salvati da Arianna (da organizzare nel museo)
- **Smithsonian (`3d.si.edu`):**
  - Helen Adams Keller: `https://3d.si.edu/object/3d/helen-adams-keller:d8c64ccc-4ebc-11ea-b77f-2e728ce88125`
  - Buddha (Draped Robes): `https://3d.si.edu/object/3d/buddha-draped-robes-portraying-realms-desire:d8c62be8-4ebc-11ea-b77f-2e728ce88125`
  - Beaker-Shaped Vase: `https://3d.si.edu/object/3d/beaker-shaped-vase-five-piece-garniture:d8c64b96-4ebc-11ea-b77f-2e728ce88125`
  - Abraham Lincoln: `https://3d.si.edu/object/3d/abraham-lincoln:c02c239d-5ebf-4a7a-a368-e2288bbf4b31`
  - Spouted Vessel (Elephant/Dragons): `https://3d.si.edu/object/3d/spouted-vessel-he-form-elephant-masks-taotie-dragons-and-snakes:d8c63598-4ebc-11ea-b77f-2e728ce88125`
  - Triceratops horridus Marsh: `https://3d.si.edu/object/3d/triceratops-horridus-marsh-1889:d8c623be-4ebc-11ea-b77f-2e728ce88125`
  - Madrepora turgida: `https://3d.si.edu/object/3d/madrepora-turgida:8548acff-8d33-46bd-850e-900bacace170`
  - Potamon (Acanthothelphusa) niloticum: `https://3d.si.edu/object/3d/potamon-acanthothelphusa-niloticum:2b39ce74-55b1-44a2-b3ca-408bf7d05a28`
- **Sketchfab — Architettura / Arredi / Passaggi:**
  - Side Chair: `https://sketchfab.com/3d-models/side-chair-9c7f1f712edc4b3196e8dcca39a9a537`
  - Sedia esterna (Pool Chair): `https://sketchfab.com/3d-models/low-poly-wooden-pool-chair-7248b95f3cf647b4aeb11bcc611cb076`
  - Passaggio (Vaulted Stone Tunnel): `https://sketchfab.com/3d-models/weathered-vaulted-stone-tunnel-underpass-cf6c2034ffca4acda646aa66437cd3ac`
  - Stanza piccola particolare: `https://sketchfab.com/3d-models/lowpoly-empty-shop-interior-2fe37e518afc4d0da25a71281237fc05`
  - Tavolo reception (`3200-2000-820`): `https://sketchfab.com/3d-models/3200-2000-820-89915140894e4b70922e8d5cf83674b6`
  - Nova Eviro: `https://sketchfab.com/3d-models/nova-eviro-2acbaeef5f5d40b894866ea03d808273`
- **Sketchfab — Sculture:**
  - Mechanical Drum: `https://sketchfab.com/3d-models/mechanical-drum-4bdf97dc6522428bb760646bd621e9b3`
  - Bird Feeder: `https://sketchfab.com/3d-models/bird-feeder-3d-model-blender-8e357fdb4c0e47888e0bada80dd0d256`
  - Auzon Chapiteau 1: `https://sketchfab.com/3d-models/auzon-chapiteau-1-d77a940e89a3427ea2ac068d4a687ca5`
  - Mandelbox Core 13 (Frattale 3D): `https://sketchfab.com/3d-models/mandelbox-core-13-procedural-3d-fractal-c0ef4cab7e654c81b81cb9594929296b`
  - Furniture Decor Sculpture: `https://sketchfab.com/3d-models/furniture-decor-sculpture-8mb-62e612dfc6064dc8847fe67d85a27079`
  - Sculpture 2: `https://sketchfab.com/3d-models/sculpture-2-ccf8c42dc379434da576bf8b97a4741f`
  - Figure 8 Sculpture: `https://sketchfab.com/3d-models/figure-8-sculpture-5d5dff084d854039aa38d5f272ba469a`
  - Totonac Sculpture: `https://sketchfab.com/3d-models/totonac-sculpture-50d70253841441cfbcba23c15705278f`
  - Ball Games Sculpture: `https://sketchfab.com/3d-models/ball-games-sculpture-efcea954e051494bbc710afd6bd4315a`
  - Hug Sculpture: `https://sketchfab.com/3d-models/hug-sculpture-photoscan-f056506b87ac40a6846bc1ff4de85816`
  - Modern Sculpture 48: `https://sketchfab.com/3d-models/modern-sculpture-48-16c0d36c27874b4f93642a9a823d4a4e`
  - Coffetable Sculpture: `https://sketchfab.com/3d-models/coffetable-sculpture-8f3527bdb6944515a8c60aa0a61c8b17`
  - Abstract Sculpture: `https://sketchfab.com/3d-models/abstract-sculpture-4412f02512de43cfa899b7d85a5d6a80`
  - Concrete Sculpture Woman: `https://sketchfab.com/3d-models/jake-webster-concrete-sculpture-woman-9bcc8e8570b74c0e9585110d398a51d9`
- **Poly Pizza:**
  - `https://poly.pizza/m/1U5roiXQZAM`
  - `https://poly.pizza/m/33m6HreB9ax`
  - `https://poly.pizza/m/BscTSjaMQ0`
  - `https://poly.pizza/m/zt2WLYypMl`

---

## 7. Punti Tecnici e Riferimenti Esatti nel Codice (Step 1)

1. **Shading (`Flat` / `Gouraud` / `Phong`) e Modello Speculare (`Phong` / `Blinn-Phong`):**
   - **GUI:** `src/GuiLayer.cpp` (`drawMaterials()`, righe `380–383`) espone due `Combo` distinti: `"Shading / Shader"` (`m.shadingMode`: 0/1/2) e `"Modello Speculare"` (`m.specularModel`: 0/1).
   - **Renderer:** `src/Renderer.cpp` (righe `129–131`) invia `uShadingMode` e `uSpecularModel` allo shader.
   - **Shader:** `shaders/objects.vert` e `shaders/objects.frag` usano `evalLight(...)` (`uSpecularModel == 1` calcola `dot(N, normalize(L + V))` per Blinn-Phong; altrimenti `dot(reflect(-L, N), V)` per Phong).
2. **`normalMatrix` (scalature non uniformi):**
   - `shaders/objects.vert` (righe `87–91`): `mat3 normalMatrix = transpose(inverse(mat3(uModel)));` e `vec3 N = normalize(normalMatrix * aNormal);`.
3. **Seconda sorgente luminosa (`uLightPosition2`):**
   - **Stato:** `include/Renderer.h` (`lightPosition2_`, `setLightPosition2()`).
   - **Invio & Marcatore:** `src/Renderer.cpp` invia `uLightPosition2` e disegna la seconda sfera segnaposto (ciano chiaro).
   - **GUI:** `src/GuiLayer.cpp` (`draw()`, sotto `"Luci"`) mostra 3 controlli separati `Luce 2 X`, `Luce 2 Y`, `Luce 2 Z`.
   - **Verifica in app:** muovi `Luce 2 X/Y/Z` nella tab `Scena` e osserva la sferetta ciano spostarsi e illuminare un secondo lato dell'oggetto.
4. **Collisioni telecamera–ambiente (3 passaggi):**
   - **Cosa è `collidable = true`:** `MarciapiedeEsterno`, `PavimentoMuseo`, muri perimetrali, cornice porta, divisori temporanei, panchina, piedistalli, sculture procedurali e modelli `.obj` (`GeneraAmbiente.cpp` / `MuseumBuilder.cpp`). Esclusi quadri piatti e `GradinoPorta`; su `SoffittoVetro` la collisione (da sopra e da sotto) è attivabile/disattivabile da GUI (`Collisione soffitto`).
   - **Passaggio 1 — AABB dinamici (`include/Scene.h`, `src/Scene.cpp` -> `Scene::collidableAABBs()`):** trasforma gli 8 vertici del bounding box locale (`boundsMin()`..`boundsMax()`) in World Space tramite `worldMatrix()` per ogni parte visibile e collidibile (si aggiorna automaticamente anche se sposti/scali con `G/T/R/H`).
   - **Passaggio 2 — Sfera camera + scorrimento (`Scene::resolveSphereCollision()`):** sfera di raggio `0.45`; calcola `closest = glm::clamp(center, box.min, box.max)` e, se distanza `< 0.45`, respinge la camera lungo la normale minima per **2 iterazioni** (gestione angoli e scorrimento fluido lungo i muri).
   - **Passaggio 3 — Integrazione nel movimento (`src/InputController.cpp`):** su `WASD+QE` (sia in `F6` Free Look sia in vista singola) e su `orbit()`, calcola `candidate = camera.position + delta`, applica `resolveSphereCollision()` + clamp `y >= 0.55f`, e sposta la camera lasciando sempre libera la rotazione dello sguardo.
5. **Reset visita:**
   - **GUI:** `include/GuiLayer.h` (`consumeResetVisit()`) e `src/GuiLayer.cpp` (pulsante `"Reset visita"` nella tab `Scena`).
   - **Ripristino:** `src/main.cpp` salva `initialCamPos`, `initialCamTarget`, `initialCamFov` e li riapplica quando `gui.consumeResetVisit()` è `true`.
   - **Verifica in app:** spostati con `WASD` o ruota la camera, poi clicca `"Reset visita"` nella tab `Scena` per tornare subito all'inquadratura iniziale.

---

## 8. Aggiornamenti Finali: Skybox, Soffitto Vetro, Ambiente Esterno e Studio

- **Selettore e tasto `Cambia sfondo` Skybox:**
  - `include/Skybox.h`: estratto `Skybox::load(directory)` per ricaricare la cubemap a runtime, supportando sia `px/nx/py/ny/pz/nz` (`.png/.jpg`) sia `posx/negx/...` (`.jpg/.png`, formato Humus).
  - `include/Renderer.h`: aggiunti `setSkyboxDirectory()`, `skyboxDirectory()` e `horizonColor_`.
  - `src/GuiLayer.cpp`: nella tab `Scena`, sotto `Skybox`, selettore + tasto **`Cambia sfondo`** (e `BeginDisabled(showCubemap_)` sul colore `Sfondo` quando la Skybox è attiva), più lo slider **`Velocita WASD`** (`2.0–12.0 m/s`, default `7.0 m/s`, letto da `InputController.cpp`).
  - Cubemap attive nel selettore in `textures/`: `skybox` (`Default (Tramonto)`), `skybox_industrial_sunset_02_puresky` (`Tramonto Caldo (Pure Sky)`), `skybox_kloofendal_43d_clear_puresky` (`Cielo Terso (Pure Sky)`) — scaricate da **PolyHaven Pure Skies** (CC0) e convertite in 6 facce `512×512` PNG (`px..nz`). In `textures/` restano anche `skybox_cedar_bridge_sunset_1`, `skybox_cobblestone_parish_road` e `skybox_homecoming_center_rooftop` (disattivate dal selettore).
- **Soffitto in vetro, Lampioni, Ambiente Esterno e Nebbia Orizzonte:**
  - `SoffittoVetro` (`y = 6.02`): texture `textures/vetro_mattonelle.png`, `opacity = 0.34`, alpha blending (`GL_BLEND` + `glDepthMask`) in `Renderer.cpp` e collisione bidirezionale (da sopra e da sotto) attivabile da GUI (`Collisione soffitto vetro`).
  - Lampioni `models/vari/street_lamp/street_lamp.obj` (UrbanEye3D, CC0) sotto **Luce 1** (`(-4.0, 2.75, 0.0)`) e **Luce 2** (`(10.0, 2.75, 0.0)`).
  - `TerrenoEsterno` (`500×500 m` fino al `far plane` con `texFloor` tiling `100×100`), `MarciapiedeEsterno` in pietra chiara (`55×31 m`), `GradinoPorta`, pareti estese a filo su `y = -0.03f`, e nebbia atmosferica all'orizzonte (`uUseHorizonFog` / `uHorizonColor` in `objects.frag`).
  - `src/InputController.cpp`: vincolo `pos.y >= 0.55f` sempre attivo (impossibile scendere sotto il pavimento anche con collisioni disattivate).
  - `src/main.cpp`: `glfwFocusWindow` + `glfwRequestWindowAttention` per portare subito la finestra in primo piano dopo il caricamento.
- **Modularizzazione & Velocizzazione avvio:**
  - La costruzione del museo è divisa tra `MuseumBuilder` (`src/MuseumBuilder.cpp`) e `MuseumSculptures` (`src/MuseumSculptures.cpp`).
  - Build configurata in **`Release` (`-O3`)** + `aiProcess_ImproveCacheLocality` disattivato (commentato) in `src/ObjLoader.cpp` per velocizzare il caricamento iniziale dei modelli `.obj`.
- **Guide di studio e Presentazione in `doc/`:**
  - `doc/presentazionecanva/presentazione.pdf`: presentazione finale da 12 slide (vecchie versioni archiviate in `doc/presentazionecanva/.archivio/`).
  - `doc/GUIDA_CLASSI.md`, `doc/GUIDA_ORALE_PRESENTAZIONE_8_10_MIN.md`, `doc/ARCHITETTURA_POSIZIONI_MUSEO.md`, `doc/GUIDA_ORALE_E_DOMANDE.md`, `doc/CHECKLIST_CONSEGNA_UFFICIALE.md`.
  - Worktree separato `../proj-3D-differenze` (branch `studio-differenze` su `0c3b0b2`) per vedere tutte le modifiche rispetto alla base della prof senza toccare `main`.
