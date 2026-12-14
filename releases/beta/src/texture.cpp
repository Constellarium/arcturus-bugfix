// texture.cpp - CTexture and the texture manager (0042B9F0 (trial 0042BB80)-0042DEF0 (trial 0042D9F0)).
//
//   0042B9F0 (trial 0042BB80)  CTexture::CTexture
//   0042BA40 (trial 0042BBA0)  BuildGammaTable (the same code as the later game's), and
//             trial 0042BC20 / trial 0042BC30 the two static initializers that call it
//   0042BAE0 (trial 0042BC40)  CTexture::CreateSurfaces        0042BBD0 (trial 0042BD10) TextureSearchCallback
//   0042BC60 (trial 0042BDA0)  CTexture::LoadBmp
//   0042C640 (trial 0042C780)  CTexture::CreateAlphaSurfaces   0042C730 (trial 0042C850) AlphaTextureSearchCallback
//   0042C7C0 (trial 0042C8E0)  CTexture::LoadTga
//   0042DAB0 (trial 0042D550)  CTextureMgr::Find   trial 0042D660 Load   0042DD70 (trial 0042D850) Get
//   trial 0042D9D0  DeleteTexture       0042DEF0 (trial 0042D9F0) Clear
//
// What is the SDK's: the shape of the two search callbacks (d3dtextr.cpp's
// TextureSearchCallback with its TEXTURESEARCHINFO). The rest is the game's:
// the files are read by hand (CFileStream), not through GDI as in the
// sample, and written straight into the locked surface.

#include "Common.h"
#include <math.h>
#include <string.h>
#include "TextureMgr.h"
#include "FileStream.h"
#include "window.h"

CTextureMgr g_textures;             // 004ACC00
int g_halfTextures;                 // 004ACBF8
int g_gammaTable[256];              // 004ACC54

// The pixel formats that were found, one for each kind of surface, kept
// after the first search.
// shared with CDecal::Create (0042D236 / 0042D277 use the same two)
DDPIXELFORMAT g_bmpFormat;                  // 004ACC30
int           g_bmpFormatFound;             // 004AD054
static DDPIXELFORMAT s_tgaFormat;           // 004ACC10
static int           s_tgaFormatFound;      // 004AD058

// ---------------------------------------------------------------------
// The gamma table of the .bmp loader (0042BA40 (trial 0042BBA0)): 256 * (i / 256) ^ (1 / 1.3).
// The gamma as a named constant: retail divides 1.0 by it at run time
// (fld / fdiv qword / fstp to a local before the loop), which VC6 does for a
// static const double and not for a literal (exp/gm.cpp).
static const double GAMMA = 1.3;        // 00483650

static void BuildGammaTable()
{
    for (int i = 0; i < 0x100; i++)
    {
        int v = (int)(pow(i / 256.0, 1.0 / GAMMA) * 256.0);
        if (v < 0)
            g_gammaTable[i] = 0;
        else if (v > 0xFF)
            g_gammaTable[i] = 0xFF;
        else
            g_gammaTable[i] = v;
    }
}

// Builds the table at start up (initializers trial 0042BC20 and trial 0042BC30).
struct CGammaInit
{
    CGammaInit() { BuildGammaTable(); }
};
static CGammaInit s_gammaInit;

