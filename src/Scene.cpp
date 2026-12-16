// modificato per progetto
// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: Scene.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Implementa il grafo di scena a 2 livelli (`Object` -> `Instance`) e la
//      gestione centralizzata delle `Geometry` condivise su GPU.
//    - Calcola la matrice di trasformazione mondiale (`worldMatrix`), gestisce
//      la duplicazione/rimozione di oggetti e parti, e centra il pivot locale.
// 2. A CHI È COLLEGATO:
//    - Popolata da `main.cpp`, `ObjLoader`, `GeneraAmbiente` e `GuiLayer`.
//    - Interrogata da `Renderer`, `Picker`, `ViewportManager` e `InputController`.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Gerarchia delle trasformazioni:
//      `M_world = obj.modelMatrix * obj.normalizationMatrix * part.sourceTransform * part.modelMatrix`.
//    - Centratura del pivot senza salto visivo: compensa `obj.position` tramite
//      `(I - A) * (oldPivot - newPivot)` dove `A` è la parte lineare 3x3 di `obj.modelMatrix`.
// ============================================================================

#include "Scene.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

// ============================================================================
// Registrazione di una Nuova Geometria GPU
// ============================================================================
std::size_t Scene::addGeometry(const MeshData& data) {
    // Alloca una nuova Geometry (carica VAO/VBO/EBO su GPU) e la inserisce nell'archivio.
    geometries_.push_back(std::make_unique<Geometry>(data));
    // Restituisce l'indice appena assegnato alla nuova geometria.
    return geometries_.size() - 1;
}

// ============================================================================
// Creazione di un Nuovo Object Contenitore
// ============================================================================
std::size_t Scene::addObject(const std::string& name, const glm::mat4& normalization) {
    // Crea un Object vuoto sul stack.
    Object object;
    // Imposta il nome dell'oggetto.
    object.name = name;
    // Memorizza la matrice di normalizzazione iniziale (identità per primitive procedurali).
    object.normalizationMatrix = normalization;
    // Sposta l'Object nel vettore della scena evitando copie superflue.
    objects_.push_back(std::move(object));
    // Restituisce l'indice del nuovo Object.
    return objects_.size() - 1;
}

// ============================================================================
// Aggiunta di una Parte (Instance) a un Object Esistente
// ============================================================================
std::size_t Scene::addPart(std::size_t objectIndex, std::size_t geometryIndex,
                           const std::string& name, const glm::mat4& source) {
    // Verifica che l'indice della geometria sia valido prima di creare la parte.
    if (geometryIndex >= geometries_.size()) throw std::out_of_range("Geometry inesistente");
    // Recupera il riferimento all'Object proprietario (lancia out_of_range se indice invalido).
    auto& object = objects_.at(objectIndex);
    // Crea la nuova istanza/parte.
    Instance part;
    // Associa l'indice della geometria condivisa.
    part.geometryIndex = geometryIndex;
    // Imposta il nome della parte.
    part.name = name;
    // Imposta la trasformazione statica proveniente dal nodo Assimp (o identità).
    part.sourceTransform = source;
    // Aggiunge la parte alla lista di istanze dell'Object.
    object.instances.push_back(std::move(part));
    // Restituisce l'indice locale della parte all'interno dell'Object.
    return object.instances.size() - 1;
}

// ============================================================================
// Aggiunta Rapida di una Primitiva Indipendente (1 Object + 1 Instance)
// ============================================================================
std::size_t Scene::addInstance(std::size_t geometryIndex, const std::string& name) {
    // Calcola quale sarà l'indice globale (flat) della nuova istanza.
    const std::size_t first = instanceCount();
    // Crea un nuovo Object contenitore con lo stesso nome.
    const std::size_t object = addObject(name);
    // Aggiunge l'unica Instance all'Object appena creato.
    addPart(object, geometryIndex, name);
    // Restituisce l'indice lineare globale dell'istanza creata.
    return first;
}

