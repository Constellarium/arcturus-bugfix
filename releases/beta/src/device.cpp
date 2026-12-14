// device.cpp - C3dDevice, the DirectDraw / Direct3D device of the Korean Beta
// (0042ACD0-0042B96F). The Beta has the later game's DX6 device class (the DirectX 6
// SDK sample framework renamed and changed by the game; src/ArcExe/Device.h), not the
// trial's DX7 CD3DFramework: its code calls IDirectDraw4 / IDirect3D3 /
// IDirect3DDevice3, and six of its functions are byte-identical to the Jewel build.
//
// Rule for this file: a body marked "from src/ArcExe window.cpp; Beta bytes
// identical" is the later game's, kept because the Beta's bytes are the same
// (inventory evidence named). Every other body is written from the Beta's bytes, with
// the later source only as a guide to names and structure.

#include "Common.h"
#include <stdio.h>
#include "Device.h"                     // the Beta copy of src/ArcExe/Device.h
#include "RC.h"
#include "TextureMgr.h"                 // InitSurfaceDesc (00430330)
extern HWND g_hWnd;                     // 004A9510 (window.cpp)

#define SAFE_RELEASE(p) { if (p) { (p)->Release(); (p) = NULL; } }

C3dDevice      g_h;                     // the Beta's device object (placeholder name, as the later game)
int            g_zBufferEnabled = 1;    // as the later game (placement not checked)
int            g_m;                     // 004B3DDC: point filtering when set (later game's "no filtering" switch)

// 0042ACD0: from src/ArcExe window.cpp; Beta bytes identical (evidence: 0042acd0 ??0C3dDevice@@QAE@XZ game:jewel-sp5-o2:window.obj exact).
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

// (first cut from src/ArcExe window.cpp; to be checked against the Beta bytes)
C3dDevice::~C3dDevice()
{
    Release();
}

// 0042AD20: from src/ArcExe window.cpp; Beta bytes identical (evidence: 0042ad20 ?Release@C3dDevice@@QAEJXZ game:jewel-sp5-o2:window.obj exact).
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

// 0042AE50 (SDK: Initialize), written from the Beta bytes: the fullscreen flag is the
// flag bit itself, the z test is GREATEREQUAL, alpha blending is not switched on here,
// and the filter choice reads the switch at 004B3DDC.
HRESULT C3dDevice::Init(HWND hWnd, GUID* pDriverGUID, GUID* pDeviceGUID,
                        DDSURFACEDESC2* pMode, DWORD dwFlags)
{
    HRESULT hr;

    m_hWnd = hWnd;
    if (NULL == m_hWnd || NULL == pDeviceGUID ||
        (NULL == pMode && (dwFlags & D3DFW_FULLSCREEN)))
        return E_INVALIDARG;

    m_bIsFullscreen = dwFlags & D3DFW_FULLSCREEN;

    if (FAILED(hr = CreateEnvironment(pDriverGUID, pDeviceGUID, pMode, dwFlags)))
    {
        Release();
        if (E_FAIL == hr)
            return D3DFWERR_INITIALIZATIONFAILED;
    }

    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_GREATEREQUAL);
    m_pd3dDevice->SetRenderState(D3DRENDERSTATE_TEXTUREPERSPECTIVE, TRUE);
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

// 0042B010: from src/ArcExe window.cpp; Beta bytes identical (evidence: 0042b010 ?CreateEnvironment@C3dDevice game:jewel-sp5-o2:window.obj exact).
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

// 0042B090: from src/ArcExe window.cpp; Beta bytes identical (evidence: 0042b090 ?CreateDirectDraw@C3dDevice game:jewel-sp5-o2:window.obj exact).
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

// 0042B130: from src/ArcExe window.cpp; Beta bytes identical (evidence: 0042b130 ?CreateDirect3D@C3dDevice game:jewel-sp5-o2:window.obj exact).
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

// 0042B280: from src/ArcExe window.cpp; Beta bytes identical (evidence: 0042b280 ?EnumZBufferFormatsCallback@@YGJPAU_DDPIXELFORMAT@@PAX@Z game:jewel-sp5-o2:window.obj exact).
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

