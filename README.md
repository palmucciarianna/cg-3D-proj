# Interactive 3D World – Base Editor 3D
**Progetto di Computer Graphics (A.A. 2025/2026) – Interactive 3D Scene**  
*C++17 / OpenGL 3.3 Core Profile / GLSL / GLFW / GLAD / GLM / Assimp / Dear ImGui / stb_image*

---

## 1. Descrizione del Progetto

Applicazione grafica 3D interattiva costruita come base modulare a partire dai laboratori **Lab 01 Dicembre** e **Lab 03 Dicembre**.  
All'avvio la scena è intenzionalmente vuota: tutta la creazione e configurazione avviene tramite **Dear ImGui**, senza dover digitare manualmente i percorsi dei file:

- **Creazione Primitive 3D:** Cubo, Piano, Piramide, Sfera, Toro, Cilindro e Cono.
- **Importazione Modelli OBJ da Elenco:** scansione automatica della cartella `models/` (auto, personaggi, edifici, oggetti vari) con selezione diretta da menu a tendina e opzione di normalizzazione.
- **Materiali, Texture e Shading da Elenco:**
  - Selezione delle texture disponibili in `textures/` da menu a tendina con **anteprima live** in ImGui (`topolino.jpg`, `steve.jpg`, `bandiera_italiana.jpg`, `muromattoni.jpg`, `grey-cement.jpg`, `texture_mare.jpg`, ecc.).
  - Scelta della modalità di **Shading** per ogni istanza/parte (**Flat**, **Gouraud**, **Phong**), illuminazione attiva/disattiva, colore diffuso/speculare, shininess, tiling UV e ripristino materiale MTL/originale.
- **Gestione Scena & Viewport:**
  - **Ray Picking** (selezione oggetti e parti con click sinistro + evidenziazione hover).
  - **4 Viewport** attivabili con `F5` (Prospettica, Frontale, Laterale, Dall'alto).
  - **Skybox Cubemap** attivabile da UI.
  - **Generazione Ambienti Procedurali** (`GeneraAmbiente`: alberi, strade, palazzi) richiamabile su richiesta.

---

## 2. Comandi Principali

| Tasto / Input | Azione |
| :--- | :--- |
| **Click Sinistro** | Selezione (Ray Picking) dell'oggetto nella viewport |
| **TAB** | Attiva/disattiva modalità navigazione camera |
| **W / A / S / D** (o Frecce) | Movimento camera (in modalità navigazione) |
| **F5** | Attiva/disattiva vista multipla a **4 Viewport** |
| **G + Mouse** | Spostamento interattivo dell'oggetto selezionato |
| **1 / 2 / 3** | Selezione asse attivo (`X`, `Y`, `Z`) |
| **T / R / H** | Selezione operazione (`Traslazione`, `Rotazione`, `Scala`) |
| **ESC** | Annulla operazione corrente |

---

## 3. Compilazione e Avvio (CMake)

### macOS (Apple Silicon & Intel)
Prerequisiti: `cmake`, `glfw`, `glm`, `assimp` (installabili via Homebrew: `brew install cmake glfw glm assimp`).
```bash
cd proj-3D
cmake -B build
cmake --build build
./build/Interactive3DWorld
```

### Windows (Visual Studio 2022)
Prerequisiti: `glfw3`, `glm`, `assimp` (es. via `vcpkg`).
```cmd
cd proj-3D
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\Interactive3DWorld.exe
```

### Linux (Ubuntu / Debian)
Prerequisiti: `libglfw3-dev`, `libglm-dev`, `libassimp-dev`.
```bash
cd proj-3D
cmake -B build
cmake --build build
./build/Interactive3DWorld
```

> **Nota:** `CMakeLists.txt` copia automaticamente `shaders/`, `textures/` e `models/` accanto all'eseguibile in `build/` ad ogni compilazione e genera `build/compile_commands.json` per evitare falsi errori di IntelliSense in VS Code (configurato in `.vscode/c_cpp_properties.json`).

---

## 4. Struttura del Progetto

```text
proj-3D/
├── CMakeLists.txt
├── README.md
├── .vscode/
│   ├── c_cpp_properties.json
│   └── settings.json
├── dependencies_GL_GLFW/   # GLAD, Dear ImGui, stb_image
├── include/                # Header delle classi C++ (con guida e commenti)
├── src/                    # Implementazione sorgenti C++
├── shaders/                # Vertex/Fragment shader GLSL (objects, skybox)
├── models/                 # Modelli .obj / .mtl pronti da importare
└── textures/               # Texture .jpg / .png e skybox/
```
