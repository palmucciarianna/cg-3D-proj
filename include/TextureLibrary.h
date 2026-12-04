// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: TextureLibrary (Cache Texture Condivise)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Evita il caricamento duplicato della stessa immagine su GPU mantenendo una
//      mappa `path -> std::weak_ptr<Texture2D>`. Se una texture è già in memoria,
//      restituisce il puntatore condiviso esistente; altrimenti la carica da disco.
//
// 2. A CHI È COLLEGATA:
//    - Creata in: `main.cpp`.
//    - Usata da: `GuiLayer` (elenco texture e anteprima) e `ObjLoader` (texture MTL).
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Gestione Risorse Condivise (Flyweight + RAII): grazie a `std::weak_ptr`,
//      quando nessun `Material` o anteprima punta più a una `Texture2D`, la
//      memoria GPU viene liberata automaticamente.
// ============================================================================

// Guard per evitare inclusioni multiple dell'header.
#pragma once
// Include Texture2D per gestire il tipo puntato da shared_ptr e weak_ptr.
#include "Texture2D.h"
// Include smart pointer (std::shared_ptr e std::weak_ptr) per gestione automatica della memoria.
#include <memory>
// Include std::string per le chiavi della mappa (percorsi normalizzati dei file).
#include <string>
// Include std::unordered_map per la cache O(1) delle texture caricate.
#include <unordered_map>

// Cache condivisa di texture 2D basata su weak_ptr (pattern Flyweight + RAII).
class TextureLibrary {
public:
    // Carica una texture dal percorso `filename` o restituisce quella già in cache se ancora viva.
    std::shared_ptr<Texture2D> load(const std::string& filename);
private:
    // Mappa percorso assoluto normalizzato -> weak_ptr alla Texture2D (non trattiene la risorsa in vita).
    std::unordered_map<std::string,std::weak_ptr<Texture2D>> cache_;
};
