# Guida Orale alla Presentazione (8–10 Minuti)

Scaletta cronometrata allineata alle **12 slide Canva (*Beige, Black & Gold*)** + **Demo Live** su `./build/Interactive3DWorld`.

> **Consiglio pre-orale:** apri `./build/Interactive3DWorld` qualche secondo *prima* di iniziare a parlare (così i ~30s di caricamento delle mesh `.obj` sono già passati) e tienilo ridotto a icona pronto per la demo!

---

## Parte 1 — Presentazione Slide (circa 6–7 minuti)

### Slide 1 — Copertina *(0:00 – 0:20 · 20s)*
> *"Buongiorno, il mio Progetto 02 di Computer Graphics è un **Museo 3D Interattivo** sviluppato in **C++ e OpenGL 3.3 Core**. L'obiettivo è offrire uno spazio esplorabile in prima persona in cui vedere e testare dal vivo tutti i concetti del corso: trasformazioni gerarchiche, telecamera, collisioni, illuminazione, modelli di shading, texture e cubemap."*

### Slide 2 — Obiettivi e Specifiche *(0:20 – 1:00 · 40s)*
> *"Il museo è organizzato in **3 sale tematiche** collegate tra loro, con un soffitto in vetro semitrasparente a mattonelle verso il cielo, quadri alle pareti e sculture su piedistalli — sia **importate in `.obj/.mtl`**, sia **create proceduralmente**.*
> *Dal punto di vista tecnico il progetto copre 6 pilastri: grafo di scena `Object → Instance`, trasformazioni attorno al pivot, tre modalità di telecamera, collisioni Sfera–AABB, due sorgenti luminose con shading multipli e texturing 2D + Skybox controllabili da Dear ImGui."*

### Slide 3 — Architettura della Scena *(1:00 – 1:50 · 50s)*
> *"Per tenere separati i dati su GPU dalle istanze in scena uso quattro moduli principali:*
> - *`Geometry` incapsula VAO, 4 VBO separati (posizioni, colori, normali, UV), EBO per `glDrawElements` e calcola i bounding box locali.*
> - *`ShapeGenerator` genera le primitive procedurali, mentre `ObjLoader` importa mesh `.obj` e materiali `.mtl` tramite Assimp.*
> - *`Scene` gestisce un grafo a due livelli `Object → Instance`, così più istanze condividono la stessa `Geometry` in VRAM senza duplicazioni (es. tutti i piedistalli e le cornici usano lo stesso cubo).*
> - *`Renderer` e `GuiLayer` si occupano rispettivamente di inviare le uniform agli shader e offrire i controlli live."*

### Slide 4 — Gerarchia delle Classi *(1:50 – 2:30 · 40s)*
> *"In questo schema vediamo il flusso completo:*
> - *In alto i dati: `Object` e `Instance` ereditano entrambi da `Transform`, e ogni `Instance` punta a una `Geometry` e a un `Material`.*
> - *Al centro la creazione: `ShapeGenerator` e `ObjLoader` producono `MeshData` → `Geometry`, mentre `MuseumBuilder` e `MuseumSculptures` popolano `Scene`.*
> - *In basso il loop di rendering: `InputController` e `Picker` aggiornano `Camera` e `Scene`, `ViewportManager` gestisce le viste e `Renderer` + `GuiLayer` disegnano il frame."*

### Slide 5 — Trasformazioni Gerarchiche *(2:30 – 3:15 · 45s)*
> *"Ogni `Object` e ogni `Instance` calcola la propria matrice di modellazione attorno al `pivot` nell'ordine `T(pos) · T(pivot) · Rz · Ry · Rx · S · T(-pivot)`.*
> *Poi `Scene::worldMatrix()` compone la trasformazione globale moltiplicando 4 livelli: `M_object · M_norm · M_source · M_part`. Questo permette di muovere o ruotare sia un intero oggetto composto (come la scultura con il suo piedistallo o una cornice), sia una singola parte interna."*

### Slide 6 — Telecamera e Controlli *(3:15 – 3:55 · 40s)*
> *"La `Camera` costruisce la View Matrix con `glm::lookAt` e la Projection Matrix con `glm::perspective`. I movimenti `WASD + QE` sono sempre moltiplicati per `dt`, quindi sono indipendenti dal framerate.*
> *Possiamo navigare in **Free Look (`F6`)** in prima persona, **orbitare (`TAB`)**, selezionare gli oggetti via ray-picking per trasformarli con `T/R/H` o `G + mouse`, e tornare subito all'ingresso con **`Reset visita`**."*

### Slide 7 — Modalità 4 Viste (`F5`) *(3:55 – 4:20 · 25s)*
> *"Premendo **`F5`**, `ViewportManager` divide il framebuffer in **4 viewport**: tre proiezioni **ortografiche fisse** (Frontale, Dall'alto e Laterale) utili per allineare gli oggetti e verificare le proporzioni, e una vista **prospettica interattiva** in basso a destra."*