// 0042B2C0 (SDK: CreateBuffers): the later game's body without the screen-format copy
// (the Beta keeps no screen-format globals here); written to the Beta bytes.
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
        InitSurfaceDesc(ddsd, DDSD_CAPS, 0);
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
        InitSurfaceDesc(ddsd, DDSD_CAPS, 0);
        ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        if (0L == (dwFlags & D3DFW_BACKBUFFER))
            ddsd.ddsCaps.dwCaps |= DDSCAPS_3DDEVICE;

        if (FAILED(hr = m_pDD->CreateSurface(&ddsd, &m_pddsFrontBuffer, NULL)))
        {
            if (hr != DDERR_OUTOFVIDEOMEMORY)
                return D3DFWERR_NOPRIMARY;
            return DDERR_OUTOFVIDEOMEMORY;
        }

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

// (first cut from src/ArcExe window.cpp; to be checked against the Beta bytes)
HRESULT C3dDevice::CreateZBuffer()
{
    HRESULT hr;

    // A device that removes hidden surfaces by itself needs no z-buffer.
    DWORD dwRasterCaps = m_ddDeviceDesc.dpcTriCaps.dwRasterCaps;
    if (dwRasterCaps & D3DPRASTERCAPS_ZBUFFERLESSHSR)
        return S_OK;

    DDSURFACEDESC2 ddsd;
    InitSurfaceDesc(ddsd, DDSD_WIDTH | DDSD_HEIGHT | DDSD_CAPS |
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

// 0042B660: from src/ArcExe window.cpp; Beta bytes identical (evidence: 0042b660 ?Create3DDevice@C3dDevice game:jewel-sp5-o2:window.obj exact).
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

// (first cut from src/ArcExe window.cpp; to be checked against the Beta bytes)
HRESULT C3dDevice::CreateViewport()
{
    D3DVIEWPORT2 vdData;
    InitViewport(vdData, m_dwRenderWidth, m_dwRenderHeight);    // 00430360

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

// 0042B770 (the trial's CD3DFramework::CreateRC, trial 0042ADE0): a CRC for the
// back buffer, with the device and a clipper on the front buffer.
CRC* C3dDevice::GetRC()
{
    CRC* rc = new CRC;
    rc->SetSize(m_dwRenderWidth, m_dwRenderHeight);
    rc->m_device = m_pd3dDevice;

    IDirectDrawClipper* clipper;
    if (FAILED(m_pDD->CreateClipper(0, &clipper, 0)))
    {
        delete rc;
        return 0;
    }
    clipper->SetHWnd(0, m_hWnd);
    m_pddsFrontBuffer->SetClipper(clipper);
    if (clipper)
        clipper->Release();
    return rc;
}

// 0042B850 (trial 0042AEC0)
void C3dDevice::DeleteRC(CRC* rc)
{
    if (rc != 0)
        delete rc;
}

// 0042B870 (SDK: ShowFrame; the trial's CD3DFramework::Present)
HRESULT C3dDevice::ShowFrame()
{
    if (NULL == m_pddsFrontBuffer)
        return D3DFWERR_NOTINITIALIZED;

    // Without a back buffer there is nothing to show.
    if (NULL == m_pddsBackBuffer)
        return m_pddsFrontBuffer->IsLost();

    if (m_bIsFullscreen)
        return m_pddsFrontBuffer->Flip(NULL, DDFLIP_WAIT);

    // Windowed: blit to the screen rectangle kept by CreateBuffers (the Beta does
    // not re-read the window position here, unlike the later game).
    return m_pddsFrontBuffer->Blt(&m_rcScreenRect, m_pddsBackBuffer,
                                  &m_rcViewportRect, DDBLT_WAIT, NULL);
}

// (first cut from src/ArcExe window.cpp; to be checked against the Beta bytes)
HRESULT C3dDevice::ClearViewport()
{
    D3DRECT rect;
    rect.x1 = 0;
    rect.x2 = m_dwRenderWidth;
    rect.y1 = 0;
    rect.y2 = m_dwRenderHeight;
    // The Beta clears to z 0 (pushes the zero register; the SDK used 1.0f).
    return m_pvViewport->Clear2(1, &rect, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                                0, 0.0f, 0);
}

// (first cut from src/ArcExe window.cpp; to be checked against the Beta bytes)
HRESULT C3dDevice::ClearZBuffer()
{
    D3DRECT rect;
    rect.x1 = 0;
    rect.x2 = m_dwRenderWidth;
    rect.y1 = 0;
    rect.y2 = m_dwRenderHeight;
    return m_pvViewport->Clear2(1, &rect, D3DCLEAR_ZBUFFER, 0,
                                0.0f, 0);
}

