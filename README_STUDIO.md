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

## 4. Cosa manca ancora per il Progetto 02 (da fare)
1. **Scelta e costruzione dell'ambiente navigabile definitivo** (togliendo la griglia temporanea in `main.cpp`).
2. **Seconda sorgente luminosa** (`uLightPosition2` negli shader + controlli `X, Y, Z` in ImGui).
3. **Collisioni telecamera–ambiente** (AABB sugli ostacoli + sfera/cilindro sulla telecamera con scorrimento su pareti e angoli).
4. **Reset visita** (ripristino posizione iniziale della camera) e **Relazione tecnica** finale.
