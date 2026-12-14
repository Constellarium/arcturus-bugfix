// mesh.cpp - CMesh (004133B0 (trial 00412430)-00412480). The constructor and Free are the
// same code as the later game's (src/ArcExe/rsm_mesh.cpp); the trial has
// no Alloc and no separate destructor body.

#include "Common.h"
#include "Mesh.h"

CMesh::CMesh()
{
    // 004133B0 (trial 00412430): clears the first six words; +0x18 is left alone
    m_numVertices = 0;
    m_numFaces = 0;
    m_numTexVertices = 0;
    m_vertices = 0;
    m_texVertices = 0;
    m_faces = 0;
}

CMesh::~CMesh()
{
    // 004133D0 (trial 00412450): nothing but a jump to Free
    Free();
}

void CMesh::Free()
{
    // 004133E0 (trial 00412460)
    if (m_faces != 0)
    {
        delete[] m_faces;
        m_faces = 0;
    }
    if (m_vertices != 0)
    {
        delete[] m_vertices;
        m_vertices = 0;
    }
    if (m_texVertices != 0)
    {
        delete[] m_texVertices;
        m_texVertices = 0;
    }
    // the counts go too (retail stores 0 at +0, +4, +8 after the arrays)
    m_numVertices = 0;
    m_numFaces = 0;
    m_numTexVertices = 0;
}
