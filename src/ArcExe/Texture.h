// Texture.h - the .bmp texture manager.
//
// Only what the reconstructed files use is declared.

#ifndef ARC_TEXTURE_H
#define ARC_TEXTURE_H

#include <ddraw.h>
#include <list>

struct CTriRecord;
class CRC;
struct IDirect3DTexture2;

// A texture.
class CTexture
{
public:
    CTexture();                 // 00428DA2
    ~CTexture();                // 00428E1F, releases the surfaces
    // Create the system memory copy and the texture surface
    // (16-bit with 1-bit alpha, or DXT1).
    HRESULT CreateSurfaces();
    // Load a.bmp (24-bit, or 8-bit with a palette).
    HRESULT LoadTexture(const char* name);  // suggested rename: LoadTextureImage, but changed optimized builds
    // As CreateSurfaces, but 4444 or DXT3.
    HRESULT CreateAlphaSurfaces();  // suggested rename: CreateTextureWithAlpha, but changed optimized builds
    // Build an alpha texture (4444 or DXT3) from w x h dwords
    // laid out as R, G, B, A from the high byte down.
    HRESULT FromRGBA(DWORD* pixels, DWORD w, DWORD h);
    // Load a .tga.
    HRESULT LoadTGA(const char* name);  // suggested rename: LoadTgaTextureImage, but changed optimized builds

    IDirect3DTexture2* GetTexture() { return m_texture; }

    IDirectDrawSurface4* m_surface;     // +0x00 the texture surface
    IDirectDrawSurface4* m_tmpSurface;  // +0x04 system memory copy
    IDirect3DTexture2* m_texture;   // +0x08 what SetTexture receives
    BYTE m_data0C[0x34 - 0x0C];
    DDSURFACEDESC2 m_ddsd;      // +0x34
    std::string m_name;         // +0xB0 file name, e.g. "charic\\line-07.bmp"
    DWORD m_width;               // +0xC0
    DWORD m_height;              // +0xC4
    DWORD m_bpp;                 // +0xC8 bits per texel
    DWORD m_lastUse;            // +0xCC timeGetTime() of the last use
    int  m_transparent;         // +0xD0 colour key texels present
    int  m_alpha;               // +0xD4 alpha texture
    BYTE m_keep;                // +0xD8 survives PurgeNew
    CTriRecord* m_queue;        // +0xDC faces queued by C3dInstance::Draw
    int  m_lockCount;           // +0xE0
};

// One entry of a CTextureMgr list.
struct CTextureEntry
{
    std::string name;           // +0x00
    CTexture*   texture;        // +0x10
};

typedef std::list<CTextureEntry> CTextureList;

class CTextureMgr
{
public:
    CTextureMgr();              // 0042C6D8
    ~CTextureMgr();             // 0042C73A
    // The texture `name` in list 0 or 1, or 0. A hit in list 0
    // also stamps its last use.
    CTexture* Get(std::string name, int list);
    // Load `name` into list `list` unless it is already there.
    // Returns 1 if it was already loaded.
    int Load(const char* name, int list);
    // Raise / lower the lock count of a texture.
    void Lock(CTexture* tex);
    void Unlock(CTexture* tex);
    void MarkAllKept();         // 0042CC71: mark every texture to keep
    void PurgeNew();            // 0042CD2D: free unlocked, unkept textures
    void PurgeStale();          // 0042CEB4: free unlocked, unused textures
    // Find the texture `name` in list 0 or 1, and load it
    // first when it is not there yet.
    CTexture* GetOrLoad(const char* name, int list);
    // Free one texture and drop its entry.
    void Destroy(CTexture* tex);
    int  IsLoaded(CTexture* tex);   // 0042D260
    void DeleteAll();           // 0042D319: free every texture (shutdown)
    void ClearQueues();         // 0042D48D: drop every queued face list
    // Draw and clear the queued triangles of the list 0
    // textures whose m_transparent matches `pass`, sorted by the depth of
    // their first triangle when g_zBufferSort is on.
    void FlushQueues(CRC* rc, int pass);
    void FlushQueuesAlpha(CRC* rc);    // 0042DB98: the same for alpha faces
    // Used by the debug overlay.
    int   GetCount0() { return m_list0.size(); }
    int   GetCount1() { return m_list1.size(); }
    DWORD GetBytes()  { return m_bytes; }

    CTextureList m_list0;       // +0x00 textures that age out
    CTextureList m_list1;       // +0x0C textures that stay
    DWORD m_bytes;              // +0x18 texture memory in use
};

extern CTextureMgr g_textures; // 006B9AE8

#endif // ARC_TEXTURE_H
