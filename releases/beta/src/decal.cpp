// decal.cpp - CDecal (0042D040 (trial 0042D160)-0042D2E0 (trial 0042D3E0)) and the surface description helper
// (00430330 (trial 0042FB70)). The texture format search callback it uses is in texture.cpp.

#include "Common.h"
#include "Decal.h"
#include "TextureMgr.h"
#include "RC.h"
#include <math.h>



// The pixel format that was found for the first decal, kept for the rest.

HRESULT CDecal::Create(int width, int height)
{
    // rounded up to a power of two from 16 to 256, written out (retail has
    // no helper; one nested ?: per side)
    m_width = width < 0x10 ? 0x10 : width < 0x20 ? 0x20 : width < 0x40 ? 0x40 : width < 0x80 ? 0x80 : 0x100;
    m_height = height < 0x10 ? 0x10 : height < 0x20 ? 0x20 : height < 0x40 ? 0x40 : height < 0x80 ? 0x80 : 0x100;

    InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    m_ddsd.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    m_ddsd.dwTextureStage = 0;
    // retail tests g_halfTextures here and has the same two stores in both
    // arms (0042D21A)
    if (g_halfTextures)
    {
        m_ddsd.dwWidth = m_width;
        m_ddsd.dwHeight = m_height;
    }
    else
    {
        m_ddsd.dwWidth = m_width;
        m_ddsd.dwHeight = m_height;
    }

    if (!g_bmpFormatFound)
    {
        TEXTURESEARCHINFO tsi;
        // in the DirectX sample's order
        tsi.bFoundGoodFormat = 0;
        tsi.pddpf = &m_ddsd.ddpfPixelFormat;
        tsi.dwDesiredBPP = 16;
        tsi.bUsePalette = 0;
        tsi.bUseAlpha = 1;
        g_h.m_pd3dDevice->EnumTextureFormats(TextureSearchCallback, &tsi);
        memcpy(&g_bmpFormat, &m_ddsd.ddpfPixelFormat, sizeof(DDPIXELFORMAT));
        g_bmpFormatFound = 1;
    }
    memcpy(&m_ddsd.ddpfPixelFormat, &g_bmpFormat, sizeof(DDPIXELFORMAT));

    // Beta: then the texture interface of the new surface (into m_texture, +0xC).
    if (FAILED(g_h.m_pDD->CreateSurface(&m_ddsd, &m_surface, 0)))
        return E_FAIL;
    HRESULT hr = m_surface->QueryInterface(IID_IDirect3DTexture2, (void**)&m_texture);
    return FAILED(hr) ? E_FAIL : S_OK;      // retail setge / dec / and
}

void CDecal::Upload(int width, int height, const WORD* pixels)
{
    m_surface->Lock(0, &m_ddsd, DDLOCK_WRITEONLY, 0);
    WORD* dst = (WORD*)m_ddsd.lpSurface;
    int pitch = m_ddsd.lPitch / 2;

    int y;
    for (y = 0; y < height; y++)
    {
        memcpy(dst + pitch * y, pixels + y * width, width * 2);
        dst[pitch * y + width] = 0;
    }
    memset(dst + pitch * y, 0, width * 2);
    dst[pitch * y + width] = 0;

    m_surface->Unlock(0);
}

void CDecal::Bind()
{
    g_h.m_pd3dDevice->SetTexture(0, m_texture);
}

void CDecal::Release()
{
    // Beta: the texture interface first, then the surface.
    if (m_texture != 0)
    {
        m_texture->Release();
        m_texture = 0;
    }
    if (m_surface != 0)
    {
        m_surface->Release();
        m_surface = 0;
    }
}

// 004196D0 (trial 0041BCE0) (folded with the other empty constructors)
CDecal::CDecal()
{
}

// 00430330 (trial 0042FB70): zero a DDSURFACEDESC2 and set its size, flags and caps.
void InitSurfaceDesc(DDSURFACEDESC2& desc, DWORD flags, DWORD caps)
{
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = flags;
    desc.ddsCaps.dwCaps = caps;
    desc.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
}

// 00430360 (Beta): a viewport of the given size, the SDK's D3DUtil_InitViewport body
// as a plain __cdecl function next to InitSurfaceDesc (C3dDevice::CreateViewport
// 0042B6D0 calls it).
void InitViewport(D3DVIEWPORT2& vp, DWORD width, DWORD height)
{
    memset(&vp, 0, sizeof(D3DVIEWPORT2));
    vp.dwSize   = sizeof(D3DVIEWPORT2);
    vp.dwWidth  = width;
    vp.dwHeight = height;
    vp.dvMaxZ   = 1.0f;

    vp.dvClipX      = -1.0f;
    vp.dvClipWidth  = 2.0f;
    vp.dvClipY      = 1.0f;
    vp.dvClipHeight = 2.0f;
}
