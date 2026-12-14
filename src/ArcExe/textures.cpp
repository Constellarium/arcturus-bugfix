// textures.cpp - textures. CTexture (the .bmp and .tga
// textures), CDecal and CAviDecal (textures filled from memory), the
// .bmp texture manager g_textures and the .tga manager g_tgaTextures.
//
// The format callbacks are the DirectX 6 SDK TextureSearchCallback
// (d3dtextr.cpp) with a DXT branch added.

#include "Common.h"
#include <math.h>
#include <map>
#include <fstream>
#include "D3DUtil.h"
#include "App.h"
#include "DataFile.h"
#include "MemFile.h"
#include "Device.h"
#include "Setup.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "Sprite.h"
#include "AviPlayer.h"
#include "RC.h"
#include "Actor3d.h"

#define SAFE_DELETE(p)  { if(p) { delete (p);     (p)=NULL; } }
#define SAFE_RELEASE(p) { if(p) { (p)->Release(); (p)=NULL; } }

// The context of the texture format callbacks (DirectX 6 SDK).
struct TEXTURESEARCHINFO
{
    DWORD dwDesiredBPP;
    BOOL  bUseAlpha;
    BOOL  bUsePalette;
    BOOL  bFoundGoodFormat;
    DDPIXELFORMAT* pddpf;
};

// ---------------------------------------------------------------------
// The first group of this file's uninitialised globals is, in memory
// order: tga mgr, bmp mgr, decalUploaded, gammaInit, gammaTable, four
// DDPIXELFORMATs, pathMap, pathTableBuilt, two found flags,
// lastDecalPixels. With the precompiled header it is laid out in reverse
// declaration order.
// ---------------------------------------------------------------------
// The Korean folder names of the data and their romanised names.

// Precompiled-header .bss is in reverse declaration order, so
// g_lastDecalPixels, g_fmtAlphaFound, g_fmtTextureFound and
// g_pathTableBuilt come before g_pathMap, and g_fmtDxt1..g_fmt4444 run
// backwards.
WORD* g_lastDecalPixels;                // 006B9FAC
int g_fmtAlphaFound;                    // 006B9FA8
int g_fmtTextureFound;                  // 006B9FA4
#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
// The 2001 family and China have neither the roman folder names nor
// __LOADTEXTURE.txt.
// RotP has no BuildPathTable: the roman folder names and
// __LOADTEXTURE.txt are absent, and LoadTexture opens fName directly.
bool g_pathTableBuilt;             // 006B9FA0
std::map<std::string, std::string> g_pathMap; // 006B9F90

// Fill g_pathMap once.
void BuildPathTable()
{
    if (!g_pathTableBuilt)
    {
        g_pathMap["\xc1\xdf\xbb\xea\xc3\xfe\xc1\xfd\xbe\xc8\xb0\xa1\xb1\xb8\\"] = "middle_hingagu\\";
        g_pathMap["\xb3\xaa\xc6\xc8\xbd\xc3\xb8\xae\xc1\xee\xc7\xb3\\"] = "naarsirizzfu\\";
        g_pathMap["\xb0\xed\xb1\xde\xc1\xfd\xbe\xc8\xb0\xa1\xb1\xb8\\"] = "high_hingagu\\";
        g_pathMap["\xb2\xde\xc6\xb2\xb2\xde\xc6\xb2_1\\"] = "_dtl_dtl_1\\";
        g_pathMap["\xb2\xde\xc6\xb2\xb2\xde\xc6\xb2_4\\"] = "_dtl_dtl_4\\";
        g_pathMap["\xb2\xde\xc6\xb2\xb2\xde\xc6\xb2_8\\"] = "_dtl_dtl_8\\";
        g_pathMap["\xb6\xf3\xb1\xd7\xb4\xcf\xc1\xfd\xbe\xc8\\"] = "ragnie_hin\\";
        g_pathMap["\xb0\xf8\xc8\xad\xb1\xb9\xc1\xfd\xbe\xc8\\"] = "kongkk_hin\\";
        g_pathMap["\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\"] = "snripozz\\";
        g_pathMap["\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\"] = "spsumovn\\";
        g_pathMap["\xbf\xd5\xb1\xb9\xc1\xfd\xbe\xc8\\"] = "kidm_hin\\";
        g_pathMap["\xc1\xa6\xb1\xb9\xc1\xfd\xbe\xc8\\"] = "jekk_hin\\";
        g_pathMap["\xb9\xe6\xc1\xd6\xbf\xa1\xb5\xa7\\"] = "_arkeden\\";
        g_pathMap["\xc0\xe2\xb4\xd9\xc7\xd1\xb0\xcd\\"] = "japdahan\\";
        g_pathMap["\xb5\xb5\xbd\xc3\xc7\xb3\\"] = "_dtl_dtl_1\\";
        g_pathMap["\xb5\xb5\xbd\xc3\xc7\xb3\\"] = "cityfu\\";
        g_pathMap["\xb5\xbf\xb9\xb0\xc7\xb3\\"] = "dowtfu\\";
        g_pathMap["\xbd\xc3\xb0\xf1\xc7\xb3\\"] = "sikofu\\";
        g_pathMap["\xc1\xbe\xb1\xb3\xc7\xb3\\"] = "rggofu\\";
        g_pathMap["\xb9\xcc\xb7\xa1\xc7\xb3\\"] = "mirefu\\";
        g_pathMap["\xb8\xf3\xbd\xba\xc5\xcd\\"] = "monstr\\";
        g_pathMap["\xb1\xab\xb9\xb0\xc7\xfc\\"] = "unwtbr\\";
        g_pathMap["\xc0\xce\xb0\xa3\xc7\xfc\\"] = "ingnbr\\";
        g_pathMap["\xc0\xcc\xb5\xbf_4\\"] = "move_4\\";
        g_pathMap["\xc0\xcc\xb5\xbf_8\\"] = "move_8\\";
        g_pathMap["\xc1\xb6\xbf\xac\xb1\xde\\"] = "suport\\";
        g_pathMap["\xc1\xd6\xbf\xac\xb1\xde\\"] = "juyeon\\";
        g_pathMap["\xb1\xe2\xba\xbb\xc7\xfc\\"] = "basebr\\";
        g_pathMap["\xc6\xaf\xbc\xf6\xc7\xfc\\"] = "spsuhy\\";
        g_pathMap["\xb0\xf8\xc8\xad\xb1\xb9\\"] = "kongkk\\";
        g_pathMap["\xba\xf1\xc1\xd6\xbe\xf3\\"] = "visual\\";
        g_pathMap["\xb9\xd9\xc7\xcf\xb6\xf3\\"] = "bahara\\";
        g_pathMap["\xc4\xb3\xb8\xaf\xc5\xcd\\"] = "charic\\";
        g_pathMap["\xb0\xf8\xbf\xeb\\"] = "koyo\\";
        g_pathMap["\xc0\xfc\xc5\xf5\\"] = "jutu\\";
        g_pathMap["\xc7\xca\xb5\xe5\\"] = "fild\\";
        g_pathMap["\xbc\xd2\xc7\xb0\\"] = "sofm\\";
        g_pathMap["\xbf\xd5\xb1\xb9\\"] = "kidm\\";
        g_pathMap["\xbf\xf6\xc5\xcd\\"] = "wate\\";
        g_pathMap["\xc0\xd3\xbd\xc3\\"] = "imsi\\";
        g_pathMap["\xc1\xa6\xb1\xb9\\"] = "jekk\\";
        g_pathMap["\xc7\xca\xb5\xe5\\"] = "fild\\";
        g_pathMap["\xb3\xaa\xb9\xab\\"] = "wood\\";
        g_pathMap["\xbc\xd2\xc7\xb0\\"] = "sofm\\";
        g_pathMap["\xc1\xfd\xbe\xc8\\"] = "_hin\\";
        g_pathTableBuilt = true;
    }
}

#endif

// ---------------------------------------------------------------------
// CTexture

DDPIXELFORMAT g_fmtDxt1; // 006B9F70 DXT1
DDPIXELFORMAT g_fmt1555;       // 006B9F50 1555
DDPIXELFORMAT g_fmtDxt3; // 006B9F30 DXT3
DDPIXELFORMAT g_fmt4444;         // 006B9F10 4444

static HRESULT CALLBACK TextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param);
static HRESULT CALLBACK AlphaTextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param);