// 0042BBD0 (trial 0042BD10): alpha formats but not 4444 (so 1555).
HRESULT CALLBACK TextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param)
{
    // the search is written out in both callbacks (retail has no shared
    // helper); only the alpha mask that is not wanted differs
    TEXTURESEARCHINFO* ptsi = (TEXTURESEARCHINFO*)param;
    if (pddpf == 0 || ptsi == 0)
        return DDENUMRET_OK;
    if (pddpf->dwFlags & (DDPF_LUMINANCE | DDPF_BUMPLUMINANCE | DDPF_BUMPDUDV))
        return DDENUMRET_OK;

    // the shape of the DirectX sample's search: the palette case takes the
    // first 8-bit format; else a matching depth is taken; anything else goes
    // on (retail: the two "found" blocks are merged, return OK is last)
    if (ptsi->bUsePalette != 0)
    {
        if ((pddpf->dwFlags & DDPF_PALETTEINDEXED8) == 0)
            return DDENUMRET_OK;
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_CANCEL;
    }
    if (pddpf->dwRGBBitCount < 16 || pddpf->dwFourCC != 0)
        return DDENUMRET_OK;
    if (ptsi->bUseAlpha == 1 &&
        ((pddpf->dwFlags & DDPF_ALPHAPIXELS) == 0 || pddpf->dwRGBAlphaBitMask == 0xF000))
        return DDENUMRET_OK;
    if (ptsi->bUseAlpha == 0 && (pddpf->dwFlags & DDPF_ALPHAPIXELS) != 0)
        return DDENUMRET_OK;
    if (pddpf->dwRGBBitCount == ptsi->dwDesiredBPP)
    {
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_CANCEL;
    }
    return DDENUMRET_OK;
}

// 0042C730 (trial 0042C850): alpha formats but not 1555 (so 4444).
HRESULT CALLBACK AlphaTextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param)
{
    // the search is written out in both callbacks (retail has no shared
    // helper); only the alpha mask that is not wanted differs
    TEXTURESEARCHINFO* ptsi = (TEXTURESEARCHINFO*)param;
    if (pddpf == 0 || ptsi == 0)
        return DDENUMRET_OK;
    if (pddpf->dwFlags & (DDPF_LUMINANCE | DDPF_BUMPLUMINANCE | DDPF_BUMPDUDV))
        return DDENUMRET_OK;

    // the shape of the DirectX sample's search: the palette case takes the
    // first 8-bit format; else a matching depth is taken; anything else goes
    // on (retail: the two "found" blocks are merged, return OK is last)
    if (ptsi->bUsePalette != 0)
    {
        if ((pddpf->dwFlags & DDPF_PALETTEINDEXED8) == 0)
            return DDENUMRET_OK;
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_CANCEL;
    }
    if (pddpf->dwRGBBitCount < 16 || pddpf->dwFourCC != 0)
        return DDENUMRET_OK;
    if (ptsi->bUseAlpha == 1 &&
        ((pddpf->dwFlags & DDPF_ALPHAPIXELS) == 0 || pddpf->dwRGBAlphaBitMask == 0x8000))
        return DDENUMRET_OK;
    if (ptsi->bUseAlpha == 0 && (pddpf->dwFlags & DDPF_ALPHAPIXELS) != 0)
        return DDENUMRET_OK;
    if (pddpf->dwRGBBitCount == ptsi->dwDesiredBPP)
    {
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_CANCEL;
    }
    return DDENUMRET_OK;
}

// ---------------------------------------------------------------------
// CTexture

CTexture::CTexture() throw()
{
    m_flags = 0;
    m_texture = 0;
    m_surface = 0;
    m_transparent = 0;
    m_alpha = 0;
}

// 0042BA10 (Beta): the texture interface first, then the surface.
void CTexture::Release()
{
    if (m_texture)
    {
        m_texture->Release();
        m_texture = 0;
    }
    if (m_surface)
    {
        m_surface->Release();
        m_surface = 0;
    }
}

HRESULT CTexture::CreateSurfaces()
{
    // written out in both (retail has no shared helper)
    InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    m_ddsd.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;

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

    // Beta: then the texture interface of the new surface (into m_texture).
    if (FAILED(g_h.m_pDD->CreateSurface(&m_ddsd, &m_surface, 0)))
        return E_FAIL;
    HRESULT hr = m_surface->QueryInterface(IID_IDirect3DTexture2, (void**)&m_texture);
    return FAILED(hr) ? E_FAIL : S_OK;
}

