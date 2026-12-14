// AviDecal.h - CAviDecal, the lockable texture that CAviPlayer draws a
// movie into.
//
// Its code sits next to CDecal, so the original declared it apart from
// CAviPlayer. In macro_frame.cpp this header has to come before 3dView.h:
// GetTexture is emitted before the C3dView inlines, and
// CAviPlayer::IsFinished after them.

#ifndef ARC_AVIDECAL_H
#define ARC_AVIDECAL_H

#include <ddraw.h>
#include <d3d.h>

// A texture with a system-memory copy that the CPU can lock.
class CAviDecal
{
public:
    CAviDecal();                    // 0042C31F
    ~CAviDecal();                   // 0042C34B
    HRESULT Create(int width, int height); // 0042C39F
    void Upload();                  // 0042C35E: BltFast the system copy
                                    // into the texture surface
    void Release();                 // 0042C61F

public:
    int                  m_width;       // +0x00
    int                  m_height;      // +0x04
    IDirectDrawSurface4* m_texSurface;  // +0x08: the texture (BltFast target)
    IDirectDrawSurface4* m_sysSurface;  // +0x0C: system memory, locked by the CPU
    IDirect3DTexture2*   m_texture;     // +0x10
    DDSURFACEDESC2       m_desc;        // +0x14: description of the texture

    IDirect3DTexture2* GetTexture() { return m_texture; }
};

#endif