CTexture::CTexture()
{
    m_queue = NULL;
    m_texture = NULL;
    m_surface = NULL;
    m_tmpSurface = NULL;
    m_transparent = 0;
    m_alpha = 0;
    m_keep = 0;
    m_lockCount = 0;
}

CTexture::~CTexture()
{
    SAFE_RELEASE(m_texture);
    SAFE_RELEASE(m_surface);
    SAFE_RELEASE(m_tmpSurface);
}

// The gamma table of the .bmp loader: 256 * (i / 256) ^ (1 / 1.3).
const double GAMMA = 1.3;               // 0063B488
int g_gammaTable[256];         // 006B9B0C

void BuildGammaTable()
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

// Builds the gamma table at startup.
struct CGammaInit
{
    CGammaInit() { BuildGammaTable(); }
};
CGammaInit g_gammaInit;         // 006B9B08

HRESULT CTexture::CreateSurfaces()
{
    if (!g_fmtTextureFound)
    {
        TEXTURESEARCHINFO tsi;
        tsi.bFoundGoodFormat = FALSE;
        tsi.pddpf = &m_ddsd.ddpfPixelFormat;
        tsi.dwDesiredBPP = 16;
        tsi.bUsePalette = FALSE;
        tsi.bUseAlpha = TRUE;
        g_h.GetD3DDevice()->EnumTextureFormats(TextureSearchCallback, &tsi);
        g_fmtTextureFound = 1;
    }

    D3DUtil_InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;
    m_ddsd.ddpfPixelFormat = g_fmt1555;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_ddsd, &m_tmpSurface, NULL)))
    {
        ShowError("Create tmp Surface Fail");
        return E_FAIL;
    }

    D3DUtil_InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    m_ddsd.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;
    if (g_l)
        m_ddsd.ddpfPixelFormat = g_fmtDxt1;
    else
        m_ddsd.ddpfPixelFormat = g_fmt1555;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_ddsd, &m_surface, NULL)))
    {
        ShowError("Create Surface Fail");
        return E_FAIL;
    }

    if (FAILED(m_surface->QueryInterface(IID_IDirect3DTexture2, (VOID**)&m_texture)))
    {
        ShowError("QueryInterface Failed");
        return E_FAIL;
    }
    return S_OK;
}

// Pick DXT1 if offered, else a 16-bit format with alpha.
static HRESULT CALLBACK TextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param)
{
    if (NULL == pddpf || NULL == param)
        return DDENUMRET_OK;

    TEXTURESEARCHINFO* ptsi = (TEXTURESEARCHINFO*)param;

    if (pddpf->dwFlags & DDPF_FOURCC)
    {
        if (pddpf->dwFourCC == MAKEFOURCC('D','X','T','1'))
        {
            memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
            memcpy(&g_fmtDxt1, pddpf, sizeof(DDPIXELFORMAT));
            return DDENUMRET_CANCEL;
        }
        return DDENUMRET_OK;
    }

    if (pddpf->dwFlags & (DDPF_LUMINANCE | DDPF_BUMPLUMINANCE | DDPF_BUMPDUDV))
        return DDENUMRET_OK;

    if (ptsi->bUsePalette)
    {
        if (!(pddpf->dwFlags & DDPF_PALETTEINDEXED8))
            return DDENUMRET_OK;
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmtDxt1, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmt1555, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_OK;
    }

    if (ptsi->bUseAlpha == TRUE
        && (!(pddpf->dwFlags & DDPF_ALPHAPIXELS) || pddpf->dwRGBAlphaBitMask == 0xF000))
        return DDENUMRET_OK;
    if (ptsi->bUseAlpha == FALSE && (pddpf->dwFlags & DDPF_ALPHAPIXELS))
        return DDENUMRET_OK;

    if (pddpf->dwRGBBitCount == ptsi->dwDesiredBPP)
    {
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmtDxt1, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmt1555, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_OK;
    }
    return DDENUMRET_OK;
}

