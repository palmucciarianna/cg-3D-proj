
#version 330 core
// modificato per progetto: aggiunti uLightPosition2, uSpecularModel, evalLight, uOpacity, uUseHorizonFog, uHorizonColor
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - SHADER: objects.frag
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Fragment shader principale: applica materiale, texture 2D con uUvTiling
//      e calcola il colore finale scegliendo tra Flat, Gouraud e Phong shading.
// 2. A CHI È COLLEGATA:
//    - Riceve vWorldPosition, vNormal, vUV e i contributi Gouraud da objects.vert;
//      pilotato dagli uniform inviati da Renderer.cpp.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - uShadingMode: 0 = Flat (normale di faccia con dFdx/dFdy), 1 = Gouraud
//      (interpolato), 2 = Phong (per-pixel su vNormal rinormalizzata).
//    - uSpecularModel: 0 = Phong (R·V), 1 = Blinn-Phong (N·H) via evalLight().
// ============================================================================

// ============================================================
// 1. DATI INTERPOLATI DAL VERTEX SHADER
// ============================================================

in vec4 vertexColor;
in vec2 vUV;

in vec3 vNormal;
in vec3 vWorldPosition;

in float vGouraudDiffuse;
in vec3 vGouraudSpecular;
in vec3 vGouraudColor;


// Colore finale del frammento. Soffitto
out vec4 FragColor;


// ============================================================
// 2. PARAMETRI DEL MATERIALE
// ============================================================

uniform vec3 uObjectColor;
uniform int uUseUniformColor;

uniform vec3 uDiffuseColor;
uniform vec3 uSpecularColor;
uniform float uShininess;
// Opacità del materiale (1.0 = opaco, < 1.0 = semitrasparente es. SoffittoVetro).
uniform float uOpacity;


// ============================================================
// 3. PARAMETRI DELLA TEXTURE
// ============================================================

uniform int uUseTexture;
uniform sampler2D uDiffuseTexture;

// Numero di ripetizioni lungo U e V.
uniform vec2 uUvTiling;


// ============================================================
// 4. PARAMETRI DI ILLUMINAZIONE
// ============================================================

uniform int uLighting;

// 0 = Flat
// 1 = Gouraud
// 2 = Phong
uniform int uShadingMode;
// AGGIUNTO: Selettore modello speculare (0 = Phong classico R·V, 1 = Blinn-Phong N·H).
uniform int uSpecularModel;

uniform vec3 uCameraPosition;
uniform vec3 uLightPosition;
// AGGIUNTO: Seconda sorgente luminosa puntiforme controllabile da GUI (X, Y, Z).
uniform vec3 uLightPosition2;
// Nebbia atmosferica all'orizzonte per sfumare il terreno lontano nella skybox.
uniform int uUseHorizonFog;
uniform vec3 uHorizonColor;

// AGGIUNTO: Helper condiviso per valutare diffuso (Lambert) e speculare (Phong o Blinn-Phong) di una singola luce.
void evalLight(vec3 lightPos, vec3 worldPos, vec3 N, vec3 V,
               out float outLambert, out float outSpecular)
{
    // Vettore unitario dal frammento verso la sorgente luminosa (L).
    vec3 L = normalize(lightPos - worldPos);
    // Legge di Lambert: coseno dell'angolo tra normale N e luce L (clampato >= 0).
    outLambert = max(dot(N, L), 0.0);
    // Inizializza a zero il contributo speculare (resta 0 se la faccia è in ombra).
    outSpecular = 0.0;

    // Calcola il riflesso speculare solo se la superficie è rivolta verso la luce (N·L > 0).
    if (outLambert > 0.0)
    {
        float cosAlpha = 0.0;
        if (uSpecularModel == 1)
        {
            // Blinn-Phong: vettore halfway H a metà tra luce L e vista V.
            vec3 H = normalize(L + V);
            // Coseno dell'angolo tra normale N e halfway H.
            cosAlpha = max(dot(N, H), 0.0);
        }
        else
        {
            // Phong classico: vettore di riflessione ideale R della luce rispetto a N.
            vec3 R = reflect(-L, N);
            // Coseno dell'angolo tra riflesso R e direzione verso la camera V.
            cosAlpha = max(dot(R, V), 0.0);
        }

        // Eleva il coseno alla potenza della lucentezza (shininess >= 1): più è alta, più il punto luce è stretto e lucido.
        outSpecular = pow(cosAlpha, max(uShininess, 1.0));
    }
}


