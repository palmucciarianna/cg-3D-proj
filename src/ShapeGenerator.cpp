// ============================================================================
// GUIDA RAPIDA PER L'ORALE - IMPLEMENTAZIONE: ShapeGenerator.cpp
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Genera proceduralmente su CPU le mesh (vertici + indici) delle 7 primitive
//      geometriche di base: cubo, piano, piramide, sfera, toro, cilindro, cono.
//    - Calcola per ciascuna primitiva posizioni, colori, normali e coordinate UV
//      con ordine dei vertici antiorario (CCW) rivolto verso l'esterno.
// 2. A CHI È COLLEGATO:
//    - Restituisce `MeshData` consumati da `Scene::addGeometry()` -> `Geometry`.
//    - Invocata da `main.cpp` all'avvio e da `Renderer` per la sfera della luce.
// 3. FORMULE & PRINCIPI CG CHIAVE:
//    - Superfici parametriche: sfera `(phi, theta)`, toro `(u, v)`, cilindro e cono.
//    - Back-face culling & winding order: triangoli in senso antiorario (CCW).
//    - Cuciture UV e spigoli netti: duplicazione dei vertici dove cambiano la
//      normale (facce piane, basi del cilindro/cono) o la coordinata U (da 1 a 0).
// ============================================================================

#include "ShapeGenerator.h"
#include <glm/gtc/constants.hpp>
#include <glm/geometric.hpp>
#include <algorithm>
#include <cmath>

namespace {
// Le coordinate UV sono definite localmente ad ogni primitiva.
// Le geometrie chiuse duplicano i vertici sulle cuciture dove U passa da 1 a 0.
// Cubo, piano e piramide: proiezioni piane; sfera e toro: parametrizzazioni;
// cilindro e cono: mappatura laterale e dischi con UV indipendenti.

// Colore bianco di default (RGBA) assegnato a tutti i vertici generati.
const glm::vec4 WHITE(1.0f);

// Ogni faccia planare possiede vertici indipendenti: spigoli netti e UV coerenti.
// Funzione helper che aggiunge un singolo triangolo (3 vertici e 3 indici) alla MeshData.
void triangle(MeshData& m, const Vertex& a, const Vertex& b, const Vertex& c) {
    // Ricava l'indice di partenza pari al numero attuale di vertici già presenti nella mesh.
    const unsigned start=static_cast<unsigned>(m.vertices.size());
    // Inserisce i tre vertici in coda all'array dei vertici.
    m.vertices.insert(m.vertices.end(), {a,b,c});
    // Inserisce i tre indici consecutivi nell'array degli indici (ordine a -> b -> c).
    m.indices.insert(m.indices.end(), {start,start+1,start+2});
}

// Funzione helper che costruisce un Vertex completo a partire da posizione, normale e UV.
Vertex vertex(glm::vec3 p, glm::vec3 n, glm::vec2 uv) {
    // Crea il vertice, imposta posizione e colore bianco di base.
    Vertex v; v.position=p; v.color=WHITE;
    // Normalizza il vettore normale (lunghezza unitaria) e assegna le coordinate texture UV, poi ritorna.
    v.normal=glm::normalize(n); v.texCoord=uv; return v;
}

// Funzione helper che costruisce un quadrilatero (a, b, c, d) suddividendolo in 2 triangoli CCW.
void quad(MeshData& m, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
          glm::vec3 normal) {
    // Primo triangolo (a, b, c) con UV (0,0), (1,0), (1,1).
    triangle(m,vertex(a,normal,{0,0}),vertex(b,normal,{1,0}),vertex(c,normal,{1,1}));
    // Secondo triangolo (a, c, d) con UV (0,0), (1,1), (0,1).
    triangle(m,vertex(a,normal,{0,0}),vertex(c,normal,{1,1}),vertex(d,normal,{0,1}));
}
}