// CTexture :: LoadTextureImage in the original's error text:
// load an 8-bit (palette) or 24-bit .bmp into the 1555 surfaces. The
// folder of the name is first looked up in g_pathMap and, on a match,
// replaced by the romanised folder; each replacement is logged to
// __LOADTEXTURE.txt. A failed open or a bad size only shows an error and
// the load goes on. Magenta texels (R and B >= 0xFE, G <= 3) become 0
// and set m_transparent; the rest go through g_gammaTable with alpha 1.
// The rows are stored bottom-up and are flipped.
HRESULT CTexture::LoadTexture(const char* fName)
{
    CDataFile spot;
    CMemFile id;

#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    // The 2001 family and China store the name on the texture too, and
    // their open-error text has the same tab.
    // RotP opens fName directly.
    // No BuildPathTable, no Korean-to-roman folder remap, no
    // __LOADTEXTURE.txt log. The open-error text has a tab after HRESULT.
    if (!spot.Open(fName, 0))
        ShowError("File Open Error In HRESULT\tCTexture :: LoadTextureImage(const char *fName)");
#else
    BuildPathTable();

    std::string cond(fName);
    std::string flag(fName);
    int best = cond.find_last_of("\\");
    std::string who = cond.substr(0, best + 1);
    std::string what = cond.substr(best + 1, cond.size() - best - 1);

    for (std::map<std::string, std::string>::iterator sick = g_pathMap.begin(); sick != g_pathMap.end(); sick++)
    {
        std::string strKorean = sick->first;
        std::string strRoman = sick->second;
        if (strKorean == who)
        {
            std::ofstream log("__LOADTEXTURE.txt", std::ios::out | std::ios::app);
            flag = strRoman + what;
            // "file name passed in", "split directory", "split file
            // name", "corrected file name"
            log << "\xb3\xd1\xbe\xee\xbf\xc2 \xc6\xc4\xc0\xcf\xc0\xcc\xb8\xa7:" << fName
                << ",\xba\xd0\xb8\xae\xb5\xc8 \xb5\xf0\xb7\xba\xc5\xe4\xb8\xae:" << who
                << ",\xba\xd0\xb8\xae\xb5\xc8 \xc6\xc4\xc0\xcf\xc0\xcc\xb8\xa7:" << what
                << ",\xbc\xf6\xc1\xa4\xb5\xc8 \xc6\xc4\xc0\xcf\xc0\xcc\xb8\xa7:" << flag
                << std::endl;
            break;
        }
    }

    if (!spot.Open(flag.c_str(), 0))
        ShowError("File Open Error In HRESULT CTexture :: LoadTextureImage(const char *fName)");
#endif
    id.Load(&spot);
    spot.Close();

    BITMAPFILEHEADER k;
    BITMAPINFOHEADER buf;
    id.Read(&k, sizeof(BITMAPFILEHEADER));
    id.Read(&buf, sizeof(BITMAPINFOHEADER));
    if (id.Size() < 1024 && buf.biBitCount < 16)
    {
        int nUnused = 0;
    }

#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    // China stores the name on the texture too.
    // RotP stores the name on the texture. The DVD path assigns the
    // leftover local `what` (bug).
    m_name = fName;
#else
    what = fName;
#endif
    m_width = buf.biWidth;
    m_height = buf.biHeight;
    m_bpp = 32;

    if (m_width != 256 && m_width != 128 && m_width != 64 && m_width != 32 && m_width != 16 && m_width != 8)
    {
        // "The texture width is wrong (valid sizes 256,128,64,32,16,8)"
        ShowError("\xc5\xd8\xbd\xba\xc3\xc4 \xb0\xa1\xb7\xce\xc5\xa9\xb1\xe2\xb0\xa1 \xba\xce\xc0\xfb\xc0\xfd\xc7\xd5\xb4\xcf\xb4\xd9.(\xc0\xfb\xc0\xfd\xc7\xd1\xc5\xa9\xb1\xe2(256,128,64,32,16,8)");
        ShowError(fName);
        Trace(m_width);
    }
    if (m_height != 256 && m_height != 128 && m_height != 64 && m_height != 32 && m_height != 16 && m_height != 8)
    {
        // "The texture height is wrong (valid sizes 256,128,64,32,16,8)"
        ShowError("\xc5\xd8\xbd\xba\xc3\xc4 \xbc\xbc\xb7\xce \xc5\xa9\xb1\xe2\xb0\xa1 \xba\xce\xc0\xfb\xc0\xfd\xc7\xd5\xb4\xcf\xb4\xd9.(\xc0\xfb\xc0\xfd\xc7\xd1\xc5\xa9\xb1\xe2(256,128,64,32,16,8)");
        ShowError(fName);
        Trace(m_height);
    }

    SAFE_RELEASE(m_surface);
    SAFE_RELEASE(m_tmpSurface);

    if (g_j)
    {
        m_width = m_width >> 1;
        m_height = m_height >> 1;
    }

    if (CreateSurfaces())
    {
        ShowError("error Create texture surface");
        return E_FAIL;
    }

    DDSURFACEDESC2 mine;
    mine.dwSize = sizeof(DDSURFACEDESC2);
    m_tmpSurface->Lock(NULL, &mine, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL);
    m_transparent = 0;

    DWORD tmp = 0, m = 8;
    DWORD last = 0, obj = 8;
    DWORD aux = 0, num = 8;
    DWORD heal = 0, lo = 8;

    DWORD no = mine.ddpfPixelFormat.dwRBitMask;
    DWORD hit = mine.ddpfPixelFormat.dwGBitMask;
    DWORD ret = mine.ddpfPixelFormat.dwBBitMask;
    DWORD zone = mine.ddpfPixelFormat.dwRGBAlphaBitMask;

    DWORD res;
    for (res = no; res && !(res & 0x1); res >>= 1) tmp++;
    for (; res; res >>= 1) m--;

    for (res = hit; res && !(res & 0x1); res >>= 1) last++;
    for (; res; res >>= 1) obj--;

    for (res = ret; res && !(res & 0x1); res >>= 1) aux++;
    for (; res; res >>= 1) num--;

    for (res = zone; res && !(res & 0x1); res >>= 1) heal++;
    for (; res; res >>= 1) lo--;

    int one, foe;
    BYTE cur[4096];
    BYTE* src;

    if (g_j)
    {
        switch (buf.biBitCount)
        {
        case 8:
            {
                RGBQUAD pal[256];
                if (buf.biClrUsed)
                    id.Read(pal, buf.biClrUsed * 4);
                else
                    id.Read(pal, 1024);
                id.Seek(k.bfOffBits, 0);
                for (one = 0; one < buf.biHeight; one++)
                {
                    int pitch = (buf.biWidth + 3) & ~3;
                    memset(cur, 0, pitch);
                    id.Read(cur, pitch);
                    WORD* p16;
                    if ((buf.biHeight - one - 1) % 2 == 0)
                        p16 = (WORD*)((BYTE*)mine.lpSurface + mine.lPitch * (buf.biHeight - one - 1) / 2);
                    else
                        p16 = (WORD*)((BYTE*)mine.lpSurface + mine.lPitch * (buf.biHeight - one - 2) / 2);
                    for (foe = 0; foe < m_width; foe++)
                    {
                        int idx = cur[foe * 2];
                        RGBQUAD c = pal[idx];
                        if (c.rgbRed <= 0xff && c.rgbRed >= 0xfe && c.rgbGreen >= 0 && c.rgbGreen <= 3
                            && c.rgbBlue <= 0xff && c.rgbBlue >= 0xfe)
                        {
                            *p16 = (WORD)(((0 >> m) << tmp)
                                        + ((0 >> obj) << last)
                                        + ((0 >> num) << aux)
                                        + ((0 >> lo) << heal));
                            p16++;
                            m_transparent = 1;
                        }
                        else
                        {
                            *p16 = (WORD)(((g_gammaTable[c.rgbRed] >> m) << tmp)
                                        + ((g_gammaTable[c.rgbGreen] >> obj) << last)
                                        + ((g_gammaTable[c.rgbBlue] >> num) << aux)
                                        + ((0xff >> lo) << heal));
                            p16++;
                        }
                    }
                }
            }
            break;
        case 24:
            id.Seek(k.bfOffBits, 0);
            for (one = 0; one < buf.biHeight; one++)
            {
                id.Read(cur, (buf.biWidth * 3 + 3) / 4 * 4);
                src = cur;
                WORD* p16;
                if ((buf.biHeight - one - 1) % 2 == 0)
                    p16 = (WORD*)((BYTE*)mine.lpSurface + mine.lPitch * (buf.biHeight - one - 1) / 2);
                else
                    p16 = (WORD*)((BYTE*)mine.lpSurface + mine.lPitch * (buf.biHeight - one - 2) / 2);
                for (foe = 0; foe < m_width; foe++)
                {
                    int r = src[2];
                    int g = src[1];
                    int blu = src[0];
                    if (r <= 0xff && r >= 0xfe && g >= 0 && g <= 3 && blu <= 0xff && blu >= 0xfe)
                    {
                        *p16 = (WORD)(((0 >> m) << tmp)
                                    + ((0 >> obj) << last)
                                    + ((0 >> num) << aux)
                                    + ((0 >> lo) << heal));
                        p16++;
                        m_transparent = 1;
                    }
                    else
                    {
                        *p16 = (WORD)(((g_gammaTable[r] >> m) << tmp)
                                    + ((g_gammaTable[g] >> obj) << last)
                                    + ((g_gammaTable[blu] >> num) << aux)
                                    + ((0xff >> lo) << heal));
                        p16++;
                    }
                    src += 6;
                }
            }
            break;
        }
    }
    else
    {
        switch (buf.biBitCount)
        {
        case 8:
            {
                RGBQUAD pal[256];
                if (buf.biClrUsed)
                    id.Read(pal, buf.biClrUsed * 4);
                else
                    id.Read(pal, 1024);
                id.Seek(k.bfOffBits, 0);
                for (one = 0; one < m_height; one++)
                {
                    DWORD pitch = (m_width + 3) & ~3;
                    memset(cur, 0, pitch);
                    id.Read(cur, pitch);
                    WORD* p16 = (WORD*)((BYTE*)mine.lpSurface + mine.lPitch * (m_height - one - 1));
                    for (foe = 0; foe < m_width; foe++)
                    {
                        int idx = cur[foe];
                        RGBQUAD c = pal[idx];
                        if (c.rgbRed <= 0xff && c.rgbRed >= 0xfe && c.rgbGreen >= 0 && c.rgbGreen <= 3
                            && c.rgbBlue <= 0xff && c.rgbBlue >= 0xfe)
                        {
                            *p16 = (WORD)(((0 >> m) << tmp)
                                        + ((0 >> obj) << last)
                                        + ((0 >> num) << aux)
                                        + ((0 >> lo) << heal));
                            p16++;
                            m_transparent = 1;
                        }
                        else
                        {
                            *p16 = (WORD)(((g_gammaTable[c.rgbRed] >> m) << tmp)
                                        + ((g_gammaTable[c.rgbGreen] >> obj) << last)
                                        + ((g_gammaTable[c.rgbBlue] >> num) << aux)
                                        + ((0xff >> lo) << heal));
                            p16++;
                        }
                    }
                }
            }
            break;
        case 24:
            id.Seek(k.bfOffBits, 0);
            for (one = 0; one < m_height; one++)
            {
                id.Read(cur, (m_width * 3 + 3) / 4 * 4);
                src = cur;
                WORD* p16 = (WORD*)((BYTE*)mine.lpSurface + mine.lPitch * (m_height - one - 1));
                for (foe = 0; foe < m_width; foe++)
                {
                    int r = src[2];
                    int g = src[1];
                    int blu = src[0];
                    if (r <= 0xff && r >= 0xfe && g >= 0 && g <= 3 && blu <= 0xff && blu >= 0xfe)
                    {
                        *p16 = (WORD)(((0 >> m) << tmp)
                                    + ((0 >> obj) << last)
                                    + ((0 >> num) << aux)
                                    + ((0 >> lo) << heal));
                        p16++;
                        m_transparent = 1;
                    }
                    else
                    {
                        *p16 = (WORD)(((g_gammaTable[r] >> m) << tmp)
                                    + ((g_gammaTable[g] >> obj) << last)
                                    + ((g_gammaTable[blu] >> num) << aux)
                                    + ((0xff >> lo) << heal));
                        p16++;
                    }
                    src += 3;
                }
            }
            break;
        }
    }

    id.Free();
    m_tmpSurface->Unlock(NULL);
    HRESULT val = m_surface->BltFast(0, 0, m_tmpSurface, NULL, DDBLTFAST_WAIT);
    if (val != DD_OK)
        ShowError("BltFast Error");
    SAFE_RELEASE(m_tmpSurface);
    return S_OK;
}