HRESULT CTexture::CreateAlphaSurfaces()
{
    // written out in both (retail has no shared helper)
    InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    m_ddsd.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;

    if (!s_tgaFormatFound)
    {
        TEXTURESEARCHINFO tsi;
        // in the DirectX sample's order
        tsi.bFoundGoodFormat = 0;
        tsi.pddpf = &m_ddsd.ddpfPixelFormat;
        tsi.dwDesiredBPP = 16;
        tsi.bUsePalette = 0;
        tsi.bUseAlpha = 1;
        g_h.m_pd3dDevice->EnumTextureFormats(AlphaTextureSearchCallback, &tsi);
        memcpy(&s_tgaFormat, &m_ddsd.ddpfPixelFormat, sizeof(DDPIXELFORMAT));
        s_tgaFormatFound = 1;
    }
    memcpy(&m_ddsd.ddpfPixelFormat, &s_tgaFormat, sizeof(DDPIXELFORMAT));

    // Beta: then the texture interface of the new surface (into m_texture).
    if (FAILED(g_h.m_pDD->CreateSurface(&m_ddsd, &m_surface, 0)))
        return E_FAIL;
    HRESULT hr = m_surface->QueryInterface(IID_IDirect3DTexture2, (void**)&m_texture);
    return FAILED(hr) ? E_FAIL : S_OK;
}

// ---------------------------------------------------------------------
// How a surface packs its colours: for each channel the position of the
// lowest bit of its mask and how many bits an 8 bit value has to be
// shifted down to fit (8 - the mask's width). A mask of 0 gives 0 and 8.
struct CChannel
{
    int shift;
    int lost;

    void Init(DWORD mask)
    {
        shift = 0;
        lost = 8;
        if (mask == 0)
            return;
        while ((mask & 1) == 0)
        {
            shift++;
            mask >>= 1;
        }
        while (mask != 0)
        {
            lost--;
            mask >>= 1;
        }
    }
    int Put(int value) const { return (value >> lost) << shift; }
};

struct CPixelFormat
{
    CChannel r, g, b, a;

    void Init(const DDPIXELFORMAT& pf)
    {
        r.Init(pf.dwRBitMask);
        g.Init(pf.dwGBitMask);
        b.Init(pf.dwBBitMask);
        a.Init(pf.dwRGBAlphaBitMask);
    }
    WORD Pack(int rv, int gv, int bv, int av) const
    {
        return (WORD)(b.Put(bv) + g.Put(gv) + r.Put(rv) + a.Put(av));
    }
};