### Slide 8 — Collisioni Sfera–AABB *(4:20 – 5:10 · 50s)*
> *"Per impedire l'attraversamento di muri, divisori, piedistalli e sculture, modello la camera come una **sfera di raggio `r = 0.45`**.*
> *A ogni passo di movimento `Scene::collidableAABBs()` trasforma gli 8 vertici locali di ogni ostacolo con `worldMatrix()` ottenendo gli AABB dinamici in World Space.*
> *Poi `resolveSphereCollision()` calcola il punto più vicino `q = clamp(p', b_min, b_max)`: se `‖p' - q‖² < r²`, respinge la camera lungo la normale fino a distanza `r`. Eseguo il controllo su **2 iterazioni** così, anche negli spigoli tra due pareti, la camera scivola in modo fluido invece di bloccarsi."*

### Slide 9 — Luce, Materiali e Modello Speculare *(5:10 – 5:55 · 45s)*
> *"Nella scena ci sono **due sorgenti luminose puntiformi indipendenti** (Luce 1 gialla e Luce 2 ciano), regolabili in tempo reale da ImGui. Gli shader combinano un termine ambientale unico con il diffuso di Lambert `k_d · max(N·L, 0)` e lo speculare di entrambe le luci tramite la funzione `evalLight()`.*
> *Dalla GUI si può scegliere separatamente il modello speculare: **Phong** usa il vettore riflesso `R = reflect(-L, N)` e `max(R·V, 0)^s`, mentre **Blinn–Phong** usa il vettore halfway `H = normalize(L + V)` e `max(N·H, 0)^s`, che produce riflessi più morbidi e continui ad angoli radenti."*

### Slide 10 — Modelli di Shading & Normal Matrix *(5:55 – 6:35 · 40s)*
> *"Oltre al modello speculare, si può cambiare lo **shading** su ogni oggetto:*
> - ***Flat (`0`):** calcola la normale geometrica di faccia nel fragment shader tramite le derivate `dFdx/dFdy`, evidenziando ogni poligono.*
> - ***Gouraud (`1`):** valuta la luce ai vertici nel vertex shader e la GPU interpola il colore (più leggero, ma può perdere piccoli riflessi speculari interni ai triangoli).*
> - ***Phong (`2`):** interpola le normali ai vertici e le rinormalizza per pixel nel fragment shader.*
> *Per mantenere le normali perpendicolari anche in caso di scale non uniformi, il vertex shader calcola la **Normal Matrix** come `(M_3×3⁻¹)^T`."*

### Slide 11 — Texture, Skybox & GUI *(6:35 – 7:05 · 30s)*
> *"Le texture 2D sono caricate con `stb_image` e campionate con `vUV · uUvTiling` (fondamentale su pavimento e muri in mattoni per evitare stiramenti), con una texture `1×1` bianca di fallback per evitare warning su OpenGL quando manca la mappa diffusa.*
> *La **Skybox** usa una cubemap a 6 facce campionata con `samplerCube`: togliendo la traslazione dalla View Matrix (`mat4(mat3(view))`) e usando `GL_LEQUAL`, lo sfondo resta all'infinito dietro tutta la scena ed è intercambiabile a runtime da ImGui."*

### Slide 12 — Chiusura *(7:05 – 7:15 · 10s)*
> *"Grazie per l'attenzione, ora vi mostro rapidamente l'applicazione dal vivo."*

---

## Parte 2 — Demo Live sull'Applicazione (circa 2 – 2:30 minuti)

1. **Ingresso & Collisioni (`25s`):**
   - Premi **`F6`** per entrare in *Free Look* (sei già dentro la Sala 1; se vuoi, puoi uscire e rientrare dalla porta a sinistra su `MarciapiedeEsterno`).
   - Avvicinati a un muro o a un piedistallo per far vedere che la camera **non passa oltre e scivola** lungo la superficie (`Collisioni camera` attiva); puoi anche regolare **`Velocita WASD`** o spuntare **`Collisione soffitto vetro`**.
2. **Esplorazione delle 3 Sale & Skybox (`25s`):**
   - Cammina lungo la navata centrale mostrando Sala 1 (fossili), Sala 2 (busti/arte orientale) e Sala 3 (arte moderna + le 4 sculture procedurali al centro).
   - Clicca **`Cambia sfondo`** nella tab *Scena* per mostrare la cubemap che cambia attraverso il soffitto in vetro!
3. **4 Viste `F5` & `Reset visita` (`20s`):**
   - Premi **`F5`** per mostrare le 3 viste ortografiche + la prospettica dall'alto senza dover volare su.
   - Ripremi **`F5`** e clicca **`Reset visita`** per tornare istantaneamente all'ingresso.
4. **Luci, Shading & Materiali (`40s`):**
   - Clicca su una scultura curva (o aggiungi al volo una **Sfera** da *Oggetti → Aggiungi primitiva* e cliccala).
   - Nella tab *Materiali* fai vedere lo switch **`Flat` → `Gouraud` → `Phong`**, poi **`Phong` vs `Blinn–Phong`** e infine muovi **`Luce 2 X/Y/Z`** nella tab *Scena*.
   - Opzionale: premi `G` e sposta una scultura col mouse, poi clicca **`Ripristina scena`** per mostrare lo snapshot istantaneo.