HRESULT CTexture::CreateAlphaSurfaces()
{
    if (!g_fmtAlphaFound)
    {
        TEXTURESEARCHINFO tsi;
        tsi.bFoundGoodFormat = FALSE;
        tsi.pddpf = &m_ddsd.ddpfPixelFormat;
        tsi.dwDesiredBPP = 16;
        tsi.bUsePalette = FALSE;
        tsi.bUseAlpha = TRUE;
        g_h.GetD3DDevice()->EnumTextureFormats(AlphaTextureSearchCallback, &tsi);
        g_fmtAlphaFound = 1;
    }

    D3DUtil_InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;
    m_ddsd.ddpfPixelFormat = g_fmt4444;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_ddsd, &m_tmpSurface, NULL)))
    {
        ShowError("Error Create Tmp Surface in CTexture :: CreateTextureWithAlpha()");
        return E_FAIL;
    }

    D3DUtil_InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    m_ddsd.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;
    if (g_l)
        m_ddsd.ddpfPixelFormat = g_fmtDxt3;
    else
        m_ddsd.ddpfPixelFormat = g_fmt4444;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_ddsd, &m_surface, NULL)))
    {
        ShowError("Error Create Surface in CTexture :: CreateTextureWithAlpha()");
        return E_FAIL;
    }

    if (FAILED(m_surface->QueryInterface(IID_IDirect3DTexture2, (VOID**)&m_texture)))
    {
        ShowError("Error Query interface in CTexture :: CreateTextureWithAlpha()");
        return E_FAIL;
    }
    return S_OK;
}

// Pick DXT3 if offered, else a 16-bit format with 4-bit alpha.
static HRESULT CALLBACK AlphaTextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param)
{
    if (NULL == pddpf || NULL == param)
        return DDENUMRET_OK;

    TEXTURESEARCHINFO* ptsi = (TEXTURESEARCHINFO*)param;

    if (pddpf->dwFlags & DDPF_FOURCC)
    {
        if (pddpf->dwFourCC == MAKEFOURCC('D','X','T','3'))
        {
            memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
            memcpy(&g_fmtDxt3, pddpf, sizeof(DDPIXELFORMAT));
            return DDENUMRET_CANCEL;
        }
        return DDENUMRET_OK;
    }

    if (pddpf->dwFlags & (DDPF_LUMINANCE | DDPF_BUMPLUMINANCE | DDPF_BUMPDUDV))
        return DDENUMRET_OK;

    if (ptsi->bUsePalette)
    {
        if (!(pddpf->dwFlags & DDPF_PALETTEINDEXED8))
            return DDENUMRET_OK;
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmtDxt3, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmt4444, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_OK;
    }

    if (ptsi->bUseAlpha == TRUE
        && (!(pddpf->dwFlags & DDPF_ALPHAPIXELS) || pddpf->dwRGBAlphaBitMask == 0x8000))
        return DDENUMRET_OK;
    if (ptsi->bUseAlpha == FALSE && (pddpf->dwFlags & DDPF_ALPHAPIXELS))
        return DDENUMRET_OK;

    if (pddpf->dwRGBBitCount == ptsi->dwDesiredBPP)
    {
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmtDxt3, pddpf, sizeof(DDPIXELFORMAT));
        memcpy(&g_fmt4444, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_OK;
    }
    return DDENUMRET_OK;
}

// Fill the alpha surfaces from 32-bit RGBA texels (R in the
// top byte, A in the low one). The pixel packing is the DirectX 6 SDK
// CopyRGBADataToSurface (d3dtextr.cpp). In the low resolution sprite
// mode every second row and column is dropped: the last texel of each
// 2 x 2 block wins.
HRESULT CTexture::FromRGBA(DWORD* pixels, DWORD w, DWORD h)
{
    SAFE_RELEASE(m_surface);
    SAFE_RELEASE(m_tmpSurface);

    m_width = w;
    m_height = h;
    m_bpp = 32;
    m_transparent = 1;
    m_alpha = 1;
    if (g_k)
    {
        m_width = m_width / 2;
        m_height = m_height / 2;
    }

    if (CreateAlphaSurfaces())
    {
        ShowError("error Create alpha texture surface");
        return E_FAIL;
    }

    m_tmpSurface->Lock(NULL, &m_ddsd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL);

    DWORD foes = 0, dst = 8;
    DWORD stat = 0, set = 8;
    DWORD pow = 0, buff = 8;
    DWORD cure = 0, aux = 8;

    DWORD one = m_ddsd.ddpfPixelFormat.dwRBitMask;
    DWORD val = m_ddsd.ddpfPixelFormat.dwGBitMask;
    DWORD pick = m_ddsd.ddpfPixelFormat.dwBBitMask;
    DWORD zone = m_ddsd.ddpfPixelFormat.dwRGBAlphaBitMask;

    DWORD ret;
    for (ret = one; ret && !(ret & 0x1); ret >>= 1) foes++;
    for (; ret; ret >>= 1) dst--;

    for (ret = val; ret && !(ret & 0x1); ret >>= 1) stat++;
    for (; ret; ret >>= 1) set--;

    for (ret = pick; ret && !(ret & 0x1); ret >>= 1) pow++;
    for (; ret; ret >>= 1) buff--;

    for (ret = zone; ret && !(ret & 0x1); ret >>= 1) cure++;
    for (; ret; ret >>= 1) aux--;

    DWORD r = 0;
    DWORD g = 0;
    DWORD b = 0;
    BYTE a = 0xff;
    DWORD* buf = pixels;

    if (g_k)
    {
        for (DWORD y = 0; y < h; y++)
        {
            WORD* p16;
            if (y % 2 == 0)
                p16 = (WORD*)((BYTE*)m_ddsd.lpSurface + m_ddsd.lPitch * y / 2);
            DWORD x = 0;
            while (x < w)
            {
                DWORD dwPixel = *buf++;
                r = dwPixel >> 24;
                g = (dwPixel & 0x00ffffff) >> 16;
                b = (dwPixel & 0x0000ffff) >> 8;
                a = (BYTE)(dwPixel & 0x000000ff);
                p16[x / 2] = (WORD)(((r >> dst) << foes)
                                  + ((g >> set) << stat)
                                  + ((b >> buff) << pow)
                                  + ((a >> aux) << cure));
                x++;
            }
        }
    }
    else
    {
        for (DWORD y = 0; y < h; y++)
        {
            WORD* p16 = (WORD*)((BYTE*)m_ddsd.lpSurface + m_ddsd.lPitch * y);
            DWORD x = 0;
            while (x < w)
            {
                DWORD dwPixel = *buf++;
                r = dwPixel >> 24;
                g = (dwPixel & 0x00ffffff) >> 16;
                b = (dwPixel & 0x0000ffff) >> 8;
                a = (BYTE)(dwPixel & 0x000000ff);
                p16[x] = (WORD)(((r >> dst) << foes)
                              + ((g >> set) << stat)
                              + ((b >> buff) << pow)
                              + ((a >> aux) << cure));
                x++;
            }
        }
    }

    m_tmpSurface->Unlock(0);
    HRESULT idx = m_surface->BltFast(0, 0, m_tmpSurface, NULL, DDBLTFAST_WAIT);
    if (idx != DD_OK)
        ShowError("BltFast Error");
    SAFE_RELEASE(m_tmpSurface);
    return S_OK;
}

// 18-byte .tga file header.
#pragma pack(push, 1)
struct TGAHEADER
{
    BYTE IDLength;
    BYTE ColorMapType;
    BYTE ImageType;         // 2 true colour, 10 run length coded true colour
    WORD CMapStart;
    WORD CMapLength;
    BYTE CMapDepth;
    WORD XOffset;
    WORD YOffset;
    WORD Width;
    WORD Height;
    BYTE PixelDepth;
    BYTE ImageDescriptor;
};
#pragma pack(pop)