// 0042BC60 (trial 0042BDA0): an uncompressed .bmp, 8 bit with a palette or 24 bit. Rows go
// into the surface bottom up, as the file has them. Pure magenta
// (255, 0, 255) becomes transparent (alpha 0, m_transparent set). Colours
// go through the gamma table.
//
// With the half size option the loop reads the file in the halved size and
// then writes every source row to two destination rows' worth of space;
// this path does not produce a half size copy of the picture (it reads
// only the top quarter of the file). It looks unfinished and is kept as
// the binary has it.
HRESULT CTexture::LoadBmp(const char* name)
{
    CFileStream file;
    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info;
    BYTE row[0x1000];
    DWORD palette[256];

    file.Open(name, 0);                 // the result is not checked
    file.Read(&header, 0xE);
    file.Read(&info, 0x28);

    m_width = info.biWidth;
    m_height = info.biHeight;
    m_bpp = 32;
    if (m_width != 0x100 && m_width != 0x80 && m_width != 0x40 && m_width != 0x20 && m_width != 0x10 && m_width != 8)   // tested in place (retail)
    {
        ErrorBox(name);
        ErrorBoxCaption(m_width);
    }
    if (m_height != 0x100 && m_height != 0x80 && m_height != 0x40 && m_height != 0x20 && m_height != 0x10 && m_height != 8)   // tested in place (retail)
    {
        ErrorBox(name);
        ErrorBoxCaption(m_height);
    }

    if (m_surface)
    {
        m_surface->Release();
        m_surface = 0;
    }
    if (g_halfTextures)
    {
        m_width >>= 1;
        m_height >>= 1;
    }
    if (CreateSurfaces() != 0)
    {
        ErrorBox("error Create texture surface");
        return E_FAIL;
    }

    DDSURFACEDESC2 desc;
    desc.dwSize = sizeof(desc);
    m_surface->Lock(0, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY, 0);

    m_transparent = 0;
    CPixelFormat pf;
    pf.Init(desc.ddpfPixelFormat);
    BYTE* bits = (BYTE*)desc.lpSurface;
    int pitch = desc.lPitch;
    const WORD magenta = pf.Pack(0xFF, 0, 0xFF, 0);

    if (info.biBitCount == 8)
    {
        file.Read(palette, 0x400);
        file.Seek(header.bfOffBits, 0);
        for (DWORD y = 0; y < m_height; y++)
        {
            int rowBytes = (m_width + 3) & ~3;
            memset(row, 0, rowBytes);
            file.Read(row, rowBytes);
            DWORD destRow = g_halfTextures ? y / 2 : y;
            WORD* dest = (WORD*)(bits + (m_height - destRow - 1) * pitch);
            for (DWORD x = 0; x < m_width; x++)
            {
                DWORD entry = palette[row[g_halfTextures ? x / 2 : x]];
                int b = (int)(entry & 0xFF);
                int g = (int)((entry >> 8) & 0xFF);
                int r = (int)((entry >> 16) & 0xFF);
                if (r == 0xFF && g == 0 && b == 0xFF)
                {
                    *dest = magenta;
                    m_transparent = 1;
                }
                else
                {
                    *dest = pf.Pack(g_gammaTable[r], g_gammaTable[g], g_gammaTable[b], 0xFF);
                }
                dest++;
            }
        }
    }
    else if (info.biBitCount == 24)
    {
        file.Seek(header.bfOffBits, 0);
        for (DWORD y = 0; y < m_height; y++)
        {
            file.Read(row, ((m_width + 1) * 3) & ~3);
            DWORD destRow = g_halfTextures ? y / 2 : y;
            WORD* dest = (WORD*)(bits + (m_height - destRow - 1) * pitch);
            const BYTE* src = row;
            for (DWORD x = 0; x < m_width; x++)
            {
                int b = src[0];
                int g = src[1];
                int r = src[2];
                if (r == 0xFF && g == 0 && b == 0xFF)
                {
                    *dest = magenta;
                    m_transparent = 1;
                }
                else
                {
                    *dest = pf.Pack(g_gammaTable[r], g_gammaTable[g], g_gammaTable[b], 0xFF);
                }
                dest++;
                src += g_halfTextures ? 6 : 3;
            }
        }
    }

    m_surface->Unlock(0);
    file.Close();
    return S_OK;
}

