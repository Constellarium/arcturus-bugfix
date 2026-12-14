// window.cpp - the display device. C3dDevice is the CD3DFramework class
// of the DirectX 6 SDK sample framework (d3dframe.cpp): the same steps,
// the same error codes (D3DFWERR_*), the same z-buffer callback. The game
// changed it in these places:
//   - DestroyObjects (here Release) shows a message box when DirectDraw
//     or the Direct3D device is still referenced, where the SDK only
//     wrote a debug message.
//   - Init sets the game's fixed render and texture states.
//   - CreateBuffers copies the front buffer's pixel format into
//     g_g and the mask globals, and in windowed mode without a
//     back buffer turns the viewport rectangle into screen coordinates.
//   - ShowFrame reads the client rectangle again before each windowed
//     blit, so a moved window still gets the right place.
//   - GetRC, DeleteRC, ClearViewport and ClearZBuffer are the game's own.
// After the device comes CDispBmp, the whole-screen picture, which
// decodes the run-length bitmaps of CBitmapRes into a DirectDraw surface.

#include "Common.h"
#include <stdio.h>
#include "D3DUtil.h"
#include "Device.h"
#include "RC.h"
#include "DispBmp.h"
#include "BitmapRes.h"
#include "App.h"
#include "UI.h"
#include "Setup.h"

#define SAFE_RELEASE(p) { if (p) { (p)->Release(); (p) = NULL; } }

// "To play Arcturus in a window, please set the desktop colours to
// 16-bit colour." (EUC-KR)
#define TEXT_WINDOWED_16BIT \
    "\xbe\xc7\xc6\xa9\xb7\xaf\xbd\xba\xb8\xa6 \xc3\xa2\xb8\xf0\xb5\xe5\xbf\xa1" \
    "\xbc\xad \xc7\xc3\xb7\xb9\xc0\xcc\xc7\xcf\xbd\xc3\xb7\xc1\xb8\xe9 \xb5\xa5" \
    "\xbd\xba\xc5\xa9\xc5\xbe\xc0\xc7 \xc4\xae\xb6\xf3\xbc\xf6\xb8\xa6 16\xba" \
    "\xf1\xc6\xae \xc4\xc3\xb7\xaf\xb7\xce \xb9\xd9\xb2\xe3\xc1\xd6\xbd\xc3\xb1" \
    "\xe2 \xb9\xd9\xb6\xf8\xb4\xcf\xb4\xd9"

// .bss order: the first group of uninitialised
// globals holds g_dispBmp (CDispBmp), the screen bit count and masks,
// g_screenDesc (DDSURFACEDESC2), g_device (C3dDevice) and the texture
// switches. With the precompiled header that group is laid out in
// reverse declaration order, so these are declared from the highest
// address down (g_dispBmp, defined further down, ends up first).
int g_o;                                // 006AF730 was g_singleDecal (from display.cpp); suggested rename: g_singleDecal, but changed optimized builds
int g_n;                                // 006AF72C was g_noSprFiltering (from display.cpp); suggested rename: g_noSprFiltering, but changed optimized builds
int g_m;                                // 006AF728 was g_noFiltering; suggested rename: g_noFiltering, but changed optimized builds
int g_l;                                // 006AF724 was g_compressedTexture; suggested rename: g_compressedTexture, but changed optimized builds
int g_k;                                // 006AF720 was g_lowResSprite; suggested rename: g_lowResSprite, but changed optimized builds
int g_j;                                // 006AF71C was g_lowResTexture; suggested rename: g_lowResTexture, but changed optimized builds
int g_i;                                // 006AF718 was g_lowResTga; suggested rename: g_lowResTga, but changed optimized builds
C3dDevice      g_h;                     // 006AF5A8 was g_device
DDSURFACEDESC2 g_g;                     // 006AF528 was g_screenDesc
DWORD          g_f;                     // 006AF520 was g_aBitMask; suggested rename: g_aBitMask, but changed optimized builds
DWORD          g_e;                     // 006AF51C was g_rBitMask; suggested rename: g_rBitMask, but changed optimized builds
DWORD          g_gBitMask;              // 006AF518
DWORD          g_bBitMask;              // 006AF514
DWORD          g_bitCount;              // 006AF510
int            g_zBufferEnabled = 1;    // second group

