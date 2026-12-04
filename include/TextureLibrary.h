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

#pragma once
#include "Texture2D.h"
#include <memory>
#include <string>
#include <unordered_map>

class TextureLibrary {
public:
    std::shared_ptr<Texture2D> load(const std::string& filename);
private:
    std::unordered_map<std::string,std::weak_ptr<Texture2D>> cache_;
};
