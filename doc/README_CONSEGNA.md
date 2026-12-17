# Cartella di Consegna (`consegna/`)

La cartella di consegna ufficiale per la docente è archiviata e condivisa su **OneDrive** (fuori dal repository Git per non duplicare ~700 MB di asset `.obj`/texture su GitHub).

## Contenuto della cartella `consegna/`
- **`proj-2D/`**: versione pulita del Progetto 01 (2D).
- **`proj-3D/`**: versione pulita del Progetto 02 (3D), allineata a questo repository ma:
  - **senza** cartelle di studio (`doc/`, `README_STUDIO.md`, `.git/`, `build/`);
  - **con** commenti ridotti al minimo essenziale nel codice sorgente (`include/`, `src/`, `shaders/`);
  - **con** [CMakeLists.txt](../CMakeLists.txt) cross-platform (macOS / Linux / Windows con fallback `FetchContent` per `glfw3`, `glm` e `assimp` `v5.3.1`), [README.md](../README.md), `Avvia_Museo3D.bat`, `Avvia_Museo3D.command`, `dependencies_GL_GLFW/`, `models/`, `textures/`, `shaders/`.

## Come ricreare la consegna pulita da `proj-3D/`
1. Copiare `CMakeLists.txt`, `README.md`, `Avvia_Museo3D.bat`, `Avvia_Museo3D.command`, `dependencies_GL_GLFW/`, `include/`, `src/`, `shaders/`, `models/`, `textures/`.
2. Escludere `build/`, `.git/`, `.vscode/` e `doc/` (la relazione PDF `doc/relazionetex/relazione.pdf` e le slide `doc/presentazionecanva/presentazione.pdf` vanno allegate solo dove richiesto).
3. Prima di zippare o caricare su OneDrive, assicurarsi che non ci siano cartelle `build/` o `out/` residue.
