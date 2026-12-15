
#version 330 core
// modificato per progetto: aggiunti uLightPosition2, uSpecularModel, evalLight
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - SHADER: objects.vert
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Vertex shader principale della scena: trasforma posizioni (Model-View-
//      Projection) e normali in World Space, e calcola l'illuminazione ai
//      vertici quando è attivo il Gouraud shading.
// 2. A CHI È COLLEGATA:
//    - Compilato da Shader/Renderer; passa attributi interpolati a objects.frag.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Normal Matrix: transpose(inverse(mat3(uModel))) per scale non uniformi.
//    - evalLight() con due luci (uLightPosition, uLightPosition2) e selettore
//      uSpecularModel (0 = Phong R·V, 1 = Blinn-Phong N·H).
// ============================================================================

// ============================================================
// 1. ATTRIBUTI DEI VERTICI
//    Ricevuti dai VBO associati al VAO.
// ============================================================

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec3 aNormal;
layout(location = 3) in vec2 aTexCoord;


// ============================================================
// 2. MATRICI DI TRASFORMAZIONE
// ============================================================

uniform mat4 uModel;       // Sistema locale -> mondo
uniform mat4 uView;        // Mondo -> camera
uniform mat4 uProjection;  // Camera -> clipping


// ============================================================
// 3. PARAMETRI DI ILLUMINAZIONE E MATERIALE
// ============================================================

uniform vec3 uLightPosition;
// AGGIUNTO: Seconda sorgente luminosa puntiforme controllabile da GUI (X, Y, Z).
uniform vec3 uLightPosition2;
uniform vec3 uCameraPosition;

uniform vec3 uSpecularColor;
uniform float uShininess;
// AGGIUNTO: Selettore modello speculare (0 = Phong classico R·V, 1 = Blinn-Phong N·H).
uniform int uSpecularModel; // 0 = Phong, 1 = Blinn-Phong

uniform vec3 uObjectColor;
uniform int uUseUniformColor;


// ============================================================
// 4. DATI IN USCITA VERSO IL FRAGMENT SHADER
// ============================================================

out vec4 vertexColor;
out vec2 vUV;

out vec3 vNormal;
out vec3 vWorldPosition;

// Risultati dell'illuminazione di Gouraud.
out float vGouraudDiffuse;
out vec3 vGouraudSpecular;
out vec3 vGouraudColor;


// Scelta Phong / Blinn-Phong (uSpecularModel)
// AGGIUNTO: Helper condiviso per valutare diffuso (Lambert) e speculare (Phong o Blinn-Phong) di una singola luce.
void evalLight(vec3 lightPos, vec3 worldPos, vec3 N, vec3 V,
               out float outLambert, out float outSpecular)
{
    // Vettore unitario dal vertice verso la sorgente luminosa (L).
    vec3 L = normalize(lightPos - worldPos);
    // Legge di Lambert: coseno dell'angolo tra normale N e luce L (clampato >= 0).
    outLambert = max(dot(N, L), 0.0);
    // Inizializza a zero il contributo speculare (resta 0 se la faccia è in ombra).
    outSpecular = 0.0;

    // Calcola il riflesso speculare solo se la superficie riceve luce (N·L > 0).
    if (outLambert > 0.0)
    {
        float cosAlpha = 0.0;
        if (uSpecularModel == 1) // Blinn-Phong
        { // Calcolo del vettore HalfWay (a metà tra luce L e vista V)
            vec3 H = normalize(L + V);
            // Coseno dell'angolo tra normale N e vettore halfway H.
            cosAlpha = max(dot(N, H), 0.0);
        }
        else
        { // Phong classico: calcolo del vettore riflesso R della luce rispetto a N
            vec3 R = reflect(-L, N);
            // Coseno dell'angolo tra riflesso R e direzione verso la camera V.
            cosAlpha = max(dot(R, V), 0.0);
        }

        // Eleva il coseno alla potenza della lucentezza (shininess >= 1): più è alta, più il punto luce è piccolo e concentrato.
        outSpecular = pow(cosAlpha, max(uShininess, 1.0));
    }
}

void main()
{
    // ========================================================
    // A. TRASFORMAZIONE DELLA POSIZIONE
    // ========================================================

    // Posizione del vertice nel sistema mondiale,
    // uso di normalMatrix, verso worldspace
    vec4 world = uModel * vec4(aPosition, 1.0);

    // Posizione finale nello spazio di clipping,
    // proietta sullo schermo clipspace
    gl_Position = uProjection * uView * world;

    // La posizione mondiale servira' per l'illuminazione
    // ruota/scala le normali mantenendole ortogonali
    vWorldPosition = world.xyz;


    // ========================================================
    // B. COLORE E COORDINATE DI TEXTURE
    // ========================================================

    vertexColor = aColor;

    // Le coordinate UV saranno interpolate sui triangoli.
    vUV = aTexCoord;


    // ========================================================
    // C. TRASFORMAZIONE DELLA NORMALE
    // ========================================================

    // La normale deve rimanere perpendicolare alla superficie.
    // La normal matrix gestisce anche scale non uniformi.
    mat3 normalMatrix =
        transpose(inverse(mat3(uModel)));

    // Normale nel sistema mondiale.
    vec3 N = normalize(normalMatrix * aNormal);

    // Passaggio al fragment shader.
    vNormal = N;


    // ========================================================
    // D-G. DIREZIONI E CONTRIBUTI DI ENTRAMBE LE LUCI (GOURAUD)
    // ========================================================

    // Direzione dal vertice verso la camera.
    vec3 V = normalize(uCameraPosition - world.xyz);

    float lambert1 = 0.0, spec1 = 0.0;
    float lambert2 = 0.0, spec2 = 0.0;
    evalLight(uLightPosition,  world.xyz, N, V, lambert1, spec1);
    evalLight(uLightPosition2, world.xyz, N, V, lambert2, spec2);

    // Parametri empirici dell'intensita' luminosa (somma delle due sorgenti).
    const float ambientIntensity  = 0.18;
    const float diffuseIntensity  = 0.50;
    const float specularIntensity = 0.35;

    // Contributi ambientale e diffuso combinati.
    vGouraudDiffuse =
        ambientIntensity +
        diffuseIntensity * (lambert1 + lambert2);

    // Contributo speculare combinato.
    vGouraudSpecular =
        specularIntensity *
        uSpecularColor *
        (spec1 + spec2);

    // Colore di base associato al vertice.
    // Determina il colore di base da utilizzare
// per il calcolo dell'illuminazione di Gouraud.

    if (uUseUniformColor != 0)
    {
        // Utilizza il colore uniforme assegnato all'oggetto.
        // Tutti i vertici ricevono lo stesso colore.
        vGouraudColor = uObjectColor;
    }
    else
    {
        // Utilizza il colore associato al singolo vertice,
        // ricevuto dal VBO dei colori.
        vGouraudColor = aColor.rgb;
    }
}