// Unlock both buffers and show the GDI surface, so that a message box
// can be seen in full-screen mode.
void PrepareMessageBox()
{
    if (g_h.GetDirectDraw())
    {
        g_h.GetBackSurface()->Unlock(NULL);
        g_h.GetFrontSurface()->Unlock(NULL);
        g_h.GetDirectDraw()->FlipToGDISurface();
    }
}

C3dDevice::C3dDevice()
{
    m_hWnd             = NULL;
    m_dwRenderWidth    = 0;
    m_dwRenderHeight   = 0;
    m_pddsFrontBuffer  = NULL;
    m_pddsBackBuffer   = NULL;
    m_pddsRenderTarget = NULL;
    m_pddsZBuffer      = NULL;
    m_pd3dDevice       = NULL;
    m_pvViewport       = NULL;
    m_pDD              = NULL;
    m_pD3D             = NULL;
    m_dwDeviceMemType  = 0;
    m_bIsFullscreen    = FALSE;
}

C3dDevice::~C3dDevice()
{
    Release();
}

// Release every object; report (in a message box) when DirectDraw or the
// device still has references after its own Release.
HRESULT C3dDevice::Release()
{
    LONG nDD  = 0L;
    LONG nD3D = 0L;

    SAFE_RELEASE(m_pvViewport);

    if (m_pd3dDevice)
    {
        if (0 < (nD3D = m_pd3dDevice->Release()))
        {
            char text[80];
            sprintf(text, " : D3D object is still referenced %d times", nD3D);
            MessageBoxA(g_hWnd, text, "Error", MB_OK);
        }
    }
    m_pd3dDevice = NULL;

    // In windowed mode the back buffer was created on its own.
    if (FALSE == m_bIsFullscreen)
        SAFE_RELEASE(m_pddsBackBuffer);
    SAFE_RELEASE(m_pddsRenderTarget);
    SAFE_RELEASE(m_pddsZBuffer);
    SAFE_RELEASE(m_pddsFrontBuffer);
    SAFE_RELEASE(m_pD3D);

    if (m_pDD)
    {
        m_pDD->SetCooperativeLevel(m_hWnd, DDSCL_NORMAL);
        if (0 < (nDD = m_pDD->Release()))
        {
            char text[80];
            sprintf(text, " : DDraw object is still referenced %d times", nDD);
            MessageBoxA(g_hWnd, text, "Error", MB_OK);
        }
    }
    m_pDD = NULL;

    return (nDD == 0 && nD3D == 0) ? S_OK : D3DFWERR_NONZEROREFCOUNT;
}

HRESULT C3dDevice::Init(HWND hWnd, GUID* pDriverGUID, GUID* pDeviceGUID,
                        DDSURFACEDESC2* pMode, DWORD dwFlags)
{
    HRESULT hr;

    m_hWnd = hWnd;
    if (NULL == m_hWnd || NULL == pDeviceGUID ||
        (NULL == pMode && (dwFlags & D3DFW_FULLSCREEN)))
        return E_INVALIDARG;

    m_bIsFullscreen = (dwFlags & D3DFW_FULLSCREEN) ? TRUE : FALSE;

    if (FAILED(hr = CreateEnvironment(pDriverGUID, pDeviceGUID, pMode, dwFlags)))
    {
        Release();
        // Bug: only E_FAIL returns here. Every other failure (and
        // CreateEnvironment returns only D3DFWERR_* codes or
        // DDERR_OUTOFVIDEOMEMORY) goes on to the render states below
        // with m_pd3dDevice NULL, and crashes before WinMain can show
        // its error. The SDK returned hr in every case.
        if (E_FAIL == hr)
            return D3DFWERR_INITIALIZATIONFAILED;
    }

    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREPERSPECTIVE, TRUE);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, TRUE);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);

    m_pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    m_pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    m_pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    m_pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    m_pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    m_pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    if (g_m)
    {
        m_pd3dDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_pd3dDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    }
    else
    {
        m_pd3dDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_pd3dDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_pd3dDevice->SetTextureStageState(0, D3DTSS_ADDRESS, D3DTADDRESS_CLAMP);
    return hr;
}

