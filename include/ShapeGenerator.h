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
    static MeshData cube();
    static MeshData plane();
    static MeshData pyramid();
    static MeshData sphere(int slices=32, int stacks=16);
    static MeshData torus(int slices=36, int rings=18);
    static MeshData cylinder(int slices=36);
    static MeshData cone(int slices=36);
};
