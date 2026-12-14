// TgaTexture.h: the .tga texture manager.
// Kept apart from Texture.h: its std::map member changes the stack slot
// order in files that include Texture.h but not this manager, so the
// original header set had it separately.

#ifndef TGATEXTURE_H
#define TGATEXTURE_H

#include <map>
#include "Texture.h"

// Like CTextureMgr, but with one std::map from file name to texture.
typedef std::map<std::string, CTexture*> CTgaTextureMap;

class CTgaTextureMgr
{
public:
    CTgaTextureMgr();               // 0042E0DE
    ~CTgaTextureMgr();              // 0042E108
    // The loaded texture `name`, or NULL.
    CTexture* Find(std::string name);
    // Load `name` with CTexture::LoadTGA and add it.
    int Load(const char* name);
    // Find the texture `name`, and load it first when it is not there yet.
    CTexture* Get(const char* name);
    void Destroy(CTexture* tex);    // 0042E401: free one texture
    void DeleteAll();               // 0042E4DF: free every texture (shutdown)
    void Lock(CTexture* tex);       // 0042E5AA
    void Unlock(CTexture* tex);     // 0042E5DB
    void MarkAllKept();             // 0042E689
    void PurgeNew();                // 0042E6E8
    void PurgeStale();              // 0042E7AB
    int IsLoaded(CTexture* tex);    // 0042E883
    // Used by the debug overlay: the memory in use and the number of textures.
    DWORD GetBytes() { return m_bytes; }
    int   GetLoadedCount() { return m_map.size(); }

    CTgaTextureMap m_map;           // +0x00
    DWORD m_bytes;                  // +0x10 texture memory in use
};

extern CTgaTextureMgr g_tgaTextures; // 006B9AD0 
#endif