// Create DirectDraw, Direct3D, the buffers, the z-buffer, the device and
// the viewport, stopping at the first failure.
HRESULT C3dDevice::CreateEnvironment(GUID* pDriverGUID, GUID* pDeviceGUID,
                                     DDSURFACEDESC2* pMode, DWORD dwFlags)
{
    HRESULT hr;

    if (FAILED(hr = CreateDirectDraw(pDriverGUID, dwFlags)))
        return hr;
    if (pDeviceGUID)
        if (FAILED(hr = CreateDirect3D(pDeviceGUID, dwFlags)))
            return hr;
    if (FAILED(hr = CreateBuffers(pMode, dwFlags)))
        return hr;
    if (NULL == pDeviceGUID)
        return S_OK;
    if (FAILED(hr = CreateZBuffer()))
        return hr;
    if (FAILED(hr = Create3DDevice(pDeviceGUID)))
        return hr;
    if (FAILED(hr = CreateViewport()))
        return hr;
    return S_OK;
}

HRESULT C3dDevice::CreateDirectDraw(GUID* pDriverGUID, DWORD dwFlags)
{
    LPDIRECTDRAW pDD;
    if (FAILED(DirectDrawCreate(pDriverGUID, &pDD, NULL)))
        return D3DFWERR_NODIRECTDRAW;

    if (FAILED(pDD->QueryInterface(IID_IDirectDraw4, (VOID**)&m_pDD)))
    {
        pDD->Release();
        return D3DFWERR_NODIRECTDRAW;
    }
    pDD->Release();

    DWORD dwCoopFlags = DDSCL_NORMAL;
    if (m_bIsFullscreen)
        dwCoopFlags = DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN;
    if (0L == (dwFlags & D3DFW_NO_FPUSETUP))
        dwCoopFlags |= DDSCL_FPUSETUP;

    if (FAILED(m_pDD->SetCooperativeLevel(m_hWnd, dwCoopFlags)))
        return D3DFWERR_COULDNTSETCOOPLEVEL;
    return S_OK;
}

static HRESULT WINAPI EnumZBufferFormatsCallback(DDPIXELFORMAT* pddpf,
                                                 VOID* pddpfDesired);

HRESULT C3dDevice::CreateDirect3D(GUID* pDeviceGUID, DWORD dwFlags)
{
    if (FAILED(m_pDD->QueryInterface(IID_IDirect3D3, (VOID**)&m_pD3D)))
        return D3DFWERR_NODIRECT3D;

    // Look the device GUID up, for its HAL or HEL description.
    D3DFINDDEVICESEARCH devSearch;
    D3DFINDDEVICERESULT devResult;
    ZeroMemory(&devResult, sizeof(D3DFINDDEVICERESULT));
    ZeroMemory(&devSearch, sizeof(D3DFINDDEVICESEARCH));
    devResult.dwSize  = sizeof(D3DFINDDEVICERESULT);
    devSearch.dwSize  = sizeof(D3DFINDDEVICESEARCH);
    devSearch.dwFlags = D3DFDS_GUID;
    CopyMemory(&devSearch.guid, pDeviceGUID, sizeof(GUID));

    if (FAILED(m_pD3D->FindDevice(&devSearch, &devResult)))
        return D3DFWERR_NODIRECT3D;

    // A software device draws into system memory, a hardware one into
    // video memory.
    if (0L == devResult.ddHwDesc.dwFlags)
    {
        m_dwDeviceMemType = DDSCAPS_SYSTEMMEMORY;
        CopyMemory(&m_ddDeviceDesc, &devResult.ddSwDesc, sizeof(D3DDEVICEDESC));
    }
    else
    {
        m_dwDeviceMemType = DDSCAPS_VIDEOMEMORY;
        CopyMemory(&m_ddDeviceDesc, &devResult.ddHwDesc, sizeof(D3DDEVICEDESC));
    }

    // Find a z-buffer format of the wanted kind (16-bit preferred).
    ZeroMemory(&m_ddpfZBuffer, sizeof(DDPIXELFORMAT));
    if (dwFlags & D3DFW_STENCILBUFFER)
        m_ddpfZBuffer.dwFlags = DDPF_ZBUFFER | DDPF_STENCILBUFFER;
    else
        m_ddpfZBuffer.dwFlags = DDPF_ZBUFFER;

    m_pD3D->EnumZBufferFormats(*pDeviceGUID, EnumZBufferFormatsCallback,
                               (VOID*)&m_ddpfZBuffer);
    if (sizeof(DDPIXELFORMAT) != m_ddpfZBuffer.dwSize)
        return D3DFWERR_NOZBUFFER;
    return S_OK;
}