// CTexture :: LoadTgaTextureImage in the original's error
// text): load a 24 or 32-bit .tga, plain or run length coded, into the
// alpha surfaces. The rows are copied in file order and the origin bit
// of the image descriptor is not looked at. The pixel packing is the
// same as FromRGBA, including the low resolution 2 x 2 reduction.
HRESULT CTexture::LoadTGA(const char* strPathname)
{
    CDataFile dst;
    CMemFile top;

    if (!dst.Open(strPathname, 0))
        return E_FAIL;
    top.Load(&dst);
    dst.Close();

    TGAHEADER hdr;
    top.Read(&hdr, sizeof(TGAHEADER));
    if (hdr.ColorMapType != 0 || (hdr.ImageType != 10 && hdr.ImageType != 2))
    {
        top.Free();
        return E_FAIL;
    }
    if (hdr.IDLength)
        top.Seek(hdr.IDLength, 1);

    m_name = strPathname;
    DWORD party = hdr.Width;
    DWORD foes = hdr.Height;
    m_bpp = hdr.PixelDepth;
    m_transparent = 1;
    m_alpha = 1;
    m_width = party;
    m_height = foes;
    if (g_i)
    {
        m_width = m_width / 2;
        m_height = m_height / 2;
    }

    SAFE_RELEASE(m_surface);
    SAFE_RELEASE(m_tmpSurface);

    if (CreateAlphaSurfaces())
    {
        ShowError("Error Create alpha texture surface in CTexture :: LoadTgaTextureImage(const char *strPathname)");
        return E_FAIL;
    }

    DDSURFACEDESC2 pick;
    pick.dwSize = sizeof(DDSURFACEDESC2);
    m_tmpSurface->Lock(NULL, &pick, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL);

    DWORD stat = 0, obj = 8;
    DWORD pow = 0, k = 8;
    DWORD buf = 0, sick = 8;
    DWORD heal = 0, aux = 8;

    DWORD num = pick.ddpfPixelFormat.dwRBitMask;
    DWORD val = pick.ddpfPixelFormat.dwGBitMask;
    DWORD one = pick.ddpfPixelFormat.dwBBitMask;
    DWORD zone = pick.ddpfPixelFormat.dwRGBAlphaBitMask;

    DWORD ret;
    for (ret = num; ret && !(ret & 0x1); ret >>= 1) stat++;
    for (; ret; ret >>= 1) obj--;

    for (ret = val; ret && !(ret & 0x1); ret >>= 1) pow++;
    for (; ret; ret >>= 1) k--;

    for (ret = one; ret && !(ret & 0x1); ret >>= 1) buf++;
    for (; ret; ret >>= 1) sick--;

    for (ret = zone; ret && !(ret & 0x1); ret >>= 1) heal++;
    for (; ret; ret >>= 1) aux--;

    DWORD r = 0;
    DWORD g = 0;
    DWORD b = 0;
    BYTE a = 0xff;

    if (g_i)
    {
        for (DWORD y = 0; y < foes; y++)
        {
            WORD* p16;
            if (y % 2 == 0)
                p16 = (WORD*)((BYTE*)pick.lpSurface + pick.lPitch * y / 2);
            DWORD x = 0;
            while (x < party)
            {
                if (hdr.ImageType == 10)
                {
                    BYTE hit;
                    top.Read(&hit, 1);
                    WORD isRun = hit & 0x80;
                    WORD count = (hit & 0x7f) + 1;
                    if (isRun)
                    {
                        top.Read(&b, 1);
                        top.Read(&g, 1);
                        top.Read(&r, 1);
                        if (m_bpp == 32)
                            top.Read(&a, 1);
                        while (count--)
                        {
                            p16[x / 2] = (WORD)(((r >> obj) << stat)
                                              + ((g >> k) << pow)
                                              + ((b >> sick) << buf)
                                              + ((a >> aux) << heal));
                            x++;
                        }
                    }
                    else
                    {
                        while (count--)
                        {
                            top.Read(&b, 1);
                            top.Read(&g, 1);
                            top.Read(&r, 1);
                            if (m_bpp == 32)
                                top.Read(&a, 1);
                            p16[x / 2] = (WORD)(((r >> obj) << stat)
                                              + ((g >> k) << pow)
                                              + ((b >> sick) << buf)
                                              + ((a >> aux) << heal));
                            x++;
                        }
                    }
                }
                else
                {
                    top.Read(&b, 1);
                    top.Read(&g, 1);
                    top.Read(&r, 1);
                    if (m_bpp == 32)
                        top.Read(&a, 1);
                    p16[x / 2] = (WORD)(((r >> obj) << stat)
                                      + ((g >> k) << pow)
                                      + ((b >> sick) << buf)
                                      + ((a >> aux) << heal));
                    x++;
                }
            }
        }
    }
    else
    {
        for (DWORD y = 0; y < foes; y++)
        {
            WORD* p16 = (WORD*)((BYTE*)pick.lpSurface + pick.lPitch * y);
            DWORD x = 0;
            while (x < party)
            {
                if (hdr.ImageType == 10)
                {
                    BYTE hit;
                    top.Read(&hit, 1);
                    WORD isRun = hit & 0x80;
                    WORD count = (hit & 0x7f) + 1;
                    if (isRun)
                    {
                        top.Read(&b, 1);
                        top.Read(&g, 1);
                        top.Read(&r, 1);
                        if (m_bpp == 32)
                            top.Read(&a, 1);
                        while (count--)
                        {
                            p16[x] = (WORD)(((r >> obj) << stat)
                                              + ((g >> k) << pow)
                                              + ((b >> sick) << buf)
                                              + ((a >> aux) << heal));
                            x++;
                        }
                    }
                    else
                    {
                        while (count--)
                        {
                            top.Read(&b, 1);
                            top.Read(&g, 1);
                            top.Read(&r, 1);
                            if (m_bpp == 32)
                                top.Read(&a, 1);
                            p16[x] = (WORD)(((r >> obj) << stat)
                                              + ((g >> k) << pow)
                                              + ((b >> sick) << buf)
                                              + ((a >> aux) << heal));
                            x++;
                        }
                    }
                }
                else
                {
                    top.Read(&b, 1);
                    top.Read(&g, 1);
                    top.Read(&r, 1);
                    if (m_bpp == 32)
                        top.Read(&a, 1);
                    p16[x] = (WORD)(((r >> obj) << stat)
                                      + ((g >> k) << pow)
                                      + ((b >> sick) << buf)
                                      + ((a >> aux) << heal));
                    x++;
                }
            }
        }
    }

    top.Free();
    m_tmpSurface->Unlock(0);
    HRESULT idx = m_surface->BltFast(0, 0, m_tmpSurface, NULL, DDBLTFAST_WAIT);
    if (idx != DD_OK)
        ShowError("BltFast Error");
    SAFE_RELEASE(m_tmpSurface);
    return S_OK;
}

// ---------------------------------------------------------------------
// CDecal

int g_decalUploaded;        // 006B9B04

CDecal::CDecal()
{
    m_texture = NULL;
    m_surface = NULL;
    m_tmpSurface = NULL;
}

CDecal::~CDecal()
{
    Release();
}

// The number of set bits in a mask (DirectX SDK helper). No
// callers.
WORD __fastcall GetNumberOfBits(DWORD dwMask)
{
    WORD wBits = 0;
    while (dwMask)
    {
        dwMask = dwMask & (dwMask - 1);
        wBits++;
    }
    return wBits;
}

