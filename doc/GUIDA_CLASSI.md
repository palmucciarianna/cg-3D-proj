# Guida Completa alle Classi e ai Moduli del Progetto

Questa guida spiega **cosa fa ogni classe / file**, **quali dati contiene**, **con chi collabora** e **cosa è base del laboratorio della prof vs cosa è stato aggiunto/modificato per il Museo 3D**.

---

## 1. Dati Geometrici, Materiali e Caricamento Asset

### `MeshData` ([MeshData.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/MeshData.h)) — *Base Prof*
- **Scopo:** contenitore dati lato CPU prima dell'upload su GPU.
- **Contiene:** `positions`, `colors`, `normals`, `uvs`, `indices` e un eventuale `anchor` locale.

### `Geometry` ([Geometry.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Geometry.h) / [Geometry.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Geometry.cpp)) — *Base Prof*
- **Scopo:** incapsula una mesh già caricata nella memoria video della GPU (RAII).
- **Contiene:** `VAO`, `4 VBO` separati (posizioni `location 0`, colori `1`, normali `2`, UV `3`), `EBO` (`glDrawElements`), più `boundsMin_`, `boundsMax_` e `anchor_` locali.
- **Uso:** più `Instance` in scena possono condividere la stessa `Geometry` senza duplicare vertici in VRAM.

### `ShapeGenerator` ([ShapeGenerator.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/ShapeGenerator.h) / [ShapeGenerator.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/ShapeGenerator.cpp)) — *Base Prof*
- **Scopo:** factory statica che genera su CPU le 7 primitive procedurali (`cube`, `plane`, `pyramid`, `sphere`, `torus`, `cylinder`, `cone`) complete di normali analitiche e coordinate UV.

### `Material` ([Material.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Material.h)) — *Base Prof + Modificato*
- **Scopo:** descrive l'aspetto superficiale di ogni `Instance`.
- **Campi principali:** `diffuseColor`, `specularColor`, `shininess`, `useTexture`, `uvTiling`, `lighting`, `shadingMode` (`0 = Flat`, `1 = Gouraud`, `2 = Phong`), `diffuseTexture`.
- **Aggiunta progetto:** `specularModel` (`0 = Phong R·V`, `1 = Blinn–Phong N·H`) per separare lo shading dal modello speculare.

### `ObjLoader` ([ObjLoader.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/ObjLoader.h) / [ObjLoader.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/ObjLoader.cpp)) — *Base Prof + Ottimizzato*
- **Scopo:** importa file `.obj` e relativi materiali `.mtl` (`Kd`, `Ks`, `Ns`, `map_Kd`) tramite **Assimp**, creando un `Object` e le sue `Instance` in `Scene`.
- **Dettagli chiave:** calcola una `normalizationMatrix` opzionale per centrare e scalare il modello in `[-1, 1]`. Disattivato (commentato) `aiProcess_ImproveCacheLocality` per velocizzare l'avvio sui modelli da 150k triangoli.

---

## 2. Grafo di Scena, Collisioni e Costruzione del Museo

### `Transform`, `Instance`, `Object`, `Scene` ([Scene.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Scene.h) / [Scene.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Scene.cpp)) — *Base Prof + Modificato*
- **`Transform`:** classe base ereditata da `Object` e `Instance`. Mantiene `position`, `rotation` (Eulero XYZ in gradi), `scale`, `pivot` e calcola:
  $$M = T(\mathbf{p}) \cdot T(\mathbf{pivot}) \cdot R_z \cdot R_y \cdot R_x \cdot S \cdot T(-\mathbf{pivot})$$
