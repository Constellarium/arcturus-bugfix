// Mesh.h - the per-node mesh of an .rsm model.
//
// The RSM loader creates one CMesh per node and keeps it at node +0x34.
// The loader allocates 0x1C bytes; the constructor clears only the first
// 0x18: three counts, then three arrays.
//
//   +0x00  vertex count            +0x0C  vertices  (D3DVECTOR[n])
//   +0x04  face count              +0x10  texture vertices (CTexVertex[n])
//   +0x08  texture-vertex count    +0x14  faces (CFace[n])
//   +0x18  not set by the constructor and not used by the loader;
//          its user, if any, is not found yet
//
// The vertex array is built with the vector-constructor iterator and the
// empty D3DVECTOR constructor (D3D_OVERLOADS), so it is a
// "new D3DVECTOR[n]". The other two element types have no constructor, so
// their arrays are plain operator new calls.

#ifndef ARC_MESH_H
#define ARC_MESH_H

#ifndef D3D_OVERLOADS
#define D3D_OVERLOADS
#endif
#include <math.h>
#include <d3dtypes.h>

// One texture vertex, 12 bytes (an .rsm 1.1 file stores only u and v; the
// loader then sets the colour to 0xFFFFFFFF).
struct CTexVertex
{
    DWORD color;    // +0x00
    float u;        // +0x04
    float v;        // +0x08
};

// One face of an .rsm 1.1 file, 20 bytes: no smoothing group, and the
// two-sided flag sits right after the padding.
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
    // Take a 1.1 face. It copies the seven index words and nothing else,
    // so the padding and twoSided keep whatever was in memory
    // (bug; the loader clears smoothGroup itself).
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
    CMesh();                                          // 004202C0
    ~CMesh();                                         // 00420309
    void Alloc(int faces, int vertices, int texVertices);  // 0042031C
    void Free();                                      // 004203F8

    int         m_numVertices;     // +0x00
    int         m_numFaces;        // +0x04
    int         m_numTexVertices;  // +0x08
    D3DVECTOR*  m_vertices;        // +0x0C
    CTexVertex* m_texVertices;     // +0x10
    CFace*      m_faces;           // +0x14
    int         m_unknown18;       // +0x18, left uninitialised
};

#endif // ARC_MESH_H
