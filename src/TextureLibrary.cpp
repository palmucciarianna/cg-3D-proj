// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: TextureLibrary.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa il metodo `load()` che normalizza il percorso del file su
//      disco, controlla se la texture è già presente e viva nella cache
//      `weak_ptr`, e solo in caso negativo crea una nuova `Texture2D`.
// 2. A CHI È COLLEGATA:
//    - Dichiarata in `TextureLibrary.h`, istanziata in `main.cpp`.
//    - Invocata da `ObjLoader` (per le texture dei file `.mtl`) e da `GuiLayer`.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Pattern Flyweight + RAII: evita duplicati identici in VRAM; grazie a
//      `std::weak_ptr::lock()`, la cache non impedisce la distruzione automatica
//      della texture quando nessun materiale la referenzia più.
// ============================================================================

// Include la dichiarazione della classe TextureLibrary.
#include "TextureLibrary.h"
// Include std::filesystem per convertire e normalizzare i percorsi su disco in modo portabile.
#include <filesystem>

// ============================================================================
// Caricamento con Cache delle Texture 2D
// ============================================================================
std::shared_ptr<Texture2D> TextureLibrary::load(const std::string& filename) {
    // Alias breve per il namespace std::filesystem.
    namespace fs=std::filesystem;
    // Calcola il percorso assoluto e lo normalizza (risolve `.` e `..`) per usare una chiave univoca.
    const std::string key=fs::absolute(fs::path(filename)).lexically_normal().string();
    // Cerca la chiave normalizzata nella mappa hash della cache.
    auto it=cache_.find(key);
    // Se la voce esiste nella mappa, prova a promuovere il weak_ptr a shared_ptr tramite lock().
    if(it!=cache_.end()) if(auto existing=it->second.lock()) return existing;
    // Se assente o scaduta, alloca una nuova Texture2D (che carica l'immagine su GPU) gestita da shared_ptr.
    auto texture=std::make_shared<Texture2D>(key);
    // Salva un weak_ptr alla nuova texture nella cache senza incrementare il reference count.
    cache_[key]=texture;
    // Restituisce lo shared_ptr al chiamante.
    return texture;
}