// ============================================================================
// Conteggio Totale delle Istanze nella Scena
// ============================================================================
std::size_t Scene::instanceCount() const {
    // Accumulatore del numero totale di parti.
    std::size_t n = 0;
    // Somma il numero di Instance contenute in ciascun Object.
    for (const Object& object : objects_) n += object.instances.size();
    // Restituisce il totale.
    return n;
}

// ============================================================================
// Ricerca dell'Object Proprietario a partire dall'Indice Globale (Flat)
// ============================================================================
std::size_t Scene::ownerOf(std::size_t flat) const {
    // Scorre tutti gli Object tenendo conto di quante istanze contiene ciascuno.
    for (std::size_t i = 0; i < objects_.size(); ++i) {
        // Numero di parti dell'Object i-esimo.
        const auto n = objects_[i].instances.size();
        // Se flat cade nell'intervallo di questo Object, i è il proprietario.
        if (flat < n) return i;
        // Altrimenti sottrae le parti saltate e passa all'Object successivo.
        flat -= n;
    }
    // Se l'indice supera il numero totale di istanze, segnala errore.
    throw std::out_of_range("Indice istanza inesistente");
}

// ============================================================================
// Accesso Modificabile a un'Instance tramite Indice Globale (Flat)
// ============================================================================
Instance& Scene::instance(std::size_t flat) {
    // Scorre ogni Object della scena.
    for (Object& obj : objects_) {
        // Se flat rientra nelle istanze di questo Object, la restituisce per riferimento.
        if (flat < obj.instances.size()) return obj.instances[flat];
        // Sottrae la dimensione dell'Object corrente per proseguire la ricerca.
        flat -= obj.instances.size();
    }
    // Indice fuori dai limiti validi.
    throw std::out_of_range("Indice istanza inesistente");
}

// ============================================================================
// Accesso in Sola Lettura a un'Instance tramite Indice Globale (Flat)
// ============================================================================
const Instance& Scene::instance(std::size_t flat) const {
    // Scorre ogni Object della scena in sola lettura.
    for (const Object& obj : objects_) {
        // Se flat rientra nelle istanze di questo Object, restituisce il riferimento const.
        if (flat < obj.instances.size()) return obj.instances[flat];
        // Altrimenti scala flat e prosegue.
        flat -= obj.instances.size();
    }
    // Indice fuori dai limiti validi.
    throw std::out_of_range("Indice istanza inesistente");
}

// ============================================================================
// Calcolo della Matrice Model Mondiale (dato Object + Part)
// World model matrix
// ============================================================================
glm::mat4 Scene::worldMatrix(std::size_t objectIndex, const Instance& part) const {
    // Recupera l'Object proprietario.
    const Object& obj = objects_.at(objectIndex);
    // Compone le 4 matrici nell'ordine gerarchico:
    // trasf. Object -> normalizzazione OBJ -> trasf. nodo Assimp -> trasf. locale della parte.
    return obj.modelMatrix * obj.normalizationMatrix * part.sourceTransform * part.modelMatrix;
}

// ============================================================================
// Calcolo della Matrice Model Mondiale (ricerca automatica dell'Object)
// ============================================================================
glm::mat4 Scene::worldMatrix(const Instance& part) const {
    // Cerca l'Object che contiene l'indirizzo di memoria esatto di `part`.
    for (std::size_t i = 0; i < objects_.size(); ++i)
        for (const Instance& p : objects_[i].instances)
            // Confronta i puntatori per identificare l'istanza specifica.
            if (&p == &part) return worldMatrix(i, part);
    // Se la parte non appartiene a nessun Object della scena, lancia eccezione.
    throw std::invalid_argument("Instance non appartenente alla Scene");
}