- **`Instance`:** singola parte renderizzabile (indice a `Geometry`, `Material`, `sourceTransform`, colore uniforme).
- **`Object`:** gruppo logico che raccoglie una o più `Instance` (es. un piedistallo = 3 parti, un quadro = 5 parti).
- **`Scene`:** gestisce tutte le `Geometry` e gli `Object`. Calcola `worldMatrix()` gerarchica:
  $$M_{\text{world}} = M_{\text{object}} \cdot M_{\text{normalization}} \cdot M_{\text{source}} \cdot M_{\text{part}}$$
  Espone inoltre `centerObjectPivot()` (già presente nella base prof).
- **Aggiunte progetto:** flag `Object::collidable`, `Scene::collidableAABBs()` (trasforma gli 8 vertici locali dell'AABB con `worldMatrix()`) e `Scene::resolveSphereCollision()` (sfera camera vs AABB su 2 iterazioni).

### `GeneraAmbiente` ([GeneraAmbiente.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/GeneraAmbiente.h) / [GeneraAmbiente.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/GeneraAmbiente.cpp)) — *Base Prof + Modificato*
- **Scopo:** contiene i generatori procedurali originali del laboratorio (`creaAlbero`, `creaPalazzo`, `creaStrada`) e l'entry point `creaMuseo()` che delega a `MuseumBuilder::build()`.

### `MuseumBuilder` ([MuseumBuilder.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/MuseumBuilder.h) / [MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp)) — *Creata per il Progetto*
- **Scopo:** costruisce l'intero allestimento del Museo 3D: `MarciapiedeEsterno` (54×30 m) + `GradinoPorta`, `PavimentoMuseo`, muri perimetrali con varco porta, soffitto in vetro semitrasparente a mattonelle (`SoffittoVetro` con `vetro_mattonelle.png`), 4 divisori temporanei tra le 3 sale, piedistalli a 3 parti anti *z-fighting*, quadri con cornici a 5 parti, lampioncino `street_lamp.obj` sotto la Luce 2, caricamento dei modelli `.obj/.mtl` e posizionamento delle sculture procedurali.

### `MuseumSculptures` ([MuseumSculptures.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/MuseumSculptures.h) / [MuseumSculptures.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumSculptures.cpp)) — *Creata per il Progetto*
- **Scopo:** costruisce le 4 sculture procedurali esposte al centro della Sala 3 (`Scultura_ConiInEquilibrio`, `Scultura_TotemCubi`, `Scultura_MonoliteCubista` in Flat shading, `Scultura_SferaInGabbia`) più `creaBalloonDog()`.

---

## 3. Telecamera, Input, Picking e Viewport

### `Camera` ([Camera.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Camera.h) / [Camera.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Camera.cpp)) — *Base Prof + Modificato*
- **Scopo:** gestisce `position`, `target`, `up`, `fovDegrees`; calcola `view()` (`glm::lookAt`) e `projection(aspect)` (`glm::perspective`).
- **Metodi:** `orbit()`, `zoom()`, `moveLocal()`, `rotateFreeLook()` e (aggiunti per collisioni) `localMoveDelta()`, `freeLookMoveDelta()`, `applyResolvedMove()`.

### `Input` & `InputController` ([Input.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Input.h), [InputController.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/InputController.h) / [.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/InputController.cpp)) — *Base Prof + Modificato*
- **Scopo:** gestiscono tastiera, mouse, scorciatoie (`F5`, `F6`, `TAB`, `SPACE`, `1/2/3`, `T/R/H`, `G+mouse`, `ESC`, `DELETE`) e movimento indipendente dal framerate (`dt`).
- **Aggiunte progetto:** integrazione di `resolveSphereCollision()` + vincolo pavimento `y >= 0.55f` prima di applicare gli spostamenti di `Camera`.

### `Picker` ([Picker.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Picker.h) / [Picker.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Picker.cpp)) — *Base Prof*
- **Scopo:** esegue il ray-casting dal cursore del mouse (unprojection dallo spazio schermo al World Space) contro gli anchor/AABB degli oggetti per selezione e hover.

### `ViewportManager` ([ViewportManager.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/ViewportManager.h) / [ViewportManager.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/ViewportManager.cpp)) — *Base Prof*
- **Scopo:** gestisce il resize del framebuffer e lo switch tra vista singola e modalità **4 viste (`F5`)**: 3 ortografiche fisse (Frontale, Dall'alto, Laterale) + 1 prospettica navigabile.

---

## 4. Shader, Texture, Skybox, Renderer e GUI

### `Shader` & `ShaderMaker` ([Shader.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Shader.h)/.cpp, [ShaderMaker.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/ShaderMaker.h)/.cpp) — *Base Prof*
- **Scopo:** leggono da disco, compilano e linkano gli shader GLSL, offrendo helper (`setInt`, `setFloat`, `setVec2`, `setVec3`, `setMatrix`).

### `objects.vert` & `objects.frag` ([objects.vert](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/objects.vert), [objects.frag](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/objects.frag)) — *Base Prof + Modificati*
- **Scopo:** pipeline principale di trasformazione, normal matrix (`transpose(inverse(mat3(uModel)))`), texturing con `uUvTiling`, e shading `Flat (0)` / `Gouraud (1)` / `Phong (2)`.
- **Aggiunte progetto:** seconda luce (`uLightPosition2`), selettore `uSpecularModel` (`0 = Phong`, `1 = Blinn–Phong`) e funzione condivisa `evalLight()`.

### `Texture2D` & `TextureLibrary` ([Texture2D.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Texture2D.h)/.cpp, [TextureLibrary.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/TextureLibrary.h)/.cpp) — *Base Prof*
- **Scopo:** caricano immagini tramite `stb_image` generando mipmap e mantenendo una cache per evitare caricamenti duplicati.

### `Skybox` ([Skybox.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Skybox.h), [skybox.vert](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/skybox.vert), [skybox.frag](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/skybox.frag)) — *Base Prof + Modificato*
- **Scopo:** gestisce la cubemap a 6 facce disegnata attorno alla camera con `mat4(mat3(view))` e `GL_LEQUAL`.
- **Aggiunta progetto:** metodo `load(directory)` per cambiare sfondo a runtime supportando sia `px..nz` sia `posx..negz` (Humus).

### `Renderer` ([Renderer.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Renderer.h) / [Renderer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/Renderer.cpp)) — *Base Prof + Modificato*
- **Scopo:** orchestra il rendering di ogni frame (Skybox → oggetti/istanze → marcatori luci → anchor).
- **Aggiunte progetto:** invio di `uLightPosition2`, `uSpecularModel`, `uOpacity` + alpha blending (`GL_BLEND`) per il soffitto in vetro `SoffittoVetro`, secondo marcatore luce ciano, texture `1×1` bianca di fallback su `GL_TEXTURE0`, e `setSkyboxDirectory()`.

### `GuiLayer` ([GuiLayer.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/GuiLayer.h) / [GuiLayer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/GuiLayer.cpp)) — *Base Prof + Modificato*
- **Scopo:** pannello **Dear ImGui** ancorato a sinistra con 3 tab (`Scena`, `Oggetti`, `Materiali`).
- **Aggiunte progetto:** selettore e tasto `Cambia sfondo` Skybox, 3 controlli `X, Y, Z` per Luce 2, combo `Modello Speculare` (Phong / Blinn–Phong), toggle `Collisioni camera` e `Collisione soffitto vetro`, slider `Velocita WASD` (`2.0–12.0 m/s`), `Reset visita` e `Ripristina scena`.

### `main.cpp` & `stb_impl.cpp` ([main.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/main.cpp), [stb_impl.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/stb_impl.cpp)) — *Base Prof + Modificato*
- **Scopo:** `stb_impl.cpp` compila l'implementazione di `stb_image`. `main.cpp` inizializza GLFW/GLAD, costruisce il museo, salva camera iniziale + snapshot `initialObjects` (per `Reset visita` e `Ripristina scena`) ed esegue il render loop.
