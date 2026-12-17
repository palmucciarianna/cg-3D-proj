// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Texture2D.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Carica un'immagine da disco in RAM tramite `stb_image`, la trasferisce
//      nella VRAM della GPU come oggetto `GL_TEXTURE_2D`, imposta i parametri di
//      wrapping e filtering, genera le mipmap e libera il buffer RAM.
//    - Gestisce il binding su una Texture Unit (`bind()`) e il rilascio RAII
//      nel distruttore (`glDeleteTextures`).
// 2. A CHI È COLLEGATA:
//    - Istanziata e condivisa tramite `std::shared_ptr` da `TextureLibrary`.
//    - Usata da `Renderer` durante il disegno delle istanze e da `GuiLayer`.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Convenzione UV OpenGL: l'origine (0, 0) è in basso a sinistra, quindi
//      `stbi_set_flip_vertically_on_load(true)` capovolge l'immagine in carico.
//    - Filtering Trilineare (`GL_LINEAR_MIPMAP_LINEAR`) in minificazione per
//      ridurre l'aliasing a distanza interpolando tra texel e livelli mipmap.
// ============================================================================

// Include la dichiarazione della classe Texture2D.
#include "Texture2D.h"
// Include stb_image per decodificare file PNG, JPG, BMP, TGA in pixel grezzi.
#include <stb_image.h>
// Include std::runtime_error per segnalare errori di caricamento immagine.
#include <stdexcept>
// Include utility standard (std::move, ecc.).
#include <utility>

// ============================================================================
// Costruttore: Caricamento Immagine e Creazione Texture GPU
// ============================================================================
// caricamento via stb_image + texturelibrary
Texture2D::Texture2D(const std::string& filename) : path_(filename) {
    // Variabili di output per larghezza, altezza e numero di canali originali dell'immagine.
    int w=0,h=0,channels=0;
    // Flip verticale dei pixel stb per allinearli alle coordinate UV OpenGL (origine in basso a sinistra).
    stbi_set_flip_vertically_on_load(true);
    // Carica l'immagine da disco forzando 4 canali (RGBA a 8 bit per canale).
    stbi_uc* pixels=stbi_load(filename.c_str(),&w,&h,&channels,4);
    // Se il file non esiste o non è decodificabile, lancia un'eccezione descrittiva.
    if (!pixels) throw std::runtime_error("Impossibile caricare texture: " + filename);
    // Genera un nuovo identificativo (handle) per la texture sulla GPU.
    glGenTextures(1,&id_);
    // Associa l'handle appena creato al target GL_TEXTURE_2D per configurarlo.
    glBindTexture(GL_TEXTURE_2D,id_);
    // Imposta il wrapping orizzontale (asse S/U) a GL_REPEAT per supportare il tiling UV.
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    // Imposta il wrapping verticale (asse T/V) a GL_REPEAT per supportare il tiling UV.
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    // Imposta il filtro di minificazione a trilineare (interpolazione lineare su texel e mipmap).
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    // Imposta il filtro di magnificazione a bilineare (interpolazione lineare dei 4 texel vicini).
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    // Trasferisce i pixel dalla RAM alla VRAM (livello 0, formato interno GL_RGBA8, formato sorgente GL_RGBA).
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    // Genera automaticamente tutti i livelli mipmap scalati (1/2, 1/4, ...) sulla GPU.
    glGenerateMipmap(GL_TEXTURE_2D);
    // Scollega la texture dal target GL_TEXTURE_2D per evitare modifiche accidentali successive.
    glBindTexture(GL_TEXTURE_2D,0);
    // Libera il buffer dei pixel in RAM ora che i dati risiedono in VRAM.
    stbi_image_free(pixels);
}

// ============================================================================
// Distruttore: Deallocazione RAII della Texture GPU
// ============================================================================
// Se l'ID è valido (diverso da 0), elimina l'oggetto texture dalla VRAM.
Texture2D::~Texture2D() { if(id_) glDeleteTextures(1,&id_); }

// ============================================================================
// Binding della Texture su una Texture Unit
// ============================================================================
void Texture2D::bind(unsigned int unit) const {
    // Seleziona la Texture Unit attiva (es. GL_TEXTURE0, GL_TEXTURE1, ...).
    glActiveTexture(GL_TEXTURE0+unit);
    // Associa questa texture 2D alla Texture Unit appena attivata per il campionamento nello shader.
    glBindTexture(GL_TEXTURE_2D,id_);
}
