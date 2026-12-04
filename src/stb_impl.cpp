// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: stb_impl.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Unità di compilazione dedicata in cui viene definita la macro
//      `STB_IMAGE_IMPLEMENTATION` prima di includere `<stb_image.h>`.
//    - In questo modo il compilatore genera il codice delle funzioni di
//      decodifica immagine (PNG, JPG, BMP, TGA) una sola volta nel progetto,
//      evitando errori di simboli duplicati al linking.
// 2. A CHI È COLLEGATA:
//    - Fornisce le implementazioni di `stbi_load`, `stbi_image_free` e
//      `stbi_set_flip_vertically_on_load` usate da `Texture2D` e `Skybox`.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Libreria single-header C (`stb_image`): separa dichiarazioni (incluse
//      ovunque) e implementazione (compilata in un unico `.cpp`).
// ============================================================================

// Attiva la generazione del corpo delle funzioni della libreria single-header stb_image.
#define STB_IMAGE_IMPLEMENTATION
// Include l'header stb_image, che grazie alla macro sopra compila l'intera implementazione in questo .cpp.
#include <stb_image.h>
