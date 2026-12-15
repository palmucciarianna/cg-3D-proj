# Architettura Spaziale e Posizionamento del Museo 3D

Questo documento descrive **come sono state scelte le coordinate** e **dove si trova ogni elemento** della scena 3D, partendo dallo sfondo fino alle singole opere (con il dettaglio delle **4 sculture procedurali** in [MuseumSculptures.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumSculptures.cpp)).

> **Sistema di riferimento del Museo:**
> - **Asse `X`** (Est–Ovest): da `-24.0` (parete Ovest) a `+24.0` (parete Est) → **larghezza totale 48 m**, divisa in **3 sale da 16 m** ciascuna (`[-24, -8]`, `[-8, +8]`, `[+8, +24]`).
> - **Asse `Y`** (Altezza): `y = 0.0` è il piano di appoggio di piedistalli e arredi; i muri arrivano a `y = 6.0`.
> - **Asse `Z`** (Nord–Sud): da `-12.0` (parete Nord, fondo) a `+12.0` (parete Sud, ingresso) → **profondità 24 m**.

---

## 1. Skybox (Sfondo Cubemap all'infinito)
- **Dove è definita:** [Skybox.h](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/include/Skybox.h), [skybox.vert](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/skybox.vert), [skybox.frag](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/shaders/skybox.frag), texture in `textures/skybox*`.
- **Come è posizionata:** non ha una posizione fissa nel mondo. Viene disegnata come cubo unitario `[-1, 1]^3` centrato sulla camera azzerando la traslazione della *View Matrix* (`mat4(mat3(view))`) e fissando la profondità massima (`gl_Position = clip.xyww` con test `GL_LEQUAL`), così resta sempre dietro a tutto il museo come cielo infinito visibile dal **lucernario** e dalla **porta d'ingresso**.
- **Cambio sfondo a runtime:** in [GuiLayer.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/GuiLayer.cpp) è presente il selettore + tasto **`Cambia sfondo`** che richiama `Renderer::setSkyboxDirectory()` (`Skybox::load()`) per passare tra `textures/skybox` (default), `skybox_cedar_bridge_sunset_1`, `skybox_cobblestone_parish_road` e `skybox_homecoming_center_rooftop` (ed eventuali cartelle `skybox_humus_*`).

---

