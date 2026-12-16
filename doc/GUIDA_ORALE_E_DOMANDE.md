# Guida Orale, Verifica Specifiche e Collegamento Domande II Parziale

> **Nota:** Questo file si trova in `doc/` (solo per il tuo studio, **non** è stato copiato in `consegna/proj-3D/`).

---

## 1. Verifica Punto per Punto delle Specifiche (`Specifiche_Progetto_2_ComputerGraphics.pdf`)

### §1. Ambiente tridimensionale e organizzazione della scena
- **1.1 Ambiente percorribile, pavimento e percorso di visita:** **FATTO** — `GeneraAmbiente::creaMuseo()` costruisce un museo su 3 sale collegate da portali aperti (`PavimentoMuseo` 48×24 m, porta d'ingresso a Sud, muri perimetrali e divisori temporanei).
- **1.2 Primitive procedurali + modelli OBJ con `.mtl`:** **FATTO** — 7 primitive (`ShapeGenerator`) + 17+ modelli `.obj`/`.mtl` (`ObjLoader` + Assimp) in `models/base/`, `models/smithsonian/`, `models/polypizza/`, `models/sketchfab/`.
- **1.3 Almeno un oggetto composto con trasformazione comune e parti con materiali/trasformazioni locali distinti:** **FATTO** — Piedistalli (`addPedestal`), quadri con cornice (`addPainting`), e le 4 sculture procedurali in Sala 3 (`Scultura_ConiInEquilibrio`, `Scultura_TotemCubi`, `Scultura_MonoliteCubista`, `Scultura_SferaInGabbia`).
- **1.4 Separazione tra geometria condivisa, istanze e trasformazioni:** **FATTO** — `Scene` mantiene `geometries_` condivise e `objects_` (`Object` -> `Instance`).

### §2. Telecamera e navigazione
- **2.1 Prima persona tastiera + mouse:** **FATTO** — `Camera` + `InputController` (`F6` Free Look FPS con mouse + `WASD`, più orbita con `TAB` / frecce).
- **2.2 Avanzamento, arretramento, spostamento laterale + `deltaTime`:** **FATTO** — `W/A/S/D/Q/E` moltiplicati per `dt` in `InputController.cpp`.
- **2.3 View matrix, proiezione prospettica e resize finestra:** **FATTO** — `Camera::view()`, `Camera::projection(aspect)`, `ViewportManager::draw()`.
- **2.4 Altezza telecamera coerente:** **FATTO** — In `F6` Free Look la locomozione resta sul piano `XZ`, e il clamp `y >= 0.55f` + `PavimentoMuseo.collidable = true` impedisce di scendere sotto il pavimento.

### §3. Collisioni tra telecamera e ambiente (OBBLIGATORIO)
- **3.1 AABB associati agli ostacoli:** **FATTO** — `Object::collidable = true` su pavimento, muri, divisori, porta, panchina, piedistalli, sculture e OBJ; `Scene::collidableAABBs()` calcola dinamicamente gli `AABB` in World Space.
- **3.2 Volume di ingombro della telecamera:** **FATTO** — Sfera di raggio `r = 0.45` attorno a `camera.position`.
- **3.3 Calcolo spostamento desiderato e correzione:** **FATTO** — `localMoveDelta()` / `freeLookMoveDelta()` -> `Scene::resolveSphereCollision()` -> `applyResolvedMove()`.
- **3.4 Direzioni multiple, spigoli e rotazione sempre libera:** **FATTO** — Risoluzione su 2 iterazioni (scorrimento fluido su pareti e angoli); `rotateFreeLook()` resta indipendente.

### §4. Illuminazione e materiali
- **4.1 Almeno 2 sorgenti luminose regolabili da GUI:** **FATTO** — `uLightPosition` (Luce 1) e `uLightPosition2` (Luce 2) in `Renderer` + `objects.vert/.frag`, entrambe contribuiscono tramite `evalLight()`.
- **4.2 Ambientale, diffuso (Lambert) e speculare:** **FATTO** — `ambientIntensity = 0.18`, `diffuseIntensity = 0.50`, `specularIntensity = 0.35`, `uShininess`.
- **4.3 Materiali diversi per oggetti diversi:** **FATTO** — Marmo sui piedistalli, metallo lucido (`shininess = 96`) su `ConiInEquilibrio`, bronzo su `TotemCubi`, legno sulle cornici, materiali `.mtl` sugli `.obj`.
- **4.4 Blinn–Phong selezionabile in alternativa a Phong:** **FATTO** — `uSpecularModel` (`0 = Phong`, `1 = Blinn-Phong`) con selettore `Modello Speculare` in `GuiLayer`.

### §5. Modelli di shading e shader GLSL
- **5.1 Vertex e Fragment shader:** **FATTO** — `shaders/objects.vert` e `shaders/objects.frag`.
- **5.2 Confronto Flat / Gouraud / Phong:** **FATTO** — `uShadingMode` (`0 = Flat` con normale geometrica `dFdx/dFdy` per frammento, `1 = Gouraud` ai vertici con interpolazione, `2 = Phong` con normali interpolate e rinormalizzate).
- **5.3 Controllo separato Shading vs Modello Speculare:** **FATTO** — Due `Combo` distinti nella tab `Materiali` di `GuiLayer.cpp`.
- **5.4 `normalMatrix` per scalature non uniformi:** **FATTO** — `transpose(inverse(mat3(uModel)))` in `objects.vert`.

### §6. Texture 2D e cubemapping
- **6.1 Texture 2D + `sampler2D` + tiling UV:** **FATTO** — `Texture2D`, `TextureLibrary`, `uUvTiling` (es. `12x6` su `PavimentoMuseo`, `12x3` sui muri).
- **6.2 Skybox cubemap + `samplerCube` + depth test:** **FATTO** — `Skybox` (`skybox.vert/.frag`), `mat4(mat3(view))` senza traslazione, `GL_LEQUAL`, soffitto in vetro semitrasparente (`SoffittoVetro`) e selettore/tasto **`Cambia sfondo`** in ImGui con cubemap multiple (`textures/skybox*`).

### §7. Interfaccia, controlli e robustezza
- **7.1 Comandi a schermo:** **FATTO** — Riepilogo scorciatoie e stato nella tab `Scena`.
- **7.2 Controlli Flat/Gouraud/Phong, Phong/Blinn–Phong e X, Y, Z distinti per Luce 2:** **FATTO** — Tre `DragFloat` (`##L2X`, `##L2Y`, `##L2Z`) sulla stessa riga in `GuiLayer.cpp`.
- **7.3 Gestione errori caricamento senza crash + percorsi relativi:** **FATTO** — `try/catch` in `GeneraAmbiente`, `GuiLayer`, `ObjLoader`, `fallbackTexture_` 1x1 bianca.
- **7.4 Chiusura regolare e ripristino stato iniziale:** **FATTO** — `ESC` / chiusura GLFW + `Reset visita` (solo camera) + `Ripristina scena` (snapshot istantaneo).

### §9. Consegna
- **Codice + CMake + `.bat`/`.command` + risorse + `README.md`:** **FATTO** in `consegna/proj-3D/` (senza `doc/` e `README_STUDIO.md`).
- **Relazione tecnica (`doc/relazionetex/relazione.pdf`):** compilata con le immagini rappresentative in `doc/img/` (e presentazione Canva finale in `doc/presentazionecanva/presentazione.pdf`).
- **Guide aggiuntive per l'orale:** vedi [GUIDA_CLASSI.md](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/doc/GUIDA_CLASSI.md), [GUIDA_ORALE_PRES_8_10_MIN.md](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/doc/GUIDA_ORALE_PRES_8_10_MIN.md) e [ARCHITETTURA_POSIZIONI_MUSEO.md](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/doc/ARCHITETTURA_POSIZIONI_MUSEO.md).

---

## 2. Discorso Orale & Spiegazione di Ogni Classe

> *"Il progetto realizza un **Museo 3D interattivo** in C++17 e OpenGL 3.3 Core suddiviso in tre sale tematiche (Storia Naturale, Ritratti & Arte Orientale, Arte Moderna & Sculture Procedurali), con un soffitto in vetro semitrasparente a mattonelle verso la Skybox. L'architettura è modulare e ricalca la pipeline grafica vista a lezione."*

- **`main.cpp`:** inizializza GLFW, contesto OpenGL 3.3 Core e GLAD, compila gli shader, registra le 7 primitive in `Scene`, chiama `GeneraAmbiente::creaMuseo()`, salva lo snapshot `initialObjects` e le posizioni iniziali di camera e luci, ed esegue il game loop calcolando `dt`.
- **`Geometry` (`Geometry.h/.cpp`):** incapsula `VAO`, 4 `VBO` separati (posizioni, colori, normali, UV) e `EBO` per il disegno indicizzato (`glDrawElements`). Calcola il bounding box locale (`boundsMin_`, `boundsMax_`) usato da `Picker` e dalle collisioni.
- **`ShapeGenerator` (`ShapeGenerator.h/.cpp`):** genera proceduralmente su CPU le 7 primitive (`cube`, `plane`, `pyramid`, `sphere`, `torus`, `cylinder`, `cone`) con normali analitiche e UV.
- **`ObjLoader` (`ObjLoader.h/.cpp`):** usa Assimp per importare `.obj` e `.mtl` (`Kd`, `Ks`, `Ns`, `map_Kd`) dentro `Instance::material`, calcolando opzionalmente una `normalizationMatrix` per centrare e scalare il modello in `[-1, 1]`.
- **`Scene` (`Scene.h/.cpp`):** grafo di scena a 2 livelli `Object -> Instance`, entrambi derivati da `Transform` (`M = T(pos)*T(pivot)*Rz*Ry*Rx*S*T(-pivot)`). Più `Instance` condividono la stessa `Geometry` senza duplicazioni su GPU. Espone `collidableAABBs()` e `resolveSphereCollision()` per le collisioni.
- **`Camera` (`Camera.h/.cpp`):** calcola `view()` (`glm::lookAt`) e `projection(aspect)` (`glm::perspective`). Gestisce `orbit`, `zoom`, `moveLocal` e Free Look (`rotateFreeLook`, `moveFreeLook`).
- **`InputController` (`InputController.h/.cpp`):** gestisce input tastiera/mouse indipendenti dal framerate (`dt`), attiva `F6` / `F5` / `G` / `T-R-H`, esegue il controllo collisioni prima di applicare `applyResolvedMove()`, e orchestra `Picker`.
- **`Picker` (`Picker.h/.cpp`):** ray-casting dal cursore del mouse (`ray` in World Space tramite unprojection) contro gli AABB/ancore degli oggetti per selezionare ed evidenziare (hover).
- **`ViewportManager` (`ViewportManager.h/.cpp`):** gestisce resize della finestra e la modalità `F5` a 4 viewport (3 ortografiche fisse + 1 prospettica interattiva).
- **`Renderer` (`Renderer.h/.cpp`):** orchestra il disegno di `Skybox`, oggetti/istanze, invio di matrici MVP, `uLightPosition`, `uLightPosition2`, parametri `Material`, marcatori sferici delle due luci, contorno wireframe di selezione e `fallbackTexture_` 1x1 bianca.
- **`Shader` / `ShaderMaker`:** compilano e linkano `objects.vert/.frag` e `skybox.vert/.frag` e inviano gli uniform alla GPU.
- **`Material` (`Material.h`):** struct con `diffuseColor`, `specularColor`, `shininess`, `shadingMode` (Flat/Gouraud/Phong), `specularModel` (Phong/Blinn–Phong), `uvTiling` e `diffuseTexture`.
- **`Texture2D` & `TextureLibrary`:** caricano immagini con `stb_image` generando mipmap (`GL_LINEAR_MIPMAP_LINEAR`) e le mettono in cache.
- **`Skybox` (`Skybox.h`):** carica 6 facce in `GL_TEXTURE_CUBE_MAP` tramite `load()` (supporta `px..nz` e `posx..negz`), usa `mat4(mat3(view))` per annullare la traslazione e disegna con `GL_LEQUAL`.
- **`GeneraAmbiente` (`GeneraAmbiente.h/.cpp`):** costruisce gli oggetti composti (`Albero`, `Palazzo`) e delega l'allestimento del museo a `MuseumBuilder`.
- **`MuseumBuilder` (`MuseumBuilder.h/.cpp`):** costruisce `TerrenoEsterno` (500×500 m fino al `far plane`), `MarciapiedeEsterno`, `GradinoPorta`, 3 sale, porta, divisori temporanei, `SoffittoVetro` a mattonelle, 2 lampioni `street_lamp.obj`, piedistalli, cornici/quadri e carica i modelli `.obj/.mtl`.
- **`MuseumSculptures` (`MuseumSculptures.h/.cpp`):** crea le sculture procedurali composte (`ConiInEquilibrio`, `TotemCubi`, `MonoliteCubista`, `SferaInGabbia`, `BalloonDog`).
- **`GuiLayer` (`GuiLayer.h/.cpp`):** interfaccia Dear ImGui con tab `Scena` (incluso selettore/tasto `Cambia sfondo` Skybox, slider `Velocita WASD`, `Collisione soffitto vetro`, `Reset visita`, `Ripristina scena`), `Oggetti` (scan ricorsivo di `models/`) e `Materiali` (Flat/Gouraud/Phong, Phong/Blinn–Phong, texture, `.mtl`).

---

## 3. Collegamento delle 58 Domande (`Domande_II_Parziale_CG.pdf`) al Progetto + Teoria + Lab

### Sezioni direttamente implementate NEL TUO PROGETTO 3D
1. **§4. Modelli di illuminazione locale (Domande 4.1–4.5):**
   - *Nel progetto:* `objects.vert` e `objects.frag` (`evalLight`), `Material.h`, `Renderer.cpp`, `GuiLayer.cpp` (`drawMaterials`).
   - *Come rispondere:*
     - **4.1 Modello locale:** calcola la luce diretta dalle sorgenti approssimando la luce indiretta con un termine ambientale costante (`ambientIntensity = 0.18`), senza ombre portate né rimbalzi tra oggetti.
     - **4.2–4.3 Phong & Lambert:** somma ambientale + diffuso ($k_d I_p \max(0, N \cdot L)$ — nel nostro codice sommato sulle 2 luci `uLightPosition` e `uLightPosition2`) + speculare.
     - **4.4–4.5 Speculare Phong vs Blinn–Phong:** selezionabile live con `uSpecularModel` su `Scultura_ConiInEquilibrio` (`shininess = 96`): Phong usa $\max(R \cdot V, 0)^\alpha$, Blinn–Phong usa il vettore halfway $H = \frac{L+V}{\|L+V\|}$ e $\max(N \cdot H, 0)^\alpha$ (più veloce/stabile).
2. **§5. Modelli di shading (Domande 5.1–5.7):**
   - *Nel progetto:* `uShadingMode` (`0, 1, 2`) in `objects.vert/.frag` + `normalMatrix = transpose(inverse(mat3(uModel)))`, visibile benissimo su `Scultura_MonoliteCubista` e `HK_NPG_75_16-150k.obj`.
   - *Come rispondere:*
     - **5.1 Lighting vs Shading:** il modello di illuminazione è la *formula* (Phong/Blinn–Phong), lo shading decide *dove* valutarla e *cosa* interpolare.
     - **5.2 Flat (`uShadingMode == 0`):** normale di faccia costante; nel nostro fragment shader la calcoliamo geometricamente con `normalize(cross(dFdx(vWorldPosition), dFdy(vWorldPosition)))` così ogni triangolo appare sfaccettato.
     - **5.3–5.4 Gouraud (`uShadingMode == 1`):** illuminazione calcolata nel *vertex shader* ai vertici (`vGouraudDiffuse`, `vGouraudSpecular`) e interpolata dalla GPU; economico ma può perdere highlight speculari piccoli.
     - **5.5–5.7 Phong shading (`uShadingMode == 2`):** il vertex shader trasforma la normale con la `normalMatrix` (fondamentale se ci sono scale non uniformi), il rasterizer interpola `vNormal`, e il fragment shader la rinormalizza (`normalize(vNormal)`) e valuta la luce per ogni pixel.
3. **§6. Tecniche di eliminazione delle superfici nascoste (Domande 6.1–6.9):**
   - *Nel progetto:*
     - **Z-buffer (6.6):** attivo in OpenGL (`glEnable(GL_DEPTH_TEST)` in `main.cpp`) e gestito esplicitamente con `GL_LEQUAL` per la `Skybox` (per disegnarla dietro tutto) e `glPolygonOffset` / `glDepthMask(GL_FALSE)` in `Renderer.cpp` (per evitare z-fighting sul contorno selezione e disegnare gli anchor in overlay).
     - **Extent box / Bounding volume (6.3):** li usiamo sia per il **picking** (`Picker.cpp` + `Geometry::boundsMin/Max`) sia per le **collisioni** (`AABB` in `Scene::collidableAABBs()` e sfera sulla camera in `resolveSphereCollision()`).
     - **Ray Casting (6.8–6.9):** usato in `Picker.cpp` (raggio dal cursore del mouse `R(t) = O + tD` intersecato contro gli AABB/ancore degli oggetti della scena).
     - *(Back-face culling 6.4, Painter 6.7, partizionamento spaziale BVH/octree/kd-tree 6.5: concetti teorici che puoi collegare spiegando che in OpenGL la visibilità è risolta da Z-buffer `image-space`, mentre gli AABB riducono il costo dei test geometrici in picking e collisioni).*

### Sezioni teoriche / di laboratorio (NON presenti nel Museo 3D, ma chieste all'esame)
4. **§1. Curve di Bézier (1.1–1.5):** non presenti nel progetto 3D (erano nei lab 2D con Hermite/Bézier). Da sapere per la teoria: polinomi di Bernstein $B_{i,n}(t)$, partizione dell'unità + non negatività $\Rightarrow$ inviluppo convesso, algoritmo di de Casteljau, limite del controllo globale e grado legato a $n+1$ punti.
5. **§2. B-spline a nodi multipli (2.1–2.13):** non presenti nel Museo 3D. Da sapere: partizione nodale e molteplicità $r$ (continuità $C^{m-1-r}$), formula dimensione spazio, ricorrenza di Cox–de Boor, supporto compatto $[t_i, t_{i+m}]$, *span* con $m$ punti attivi, de Boor, modifica locale e mancata invarianza proiettiva.
6. **§3. Curve razionali e NURBS (3.1–3.10):** non presenti nel Museo 3D. Da sapere: pesi $w_i$, coordinate omogenee $(w_i P_i, w_i)$ e divisione per $W(t)$ che garantiscono invarianza proiettiva e coniche esatte ($w_1 = \cos\theta$, quarto di cerchio $\sqrt{2}/2$).
7. **§7. Illuminazione globale (7.1–7.9):** il Museo 3D usa illuminazione *locale* in tempo reale (OpenGL rasterization), quindi **non** implementa Ray Tracing ricorsivo, Path Tracing, Photon Mapping o Radiosity. All'orale spiega chiaramente il confronto: *il nostro progetto usa Phong/Blinn–Phong locale (veloce per navigazione real-time, niente ombre portate né rimbalzi indiretti), mentre l'illuminazione globale (Backward Ray Tracing con shadow rays + riflessione/rifrazione ricorsiva, Path Tracing Monte Carlo, Photon Mapping e Radiosity view-independent) simula anche gli scambi di luce tra superfici*.