// ============================================================================
// Verifica di Visibilità Effettiva di una Parte
// ============================================================================
bool Scene::isVisible(const Instance& part) const {
    // Se la parte stessa è nascosta, il risultato è subito false.
    if (!part.visible) return false;
    // Cerca l'Object proprietario e controlla che anch'esso sia visibile.
    for (const Object& obj : objects_)
        for (const Instance& p : obj.instances)
            if (&p == &part) return obj.visible;
    // Se non trovata nella scena, non è visibile.
    return false;
}

// ============================================================================
// Duplicazione di un Object Esistente (condividendo le Geometry GPU)
// ============================================================================
std::size_t Scene::duplicateObject(std::size_t sourceObjectId)
{
    // Copio l'Object originale (vengono copiati TRS, parti e indici alle Geometry, non i buffer GPU).
    Object copia = objects_.at(sourceObjectId);

    // Assegno un nome distintivo alla copia.
    copia.name += " (copia)";

    // Aggiungo il nuovo Object alla scena.
    objects_.push_back(std::move(copia));

    // Restituisco l'indice del nuovo Object.
    return objects_.size() - 1;
}

// ============================================================================
// Centratura del Pivot Locale dell'Object sul suo Bounding Box
// ============================================================================
bool Scene::centerObjectPivot(std::size_t id) {
    // Verifica la validità dell'indice dell'Object.
    if (id >= objects_.size()) return false;
    // Riferimento modificabile all'Object target.
    Object& obj = objects_[id];
    // Estremi inizializzati ai valori estremi opposti per accumulare il bounding box.
    glm::vec3 lo(std::numeric_limits<float>::max());
    glm::vec3 hi(std::numeric_limits<float>::lowest());
    // Flag che segnala se è stato trovato almeno un vertice valido.
    bool found = false;
    // Scorre tutte le parti visibili dell'Object per calcolare l'AABB nello spazio locale dell'Object.
    for (const Instance& part : obj.instances) {
        // Ignora le parti nascoste.
        if (!part.visible) continue;
        // Recupera la geometria associata alla parte.
        const Geometry& g = geometry(part.geometryIndex);
        // Salta eventuali geometrie vuote prive di ancora/vertici.
        if (!g.hasAnchor()) continue;
        // Il pivot e' espresso nel riferimento dell'Object:
        // NON includiamo obj.modelMatrix, che dipende gia' dal pivot.
        const glm::mat4 local = obj.normalizationMatrix *
                                part.sourceTransform * part.modelMatrix;
        // Trasforma tutti gli 8 vertici del bounding box della geometria nello spazio dell'Object.
        for (int corner = 0; corner < 8; ++corner) {
            // Seleziona min o max su ciascun asse in base ai bit di `corner` (0..7).
            const glm::vec3 q((corner & 1) ? g.boundsMax().x : g.boundsMin().x,
                              (corner & 2) ? g.boundsMax().y : g.boundsMin().y,
                              (corner & 4) ? g.boundsMax().z : g.boundsMin().z);
            // Applica la matrice locale al vertice dell'AABB.
            const glm::vec3 p = glm::vec3(local * glm::vec4(q, 1.0f));
            // Espande gli estremi complessivi lo e hi.
            lo = glm::min(lo, p);
            hi = glm::max(hi, p);
            found = true;
        }
    }
    // Se nessuna parte aveva vertici validi, non modifica nulla.
    if (!found) return false;
    // Calcola il centro geometrico dell'AABB locale come nuovo pivot.
    const glm::vec3 newPivot = 0.5f * (lo + hi);
    // Conserva la trasformazione mondiale anche se il pivot cambia quando
    // l'Object e' gia' ruotato o scalato.
    // T(p) T(c) A T(-c) = [A, p + (I-A)c].
    const glm::mat3 A(obj.modelMatrix);
    // Compensa la traslazione dell'Object affinché l'oggetto resti fermo sullo schermo.
    obj.position += (glm::mat3(1.0f) - A) * (obj.pivot - newPivot);
    // Assegna il nuovo pivot.
    obj.pivot = newPivot;
    // Abilita il disegno dell'ancora direttamente sul pivot.
    obj.anchorAtPivot = true;
    // Rigenera obj.modelMatrix con i nuovi valori di position e pivot.
    obj.updateModelMatrix();
    return true;
}

