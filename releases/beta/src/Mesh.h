// Mesh.h - the per-node mesh of an .rsm model (1999 trial).
//
// The trial's CMesh is the same 0x1C bytes as the later game's
// (src/ArcExe/Mesh.h) but has no destructor and no Alloc: the loader
// (C3dModelRes::Load) allocates the three arrays itself, and
// C3dModelNode::Free calls Free() and then deletes the mesh. The same-named
// header in src/ArcExe is hidden by this one.
//
//   +0x00  vertex count            +0x0C  vertices  (D3DVECTOR[n])
//   +0x04  face count              +0x10  texture vertices (CTexVertex[n])
//   +0x08  texture-vertex count    +0x14  faces (CFace[n])
//   +0x18  never set (uninitialised, never read)

#ifndef TRIAL_MESH_H
#define TRIAL_MESH_H

#include <math.h>
#include <d3dtypes.h>
#include "Math3d.h"

// One texture vertex, 12 bytes (an .rsm 1.1 file stores only u and v; the
// loader then sets the colour to 0xFFFFFFFF).
struct CTexVertex
{
    DWORD color;    // +0x00
    float u;        // +0x04
    float v;        // +0x08
};

// One face of an .rsm 1.1 file, 20 bytes.
struct CFace11
{
    WORD vertex[3];     // +0x00
    WORD texVertex[3];  // +0x06
    WORD texture;       // +0x0C
    WORD pad;           // +0x0E
    int  twoSided;      // +0x10
};

// One face, 24 bytes.
struct CFace
{
    // The loader copies the seven index words of a 1.1 face (inline in
    // C3dModelRes::Load, 0041EE..) and clears smoothGroup; pad and twoSided
    // keep whatever the allocation held (the same bug as the later game's
    // BUG-RES-005).
    CFace& operator=(const CFace11& f)
    {
        vertex[0] = f.vertex[0];
        vertex[1] = f.vertex[1];
        vertex[2] = f.vertex[2];
        texVertex[0] = f.texVertex[0];
        texVertex[1] = f.texVertex[1];
        texVertex[2] = f.texVertex[2];
        texture = f.texture;
        return *this;
    }

    WORD vertex[3];     // +0x00 indices into the vertex array
    WORD texVertex[3];  // +0x06 indices into the texture-vertex array
    WORD texture;       // +0x0C index into the node's texture list
    WORD pad;           // +0x0E
    int  twoSided;      // +0x10
    int  smoothGroup;   // +0x14
};

class CMesh
{
public:
    CMesh();            // 004133B0 (trial 00412430)
    ~CMesh();           // 004133D0 (trial 00412450): a jump to Free (never called by the loader's code)
    void Free();        // 004133E0 (trial 00412460): delete faces, vertices and texture vertices

    int         m_numVertices;     // +0x00
    int         m_numFaces;        // +0x04
    int         m_numTexVertices;  // +0x08
    CVector*    m_vertices;        // +0x0C (CVector, not D3DVECTOR: the Beta's
                                   //  new[] keeps the empty-constructor loop of C3dModelRes::Load)
    CTexVertex* m_texVertices;     // +0x10
    CFace*      m_faces;           // +0x14
    int         m_unknown18;       // +0x18, left uninitialised
};

#endif // TRIAL_MESH_H
