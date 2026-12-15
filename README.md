# Museo 3D Interattivo — Progetto 02 di Computer Graphics

Applicazione grafica interattiva in **C++17 / OpenGL 3.3 Core** per l'esplorazione di un museo 3D suddiviso in **3 sale** (*Storia Naturale*, *Ritratti & Arte Orientale*, *Arte Moderna & Sculture Procedurali*), con collisioni sfera–AABB, doppia sorgente luminosa, shading multiplo, texture 2D e Skybox cubemap intercambiabile.

---

## 1. Requisiti
- **Compilatore C++17** (Clang / GCC / MSVC) e **CMake >= 3.16**
- **OpenGL 3.3 Core**
- **Dipendenze in `dependencies_GL_GLFW/`:** GLAD, GLFW, GLM, Dear ImGui, `stb_image`
- **Libreria esterna:** Assimp (`.obj` / `.mtl`)

---

## 2. Compilazione ed Esecuzione

### macOS / Linux
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/Interactive3DWorld
```
*(Su macOS con Homebrew, se `cmake` non è nel `PATH`, usare `/opt/homebrew/bin/cmake`, oppure fare doppio click su **`Avvia_Museo3D.command`**).*

### Windows
```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\Interactive3DWorld.exe
```
Oppure doppio click su **`Avvia_Museo3D.bat`**.

*(I percorsi `shaders/`, `models/`, `textures/` sono risolti in modo relativo alla directory di lavoro dell'eseguibile).*

---

## 3. Comandi Principali

| Comando | Funzione |
| :--- | :--- |
| **`F6`** | Attiva/disattiva **Free Look** (sguardo col mouse + movimento sul pavimento) |
| **`W A S D` / `Q E`** | Movimento e quota (con collisioni sfera–AABB attive) |
| **`F5`** | Griglia **4 viste** (3 ortografiche fisse + 1 prospettica) |
| **`SPACE`** | Wireframe globale |
| **`1 / 2 / 3`** | Asse attivo (`X`, `Y`, `Z`) |
| **`T / R / H`** | Trasla / Ruota / Scala l'oggetto selezionato |
| **`G` + Mouse** | Sposta l'oggetto selezionato |
| **`ESC` / `DELETE`** | Annulla o esce / Rimuove l'oggetto selezionato |

### Pannello GUI (`Dear ImGui`)
- **Tab `Scena`:** `Collisioni camera`, `Collisione soffitto vetro`, slider **`Velocita WASD`** (`2.0–12.0 m/s`), `Reset visita`, `Ripristina scena`, `Svuota scena`, controlli **Luce 1** e **Luce 2 (`X, Y, Z`)**, `Skybox` con selettore cubemap e tasto **`Cambia sfondo`**.
- **Tab `Oggetti`:** primitive, elementi procedurali e importazione `.obj` da `models/`.
- **Tab `Materiali`:** **Shading** (`Flat`, `Gouraud`, `Phong`), **Modello Speculare** (`Phong`, `Blinn-Phong`), colori, `Shininess`, texture 2D e ripristino `.mtl`.

---

## 4. Risorse e Licenze
- **Asset del corso (`models/base/`, `textures/`):** modelli e texture di laboratorio + quadri locali (`quadro_notte_oro.jpg`, `quadro_mondrian.png`, `quadro_rothko.png`).
- **Smithsonian 3D Voyager (`models/smithsonian/`):** [3d.si.edu](https://3d.si.edu/) (CC0).
- **Poly Pizza (`models/polypizza/`):** [poly.pizza](https://poly.pizza/) (CC0).
- **Sketchfab (`models/sketchfab/`):** [sketchfab.com](https://sketchfab.com/) (CC0 / CC-BY).
- **PolyHaven (`textures/skybox_*`):** [polyhaven.com](https://polyhaven.com/) (CC0 — Pure Skies `industrial_sunset_02_puresky`, `kloofendal_43d_clear_puresky`, oltre a `cedar_bridge_sunset_1`, `cobblestone_parish_road`, `homecoming_center_rooftop`).
- **UrbanEye3D (`models/vari/street_lamp/`):** [github.com/Zkir/UrbanEye3D](https://github.com/Zkir/UrbanEye3D) (CC0 1.0 Universal — `street_lamp.obj/.mtl`).