// Take the first format with the wanted flags; stop at a 16-bit one.
static HRESULT WINAPI EnumZBufferFormatsCallback(DDPIXELFORMAT* pddpf,
                                                 VOID* pddpfDesired)
{
    if (NULL == pddpf || NULL == pddpfDesired)
        return D3DENUMRET_CANCEL;

    if (pddpf->dwFlags == ((DDPIXELFORMAT*)pddpfDesired)->dwFlags)
    {
        memcpy(pddpfDesired, pddpf, sizeof(DDPIXELFORMAT));
        if (pddpf->dwZBufferBitDepth == 16)
            return D3DENUMRET_CANCEL;
    }
    return D3DENUMRET_OK;
}

// Store the pixel format of the screen for the rest of the game.
#define COPY_SCREEN_FORMAT()                                             \
    D3DUtil_InitSurfaceDesc(g_g, DDSD_CAPS, 0);                 \
    m_pddsFrontBuffer->GetSurfaceDesc(&g_g);                    \
    g_f = g_g.ddpfPixelFormat.dwRGBAlphaBitMask;         \
    g_e = g_g.ddpfPixelFormat.dwRBitMask;                \
    g_gBitMask = g_g.ddpfPixelFormat.dwGBitMask;                \
    g_bBitMask = g_g.ddpfPixelFormat.dwBBitMask;                \
    g_bitCount = g_g.ddpfPixelFormat.dwRGBBitCount;

HRESULT C3dDevice::CreateBuffers(DDSURFACEDESC2* pddsd, DWORD dwFlags)
{
    HRESULT hr;

    if (dwFlags & D3DFW_FULLSCREEN)
    {
        // The display mode sets the size.
        SetRect(&m_rcViewportRect, 0, 0, pddsd->dwWidth, pddsd->dwHeight);
        memcpy(&m_rcScreenRect, &m_rcViewportRect, sizeof(RECT));
        m_dwRenderWidth  = m_rcViewportRect.right;
        m_dwRenderHeight = m_rcViewportRect.bottom;

        DWORD dwModeFlags = 0;
        if (320 == m_dwRenderWidth && 200 == m_dwRenderHeight &&
            8 == pddsd->ddpfPixelFormat.dwRGBBitCount)
            dwModeFlags |= DDSDM_STANDARDVGAMODE;

        if (FAILED(m_pDD->SetDisplayMode(m_dwRenderWidth, m_dwRenderHeight,
                                         pddsd->ddpfPixelFormat.dwRGBBitCount,
                                         pddsd->dwRefreshRate, dwModeFlags)))
            return D3DFWERR_BADDISPLAYMODE;

        // The primary surface, with a flipping back buffer if asked.
        DDSURFACEDESC2 ddsd;
        D3DUtil_InitSurfaceDesc(ddsd, DDSD_CAPS, 0);
        ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_3DDEVICE;
        if (dwFlags & D3DFW_BACKBUFFER)
        {
            ddsd.dwFlags           |= DDSD_BACKBUFFERCOUNT;
            ddsd.ddsCaps.dwCaps    |= DDSCAPS_FLIP | DDSCAPS_COMPLEX;
            ddsd.dwBackBufferCount  = 1;
        }

        if (FAILED(hr = m_pDD->CreateSurface(&ddsd, &m_pddsFrontBuffer, NULL)))
        {
            if (hr != DDERR_OUTOFVIDEOMEMORY)
                return D3DFWERR_NOPRIMARY;
            return DDERR_OUTOFVIDEOMEMORY;
        }

        COPY_SCREEN_FORMAT()

        if (dwFlags & D3DFW_BACKBUFFER)
        {
            DDSCAPS2 ddscaps;
            ddscaps.dwCaps = DDSCAPS_BACKBUFFER;
            if (FAILED(hr = m_pddsFrontBuffer->GetAttachedSurface(&ddscaps,
                                                    &m_pddsBackBuffer)))
            {
                if (hr != DDERR_OUTOFVIDEOMEMORY)
                    return D3DFWERR_NOBACKBUFFER;
                return DDERR_OUTOFVIDEOMEMORY;
            }
        }
    }
    else
    {
        // The window's client area sets the size.
        GetClientRect(m_hWnd, &m_rcViewportRect);
        GetClientRect(m_hWnd, &m_rcScreenRect);
        ClientToScreen(m_hWnd, (POINT*)&m_rcScreenRect.left);
        ClientToScreen(m_hWnd, (POINT*)&m_rcScreenRect.right);
        m_dwRenderWidth  = m_rcViewportRect.right;
        m_dwRenderHeight = m_rcViewportRect.bottom;

        DDSURFACEDESC2 ddsd;
        D3DUtil_InitSurfaceDesc(ddsd, DDSD_CAPS, 0);
        ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        if (0L == (dwFlags & D3DFW_BACKBUFFER))
            ddsd.ddsCaps.dwCaps |= DDSCAPS_3DDEVICE;

        if (FAILED(hr = m_pDD->CreateSurface(&ddsd, &m_pddsFrontBuffer, NULL)))
        {
            if (hr != DDERR_OUTOFVIDEOMEMORY)
                return D3DFWERR_NOPRIMARY;
            return DDERR_OUTOFVIDEOMEMORY;
        }

        COPY_SCREEN_FORMAT()

        // A clipper keeps the blits inside the visible parts of the window.
        LPDIRECTDRAWCLIPPER pcClipper;
        if (FAILED(hr = m_pDD->CreateClipper(0, &pcClipper, NULL)))
            return D3DFWERR_NOCLIPPER;
        pcClipper->SetHWnd(0, m_hWnd);
        m_pddsFrontBuffer->SetClipper(pcClipper);
        SAFE_RELEASE(pcClipper);

        if (dwFlags & D3DFW_BACKBUFFER)
        {
            ddsd.dwFlags        = DDSD_WIDTH | DDSD_HEIGHT | DDSD_CAPS;
            ddsd.dwWidth        = m_dwRenderWidth;
            ddsd.dwHeight       = m_dwRenderHeight;
            ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;

            if (FAILED(hr = m_pDD->CreateSurface(&ddsd, &m_pddsBackBuffer, NULL)))
            {
                if (hr != DDERR_OUTOFVIDEOMEMORY)
                    return D3DFWERR_NOBACKBUFFER;
                return DDERR_OUTOFVIDEOMEMORY;
            }
        }
        else
        {
            ClientToScreen(m_hWnd, (POINT*)&m_rcViewportRect.left);
            ClientToScreen(m_hWnd, (POINT*)&m_rcViewportRect.right);
        }
    }

    if (dwFlags & D3DFW_BACKBUFFER)
        m_pddsRenderTarget = m_pddsBackBuffer;
    else
        m_pddsRenderTarget = m_pddsFrontBuffer;
    m_pddsRenderTarget->AddRef();
    return S_OK;
}

