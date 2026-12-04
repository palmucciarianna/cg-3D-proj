// ============================================================================
// GUIDA RAPIDA PER L'ORALE - CLASSE: ShapeGenerator (Generatori Primitive 3D)
// ----------------------------------------------------------------------------
// 1. A COSA SERVE:
//    - Factory statica che genera proceduralmente su CPU il `MeshData` (vertici,
//      normali, UV, colori e indici) delle primitive 3D di base: Cubo, Piano,
//      Piramide, Sfera, Toro, Cilindro e Cono.
//
// 2. A CHI È COLLEGATA:
//    - Invocata in: `main.cpp` per popolare `geometryIds` nella `Scene` e in
//      `Renderer` per generare la sfera del marcatore luce.
//
// 3. FORMULE & PRINCIPI DI COMPUTER GRAPHICS:
//    - Superfici Parametriche: sfera, toro, cilindro e cono sono campionati tramite
//      coordinate polari/sferiche/toroidali `(u, v) -> (x, y, z)` con calcolo
//      analitico delle normali e delle coordinate texture `(u, v)`.
// ============================================================================

#pragma once
#include "MeshData.h"
class ShapeGenerator {
public:
    // Genera un cubo centrato nell'origine con estensione [-1, 1] su ogni asse (6 facce, 12 triangoli).
    static MeshData cube();
    // Genera un piano orizzontale sul piano XZ (y = 0) di lato 1 (da -0.5 a +0.5).
    static MeshData plane();
    // Genera una piramide a base quadrata (y in [0, 1]) con 4 facce laterali e 1 base.
    static MeshData pyramid();
    // Genera una sfera unitaria (raggio 1) campionata in coordinate sferiche (slices = meridiani, stacks = paralleli).
    static MeshData sphere(int slices=32, int stacks=16);
    // Genera un toro (ciambella) con raggio maggiore R=1.0 e raggio minore r=0.35.
    static MeshData torus(int slices=36, int rings=18);
    // Genera un cilindro unitario (raggio 1, altezza 2 da y=-1 a y=+1) con basi superiore e inferiore.
    static MeshData cylinder(int slices=36);
    // Genera un cono unitario (raggio base 1 a y=-1, punta a y=+1) con disco di base.
    static MeshData cone(int slices=36);
};
