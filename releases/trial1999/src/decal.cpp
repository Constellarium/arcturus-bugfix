// decal.cpp - CDecal (0042D160-0042D3E0) and the surface description helper
// (0042FB70). The texture format search callback it uses is in texture.cpp.

#include "Common.h"
#include "Decal.h"
#include "TextureMgr.h"
#include "RC.h"
#include <math.h>

// 0042FB70: zero a DDSURFACEDESC2 and set its size, flags and caps.
void InitSurfaceDesc(DDSURFACEDESC2& desc, DWORD flags, DWORD caps)
{
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = flags;
    desc.ddsCaps.dwCaps = caps;
    desc.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
}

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
        g_framework.m_pd3dDevice->EnumTextureFormats(TextureSearchCallback, &tsi);
        memcpy(&g_bmpFormat, &m_ddsd.ddpfPixelFormat, sizeof(DDPIXELFORMAT));
        g_bmpFormatFound = 1;
    }
    memcpy(&m_ddsd.ddpfPixelFormat, &g_bmpFormat, sizeof(DDPIXELFORMAT));

    HRESULT hr = g_framework.m_pDD->CreateSurface(&m_ddsd, &m_surface, 0);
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
    g_framework.m_pd3dDevice->SetTexture(0, m_surface);
}

void CDecal::Release()
{
    if (m_surface != 0)
    {
        m_surface->Release();
        m_surface = 0;
    }
}

// 0041BCE0 (folded with the other empty constructors)
CDecal::CDecal()
{
}
