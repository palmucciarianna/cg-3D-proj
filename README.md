# Museo 3D Interattivo — Progetto 02 di Computer Graphics

Applicazione grafica interattiva in **C++17 / OpenGL 3.3 Core** per l'esplorazione in prima persona (e multi-vista) di un museo tridimensionale suddiviso in **3 sale tematiche** (*Storia Naturale*, *Ritratti & Arte Orientale*, *Arte Moderna & Sculture Procedurali*), completo di collisioni sfera–AABB, doppia sorgente luminosa, modelli di shading multipli, texture 2D con tiling e Skybox cubemap.

---

## 1. Requisiti Software e Librerie Esterne
- **Compilatore C++17** (Clang / GCC / MSVC) e **CMake >= 3.16**
- **OpenGL 3.3 Core**
- **Dipendenze incluse in `dependencies_GL_GLFW/`:** GLAD, GLFW, GLM, Dear ImGui, `stb_image`
- **Libreria esterna:** Assimp (caricamento modelli `.obj` e materiali `.mtl`)

---

## 2. Compilazione ed Esecuzione

### macOS / Linux (CMake)
```bash
cmake -S . -B build
cmake --build build -j4
./build/Interactive3DWorld
```
Oppure doppio click su **`Avvia_Museo3D.command`** (su macOS).

### Windows (CMake / Visual Studio)
```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\Interactive3DWorld.exe
```
Oppure doppio click su **`Avvia_Museo3D.bat`**.

*(I percorsi delle risorse `shaders/`, `models/`, `textures/` sono risolti in modo relativo alla directory di lavoro dell'eseguibile, senza dipendere da percorsi assoluti).*

---

## 3. Comandi della Telecamera e Interazione

| Comando | Funzione |
| :--- | :--- |
| **`F6`** | Attiva/disattiva la visita in prima persona **Free Look** (sguardo col mouse + movimento sul pavimento) |
| **`W A S D`** | Avanti, sinistra, indietro, destra (con controllo collisioni sfera–AABB) |
| **`Q / E`** | Salita / discesa verticale (rispettando il pavimento) |
| **`Frecce`** | Orbita della telecamera |
| **`TAB`** | Attiva/disattiva la navigazione orbitale con trascinamento sinistro del mouse |
| **`F5`** | Attiva/disattiva la griglia a **4 viewport** (*Frontale*, *Dall'alto*, *Laterale*, *Prospettica*) |
| **`SPACE`** | Attiva/disattiva la modalità Wireframe globale |
| **`1 / 2 / 3`** | Seleziona l'asse attivo (`X`, `Y`, `Z`) |
| **`T / R / H`** | Trasla / Ruota / Scala uniformemente l'oggetto selezionato |
| **`G` + Mouse** | Sposta l'oggetto selezionato trascinandolo dal suo anchor |
| **`DELETE`** | Rimuove l'oggetto selezionato |
| **`ESC`** | Annulla lo spostamento o chiude Free Look |

---

## 4. Controlli di Rendering e GUI (`Dear ImGui`)
- **Tab `Scena`:**
  - **Collisioni camera:** abilita/disabilita il controllo sfera–AABB (attivo di default).
  - **Reset visita:** riporta la telecamera alla posizione e orientamento iniziali all'ingresso.
  - **Ripristina scena:** ripristina istantaneamente tutti gli oggetti, la telecamera e le luci allo stato iniziale di lancio.
  - **Svuota scena:** rimuove gli oggetti dalla scena.
  - **Luci:** controlli indipendenti per **Luce 1 (`X, Y, Z`)** e **Luce 2 (`Luce 2 X`, `Luce 2 Y`, `Luce 2 Z`)**, più visibilità e raggio dei marcatori.
  - **Skybox:** attiva/disattiva la cubemap di sfondo visibile dal lucernario centrale.
- **Tab `Oggetti`:** creazione delle 7 primitive, elementi procedurali e importazione `.obj` da `models/`.
- **Tab `Materiali`:**
  - **Shading / Shader:** `Flat`, `Gouraud`, `Phong`.
  - **Modello Speculare:** `Phong`, `Blinn-Phong`.
  - Colori diffuso/speculare, `Shininess`, caricamento/rimozione texture 2D e ripristino materiale `.mtl`.

---

## 5. Provenienza e Licenze delle Risorse
- **Asset di base del corso (`models/base/`, `textures/`):** modelli e texture forniti dal laboratorio del corso (più quadri originali generati localmente `textures/quadro_notte_oro.jpg`, `textures/quadro_mondrian.png`, `textures/quadro_rothko.png`).
- **Smithsonian 3D Voyager (`models/smithsonian/`):** [3d.si.edu](https://3d.si.edu/) — licenza **CC0 Public Domain** (Helen Adams Keller, Abraham Lincoln Life Mask, Cosmic Buddha, Elephant Zun, Vessel `f1980_194`, Triceratops horridus, Potamon niloticum, Madrepora turgida).
- **Poly Pizza (`models/polypizza/`):** [poly.pizza](https://poly.pizza/) — licenza **CC0** (Low Building by Kenney, Cardboard Boxes, Wall Art).
- **Sketchfab (`models/sketchfab/`):** [sketchfab.com](https://sketchfab.com/) — modelli scaricati per uso didattico con licenze **CC0 / CC-BY** dei rispettivi autori (Auzon Chapiteau, Hug Sculpture, Figure 8 Sculpture, Abstract Sculpture, Mandelbox Core 1.3, SpiralCube, Side Chair, Chair, Meeting Table).