// ============================================================================
// Generazione del Cubo [-1, 1]^3
// ============================================================================
MeshData ShapeGenerator::cube() {
    // Struttura MeshData risultante.
    MeshData m;
    // Definisce gli 8 vertici del cubo (i pedici 0/1 indicano -1/+1 su X, Y, Z).
    const glm::vec3 p000(-1,-1,-1),p001(-1,-1,1),p010(-1,1,-1),p011(-1,1,1);
    const glm::vec3 p100(1,-1,-1),p101(1,-1,1),p110(1,1,-1),p111(1,1,1);
    // Faccia anteriore (+Z) con normale (0, 0, 1).
    quad(m,p001,p101,p111,p011,{0,0,1});
    // Faccia posteriore (-Z) con normale (0, 0, -1).
    quad(m,p100,p000,p010,p110,{0,0,-1});
    // Faccia destra (+X) con normale (1, 0, 0).
    quad(m,p101,p100,p110,p111,{1,0,0});
    // Faccia sinistra (-X) con normale (-1, 0, 0).
    quad(m,p000,p001,p011,p010,{-1,0,0});
    // Faccia superiore (+Y) con normale (0, 1, 0).
    quad(m,p011,p111,p110,p010,{0,1,0});
    // Faccia inferiore (-Y) con normale (0, -1, 0).
    quad(m,p000,p100,p101,p001,{0,-1,0});
    // Restituisce la mesh del cubo completa.
    return m;
}

// ============================================================================
// Generazione del Piano Orizzontale (y = 0, lato 1)
// ============================================================================
MeshData ShapeGenerator::plane() {
    // Struttura MeshData risultante.
    MeshData m;
    // Crea un singolo quad sul piano XZ tra -0.5 e +0.5 con normale rivolta verso +Y.
    quad(m,{-0.5f,0,0.5f},{0.5f,0,0.5f},{0.5f,0,-0.5f},
         {-0.5f,0,-0.5f},{0,1,0});
    // Restituisce la mesh del piano.
    return m;
}

// ============================================================================
// Generazione della Piramide a Base Quadrata
// ============================================================================
MeshData ShapeGenerator::pyramid() {
    // Struttura MeshData risultante.
    MeshData m;
    // Definisce i 4 angoli della base a y=0 e il vertice di punta (tip) a y=1.
    const glm::vec3 p0(-1,0,1),p1(1,0,1),p2(1,0,-1),p3(-1,0,-1),tip(0,1,0);
    // Costruisce la base quadrata rivolta verso il basso (normale -Y).
    quad(m,p0,p3,p2,p1,{0,-1,0});
    // Lambda per costruire ciascuna faccia triangolare laterale dato lo spigolo di base (a, b).
    auto side=[&](glm::vec3 a,glm::vec3 b) {
        // Calcola la normale della faccia tramite prodotto vettoriale (b - a) x (tip - a) normalizzato.
        const glm::vec3 n=glm::normalize(glm::cross(b-a,tip-a));
        // Aggiunge il triangolo (a, b, tip) con la normale calcolata e coordinate UV triangolari.
        triangle(m,vertex(a,n,{0,0}),vertex(b,n,{1,0}),vertex(tip,n,{0.5f,1}));
    };
    // Genera le 4 facce laterali in ordine antiorario attorno alla base.
    side(p0,p1);side(p1,p2);side(p2,p3);side(p3,p0);
    // Restituisce la mesh della piramide.
    return m;
}