HRESULT C3dDevice::CreateZBuffer()
{
    HRESULT hr;

    // A device that removes hidden surfaces by itself needs no z-buffer.
    DWORD dwRasterCaps = m_ddDeviceDesc.dpcTriCaps.dwRasterCaps;
    if (dwRasterCaps & D3DPRASTERCAPS_ZBUFFERLESSHSR)
        return S_OK;
    g_zBufferEnabled = 1;

    DDSURFACEDESC2 ddsd;
    D3DUtil_InitSurfaceDesc(ddsd, DDSD_WIDTH | DDSD_HEIGHT | DDSD_CAPS |
                                  DDSD_PIXELFORMAT, 0);
    ddsd.ddsCaps.dwCaps = m_dwDeviceMemType | DDSCAPS_ZBUFFER;
    ddsd.dwWidth        = m_dwRenderWidth;
    ddsd.dwHeight       = m_dwRenderHeight;
    memcpy(&ddsd.ddpfPixelFormat, &m_ddpfZBuffer, sizeof(DDPIXELFORMAT));

    if (FAILED(hr = m_pDD->CreateSurface(&ddsd, &m_pddsZBuffer, NULL)))
    {
        if (hr != DDERR_OUTOFVIDEOMEMORY)
            return D3DFWERR_NOZBUFFER;
        return DDERR_OUTOFVIDEOMEMORY;
    }

    if (FAILED(m_pddsRenderTarget->AddAttachedSurface(m_pddsZBuffer)))
        return D3DFWERR_NOZBUFFER;
    return S_OK;
}

