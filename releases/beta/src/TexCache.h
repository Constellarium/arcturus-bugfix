// TexCache.h - the Korean Beta's second texture cache (0042D320-0042D95F), written
// from the Beta bytes; the trial has none. A std::list of (name, texture) the ground and
// model loaders use (C3dGround::Load 00415EF0, C3dModelRes::Load), .bmp files only.
// Each of its textures queues its transparent faces on itself (CTexture::m_faces);
// FlushFaces draws them. Class, method and member names are placeholders.

#ifndef BETA_TEXCACHE_H
#define BETA_TEXCACHE_H

#include "Common.h"
#include "RC.h"
#include <list>

// CQueuedFace (one queued face) is in RC.h: the CRC queues them too.

// One cache entry (0x14 bytes; the list node keeps it at +0x08).
struct CTexEntry
{
    std::string m_name;             // +0x00
    CTexture*   m_texture;          // +0x10
};

class CTextureList
{
public:
    CTexture* Find(std::string name);               // 0042D3E0
    HRESULT   Load(const char* name);               // 0042D4B0: 1 when cached, E_FAIL when it fails
    CTexture* Get(const char* name);                // 0042D6C0: Find, else Load and Find again
    void      DeleteTexture(CTexture* texture);     // 0042D840 (`this` unused)
    void      Clear();                              // 0042D860
    // 0042D8D0: draw and forget the queued faces of the textures with (transparent != 0)
    // or without (== 0) a transparent colour.
    void      FlushFaces(CRC* rc, int transparent);

    std::list<CTexEntry> m_list;    // +0x00 (constructor 0042D350, destructor 0042D380)
};

extern CTextureList g_textureList;  // 004B3E10 (static constructor 0042D320, destructor 0042D330)

#endif // BETA_TEXCACHE_H