// ============================================================================
// Generazione della Sfera Parametrica (raggio = 1)
// ============================================================================
MeshData ShapeGenerator::sphere(int slices,int stacks) {
    // Impone un numero minimo di suddivisioni (almeno 3 meridiani e 2 paralleli).
    slices=std::max(slices,3); stacks=std::max(stacks,2);
    // Struttura MeshData risultante.
    MeshData m;
    // Campiona la griglia di vertici: j scorre la colatitudine phi in [0, pi].
    for(int j=0;j<=stacks;++j) {
        // Calcola l'angolo polare phi dal polo nord (0) al polo sud (pi).
        const float phi=glm::pi<float>()*float(j)/stacks;
        // i scorre la longitudine theta in [0, 2*pi] (con i=slices che duplica i=0 per la cucitura UV).
        for(int i=0;i<=slices;++i) {
            // Calcola l'angolo azimutale theta attorno all'asse Y.
            const float theta=glm::two_pi<float>()*float(i)/slices;
            // Conversione da coordinate sferiche a cartesiane (raggio unitario):
            // x = sin(phi)*cos(theta), y = cos(phi), z = sin(phi)*sin(theta).
            glm::vec3 p(std::sin(phi)*std::cos(theta),std::cos(phi),
                        std::sin(phi)*std::sin(theta));
            // Per la sfera unitaria centrata nell'origine, la normale coincide con la posizione p.
            m.vertices.push_back(vertex(p,p,{float(i)/slices,1.0f-float(j)/stacks}));
        }
    }
    // Collega i vertici della griglia in triangoli tramite indici EBO.
    for(int j=0;j<stacks;++j) for(int i=0;i<slices;++i) {
        // Indici dei vertici della cella corrente: a (alto-sx) e b (basso-sx).
        unsigned a=j*(slices+1)+i, b=a+slices+1;
        // CCW rivolto all'esterno, senza triangoli degeneri ai poli.
        // Nella prima fascia (j==0) il lato superiore collassa al polo nord, quindi si salta il primo triangolo.
        if(j>0) m.indices.insert(m.indices.end(),{a,a+1,b});
        // Nell'ultima fascia (j==stacks-1) il lato inferiore collassa al polo sud, quindi si salta il secondo triangolo.
        if(j<stacks-1) m.indices.insert(m.indices.end(),{a+1,b+1,b});
    }
    // Restituisce la mesh della sfera.
    return m;
}

// ============================================================================
// Generazione del Toro Parametrico (R = 1.0, r = 0.35)
// ============================================================================
MeshData ShapeGenerator::torus(int slices,int rings) {
    // Impone almeno 3 suddivisioni sia per l'anello principale che per la sezione tubolare.
    slices=std::max(slices,3);rings=std::max(rings,3);
    // Struttura MeshData risultante.
    MeshData m;
    // R = raggio dal centro del toro al centro del tubo; r = raggio della sezione del tubo.
    const float R=1.0f,r=0.35f;
    // j scorre l'angolo v attorno alla sezione trasversale del tubo [0, 2*pi].
    for(int j=0;j<=rings;++j) {
        const float v=glm::two_pi<float>()*float(j)/rings;
        // i scorre l'angolo u attorno all'asse Y principale del toro [0, 2*pi].
        for(int i=0;i<=slices;++i) {
            const float u=glm::two_pi<float>()*float(i)/slices;
            // Distanza radiale dal centro del toro nel piano XZ.
            const float radial=R+r*std::cos(v);
            // Posizione parametrica del punto sulla superficie del toro.
            glm::vec3 p(radial*std::cos(u),r*std::sin(v),radial*std::sin(u));
            // Normale uscente dal centro del tubo verso il punto p.
            glm::vec3 n(std::cos(v)*std::cos(u),std::sin(v),std::cos(v)*std::sin(u));
            // Aggiunge il vertice con le rispettive coordinate UV normalizzate in [0, 1].
            m.vertices.push_back(vertex(p,n,{float(i)/slices,float(j)/rings}));
        }
    }
    // Genera i due triangoli per ogni quadrilatero della griglia (u, v).
    for(int j=0;j<rings;++j) for(int i=0;i<slices;++i) {
        unsigned a=j*(slices+1)+i,b=a+slices+1;
        // In questa parametrizzazione: (dP/dv) x (dP/du) punta all'esterno.
        m.indices.insert(m.indices.end(),{a,b,a+1, a+1,b,b+1});
    }
    // Restituisce la mesh del toro.
    return m;
}