// 0042C7C0 (trial 0042C8E0): a .tga of type 2 (raw) or 10 (run length), 24 or 32 bit, no
// colour map. The rows go in top to bottom as the file has them (the
// textures are drawn upside down with DrawFlippedTexture, which undoes it).
// A pixel's alpha is the fourth byte of a 32 bit file, else 255.
//
// The half size path steps the destination by pixel pairs; as with the
// .bmp it is not a clean half size copy and is written as it is.
HRESULT CTexture::LoadTga(const char* name)
{
    CFileStream file;
    BYTE header[0x12];

    if (!file.Open(name, 0))
        return E_FAIL;

    file.Read(header, 0x12);
    int imageType = header[2];
    if (header[1] != 0 || (imageType != 10 && imageType != 2))
    {
        file.Close();
        return E_FAIL;
    }
    if (header[0] != 0)
        file.Seek(header[0], 1);        // the image id

    DWORD fileWidth = *(WORD*)(header + 12);
    DWORD fileHeight = *(WORD*)(header + 14);
    m_bpp = header[16];
    m_transparent = 1;
    m_alpha = 1;
    m_width = fileWidth;
    m_height = fileHeight;
    if (g_halfTextures)
    {
        m_width = fileWidth >> 1;
        m_height = fileHeight >> 1;
    }

    if (m_surface)
    {
        m_surface->Release();
        m_surface = 0;
    }
    if (CreateAlphaSurfaces() != 0)
    {
        ErrorBox("error Create texture surface");
        return E_FAIL;
    }

    DDSURFACEDESC2 desc;
    desc.dwSize = sizeof(desc);
    m_surface->Lock(0, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY, 0);

    CPixelFormat pf;
    pf.Init(desc.ddpfPixelFormat);
    BYTE* bits = (BYTE*)desc.lpSurface;
    int pitch = desc.lPitch;

    // One pixel from the file, packed for the surface.
    BYTE b, g, r;
    BYTE a = 0xFF;
#define READ_PIXEL()                                            \
    do {                                                        \
        file.Read(&b, 1);                                       \
        file.Read(&g, 1);                                       \
        file.Read(&r, 1);                                       \
        if (m_bpp == 0x20)                                      \
            file.Read(&a, 1);                                   \
    } while (0)

    for (DWORD y = 0; y < fileHeight; y++)
    {
        BYTE* rowStart;
        if (!g_halfTextures)
            rowStart = bits + y * pitch;
        else
            rowStart = bits + ((DWORD)(pitch * y) >> 1);

        DWORD x = 0;
        while (x < fileWidth)
        {
            if (imageType == 10)
            {
                BYTE packet;
                file.Read(&packet, 1);
                int count = (packet & 0x7F) + 1;
                if ((packet & 0x80) == 0)
                {
                    // Raw packet: `count` pixels.
                    for (int i = 0; i < count; i++)
                    {
                        READ_PIXEL();
                        WORD pixel = pf.Pack(r, g, b, a);
                        if (!g_halfTextures)
                            *(WORD*)(rowStart + x * 2) = pixel;
                        else
                            *(WORD*)(rowStart + (x & ~1)) = pixel;
                        x++;
                    }
                }
                else
                {
                    // Run packet: one pixel, `count` times.
                    READ_PIXEL();
                    WORD pixel = pf.Pack(r, g, b, a);
                    for (int i = 0; i < count; i++)
                    {
                        if (!g_halfTextures)
                            *(WORD*)(rowStart + x * 2) = pixel;
                        else
                            *(WORD*)(rowStart + (x & ~1)) = pixel;
                        x++;
                    }
                }
                if (g_halfTextures)
                    x++;
            }
            else
            {
                READ_PIXEL();
                WORD pixel = pf.Pack(r, g, b, a);
                if (!g_halfTextures)
                {
                    *(WORD*)(rowStart + x * 2) = pixel;
                    x++;
                }
                else
                {
                    *(WORD*)(rowStart + (x & ~1)) = pixel;
                    x += 2;
                }
            }
        }
    }
#undef READ_PIXEL

    file.Close();
    m_surface->Unlock(0);
    return S_OK;
}

// ---------------------------------------------------------------------
// CTextureMgr

CTexture* CTextureMgr::Find(std::string name)
{
    std::map<std::string, CTexture*>::iterator it = m_textures.find(name);
    if (it == m_textures.end())
        return 0;
    return it->second;
}

HRESULT CTextureMgr::Load(const char* name, DWORD flags)
{
    std::string key(name);
    if (Find(key) != 0)
        return 1;

    CTexture* texture = new CTexture;
    SetBasePath(g_textureDir);
    texture->m_flags = flags;
    strcpy(texture->m_name, name);
    strlwr(texture->m_name);

    HRESULT hr;
    if (strstr(texture->m_name, ".tga") == 0)
        hr = texture->LoadBmp(name);
    else
        hr = texture->LoadTga(name);

    if (hr != 0)
    {
        ErrorBox("texture load failed");
        if (texture != 0)
        {
            texture->Release();
            delete texture;
        }
        return E_FAIL;
    }

    m_textures[std::string(name)] = texture;
    return 0;
}

CTexture* CTextureMgr::Get(const char* name)
{
    CTexture* texture = Find(std::string(name));
    if (texture != 0)
        return texture;
    if (Load(name, 0) == 0)             // 0042D8D5: the found path falls through
        return Find(std::string(name));
    return 0;
}

void CTextureMgr::DeleteTexture(CTexture* texture)
{
    if (texture != 0)
    {
        texture->Release();
        delete texture;
    }
}

void CTextureMgr::Clear()
{
    std::map<std::string, CTexture*>::iterator it;
    for (it = m_textures.begin(); it != m_textures.end(); ++it)
        DeleteTexture(it->second);
    m_textures.erase(m_textures.begin(), m_textures.end());
}