HRESULT CDecal::Create(int w, int h, int half)
{
    if (half < 0)
        half = g_k;
    if (half)
    {
        w /= 2;
        h /= 2;
    }

    if (w < 0x10)
        w = 0x10;
    else if (w < 0x20)
        w = 0x20;
    else if (w < 0x40)
        w = 0x40;
    else if (w < 0x80)
        w = 0x80;
    else
        w = 0x100;
    m_width = w;

    if (h < 0x10)
        h = 0x10;
    else if (h < 0x20)
        h = 0x20;
    else if (h < 0x40)
        h = 0x40;
    else if (h < 0x80)
        h = 0x80;
    else
        h = 0x100;
    m_height = h;

    if (!g_fmtTextureFound)
    {
        TEXTURESEARCHINFO tsi;
        tsi.bFoundGoodFormat = FALSE;
        tsi.pddpf = &m_ddsd.ddpfPixelFormat;
        tsi.dwDesiredBPP = 16;
        tsi.bUsePalette = FALSE;
        tsi.bUseAlpha = TRUE;
        g_h.GetD3DDevice()->EnumTextureFormats(TextureSearchCallback, &tsi);
        memcpy(&g_fmtDxt1, &m_ddsd.ddpfPixelFormat, sizeof(DDPIXELFORMAT));
        g_fmtTextureFound = 1;
    }

    D3DUtil_InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
    m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY;
    m_ddsd.dwTextureStage = 0;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;
    m_ddsd.ddpfPixelFormat = g_fmt1555;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_ddsd, &m_tmpSurface, NULL)))
    {
        ShowError("Decal Create tmp Surface Failed");
        return E_FAIL;
    }

    D3DUtil_InitSurfaceDesc(m_ddsd, 0, 0);
    m_ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
    if (!g_o)
    {
        m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
        m_ddsd.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    }
    else
    {
        m_ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
        m_ddsd.ddsCaps.dwCaps2 = 0;
    }
    m_ddsd.dwTextureStage = 0;
    m_ddsd.dwWidth = m_width;
    m_ddsd.dwHeight = m_height;
    if (g_l)
        m_ddsd.ddpfPixelFormat = g_fmtDxt1;
    else
        m_ddsd.ddpfPixelFormat = g_fmt1555;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_ddsd, &m_surface, NULL)))
    {
        ShowError("Decal Create Surface Failed");
        return E_FAIL;
    }

    if (FAILED(m_surface->QueryInterface(IID_IDirect3DTexture2, (VOID**)&m_texture)))
    {
        ShowError("Decal Query Interface Failed");
        return E_FAIL;
    }
    return S_OK;
}

void CDecal::Upload(int w, int h, WORD* pixels, int half)
{
    if (half < 0)
        half = g_k;
    h = (h > 254) ? 254 : h;
    if (g_o)
    {
        if (g_lastDecalPixels == pixels)
            return;
        g_lastDecalPixels = pixels;
    }

    m_tmpSurface->Lock(NULL, &m_ddsd, DDLOCK_WRITEONLY, NULL);
    WORD* dst = (WORD*)m_ddsd.lpSurface;
    int pitch = m_ddsd.lPitch / 2;
    if (half)
    {
        for (int y = 0; y < h / 2; y++)
        {
            for (int x = 0; x < w / 2; x++)
                *(dst + pitch * y + x) = *(pixels + y * w * 2 + x * 2);
            *(dst + pitch * y + w / 2) = 0;
        }
        memset(dst + pitch * y, 0, w);
        *(dst + pitch * y + w / 2) = 0;
    }
    else
    {
        for (int k = 0; k < h; k++)
        {
            memcpy(dst + pitch * k, pixels + k * w, w * 2);
            *(dst + pitch * k + w) = 0;
        }
        memset(dst + pitch * k, 0, w * 2);
        *(dst + pitch * k + w) = 0;
    }
    m_tmpSurface->Unlock(NULL);

    HRESULT hr = m_surface->BltFast(0, 0, m_tmpSurface, NULL, DDBLTFAST_WAIT);
    if (hr != DD_OK)
        ShowError("BltFast Error");
    if (!g_o)
        SAFE_RELEASE(m_tmpSurface);
    g_decalUploaded = 1;
}

void CDecal::Bind()
{
    g_h.GetD3DDevice()->SetTexture(0, m_texture);
}

void CDecal::Release()
{
    SAFE_RELEASE(m_texture);
    SAFE_RELEASE(m_surface);
    SAFE_RELEASE(m_tmpSurface);
}

// ---------------------------------------------------------------------
// CAviDecal

static HRESULT CALLBACK AviTextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param);

CAviDecal::CAviDecal()
{
    m_texture = NULL;
    m_texSurface = NULL;
    m_sysSurface = NULL;
}

CAviDecal::~CAviDecal()
{
    Release();
}

void CAviDecal::Upload()
{
    HRESULT hr = m_texSurface->BltFast(0, 0, m_sysSurface, NULL, DDBLTFAST_NOCOLORKEY);
    if (hr != DD_OK)
        ShowError("BltFast Error");
}

HRESULT CAviDecal::Create(int width, int height)
{
    m_width = width;
    m_height = height;

    DDPIXELFORMAT ddpf;
    TEXTURESEARCHINFO tsi;
    tsi.bFoundGoodFormat = FALSE;
    tsi.pddpf = &ddpf;
    tsi.dwDesiredBPP = 16;
    tsi.bUsePalette = FALSE;
    tsi.bUseAlpha = FALSE;
    g_h.GetD3DDevice()->EnumTextureFormats(AviTextureSearchCallback, &tsi);

    D3DUtil_InitSurfaceDesc(m_desc, 0, 0);
    m_desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
    m_desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY;
    m_desc.dwTextureStage = 0;
    m_desc.dwWidth = m_width;
    m_desc.dwHeight = m_height;
    m_desc.ddpfPixelFormat = ddpf;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_desc, &m_sysSurface, NULL)))
    {
        ShowError("Decal Create tmp Surface Failed");
        return E_FAIL;
    }

    D3DUtil_InitSurfaceDesc(m_desc, 0, 0);
    m_desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
    m_desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    m_desc.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
    m_desc.dwTextureStage = 0;
    m_desc.dwWidth = m_width;
    m_desc.dwHeight = m_height;
    m_desc.ddpfPixelFormat = ddpf;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&m_desc, &m_texSurface, NULL)))
    {
        ShowError("AviDecal Create Surface Failed");
        return E_FAIL;
    }

    if (FAILED(m_texSurface->QueryInterface(IID_IDirect3DTexture2, (VOID**)&m_texture)))
    {
        ShowError("AviDecal Query Interface Failed");
        return E_FAIL;
    }
    return S_OK;
}

// The first plain 16-bit format without alpha.
static HRESULT CALLBACK AviTextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param)
{
    if (NULL == pddpf || NULL == param)
        return DDENUMRET_OK;

    TEXTURESEARCHINFO* ptsi = (TEXTURESEARCHINFO*)param;

    if (pddpf->dwFlags & DDPF_FOURCC)
        return DDENUMRET_OK;
    if (pddpf->dwFlags & (DDPF_LUMINANCE | DDPF_BUMPLUMINANCE | DDPF_BUMPDUDV))
        return DDENUMRET_OK;
    if (ptsi->bUsePalette)
        return DDENUMRET_OK;
    if (pddpf->dwFlags & DDPF_ALPHAPIXELS)
        return DDENUMRET_OK;

    if (pddpf->dwRGBBitCount == ptsi->dwDesiredBPP)
    {
        memcpy(ptsi->pddpf, pddpf, sizeof(DDPIXELFORMAT));
        ptsi->bFoundGoodFormat = TRUE;
        return DDENUMRET_CANCEL;
    }
    return DDENUMRET_OK;
}

void CAviDecal::Release()
{
    SAFE_RELEASE(m_texture);
    SAFE_RELEASE(m_texSurface);
    SAFE_RELEASE(m_sysSurface);
}

// ---------------------------------------------------------------------
// CTextureMgr, the .bmp textures

CTextureMgr g_textures;          // 006B9AE8
extern DWORD g_staleTime;               // 00665454, defined in res_mgr.cpp

CTextureMgr::CTextureMgr()
{
    m_bytes = 0;
}

CTextureMgr::~CTextureMgr()
{
}

CTexture* CTextureMgr::Get(std::string name, int list)
{
    if (list)
        goto LIST1;
    {
        CTextureList::iterator it = m_list0.begin();
        while (it != m_list0.end())
        {
            if (it->name == name)
            {
                it->texture->m_lastUse = timeGetTime();
                return it->texture;
            }
            it++;
        }
        return NULL;
    }
LIST1:
        CTextureList::iterator itb = m_list1.begin();
        while (itb != m_list1.end())
        {
            if (itb->name == name)
                return itb->texture;
            itb++;
        }
        return NULL;
}

int CTextureMgr::Load(const char* name, int list)
{
    if (Get(name, list))
        return 1;

    CTexture* tmp = new CTexture;
    SetCurrentDir(g_texturePath);
    HRESULT hr = tmp->LoadTexture(name);
    if (hr == S_OK)
    {
        m_bytes += tmp->m_width * tmp->m_height * tmp->m_bpp >> 3;
        if (list)
        {
            CTextureEntry entry;
            m_list1.push_back(entry);
            m_list1.back().name = name;
            m_list1.back().texture = tmp;
            return S_OK;
        }
        else
        {
            CTextureEntry entry;
            m_list0.push_back(entry);
            m_list0.back().name = name;
            m_list0.back().texture = tmp;
            return S_OK;
        }
    }
    else
    {
        char buf[256];
        wsprintf(buf, "texture %s load failed", name);
        ShowError(buf);
        delete tmp;
        tmp = NULL;
        return E_FAIL;
    }
}

