#version 330 core
// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - SHADER: skybox.frag
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Fragment shader della skybox: campiona la cubemap a 6 facce usando la
//      direzione 3D interpolata dal vertex shader.
// 2. A CHI È COLLEGATA:
//    - Riceve vDirection da skybox.vert e campiona uSkybox da Skybox.cpp.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Campionamento cubemap tramite samplerCube lungo normalize(vDirection).
// ============================================================================
in vec3 vDirection;
out vec4 FragColor;
uniform samplerCube uSkybox;
void main() {
    FragColor = texture(uSkybox, normalize(vDirection));
}