HRESULT C3dDevice::Create3DDevice(GUID* pDeviceGUID)
{
    // Direct3D draws only into 16-bit or deeper modes.
    DDSURFACEDESC2 ddsd;
    ddsd.dwSize = sizeof(DDSURFACEDESC2);
    m_pDD->GetDisplayMode(&ddsd);
    if (ddsd.ddpfPixelFormat.dwRGBBitCount <= 8)
        return D3DFWERR_INVALIDMODE;

    if (FAILED(m_pD3D->CreateDevice(*pDeviceGUID, m_pddsRenderTarget,
                                    &m_pd3dDevice, NULL)))
        return D3DFWERR_NO3DDEVICE;
    return S_OK;
}

HRESULT C3dDevice::CreateViewport()
{
    D3DVIEWPORT2 vdData;
    D3DUtil_InitViewport(vdData, m_dwRenderWidth, m_dwRenderHeight);

    if (FAILED(m_pD3D->CreateViewport(&m_pvViewport, NULL)))
        return D3DFWERR_NOVIEWPORT;

    HRESULT hr;
    if (FAILED(hr = m_pd3dDevice->AddViewport(m_pvViewport)))
        return D3DFWERR_NOVIEWPORT;
    if (FAILED(m_pvViewport->SetViewport2(&vdData)))
        return D3DFWERR_NOVIEWPORT;
    if (FAILED(m_pd3dDevice->SetCurrentViewport(m_pvViewport)))
        return D3DFWERR_NOVIEWPORT;
    return S_OK;
}

// Make the software renderer that matches the screen's red mask, and
// give it the device. Only 565 and 555 have a renderer; every other
// format gets the 565 one after a message.
CRC* C3dDevice::GetRC()
{
    CRC* rc;
    LPDIRECTDRAWCLIPPER pClipper;

    if (g_e == 0xF800)
        rc = new CRC565;
    else if (g_e == 0x7C00)
        rc = new CRC555;
    else if (g_e == 0x1F)
    {
        ShowError("BGR 565 MODE. NOT SUPPORTED YET");
        ShowError("Error In CRC *   C3dDevice::GetRC()");
        rc = new CRC565;
    }
    else
    {
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate the text, and the caption
        // is the Korean word for "notice".
        MessageBoxA(g_hWnd, TEXT_WINDOWED_16BIT, "\xbe\xcb\xb8\xb2", MB_OK);
#else
        MessageBoxA(g_hWnd, Translate(TEXT_WINDOWED_16BIT), "MESSAGE", MB_OK);
#endif
        rc = new CRC565;
    }

    rc->SetSize(m_dwRenderWidth, m_dwRenderHeight);
    rc->m_device = m_pd3dDevice;
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, g_fogEnabled);

    if (FAILED(m_pDD->CreateClipper(0, &pClipper, NULL)))
    {
        delete rc;
        return NULL;
    }
    pClipper->SetHWnd(0, m_hWnd);
    m_pddsFrontBuffer->SetClipper(pClipper);
    SAFE_RELEASE(pClipper);
    return rc;
}

void C3dDevice::DeleteRC(CRC* rc)
{
    delete rc;
}

HRESULT C3dDevice::FlipToGDISurface(BOOL bDrawFrame)
{
    if (m_pDD && m_bIsFullscreen)
    {
        if (m_pDD)
        {
            m_pDD->FlipToGDISurface();
            if (bDrawFrame)
            {
                DrawMenuBar(m_hWnd);
                RedrawWindow(m_hWnd, NULL, NULL, RDW_FRAME);
            }
        }
    }
    return S_OK;
}

HRESULT C3dDevice::ShowFrame()
{
    if (NULL == m_pddsFrontBuffer)
        return D3DFWERR_NOTINITIALIZED;

    // Without a back buffer there is nothing to show.
    if (NULL == m_pddsBackBuffer)
        return m_pddsFrontBuffer->IsLost();

    if (m_bIsFullscreen)
        return m_pddsFrontBuffer->Flip(NULL, DDFLIP_WAIT);

    // Windowed: copy the back buffer to where the window is now.
    GetClientRect(m_hWnd, &m_rcScreenRect);
    ClientToScreen(m_hWnd, (POINT*)&m_rcScreenRect.left);
    ClientToScreen(m_hWnd, (POINT*)&m_rcScreenRect.right);
    return m_pddsFrontBuffer->Blt(&m_rcScreenRect, m_pddsBackBuffer,
                                  &m_rcViewportRect, DDBLT_WAIT, NULL);
}