// ============================================================================
// Generazione del Cilindro (raggio = 1, y in [-1, 1])
// ============================================================================
MeshData ShapeGenerator::cylinder(int slices) {
    // Impone almeno 3 lati per approssimare la circonferenza.
    slices=std::max(slices,3); MeshData m;
    // Laterale: normali radiali. Vertici della cucitura duplicati per UV.
    for(int i=0;i<=slices;++i) {
        // Parametro u in [0, 1] e corrispondente angolo azimutale a in [0, 2*pi].
        const float u=float(i)/slices, a=glm::two_pi<float>()*u;
        // Normale orizzontale radiale sul piano XZ.
        const glm::vec3 n(std::cos(a),0,std::sin(a));
        // Vertice inferiore (y=-1, v=0) e vertice superiore (y=+1, v=1) lungo la generatrice.
        m.vertices.push_back(vertex({n.x,-1,n.z},n,{u,0}));
        m.vertices.push_back(vertex({n.x,1,n.z},n,{u,1}));
    }
    // Collega le coppie di vertici della superficie laterale in 2 triangoli per settore.
    for(int i=0;i<slices;++i) {
        const unsigned a=2*i,b=a+2;
        m.indices.insert(m.indices.end(),{a,a+1,b,b,a+1,b+1});
    }
    // Basi con normali separate: il bordo deve rimanere spigoloso.
    for(int i=0;i<slices;++i) {
        // Angoli iniziale e finale dello spicchio i-esimo.
        float a=glm::two_pi<float>()*float(i)/slices;
        float b=glm::two_pi<float>()*float(i+1)/slices;
        // Punti sul bordo inferiore (y=-1) e superiore (y=+1).
        glm::vec3 lo(std::cos(a),-1,std::sin(a)),ln(std::cos(b),-1,std::sin(b));
        glm::vec3 hi(std::cos(a),1,std::sin(a)),hn(std::cos(b),1,std::sin(b));
        // Proiezione planare delle coordinate XZ nello spazio UV [0, 1]^2.
        auto uv=[](glm::vec3 p){return glm::vec2(p.x*.5f+.5f,p.z*.5f+.5f);};
        // Triangolo dello spicchio della base inferiore (normale 0, -1, 0).
        triangle(m,vertex({0,-1,0},{0,-1,0},{.5f,.5f}),vertex(lo,{0,-1,0},uv(lo)),vertex(ln,{0,-1,0},uv(ln)));
        // Triangolo dello spicchio della base superiore (normale 0, 1, 0).
        triangle(m,vertex({0,1,0},{0,1,0},{.5f,.5f}),vertex(hn,{0,1,0},uv(hn)),vertex(hi,{0,1,0},uv(hi)));
    }
    // Restituisce la mesh del cilindro.
    return m;
}

// ============================================================================
// Generazione del Cono (raggio base = 1, altezza = 2, y in [-1, 1])
// ============================================================================
MeshData ShapeGenerator::cone(int slices) {
    // Impone almeno 3 lati per la base circolare.
    slices=std::max(slices,3); MeshData m;
    // Cono: r=1, altezza=2, quindi normale laterale n=(cos t, r/h, sin t).
    // Vertice di punta del cono.
    const glm::vec3 top(0,1,0);
    // Costruisce la superficie laterale e il disco di base spicchio per spicchio.
    for(int i=0;i<slices;++i) {
        // Coordinate u e angoli agli estremi dello spicchio i-esimo.
        const float u0=float(i)/slices,u1=float(i+1)/slices;
        const float a=glm::two_pi<float>()*u0,b=glm::two_pi<float>()*u1;
        // Due punti consecutivi sul bordo circolare inferiore (y=-1).
        const glm::vec3 p0(std::cos(a),-1,std::sin(a));
        const glm::vec3 p1(std::cos(b),-1,std::sin(b));
        // Normali inclinate per i due punti di base (rapporto r/h = 1/2 = 0.5).
        const glm::vec3 n0=glm::normalize(glm::vec3(std::cos(a),.5f,std::sin(a)));
        const glm::vec3 n1=glm::normalize(glm::vec3(std::cos(b),.5f,std::sin(b)));
        // Angolo medio dello spicchio per calcolare la normale del vertice in punta.
        const float mid=(a+b)*.5f;
        const glm::vec3 nt=glm::normalize(glm::vec3(std::cos(mid),.5f,std::sin(mid)));
        // Rivolto all'esterno: p0, top, p1.
        triangle(m,vertex(p0,n0,{u0,0}),vertex(top,nt,{(u0+u1)*.5f,1}),vertex(p1,n1,{u1,0}));
        // Proiezione planare XZ -> UV per il disco di base.
        auto uv=[](glm::vec3 p){return glm::vec2(p.x*.5f+.5f,p.z*.5f+.5f);};
        // Triangolo della base inferiore con normale rivolta verso -Y.
        triangle(m,vertex({0,-1,0},{0,-1,0},{.5f,.5f}),
                   vertex(p0,{0,-1,0},uv(p0)),vertex(p1,{0,-1,0},uv(p1)));
    }
    // Restituisce la mesh del cono.
    return m;
}