// ============================================================================
// Calcolo del Punto di Ancoraggio in Coordinate Mondo
// ============================================================================
bool Scene::objectAnchorWorld(std::size_t id, glm::vec3& center) const {
    // Controlla che l'indice sia valido.
    if (id >= objects_.size()) return false;
    // Riferimento in sola lettura all'Object.
    const Object& obj = objects_[id];
    // Se l'Object non è visibile o non è selezionabile, non espone alcuna ancora.
    if (!obj.visible || !obj.selectable) return false;
    // Se il flag anchorAtPivot è attivo, l'ancora coincide col pivot trasformato nel mondo.
    if (obj.anchorAtPivot) {
        // Punto fisso della rotazione: modelMatrix * pivot = position + pivot.
        center = glm::vec3(obj.modelMatrix * glm::vec4(obj.pivot, 1.0f));
        return true;
    }
    // Altrimenti calcola il centro del bounding box mondiale di tutte le parti selezionabili.
    glm::vec3 lo(std::numeric_limits<float>::max());
    glm::vec3 hi(std::numeric_limits<float>::lowest());
    bool found = false;
    // Scorre tutte le parti dell'Object.
    for (const Instance& p : obj.instances) {
        // Salta parti nascoste o non selezionabili.
        if (!p.visible || !p.selectable) continue;
        // Recupera la geometria della parte.
        const Geometry& g = geometry(p.geometryIndex);
        if (!g.hasAnchor()) continue;
        // Matrice completa da spazio locale della mesh a spazio mondo.
        const glm::mat4 M = worldMatrix(id, p);
        // Proietta gli 8 angoli dell'AABB locale in coordinate mondo.
        for (int corner = 0; corner < 8; ++corner) {
            const glm::vec3 q((corner & 1) ? g.boundsMax().x : g.boundsMin().x,
                              (corner & 2) ? g.boundsMax().y : g.boundsMin().y,
                              (corner & 4) ? g.boundsMax().z : g.boundsMin().z);
            const glm::vec3 w = glm::vec3(M * glm::vec4(q, 1));
            lo = glm::min(lo, w);
            hi = glm::max(hi, w);
            found = true;
        }
    }
    // Il centro mondiale è il punto medio tra lo e hi.
    if (found) center = 0.5f * (lo + hi);
    return found;
}

// ============================================================================
// Rimozione di un Object dalla Scena
// ============================================================================
void Scene::removeObject(std::size_t id) {
    // Se l'indice è valido, rimuove l'Object dal vettore (le Geometry restano nell'archivio).
    if (id < objects_.size()) objects_.erase(objects_.begin() + static_cast<std::ptrdiff_t>(id));
}

// ============================================================================
// Rimozione di una Singola Instance tramite Indice Globale (Flat)
// ============================================================================
void Scene::removeInstance(std::size_t flat) {
    // Scorre gli Object per individuare quello che contiene l'istanza `flat`.
    for (std::size_t i=0; i<objects_.size(); ++i) {
        auto& parts = objects_[i].instances;
        // Se `flat` rientra nelle parti dell'Object i-esimo:
        if (flat < parts.size()) {
            // Elimina la parte specifica dal vettore dell'Object.
            parts.erase(parts.begin() + static_cast<std::ptrdiff_t>(flat));
            // Se l'Object è rimasto senza parti, rimuove anche l'Object stesso.
            if (parts.empty()) removeObject(i);
            return;
        }
        // Altrimenti scala `flat` e passa all'Object successivo.
        flat -= parts.size();
    }
}