HRESULT C3dDevice::ClearViewport()
{
    D3DRECT rect;
    rect.x1 = 0;
    rect.x2 = m_dwRenderWidth;
    rect.y1 = 0;
    rect.y2 = m_dwRenderHeight;
    return m_pvViewport->Clear2(1, &rect, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                                0, 1.0f, 0);
}

// Clears only the z-buffer; the colour argument is unused for that.
HRESULT C3dDevice::ClearZBuffer()
{
    D3DRECT rect;
    rect.x1 = 0;
    rect.x2 = m_dwRenderWidth;
    rect.y1 = 0;
    rect.y2 = m_dwRenderHeight;
    return m_pvViewport->Clear2(1, &rect, D3DCLEAR_ZBUFFER, g_fogColor,
                                1.0f, 0);
}

HRESULT C3dDevice::RestoreSurfaces()
{
    if (m_pddsFrontBuffer && m_pddsFrontBuffer->IsLost())
        m_pddsFrontBuffer->Restore();
    if (m_pddsBackBuffer && m_pddsBackBuffer->IsLost())
        m_pddsBackBuffer->Restore();
    if (m_pddsZBuffer && m_pddsZBuffer->IsLost())
        m_pddsZBuffer->Restore();
    return S_OK;
}

HRESULT C3dDevice::ChangeRenderTarget(IDirectDrawSurface4* pddsNewTarget)
{
    if (NULL == pddsNewTarget)
        return E_INVALIDARG;

    DDSURFACEDESC2 ddsd;
    D3DUtil_InitSurfaceDesc(ddsd, 0, 0);
    pddsNewTarget->GetSurfaceDesc(&ddsd);
    m_dwRenderWidth  = ddsd.dwWidth;
    m_dwRenderHeight = ddsd.dwHeight;

    if (NULL != m_pddsZBuffer)
    {
        // The z-buffer belongs to the old target: make a new one.
        m_pddsRenderTarget->DeleteAttachedSurface(0, m_pddsZBuffer);
        SAFE_RELEASE(m_pddsZBuffer);
        SAFE_RELEASE(m_pddsRenderTarget);
        m_pddsRenderTarget = pddsNewTarget;
        m_pddsRenderTarget->AddRef();
        if (FAILED(CreateZBuffer()))
            return D3DFWERR_NOZBUFFER;
    }
    else
    {
        SAFE_RELEASE(m_pddsRenderTarget);
        m_pddsRenderTarget = pddsNewTarget;
        m_pddsRenderTarget->AddRef();
    }

    if (FAILED(m_pd3dDevice->SetRenderTarget(m_pddsRenderTarget, 0)))
        return D3DFWERR_NORENDERTARGET;
    return S_OK;
}

// ---------------------------------------------------------------------
// CDispBmp

CDispBmp g_dispBmp;                    // 006AF508

CDispBmp::CDispBmp()
{
    m_surface = NULL;
}

CDispBmp::~CDispBmp()
{
    Release();
}

