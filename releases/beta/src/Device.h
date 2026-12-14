// Device.h - C3dDevice, the one DirectDraw / Direct3D device of the game
// (declaration only). Korean Beta copy of src/ArcExe/Device.h: the same class
// layout (the Beta bytes of its Jewel-identical functions agree); PrepareMessageBox
// is declared in window.h here (the trial tree's), and the later game's screen-format
// globals are left out (the Beta's CreateBuffers does not set them).
//
// The global is at 006AF5A8; the code is TU 6 (window.cpp). The class
// name comes from the game's own error text "Error In CRC *
// C3dDevice::GetRC()" (there is no vtable, so no RTTI record). The
// class is the CD3DFramework class of the DirectX 6 SDK sample framework
// (d3dframe.cpp), renamed and changed by the game; the member names
// below follow the SDK. See notes/game/ArcExe/display-device.md.

#ifndef ARC_DEVICE_H
#define ARC_DEVICE_H

#include <ddraw.h>
#include <d3d.h>

class CRC;

// The framework's error codes (d3dframe.h of the SDK).
#define D3DFWERR_INITIALIZATIONFAILED 0x82000000
#define D3DFWERR_NODIRECTDRAW         0x82000001
#define D3DFWERR_COULDNTSETCOOPLEVEL  0x82000002
#define D3DFWERR_NODIRECT3D           0x82000003
#define D3DFWERR_NO3DDEVICE           0x82000004
#define D3DFWERR_NOZBUFFER            0x82000005
#define D3DFWERR_NOVIEWPORT           0x82000006
#define D3DFWERR_NOPRIMARY            0x82000007
#define D3DFWERR_NOCLIPPER            0x82000008
#define D3DFWERR_BADDISPLAYMODE       0x82000009
#define D3DFWERR_NOBACKBUFFER         0x8200000a
#define D3DFWERR_NONZEROREFCOUNT      0x8200000b
#define D3DFWERR_NORENDERTARGET       0x8200000c
#define D3DFWERR_INVALIDMODE          0x8200000d
#define D3DFWERR_NOTINITIALIZED       0x8200000e

// The flags of Init (also from d3dframe.h).
#define D3DFW_FULLSCREEN    0x00000001  // exclusive full-screen mode
#define D3DFW_BACKBUFFER    0x00000002  // create and use a back buffer
#define D3DFW_ZBUFFER       0x00000004  // (not tested by the game's copy)
#define D3DFW_STENCILBUFFER 0x00000008  // ask for a Z format with stencil
#define D3DFW_NO_FPUSETUP   0x00000010  // leave DDSCL_FPUSETUP out

class C3dDevice
{
public:
    C3dDevice();                    // 0040E6CC
    ~C3dDevice();                   // 0040E761

    // 0040E9E8 (SDK: Initialize): create DirectDraw, the surfaces and the
    // Direct3D device for the driver and device GUIDs, then set the
    // game's fixed render states. mode holds the width, height, bit
    // depth and refresh rate; flags are the D3DFW_ values above.
    HRESULT Init(HWND hWnd, GUID* driverGuid, GUID* deviceGuid,
                 DDSURFACEDESC2* mode, DWORD flags);
    // 0040E774 (SDK: DestroyObjects): release everything.
    HRESULT Release();
    HRESULT ShowFrame();            // 0040FAD7: flip or blit to the screen
    HRESULT RestoreSurfaces();      // 0040FC45: Restore any lost buffer
    // 0040FA71: show the GDI surface (full screen only).
    HRESULT FlipToGDISurface(BOOL bDrawFrame);
    // 0040FCE5: draw into another surface from now on.
    HRESULT ChangeRenderTarget(IDirectDrawSurface4* pddsNewTarget);
    // 0040FBA0 / 0040FBF0: clear the whole viewport (colour and Z), or
    // only the Z buffer.
    HRESULT ClearViewport();
    HRESULT ClearZBuffer();
    CRC*    GetRC();                // 0040F7D2: a renderer for the back
                                    // buffer's pixel format (565 or 555)
    void    DeleteRC(CRC* rc);      // 0040FA3A: delete that renderer

    // Inline getters (COMDATs). The linker folded identical getters, so
    // 00580DF0 is shared with other classes' "+0x2C" getters.
    // GetDirectDraw is defined before GetBackSurface: window.cpp's
    // first user of the three gets them as 00580DF0, 004106F0, 00410710.
    IDirectDrawSurface4* GetFrontSurface() { return m_pddsFrontBuffer; }  // 00580DF0
    IDirectDraw4*        GetDirectDraw()   { return m_pDD; }              // 004106F0
    IDirectDrawSurface4* GetBackSurface()  { return m_pddsBackBuffer; }   // 00410710
    int                  IsFullScreen()    { return m_bIsFullscreen; }    // 00433B70
    IDirect3DDevice3*    GetD3DDevice()    { return m_pd3dDevice; }       // 0042E970
    IDirectDrawSurface4* GetRenderTarget() { return m_pddsRenderTarget; } // 00452290
    D3DDEVICEDESC        GetDeviceDesc()   { return m_ddDeviceDesc; }     // 004522B0

protected:
    // The steps of Init, in the order CreateEnvironment runs them.
    HRESULT CreateEnvironment(GUID* pDriverGUID, GUID* pDeviceGUID,
                              DDSURFACEDESC2* pMode, DWORD dwFlags);
    HRESULT CreateDirectDraw(GUID* pDriverGUID, DWORD dwFlags);
    HRESULT CreateDirect3D(GUID* pDeviceGUID, DWORD dwFlags);
    HRESULT CreateBuffers(DDSURFACEDESC2* pddsd, DWORD dwFlags);
    HRESULT CreateZBuffer();
    HRESULT Create3DDevice(GUID* pDeviceGUID);
    HRESULT CreateViewport();

public:
    HWND                 m_hWnd;            // +0x00
    DWORD                m_dwRenderWidth;   // +0x04
    DWORD                m_dwRenderHeight;  // +0x08
    RECT                 m_rcScreenRect;    // +0x0C client area, screen coordinates
    RECT                 m_rcViewportRect;  // +0x1C client area, own coordinates
    IDirectDrawSurface4* m_pddsFrontBuffer; // +0x2C
    IDirectDrawSurface4* m_pddsBackBuffer;  // +0x30
    IDirectDrawSurface4* m_pddsRenderTarget;// +0x34 back buffer, or front if none
    IDirectDrawSurface4* m_pddsZBuffer;     // +0x38
    IDirect3DDevice3*    m_pd3dDevice;      // +0x3C
    IDirect3DViewport3*  m_pvViewport;      // +0x40
    IDirectDraw4*        m_pDD;             // +0x44
    IDirect3D3*          m_pD3D;            // +0x48
    D3DDEVICEDESC        m_ddDeviceDesc;    // +0x4C the HAL or HEL description
    DWORD                m_dwDeviceMemType; // +0x148 DDSCAPS_VIDEOMEMORY or _SYSTEMMEMORY
    DDPIXELFORMAT        m_ddpfZBuffer;     // +0x14C the Z format found
    BOOL                 m_bIsFullscreen;   // +0x16C
};

extern int g_m;                // 004B3DDC (device.cpp): point filtering when set
extern C3dDevice g_h;          // the Beta's device object (later game's name)

#endif // ARC_DEVICE_H