// ============================================================================
// Estrazione AABB Mondiali per Tutti gli Ostacoli Collidibili
// ============================================================================
// COLLISIONI
std::vector<AABB> Scene::collidableAABBs() const {
    std::vector<AABB> boxes;
    // Esamina ogni Object della scena: considera solo quelli visibili e marcati collidable.
    for (std::size_t o = 0; o < objects_.size(); ++o) {
        const Object& obj = objects_[o];
        if (!obj.visible || !obj.collidable) continue;

        for (const Instance& part : obj.instances) {
            if (!part.visible) continue;
            const Geometry& g = *geometries_.at(part.geometryIndex);
            const glm::vec3 bmin = g.boundsMin();
            const glm::vec3 bmax = g.boundsMax();
            const glm::mat4 M = worldMatrix(o, part);

            // Trasforma gli 8 vertici dell'AABB locale in spazio mondo per ricavare l'AABB mondiale.
            glm::vec3 wmin(std::numeric_limits<float>::max());
            glm::vec3 wmax(-std::numeric_limits<float>::max());
            for (int ix = 0; ix < 2; ++ix) {
                for (int iy = 0; iy < 2; ++iy) {
                    for (int iz = 0; iz < 2; ++iz) {
                        const glm::vec3 corner(
                            ix ? bmax.x : bmin.x,
                            iy ? bmax.y : bmin.y,
                            iz ? bmax.z : bmin.z
                        );
                        const glm::vec3 wp = glm::vec3(M * glm::vec4(corner, 1.0f));
                        wmin = glm::min(wmin, wp);
                        wmax = glm::max(wmax, wp);
                    }
                }
            }
            boxes.push_back(AABB{wmin, wmax});
        }
    }
    return boxes;
}

// ============================================================================
// Risoluzione Collisione Sfera (Camera) vs AABB (Ostacoli) con Scorrimento
// ============================================================================
// COLLISIONI
bool Scene::resolveSphereCollision(glm::vec3& center, float radius, const std::vector<AABB>& boxes) {
    bool collided = false;
    const float r2 = radius * radius;

    // 2 passaggi per gestire in modo stabile anche gli spigoli tra due pareti adiacenti.
    for (int iter = 0; iter < 2; ++iter) {
        for (const AABB& box : boxes) {
            // Punto dell'AABB più vicino al centro della sfera (della camera)
            // box.min e box.max sono i limiti dell'AABB di un ostacolo
            // Blocco ogni coordinata (x,y,z) di center dentro l'intervallo box indicato
            const glm::vec3 closest = glm::clamp(center, box.min, box.max);
            // Distanza dal quadrato rispetto al centro
            const glm::vec3 diff = center - closest;
            const float dist2 = glm::dot(diff, diff);

            if (dist2 < r2) {
                collided = true;
                if (dist2 > 1e-8f) {
                    // Spinge il centro lungo la normale minima fino alla distanza `radius`.
                    const float dist = std::sqrt(dist2);
                    // Spinta perpendicolare:
                    // se la vista è inclinata e sono schiacciato contro un ostacolo, 
                    // potrebbe capitare di andare verso su o giu o, al contrario verso dx o sx
                    center += (diff / dist) * (radius - dist);
                } else {
                    // Caso limite: centro esattamente dentro l'AABB; esce lungo l'asse più vicino.
                    const float dxMin = center.x - box.min.x;
                    const float dxMax = box.max.x - center.x;
                    const float dyMin = center.y - box.min.y;
                    const float dyMax = box.max.y - center.y;
                    const float dzMin = center.z - box.min.z;
                    const float dzMax = box.max.z - center.z;
                    const float minPen = std::min({dxMin, dxMax, dyMin, dyMax, dzMin, dzMax});
                    if (minPen == dxMin) center.x = box.min.x - radius;
                    else if (minPen == dxMax) center.x = box.max.x + radius;
                    else if (minPen == dyMin) center.y = box.min.y - radius;
                    else if (minPen == dyMax) center.y = box.max.y + radius;
                    else if (minPen == dzMin) center.z = box.min.z - radius;
                    else center.z = box.max.z + radius;
                }
            }
        }
    }
    return collided;
}