// Build a 16-bit surface of the bitmap's size and decode the bitmap's
// rows into it. Each row is a list of runs: a type byte, a 16-bit pixel
// count, then the run's data:
//   0  transparent: skip count pixels
//   1  count pixels of alpha, blue, green, red bytes, blended with the
//      pixel already in the surface
//   2  count opaque pixels, copied as they are (16-bit values)
//   3  count alpha bytes, each blended with the colour of the last
//      type 1 pixel (bug: against a stale background)
// The blend always packs 565 pixels.
void CDispBmp::Load(CBitmapRes* bmp)
{
    // The declaration order below gives the original stack layout.
    int   sumR;
    int   sumB;
    WORD  xPos;
    int   oldPixel;
    int   alpha;
    BYTE* row;
    int   oldG;
    DDSURFACEDESC2 ddsd;
    WORD* dest;
    WORD  runCount;
    WORD* bits;
    int   sR;
    int   sB;
    int   runColumn;
    int   sumG;
    HRESULT hr;
    WORD* runStart;
    int   y;
    int   j;
    int   sG;
    WORD  len;
    int   oldR;
    int   oldB;
    int   pitch;
    BYTE  lowPart;
    WORD  rp;
    WORD* rowStart;
    BYTE  kind;
    BYTE  highPart;

    Release();

    D3DUtil_InitSurfaceDesc(ddsd, DDSD_CAPS, 0);
    ddsd.ddpfPixelFormat = g_g.ddpfPixelFormat;
    ddsd.dwFlags         = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    ddsd.dwWidth         = bmp->m_width;
    ddsd.dwHeight        = bmp->m_height;
    ddsd.ddsCaps.dwCaps  = DDSCAPS_OFFSCREENPLAIN;

    hr = g_h.GetDirectDraw()->CreateSurface(&ddsd, &m_surface, NULL);
    if (FAILED(hr))
    {
        if (hr != DDERR_OUTOFVIDEOMEMORY)
            return;
        return;
    }

    hr = m_surface->Lock(NULL, &ddsd, DDLOCK_WAIT, NULL);
    if (hr == DD_OK)
    {
        bits  = (WORD*)ddsd.lpSurface;
        pitch = ddsd.lPitch / 2;
    }
    else
    {
        // Bug: after a message the decoder goes on with bits
        // and pitch not set.
        switch (hr)
        {
        case DDERR_INVALIDOBJECT:   ShowError("DDERR_INVALIDOBJECT");   break;
        case DDERR_INVALIDPARAMS:   ShowError("DDERR_INVALIDPARAMS");   break;
        case DDERR_OUTOFMEMORY:     ShowError("DDERR_OUTOFMEMORY");     break;
        case DDERR_SURFACEBUSY:     ShowError("DDERR_SURFACEBUSY");     break;
        case DDERR_SURFACELOST:     return;
        case DDERR_WASSTILLDRAWING: ShowError("DDERR_WASSTILLDRAWING"); break;
        default:                    ShowError("unknown error");         break;
        }
    }

    // The background colour starts as the surface's centre oldPixel.
    dest   = bits + bmp->m_width / 2 + bmp->m_height / 2 * pitch;
    rowStart  = bits;
    xPos     = 0;
    oldPixel = *dest;
    oldR     = (oldPixel & 0xF800) >> 8;
    oldG     = (oldPixel & 0x07E0) >> 3;
    oldB     = (oldPixel & 0x001F) << 3;
    sR  = 0;
    sG  = 0;
    sB  = 0;

    for (y = 0; y < bmp->m_height; y++)
    {
        dest  = bits + y * pitch;
        rowStart = bits + y * pitch;
        row  = bmp->m_rows[y];
        xPos    = 0;
        rp  = 0;
        while (xPos < ((bmp->m_width + 3) & ~3))
        {
            kind    = row[rp++];
            lowPart = row[rp++];
            highPart = row[rp++];
            // MAKEWORD: VC98 gives the DVD/China form, the February 2003 Platform SDK
            // (DWORD_PTR casts, extra and 0xff) gives RotP 0x40FECB (1 979 bytes).
            len   = MAKEWORD(lowPart, highPart);

            // Written but never read.
            runColumn   = (dest - bits) % pitch;
            runStart = dest;
            runCount = len;

            switch (kind)
            {
            case 0:
                dest += len;
                break;
            case 1:
                for (j = 0; j < len; j++)
                {
                    oldPixel = *dest;
                    oldR = (oldPixel & 0xF800) >> 8;
                    oldG = (oldPixel & 0x07E0) >> 3;
                    oldB = (oldPixel & 0x001F) << 3;
                    alpha = row[rp++];
                    sB  = row[rp++];
                    sG  = row[rp++];
                    sR  = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 8) & 0xF800) | ((sumG << 3) & 0x07E0) |
                           ((sumB >> 3) & 0x001F);
                    dest++;
                }
                break;
            case 2:
                memcpy(dest, row + rp, len * 2);
                rp += len * 2;
                dest += len;
                break;
            case 3:
                // Bug: oldR, oldG and oldB are not read from *dest here,
                // so every oldPixel of the run blends against the
                // background of the last kind 1 oldPixel.
                for (j = 0; j < len; j++)
                {
                    alpha = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 8) & 0xF800) | ((sumG << 3) & 0x07E0) |
                           ((sumB >> 3) & 0x001F);
                    dest++;
                }
                break;
            }
            xPos += len;
        }
    }

    m_surface->Unlock(NULL);
}

// Copy the picture onto the whole back buffer.
void CDispBmp::Draw()
{
    if (m_surface == NULL)
        ShowError("dispbmp Error!");
    else
        g_h.GetBackSurface()->Blt(NULL, m_surface, NULL, DDBLT_WAIT, NULL);
}

void CDispBmp::Release()
{
    if (m_surface)
    {
        m_surface->Release();
        m_surface = NULL;
    }
}
