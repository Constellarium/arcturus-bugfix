// Sprite.h - CSprRes, the .spr sprite resource, its two kinds of frame,
// and the decal (a 16-bit texture for one palette frame).

#ifndef ARC_SPRITE_H
#define ARC_SPRITE_H

#include <vector>
#include "Res.h"
#include "Texture.h"
#include "Setup.h"

// A 16-bit texture that holds one palette frame (0x90 bytes, no vtable).
class CDecal
{
public:
    CDecal();                   // 0042BC8A
    ~CDecal();                  // 0042BCB6
    // Create the texture, each side rounded up to a power of
    // two with room for a one-texel border. half < 0 means "use the
    // isLowResSprite setting"; non-zero halves both sides.
    HRESULT Create(int w, int h, int half);
    // Copy w x h 16-bit texels into the texture.
    void Upload(int w, int h, WORD* pixels, int half);
    // Make this the texture of stage 0.
    void Bind();
    // Free the texture (the destructor forwards here).
    void Release();

    int     m_width;            // +0x00 texture size, rounded up
    int     m_height;           // +0x04
    IDirectDrawSurface4* m_surface;     // +0x08 the texture surface
    IDirectDrawSurface4* m_tmpSurface;  // +0x0C system memory copy
    IDirect3DTexture2*   m_texture;     // +0x10
    DDSURFACEDESC2       m_ddsd;        // +0x14
};

// A palette frame (0xA0 bytes). The constructor and destructor are
// inline.
class CSprFrame
{
public:
    CSprFrame()
    {
        m_pixels = 0;
        m_noHalf = 0;
    }
    ~CSprFrame()
    {
        if (m_pixels)
            delete[] m_pixels;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not clear the pointer.
        m_pixels = 0;
#endif
    }
    // The size as drawn; halved in low-res sprite
    // mode unless the frame is a "system" sprite.
    int GetWidth()
    {
        if (g_k && m_noHalf == 0)
            return m_width / 2;
        return m_width;
    }
    int GetHeight()
    {
        if (g_k && m_noHalf == 0)
            return m_height / 2;
        return m_height;
    }

    int     m_width;            // +0x00
    int     m_height;           // +0x04
    int     m_noHalf;           // +0x08 set for "system" sprites
    CDecal  m_decal;            // +0x0C
    WORD*   m_pixels;           // +0x9C kept only in SingleDecal mode
};

// An RGBA frame (0xEC bytes): a plain alpha texture. Constructor and
// destructor are inline.
class CSprRgbaFrame
{
public:
    // Unlike CSprFrame's getters, these never halve.
    int GetWidth()  { return m_width; }
    int GetHeight() { return m_height; }

    int      m_width;           // +0x00
    int      m_height;          // +0x04
    CTexture m_texture;         // +0x08
};

// Registered for the extension "spr" in the folder "sprite\\".
class CSprRes : public CRes
{
    DECLARE_RESOURCE(CSprRes)
public:
    CSprRes();                              // 0042725D
    virtual ~CSprRes();                     // 004272D7
    virtual bool Load(const char* name);    // 00427451
    virtual void Unload();                  // 00427346

    std::vector<CSprFrame*>     m_frames;       // +0x10 palette frames
    std::vector<CSprRgbaFrame*> m_rgbaFrames;   // +0x20 RGBA frames
    int                         m_count;        // +0x30 palette frames
};

// The one decal that every sprite draw uploads into when the
// SingleDecal registry value is set (created by WinMain).
extern CDecal g_sharedDecal;
// The SingleDecal registry value.
extern int g_o;

#endif // ARC_SPRITE_H
