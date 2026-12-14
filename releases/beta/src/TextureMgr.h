// TextureMgr.h - the Direct3D texture manager and its helpers
// (0042B9F0 (trial 0042BB80)-0042DEF0 (trial 0042D9F0); 0042DFA0 (trial 0042DA40)-0042EE80 (trial 0042E6E0) is the std::map template code).
// The trial's textures are simpler than the later game's (src/ArcExe/
// Texture.h): one cache keyed by file name for both .bmp and .tga, no
// lock counts and no purging.
//
// The two format search callbacks are the DirectX 7 SDK's
// TextureSearchCallback (d3dtextr.cpp) with the checks the game wants;
// everything else here is the game's own (the SDK's loader goes through
// GDI and DIBs, the game's reads the files itself).

#ifndef TRIAL_TEXTUREMGR_H
#define TRIAL_TEXTUREMGR_H

#include "Common.h"
#include "RC.h"

// The SDK's search record (TEXTURESEARCHINFO, d3dtextr.cpp).
struct TEXTURESEARCHINFO
{
    DWORD          dwDesiredBPP;        // +0x00
    BOOL           bUseAlpha;           // +0x04
    BOOL           bUsePalette;         // +0x08
    BOOL           bFoundGoodFormat;    // +0x0C
    DDPIXELFORMAT* pddpf;               // +0x10 where to copy the format
};

// 0042BBD0 (trial 0042BD10): a format with 1 bit alpha (not 4444) of the desired depth.
HRESULT CALLBACK TextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param);
// 0042C730 (trial 0042C850): the same but a format that is not 1555 (so 4444).
HRESULT CALLBACK AlphaTextureSearchCallback(DDPIXELFORMAT* pddpf, VOID* param);
// 00430330 (trial 0042FB70) (decal.cpp): zero a DDSURFACEDESC2 and set its size, flags, caps.
void InitSurfaceDesc(DDSURFACEDESC2& desc, DWORD flags, DWORD caps);
// 00430360 (Beta, decal.cpp): a D3DVIEWPORT2 of that size (the SDK's InitViewport).
void InitViewport(D3DVIEWPORT2& vp, DWORD width, DWORD height);

// 004ACBF8: the "half size textures" check box of the device dialog; when
// set the loaders shrink the textures to half.
extern int g_halfTextures;
// the .bmp texture format, found once (texture.cpp; the decals use it too)
extern DDPIXELFORMAT g_bmpFormat;
extern int g_bmpFormatFound;
// 004ACC54: the .bmp loader's gamma table, 256 * (i / 256) ^ (1 / 1.3)
// (BuildGammaTable, 0042BA40 (trial 0042BBA0): the same code as the later game's, shared).
extern int g_gammaTable[256];

// 0x10 bytes at 004ACC00: the std::map itself, nothing else.
class CTextureMgr
{
public:
    // 0042DAB0 (trial 0042D550): the cached texture called `name`, or NULL.
    CTexture* Find(std::string name);
    // trial 0042D660: load texture `name` from the texture folder; `flags` is
    // kept in the texture. 0 for a new one, 1 when it was already loaded,
    // E_FAIL (after an error box "texture load failed") when it failed.
    HRESULT   Load(const char* name, DWORD flags);
    // 0042DD70 (trial 0042D850): Find, else Load and Find again; NULL when it fails.
    CTexture* Get(const char* name);
    // 0042DEF0 (trial 0042D9F0): delete every texture and empty the map.
    void      Clear();
    // trial 0042D9D0: release a texture and delete it (NULL is fine). A member
    // (Clear calls it with ecx = this, it returns with ret 4); `this` unused.
    void      DeleteTexture(CTexture* texture);

    std::map<std::string, CTexture*> m_textures;    // +0x00
};

extern CTextureMgr g_textures;                      // 004ACC00

#endif // TRIAL_TEXTUREMGR_H