void CTextureMgr::Lock(CTexture* tex)
{
    tex->m_lastUse = timeGetTime();
    tex->m_lockCount++;
}

void CTextureMgr::Unlock(CTexture* tex)
{
    tex->m_lockCount--;
    if (tex->m_lockCount < 0)
    {
        char buf[256];
        std::string texName = tex->m_name;
        sprintf(buf, "Lock Count misMatch in void\tCTextureMgr\t:: UnLock(PTexture t) Texture Name : %s ",
                texName.c_str());
        ShowError(buf);
    }
}

void CTextureMgr::MarkAllKept()
{
    CTextureList::iterator it = m_list0.begin();
    while (it != m_list0.end())
    {
        CTexture* tex = it->texture;
        tex->m_keep = 1;
        it++;
    }
    it = m_list1.begin();
    while (it != m_list1.end())
    {
        CTexture* tex = it->texture;
        tex->m_keep = 1;
        it++;
    }
}

void CTextureMgr::PurgeNew()
{
    CTextureList::iterator it = m_list0.begin();
    while (it != m_list0.end())
    {
        CTexture* tex = it->texture;
        if (tex->m_lockCount == 0 && !tex->m_keep)
        {
            SAFE_DELETE(tex);
            it = m_list0.erase(it);
        }
        else
            it++;
    }
    it = m_list1.begin();
    while (it != m_list1.end())
    {
        CTexture* tex = it->texture;
        if (tex->m_lockCount == 0 && !tex->m_keep)
        {
            SAFE_DELETE(tex);
            it = m_list1.erase(it);
        }
        else
            it++;
    }
}

void CTextureMgr::PurgeStale()
{
    int no = 0;
    DWORD now = timeGetTime();
    CTextureList::iterator it = m_list0.begin();
    while (it != m_list0.end())
    {
        CTexture* tex = it->texture;
        if (tex->m_lockCount == 0 && now - tex->m_lastUse > g_staleTime)
        {
            SAFE_DELETE(tex);
            it = m_list0.erase(it);
        }
        else
            it++;
    }
    no = 0;
    it = m_list1.begin();
    while (it != m_list1.end())
    {
        CTexture* tex = it->texture;
        if (tex->m_lockCount == 0 && now - tex->m_lastUse > g_staleTime)
        {
            SAFE_DELETE(tex);
            it = m_list1.erase(it);
        }
        else
            it++;
    }
}

CTexture* CTextureMgr::GetOrLoad(const char* name, int list)
{
    CTexture* tex = Get(name, list);
    if (tex)
        return tex;
    if (Load(name, list) == S_OK)
        return Get(name, list);
    return NULL;
}

void CTextureMgr::Destroy(CTexture* tex)
{
    m_bytes -= tex->m_width * tex->m_height * tex->m_bpp >> 3;
    CTextureList::iterator it0 = m_list0.begin();
    while (it0 != m_list0.end())
    {
        if (it0->texture == tex)
        {
            SAFE_DELETE(tex);
            m_list0.erase(it0);
            return;
        }
        it0++;
    }
    CTextureList::iterator it1 = m_list1.begin();
    while (it1 != m_list1.end())
    {
        if (it1->texture == tex)
        {
            SAFE_DELETE(tex);
            m_list1.erase(it0);  // original bug: erases with the list0 iterator (see bugs.md)
            return;
        }
        it1++;
    }
    ShowError("Destroy Failure!!!");
}

int CTextureMgr::IsLoaded(CTexture* tex)
{
    CTextureList::iterator it0 = m_list0.begin();
    while (it0 != m_list0.end())
    {
        if (tex == it0->texture)
            return 1;
        it0++;
    }
    CTextureList::iterator it1 = m_list1.begin();
    while (it1 != m_list1.end())
    {
        if (tex == it1->texture)
            return 1;
        it1++;
    }
    return 0;
}

void CTextureMgr::DeleteAll()
{
    m_bytes = 0;
    CTextureList::iterator it0 = m_list0.begin();
    while (it0 != m_list0.end())
    {
        CTexture* tex = it0->texture;
        SAFE_DELETE(tex);
        it0++;
    }
    m_list0.erase(m_list0.begin(), m_list0.end());
    CTextureList::iterator it1 = m_list1.begin();
    while (it1 != m_list1.end())
    {
        CTexture* tex = it1->texture;
        SAFE_DELETE(tex);
        it1++;
    }
    m_list1.erase(m_list1.begin(), m_list1.end());
}

void CTextureMgr::ClearQueues()
{
    CTextureList::iterator it;
    it = m_list0.begin();
    while (it != m_list0.end())
    {
        CTexture* tex = it->texture;
        tex->m_queue = NULL;
        it++;
    }
    it = m_list1.begin();
    while (it != m_list1.end())
    {
        CTexture* tex = it->texture;
        tex->m_queue = NULL;
        it++;
    }
}

// The scene brightness; the queued triangle flushes scale the
// diffuse colours by it when it is not 1.0.
float g_brightness = 1.0f;          // 006642F0 (after res_texture CSprRes RTTI)

typedef std::multimap<float, CTexture*> CDepthSortMap;

// Called by the translucent passes (pass 1 and pass 0). Only list 0 is looked at.
void CTextureMgr::FlushQueues(CRC* rc, int pass)
{
    IDirect3DDevice3* dev = rc->m_device;
    HRESULT hr;

    if (g_zBufferSort)
    {
        CDepthSortMap idx;
        CTextureList::iterator tmp;
        tmp = m_list0.begin();
        while (tmp != m_list0.end())
        {
            CTexture* tex = tmp->texture;
            if (tex->m_queue)
                idx.insert(std::pair<float, CTexture*>(tex->m_queue->v[0].rhw, tex));
            tmp++;
        }
        CDepthSortMap::iterator st = idx.begin();
        while (st != idx.end())
        {
            CTexture* t = (*st).second;
            if ((t->m_transparent && pass) || (!t->m_transparent && !pass))
            {
                CTriRecord* rec = t->m_queue;
                hr = dev->SetTexture(0, t->m_texture);
                for (; rec; rec = rec->next)
                {
                    for (int slot = 0; slot < 3; slot++)
                    {
                        rec->v[slot].specular = 0x80ffffff;
                        rec->v[slot].sz = DepthFromRhw(rec->v[slot].rhw);
                    }
                    DWORD saved[3];
                    if (g_brightness != 1.0f)
                    {
                        for (int j = 0; j < 3; j++)
                        {
                            saved[j] = rec->v[j].color;
                            DWORD r = (DWORD)(((saved[j] >> 16) & 0xff) * g_brightness);
                            DWORD g = (DWORD)(((saved[j] >> 8) & 0xff) * g_brightness);
                            DWORD b = (DWORD)((saved[j] & 0xff) * g_brightness);
                            DWORD a = saved[j] & 0xff000000;
                            rec->v[j].color = a | (r << 16) | (g << 8) | b;
                        }
                    }
                    hr = dev->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, rec->v, 3, 0);
                    if (g_brightness != 1.0f)
                    {
                        rec->v[0].color = saved[0];
                        rec->v[1].color = saved[1];
                        rec->v[2].color = saved[2];
                    }
                }
                t->m_queue = NULL;
            }
            st++;
        }
    }
    else
    {
        CTextureList::iterator li;
        li = m_list0.begin();
        while (li != m_list0.end())
        {
            CTexture* tx = li->texture;
            if ((tx->m_transparent && pass) || (!tx->m_transparent && !pass))
            {
                CTriRecord* tri = tx->m_queue;
                if (tri)
                {
                    hr = dev->SetTexture(0, tx->m_texture);
                    for (; tri; tri = tri->next)
                    {
                        for (int k = 0; k < 3; k++)
                        {
                            tri->v[k].specular = 0x80ffffff;
                            tri->v[k].sz = DepthFromRhw(tri->v[k].rhw);
                        }
                        DWORD old[3];
                        if (g_brightness != 1.0f)
                        {
                            for (int m = 0; m < 3; m++)
                            {
                                old[m] = tri->v[m].color;
                                DWORD rr = (DWORD)(((old[m] >> 16) & 0xff) * g_brightness);
                                DWORD gg = (DWORD)(((old[m] >> 8) & 0xff) * g_brightness);
                                DWORD bb = (DWORD)((old[m] & 0xff) * g_brightness);
                                DWORD val = old[m] & 0xff000000;
                                tri->v[m].color = val | (rr << 16) | (gg << 8) | bb;
                            }
                        }
                        hr = dev->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri->v, 3, 0);
                        if (g_brightness != 1.0f)
                        {
                            tri->v[0].color = old[0];
                            tri->v[1].color = old[1];
                            tri->v[2].color = old[2];
                        }
                    }
                }
                tx->m_queue = NULL;
            }
            li++;
        }
    }
}