## 2. Marciapiede / Marciapiede Esterno (`MarciapiedeEsterno` + `GradinoPorta`)
- **Dove è definito:** [MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp#L179-L188).
- **Coordinate e scala:** `MarciapiedeEsterno` (`pos = (0.0, -0.11, 0.0)`, `scale = (27.0, 0.08, 15.0)`) → piattaforma in pietra di **54 m × 30 m** (`3 m` di marciapiede attorno alle pareti, `uvTiling = (18, 10)`, `collidable = true`), senza coprire il terreno della skybox all'orizzonte.
- **Gradino d'ingresso (`GradinoPorta`):** `pos = (-16.0, -0.0175, 12.65)`, `scale = (1.85, 0.0125, 0.45)` → soglia in pietra scura davanti alla porta Sud (`y ∈ [-0.03, -0.005]`, `collidable = false` per entrare e uscire fluidamente).
- **Anti z-fighting:** la faccia superiore del marciapiede sta a **`y = -0.03`**, cioè `2.5 cm` sotto `PavimentoMuseo` (`y = -0.005`).

---

## 3. Pavimento + Muri Perimetrali + Porta + Lucernario
Definiti in [MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp#L172-L186):

| Elemento | Posizione `(x, y, z)` | Semidimensioni `scale` | Note / Scelta progettuale |
| :--- | :--- | :--- | :--- |
| **`PavimentoMuseo`** | `(0, -0.055, 0)` | `(24, 0.05, 12)` | Cima a **`y = -0.005`**: evita *z-fighting* con basi a `y = 0`; tiling `(12, 6)`. |
| **`PareteNord`** | `(0, 3.0, -12.0)` | `(24.0, 3.0, 0.3)` | Parete di fondo (mattoni, `collidable = true`, alta 6 m). |
| **`PareteSud_Ovest`** | `(-20.75, 3.0, 12.0)` | `(3.25, 3.0, 0.3)` | Tratto sinistro della parete Sud prima della porta (`x ∈ [-24, -17.5]`). |
| **`PareteSud_Est`** | `(4.75, 3.0, 12.0)` | `(19.25, 3.0, 0.3)` | Tratto destro della parete Sud dopo la porta (`x ∈ [-14.5, +24]`). |
| **`PareteSud_SopraPorta`** | `(-16.0, 4.8, 12.0)` | `(1.5, 1.2, 0.3)` | Architrave in muratura sopra il vano porta (`y ∈ [3.6, 6.0]`). |
| **`Porta_StipiteSx` / `Dx` / `Architrave`** | `x = -17.42 / -14.58 / -16.0`, `z = 12.0` | Spessore `0.10–0.12` | Cornice marrone del varco d'ingresso (`x = -16`, largo 3 m, alto 3.6 m). |
| **`PareteOvest` / `PareteEst`** | `(±24.0, 3.0, 0)` | `(0.3, 3.0, 12.0)` | Chiudono le sale laterali (`collidable = true`, tiling `(6, 3)`). |
| **`SoffittoVetro`** | `(0, 6.02, 0)` | `(24.0, 0.03, 12.0)` | Copertura completa semitrasparente a mattonelle (`vetro_mattonelle.png`, `opacity = 0.34`, `tiling = (24, 12)`): lascia filtrare la skybox e le collisioni da sopra/sotto sono attivabili da GUI. |

---

## 4. Muretti Divisori, Piedistalli e Cornici

### Muretti divisori temporanei (`h = 1.1 m`)
Definiti in [MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp#L192-L195):
- **`DivisorioTemp_Sala1_2_Nord` / `Sud`**: a **`x = -8.0`**, `z = ±7.75`, `scale = (0.18, 0.55, 4.25)`.
- **`DivisorioTemp_Sala2_3_Nord` / `Sud`**: a **`x = +8.0`**, `z = ±7.75`, `scale = (0.18, 0.55, 4.25)`.
- **Perché così:** essendo bassi (`1.1 m`) e interrotti al centro per `7 m` (`z ∈ [-3.5, +3.5]`), delimitano visivamente le 3 sale senza chiudere la visuale d'insieme e guidano le collisioni lungo il corridoio centrale.

### Piedistalli (`addPedestal`)
Definiti in [MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp#L75-L110):
- Ogni piedistallo è un **`Object` composto da 3 `Instance`** (`Base`, `Colonna`, `Piano`), con `collidable = true` e `anchorAtPivot = true`:
  1. **`Base`**: `y = 0.08`, `scale.y = 0.08` (poggia a `y = 0`, leggermente più larga `halfW * 1.08`).
  2. **`Colonna`**: `bodyH = height - 0.24`, posizionata a `y = 0.16 + bodyH * 0.5` → termina esattamente sotto il piano superiore (`height - 0.08`) per **eliminare ogni z-fighting**.
  3. **`Piano`**: `y = height - 0.04`, `scale.y = 0.04` → la faccia superiore arriva esattamente a `y = height`, valore restituito dalla funzione per appoggiarci sopra la scultura.

### Cornici e Quadri (`addPainting`)
Definiti in [MuseumBuilder.cpp](file:///Users/ariannapalmucci/Desktop/cg-project/proj-3D/src/MuseumBuilder.cpp#L112-L149):
- Ogni quadro è un **`Object` composto da 5 `Instance`**: 4 listelli marroni (`CorniceSopra`, `CorniceSotto`, `CorniceSinistra`, `CorniceDestra` con `border = 0.08`) + **`Tela`** (`planeGeometry` ruotata di `90°` su `X` e spostata avanti di `z = 0.02` per non compenetrare il muro).
- **Dove sono appesi (`y = 2.8`):**
  - **Parete Nord (`z = -11.65`, `rotY = 0°`):**
    - `Quadro_Mare` a `x = -16.0` (Sala 1)
    - `Quadro_NotteOro` a `x = -3.0` e `Quadro_Mondrian` a `x = +3.0` (Sala 2)
    - `Quadro_Topolino` a `x = +16.0` (Sala 3)
  - **Parete Ovest (`x = -23.65`, `rotY = +90°`):** `Quadro_Bandiera` a `z = 0.0` (Sala 1)
  - **Parete Est (`x = +23.65`, `rotY = -90°`):** `Quadro_Steve` a `z = 0.0` (Sala 3)

---

## 5. Altri Oggetti (Modelli `.obj` e Arredi nelle 3 Sale)

### Sala 1 — Ovest (`x ∈ [-24, -8]`): Accoglienza e Storia Naturale
- **Zona ingresso / accoglienza (vicino alla porta a `x = -16, z = 12`):**
  - `meeting 2.obj` (tavolo reception) a `(-20.5, 0.55, 8.5)`, scala `1.4`
  - `side_chair.obj` (sedia dietro il tavolo) a `(-20.5, 0.50, 10.2)`, `rotY = 180°`, scala `0.55`
  - `polypizza_zt2wlyypml.obj` (scatole imballaggio) a `(-22.5, 0.50, 9.5)`, `rotY = 25°`, scala `0.65`
- **4 piedistalli simmetrici a coppie (`x = -19` e `x = -13`):**
  - **Triceratopo** (`(-19.0, h+0.75, -4.5)`, `rotY = 30°`, scala `0.95`) su `Piedistallo_Triceratopo` (`h = 1.0`)
  - **Raptor** (`(-13.0, h+0.75, -4.5)`, `rotY = -30°`, scala `0.95`) su `Piedistallo_Raptor` (`h = 1.0`)
  - **Granchio `Potamon`** (`(-19.0, h+0.45, 4.2)`, `rotY = 15°`, scala `0.65`) su `Piedistallo_Granchio` (`h = 1.05`)
  - **Corallo `Madrepora`** (`(-13.0, h+0.55, 4.2)`, `rotY = -20°`, scala `0.70`) su `Piedistallo_Madrepora` (`h = 1.05`)

### Sala 2 — Centro (`x ∈ [-8, +8]`): Ritratti Storici & Arte Orientale
- **Fila Nord (`z = -7.8`, rivolti verso il centro `rotY = 0°`):**
  - `Piedistallo_HelenKeller` (`x = -4.5, h = 1.15`) + busto **Helen Keller** (`y = h + 0.70`, scala `0.75`)
  - `Piedistallo_Capitello` (`x = 0.0, h = 1.05`) + **Capitello `auzon_chapiteau_1`** (`y = h + 0.65`, scala `0.70`)
  - `Piedistallo_Lincoln` (`x = +4.5, h = 1.15`) + maschera **Abraham Lincoln** (`y = h + 0.70`, scala `0.75`)
- **Fila Sud (`z = +7.8`, rivolti verso il centro `rotY = 180°`):**
  - `Piedistallo_Buddha` (`x = -4.5, h = 1.10`) + **Cosmic Buddha** (`y = h + 0.85`, scala `0.90`)
  - `Piedistallo_ElefanteZun` (`x = 0.0, h = 1.10`) + **Elefante Zun** (`y = h + 0.60`, scala `0.75`)
  - `Piedistallo_Vaso` (`x = +4.5, h = 1.10`) + **Vaso `f1980_194`** (`y = h + 0.75`, scala `0.80`)
- **Centro Sala 2:** **`PanchinaSala2`** a `(0.0, 0.25, 0.0)`, `scale = (1.6, 0.25, 0.55)`, colore legno scuro.

### Sala 3 — Est (`x ∈ [+8, +24]`): Arte Moderna
- **5 opere moderne su piedistalli perimetrali (`h = 1.05`):**
  - **Hug** (`(12.0, h+0.75, -7.8)`, `rotY = 0°`, scala `0.80`)
  - **Figure 8** (`(19.5, h+0.75, -7.8)`, `rotY = -25°`, scala `0.80`)
  - **Abstract Sculpture** (`(12.0, h+0.75, 7.8)`, `rotY = 180°`, scala `0.80`)
  - **Mandelbox Fractal** (`(19.5, h+0.75, 7.8)`, `rotY = 145°`, scala `0.80`)
  - **SpiralCube** (`(21.5, h+0.70, 0.0)`, `rotY = -90°`, scala `0.75`) davanti al quadro di Steve.

---

## 6. Le 4 Sculture Procedurali in `MuseumSculptures.cpp` (Centro Sala 3)
Posizionate in quadrato al centro della Sala 3 su 4 piedistalli (`h = 0.90`, `halfW = halfD = 0.70`), in `x ∈ {13.5, 17.5}` e `z ∈ {-2.5, +2.5}` — così al centro della sala è subito possibile confrontare i diversi modelli di **shading e speculare**:

1. **`Scultura_ConiInEquilibrio`** — base a **`(13.5, 0.90, -2.5)`** (`Piedistallo_ConiEquilibrio`)
   - **Composizione:** 4 coni (`coneGeometry`) impilati punta-su-punta lungo `Y`:
     - `Cono1_Giu` (`y = 0.30`, `rotX = 180°`, raggio `0.42`)
     - `Cono2_Su` (`y = 0.86`, `rotX = 0°`, raggio `0.36`)
     - `Cono3_Giu` (`y = 1.42`, `rotX = 180°`, raggio `0.30`)
     - `Cono4_Su` (`y = 1.98`, `rotX = 0°`, raggio `0.24`)
   - **Materiale & Scopo:** grigio-argento metallico, `specular = 0.95`, `shininess = 96.0`, `shadingMode = 2` (Phong) → superficie curva ideale per mostrare i riflessi speculari (**Phong vs Blinn–Phong**).

2. **`Scultura_TotemCubi`** — base a **`(13.5, 0.90, +2.5)`** (`Piedistallo_TotemCubi`)
   - **Composizione:** 4 parti miste che sfruttano rotazioni su tutti e 3 gli assi:
     - `GiuntoBase`: toro (`y = 0.12`, `rotX = 90°`)
     - `CuboInferiore`: cubo inclinato (`y = 0.62`, `rot = (35°, 25°, 45°)`, scala `0.32`)
     - `GiuntoCentro`: sfera di collegamento (`y = 1.15`, scala `0.16`)
     - `CuboSuperiore`: cubo inclinato opposto (`y = 1.68`, `rot = (-30°, 40°, 45°)`, scala `0.28`)
   - **Materiale & Scopo:** bronzo caldo (`specular = (0.65, 0.48, 0.32)`, `shininess = 42.0`) con trasformazioni gerarchiche multi-asse.

3. **`Scultura_MonoliteCubista`** — base a **`(17.5, 0.90, -2.5)`** (`Piedistallo_Monolite`)
   - **Composizione:** 5 parallelepipedi (`cubeGeometry`) impilati in modo asimmetrico con toni alternati chiaro/antracite (`Blocco1`…`Blocco5`, da `y = 0.25` fino a `y = 1.85`).
   - **Materiale & Scopo:** impostato esplicitamente con **`shadingMode = 0` (Flat shading)** per evidenziare gli spigoli netti e le facce piane.

4. **`Scultura_SferaInGabbia`** — base a **`(17.5, 0.90, +2.5)`** (`Piedistallo_SferaGabbia`)
   - **Composizione:**
     - `SferaLuminosa`: sfera centrale (`y = 1.05`, scala `0.34`), giallo-oro con `lighting = false` (auto-illuminata)
     - 6 cilindri `Asta_0`…`Asta_5`: disposti in cerchio ogni `60°` a raggio `r = 0.44` (`(r·cos θ, 0.95, r·sin θ)`)
     - `Anello`: toro superiore (`y = 1.55`, `rotX = 90°`, scala `(0.45, 0.45, 0.16)`)
   - **Materiale & Scopo:** aste e anello dorati (`shininess = 80.0`) che racchiudono il punto luce della **seconda sorgente luminosa (`Luce 2`)**.

*(In `MuseumSculptures.cpp` è inoltre definita `creaBalloonDog()`, composta da 12 ellissoidi lucidi con `shininess = 128.0`, disponibile come modello procedurale aggiuntivo.)*
