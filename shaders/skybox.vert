#version 330 core
// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - SHADER: skybox.vert
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Vertex shader della skybox cubemap: proietta il cubo unitario attorno
//      alla telecamera senza traslazione, fissandolo alla profondità massima.
// 2. A CHI È COLLEGATA:
//    - Usato dalla classe Skybox; passa la direzione 3D vDirection a skybox.frag.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - View senza traslazione: uViewRotation = mat4(mat3(view)).
//    - gl_Position = clip.xyww così z/w = 1.0 (sfondo infinito con GL_LEQUAL).
// ============================================================================
layout (location = 0) in vec3 aPosition;
out vec3 vDirection;
uniform mat4 uViewRotation;
uniform mat4 uProjection;
void main()
{
    vDirection = aPosition;
    vec4 clip = uProjection * uViewRotation * vec4(aPosition, 1.0);
    gl_Position = clip.xyww; // Profondita' massima: lo skybox resta dietro le mesh.
}