// The same for the alpha faces, over list 1, with no pass test. The
// z-sorted path sets each vertex depth twice (once in the loop, then
// again for v[0], v[1] and v[2]); the unsorted path does not scale the
// colours by g_brightness.
void CTextureMgr::FlushQueuesAlpha(CRC* rc)
{
    IDirect3DDevice3* dev = rc->m_device;
    HRESULT hr;

    if (g_zBufferSort)
    {
        CDepthSortMap idx;
        CTextureList::iterator tmp;
        tmp = m_list1.begin();
        while (tmp != m_list1.end())
        {
            CTexture* tex = tmp->texture;
            if (tex->m_queue)
                idx.insert(std::pair<float, CTexture*>(tex->m_queue->v[0].rhw, tex));
            tmp++;
        }
        CDepthSortMap::iterator st = idx.begin();
        while (st != idx.end())
        {
            CTexture* t = (*st).second;
            CTriRecord* rec = t->m_queue;
            hr = dev->SetTexture(0, t->m_texture);
            for (; rec; rec = rec->next)
            {
                for (int slot = 0; slot < 3; slot++)
                {
                    rec->v[slot].specular = 0x80ffffff;
                    rec->v[slot].sz = DepthFromRhw(rec->v[slot].rhw);
                }
                rec->v[0].sz = DepthFromRhw(rec->v[0].rhw);
                rec->v[1].sz = DepthFromRhw(rec->v[1].rhw);
                rec->v[2].sz = DepthFromRhw(rec->v[2].rhw);
                DWORD saved[3];
                if (g_brightness != 1.0f)
                {
                    for (int j = 0; j < 3; j++)
                    {
                        saved[j] = rec->v[j].color;
                        DWORD r = (DWORD)(((saved[j] >> 16) & 0xff) * g_brightness);
                        DWORD g = (DWORD)(((saved[j] >> 8) & 0xff) * g_brightness);
                        DWORD b = (DWORD)((saved[j] & 0xff) * g_brightness);
                        DWORD a = saved[j] & 0xff000000;
                        rec->v[j].color = a | (r << 16) | (g << 8) | b;
                    }
                }
                hr = dev->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, rec->v, 3, 0);
                if (g_brightness != 1.0f)
                {
                    rec->v[0].color = saved[0];
                    rec->v[1].color = saved[1];
                    rec->v[2].color = saved[2];
                }
            }
            t->m_queue = NULL;
            st++;
        }
    }
    else
    {
        CTextureList::iterator li;
        li = m_list1.begin();
        while (li != m_list1.end())
        {
            CTexture* val = li->texture;
            CTriRecord* tri = val->m_queue;
            if (tri)
            {
                hr = dev->SetTexture(0, val->m_texture);
                for (; tri; tri = tri->next)
                {
                    for (int k = 0; k < 3; k++)
                    {
                        tri->v[k].specular = 0x80ffffff;
                        tri->v[k].sz = DepthFromRhw(tri->v[k].rhw);
                    }
                    tri->v[0].sz = DepthFromRhw(tri->v[0].rhw);
                    tri->v[1].sz = DepthFromRhw(tri->v[1].rhw);
                    tri->v[2].sz = DepthFromRhw(tri->v[2].rhw);
                    hr = dev->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri->v, 3, 0);
                }
            }
            val->m_queue = NULL;
            li++;
        }
    }
}

// ---------------------------------------------------------------------
// The .tga texture manager.

CTgaTextureMgr g_tgaTextures; // 006B9AD0

CTgaTextureMgr::CTgaTextureMgr()
{
    m_bytes = 0;
}

CTgaTextureMgr::~CTgaTextureMgr()
{
}

CTexture* CTgaTextureMgr::Find(std::string name)
{
    CTgaTextureMap::iterator it;
    it = m_map.find(name);
    if (it == m_map.end())
        return NULL;
    it->second->m_lastUse = timeGetTime();
    return it->second;
}

int CTgaTextureMgr::Load(const char* name)
{
    CTexture* tmp = new CTexture;
    SetCurrentDir(g_texturePath);
    HRESULT hr = tmp->LoadTGA(name);
    if (hr == S_OK)
    {
        m_bytes += tmp->m_width * tmp->m_height * tmp->m_bpp >> 3;
        m_map[name] = tmp;
        ResetFrameTimer();
        return S_OK;
    }
    else
    {
        char buf[256];
        wsprintf(buf, "TGA texture %s load failed", name);
        ShowError(buf);
        delete tmp;
        tmp = NULL;
        return E_FAIL;
    }
}

CTexture* CTgaTextureMgr::Get(const char* name)
{
    CTexture* tex = Find(name);
    if (tex)
        return tex;
    if (Load(name) == S_OK)
        return Find(name);
    return NULL;
}

void CTgaTextureMgr::Destroy(CTexture* tex)
{
    m_bytes -= tex->m_width * tex->m_height * tex->m_bpp >> 3;
    CTgaTextureMap::iterator it;
    it = m_map.begin();
    while (it != m_map.end())
    {
        if (tex == it->second)
        {
            SAFE_DELETE(tex);
            m_map.erase(it);
            return;
        }
        it++;
    }
}

void CTgaTextureMgr::DeleteAll()
{
    m_bytes = 0;
    CTgaTextureMap::iterator it;
    it = m_map.begin();
    while (it != m_map.end())
    {
        CTexture* tex = it->second;
        SAFE_DELETE(tex);
        it++;
    }
    m_map.erase(m_map.begin(), m_map.end());
}

void CTgaTextureMgr::Lock(CTexture* tex)
{
    tex->m_lastUse = timeGetTime();
    tex->m_lockCount++;
}

void CTgaTextureMgr::Unlock(CTexture* tex)
{
    tex->m_lockCount--;
    if (tex->m_lockCount < 0)
    {
        char buf[256];
        std::string texName = tex->m_name;
        sprintf(buf, "Lock Count misMatch in void\tCTextureMgr\t:: UnLock(PTexture t) Texture Name : %s ",
                texName.c_str());
        ShowError(buf);
    }

    // A leftover string that no code refers to; kept so the data order matches.
    "tgamgr :: trying to unload rarely used texture resources\n";
}

void CTgaTextureMgr::MarkAllKept()
{
    CTgaTextureMap::iterator it = m_map.begin();
    while (it != m_map.end())
    {
        CTexture* tex = it->second;
        tex->m_keep = 1;
        it++;
    }
}

void CTgaTextureMgr::PurgeNew()
{
    CTgaTextureMap::iterator it = m_map.begin();
    while (it != m_map.end())
    {
        CTexture* tex = it->second;
        if (tex->m_lockCount == 0 && !tex->m_keep)
        {
            SAFE_DELETE(tex);
            it = m_map.erase(it);
        }
        else
            it++;
    }
}

void CTgaTextureMgr::PurgeStale()
{
    DWORD idx = timeGetTime();
    int no = 0;
    CTgaTextureMap::iterator it = m_map.begin();
    while (it != m_map.end())
    {
        CTexture* tex = it->second;
        if (tex->m_lockCount == 0 && idx - tex->m_lastUse > g_staleTime)
        {
            SAFE_DELETE(tex);
            it = m_map.erase(it);
        }
        else
            it++;
    }
}

int CTgaTextureMgr::IsLoaded(CTexture* tex)
{
    CTgaTextureMap::iterator it = m_map.begin();
    while (it != m_map.end())
    {
        if (tex == it->second)
            return 1;
        it++;
    }
    return 0;
}