void main()
{
    // ========================================================
    // A. DETERMINAZIONE DEL COLORE DI BASE
    // ========================================================

    // Si sceglie tra il colore uniforme dell'oggetto
    // e quello interpolato dai colori dei vertici.
    vec4 base;

    if (uUseUniformColor != 0)
    {
        base = vec4(uObjectColor, vertexColor.a);
    }
    else
    {
        base = vertexColor;
    }

    // Il colore diffuso del materiale modula il colore.
    base.rgb *= uDiffuseColor;


    // ========================================================
    // B. APPLICAZIONE DELLA TEXTURE
    // ========================================================

    if (uUseTexture != 0)
    {
        // Ripetizione della texture lungo U e V.
        vec2 uv = vUV * uUvTiling;

        // Campionamento della texture.
        vec4 texColor = texture(uDiffuseTexture, uv);

        // Modulazione del colore di base.
        base *= texColor;
    }


    // ========================================================
    // C. MATERIALE SENZA ILLUMINAZIONE
    // ========================================================

    if (uLighting == 0)
    {
        FragColor = base;
        return;
    }


    // ========================================================
    // D. INIZIALIZZAZIONE DEI CONTRIBUTI LUMINOSI
    // ========================================================

    float lightFactor = 1.0;
    vec3 specularColor = vec3(0.0);


    // ========================================================
    // E. SHADING DI GOURAUD
    // ========================================================

    if (uShadingMode == 1)
    {
        // I contributi sono stati calcolati ai vertici.
        // Qui vengono utilizzati i valori interpolati
        // dalla GPU durante la rasterizzazione.

        lightFactor = vGouraudDiffuse;

        specularColor = vGouraudSpecular;
    }
    else
    {
        // ====================================================
        // F. SHADING FLAT O PHONG
        // ====================================================

        // Normale interpolata e rinormalizzata.
        vec3 N = normalize(vNormal);

        if (uShadingMode == 0)
        {
            // FLAT:
            // normale geometrica ricavata dalle derivate
            // della posizione mondiale sul triangolo.
            N = normalize(
                cross(
                    dFdx(vWorldPosition),
                    dFdy(vWorldPosition)
                )
            );

            // Allineamento al verso delle normali del modello.
            if (dot(N, vNormal) < 0.0)
                N = -N;
        }

        // Per Phong viene usata la normale interpolata.
        // Per Flat viene usata quella geometrica.


        // ====================================================
        // G-L. CONTRIBUTI DI ENTRAMBE LE LUCI (FLAT / PHONG)
        // ====================================================

        // Dal frammento verso la camera.
        vec3 V = normalize(
            uCameraPosition - vWorldPosition
        );

        float lambert1 = 0.0, spec1 = 0.0;
        float lambert2 = 0.0, spec2 = 0.0;
        evalLight(uLightPosition,  vWorldPosition, N, V, lambert1, spec1);
        evalLight(uLightPosition2, vWorldPosition, N, V, lambert2, spec2);

        const float ambientIntensity  = 0.18;
        const float diffuseIntensity  = 0.50;
        const float specularIntensity = 0.35;

        // Luce ambientale + luce diffusa combinata delle 2 sorgenti.
        lightFactor =
            ambientIntensity +
            diffuseIntensity * (lambert1 + lambert2);

        // Riflessione speculare combinata delle 2 sorgenti.
        specularColor =
            specularIntensity *
            uSpecularColor *
            (spec1 + spec2);
    }


    // ========================================================
    // M. COLORE FINALE
    // ========================================================

    vec3 finalColor =
        base.rgb * lightFactor +
        specularColor;

    // Sfuma dolcemente le superfici molto lontane (es. bordo esterno del terreno) verso l'orizzonte della skybox.
    if (uUseHorizonFog != 0) {
        float dist = length(uCameraPosition - vWorldPosition);
        float fogFactor = smoothstep(85.0, 240.0, dist);
        finalColor = mix(finalColor, uHorizonColor, fogFactor);
    }

    // Moltiplica l'alpha base per uOpacity per rendere semitrasparente il soffitto in vetro.
    FragColor = vec4(finalColor, base.a * uOpacity);
}

