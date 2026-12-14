// rsm_mesh.cpp - the mesh of one .rsm model node.
//
// The loader calls the constructor and then allocates and fills the three
// arrays itself. Nothing in the game calls Alloc.

#include "Common.h"
#include "Mesh.h"

CMesh::CMesh()
{
    m_numVertices = 0;
    m_numFaces = 0;
    m_numTexVertices = 0;
    m_vertices = 0;
    m_texVertices = 0;
    m_faces = 0;
}

CMesh::~CMesh()
{
    Free();
}

// Allocates the three arrays, leaving their contents uninitialised.
// Old arrays are not freed first. The loader does the same work inline.
void CMesh::Alloc(int faces, int vertices, int texVertices)
{
    m_numFaces = faces;
    m_faces = new CFace[faces];
    m_numVertices = vertices;
    m_vertices = new D3DVECTOR[vertices];
    m_numTexVertices = texVertices;
    m_texVertices = new CTexVertex[texVertices];
}

// The element types have no destructor, so delete[] compiles to a plain
// operator delete.
void CMesh::Free()
{
    if (m_faces)
    {
        delete[] m_faces;
        m_faces = 0;
    }
    if (m_vertices)
    {
        delete[] m_vertices;
        m_vertices = 0;
    }
    if (m_texVertices)
    {
        delete[] m_texVertices;
        m_texVertices = 0;
    }
    m_numVertices = 0;
    m_numFaces = 0;
    m_numTexVertices = 0;
}
