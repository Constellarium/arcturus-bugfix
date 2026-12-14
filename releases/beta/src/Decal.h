// Decal.h - CDecal, one Direct3D texture made from 16-bit pixels
// (0x88 bytes). Code 0042D040 (trial 0042D160)-0042D2E0 (trial 0042D3E0).
//
// The class name is the later game's: its CDecal (src/ArcExe/Texture.h)
// has the same four methods. The trial's is much plainer. It has one
// surface in managed texture memory and no tmp surface, no half-size mode
// and no AVI variant, and the pixel format is found once and kept.

#ifndef TRIAL_DECAL_H
#define TRIAL_DECAL_H

#include "Common.h"
#include <ddraw.h>
#include <d3d.h>

class CDecal
{
public:
    CDecal();                                   // 004196D0 (trial 0041BCE0) (empty; out of line in decal.cpp: CSprRgbaFrame's implicit constructor calls it)
    // 0042D040 (trial 0042D160): round the size up to a power of two (16..256), find the
    // 16-bit alpha texture format once, and create the surface. Returns 0
    // when it worked and E_FAIL (0x80004005) when CreateSurface failed.
    HRESULT Create(int width, int height);
    // 0042D1D0 (trial 0042D2D0): copy width x height 16-bit pixels into the surface (rows are
    // `width` apart in `pixels`), with one zero texel after each row and a
    // zero row below, so that bilinear filtering does not pick up the next
    // texture row.
    void Upload(int width, int height, const WORD* pixels);
    void Bind();                                // 0042D2C0 (trial 0042D3C0) SetTexture(0, surface)
    void Release();                             // 0042D2E0 (trial 0042D3E0)

    int                  m_width;               // +0x00 (power of two)
    int                  m_height;              // +0x04
    IDirectDrawSurface4* m_surface;             // +0x08
    IDirect3DTexture2*   m_texture;             // +0x0C Beta: its texture interface (Bind 0042D2C0 reads it)
    DDSURFACEDESC2       m_ddsd;                // +0x10 (0x7C bytes; trial +0x0C)
};

#endif
