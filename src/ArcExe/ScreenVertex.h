// ScreenVertex.h - CScreenVertex, one projected vertex.

#ifndef ARC_SCREENVERTEX_H
#define ARC_SCREENVERTEX_H

// Laid out like D3DTLVERTEX, but declared without the D3D_OVERLOADS constructor.
struct CScreenVertex
{
    float sx, sy, sz, rhw;      // +0x00
    DWORD color;                // +0x10
    DWORD specular;             // +0x14
    float tu, tv;               // +0x18
};

#endif // ARC_SCREENVERTEX_H
