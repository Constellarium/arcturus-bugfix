// d3denum.cpp - Direct3D driver and device enumeration.
//
// The driver and device enumeration of the DirectX 6 SDK sample
// framework (D3DFrame). It builds a list of DirectDraw drivers, each
// with its Direct3D devices, each with its display modes, and picks a
// default. The game does not use it: it reads the driver and device
// GUIDs from the registry. Only D3DEnum_FreeResources is called (from
// WinMain at shutdown), and the list it frees is always empty. The
// "Select driver" dialog that goes with this file is in display_2.cpp.
//
// Like d3dutil.cpp, this file was compiled with /Gr: every
// function that is not declared WINAPI or CALLBACK takes its first two
// integer or pointer arguments in ecx and edx. That includes the
// confirm callback the caller passes in, and the inline IsEqualGUID of
// <objbase.h>, which is placed right after this file.
//
#include <stdio.h>
#include "D3DEnum.h"

// Live engine switches (Setup.h). The DVD places them in .data immediately
// after window's CDispBmp RTTI and before this file's "DDRAW.DLL" string.
// They must be defined in this file, not display.cpp.
int g_zBufferSort = 1;                  // 00663CE0
int g_fogRender = 1;                    // 00663CE4

// The globals, all written with an initializer, as in
// the SDK sample (they land in the initialized group of .bss, in source
// order). g_pDefaultDriver is never referenced.
static LPDIRECTDRAW4 g_pDD                = NULL;   // 006AF734 the driver being enumerated
static BOOL          g_bRefRastEnumerated = FALSE;  // 006AF738
static BOOL          g_bDevicesEnumerated = FALSE;  // 006AF73C
D3DEnum_DriverInfo*  g_pFirstDriver       = NULL;   // 006AF740
D3DEnum_DriverInfo*  g_pDefaultDriver     = NULL;   // 006AF744
D3DEnum_DriverInfo*  g_pCurrentDriver     = NULL;   // 006AF748
static HRESULT (*g_fnAppConfirmFn)(DDCAPS*, D3DDEVICEDESC*) = NULL; // 006AF74C

static BOOL WINAPI DriverEnumCallback(GUID* pGUID, TCHAR* strDesc,
                                      TCHAR* strName, VOID*,
                                      HMONITOR hMonitor);
static HRESULT WINAPI DeviceEnumCallback(GUID* pGUID, LPSTR strDesc,
                                         LPSTR strName,
                                         D3DDEVICEDESC* pHALDesc,
                                         D3DDEVICEDESC* pHELDesc,
                                         VOID* pvContext);
static HRESULT WINAPI ModeEnumCallback(DDSURFACEDESC2* pddsd,
                                       VOID* pvContext);
static BOOL WINAPI DriverEnumCallbackOld(GUID* pGUID, TCHAR* strDesc,
                                         TCHAR* strName, VOID*);
static VOID UpdateDesktopCompatibility();

// free the three lists. Each record is unlinked before it is
// deleted.
VOID D3DEnum_FreeResources()
{
    while (g_pFirstDriver)
    {
        D3DEnum_DriverInfo* pDriverVictim = g_pFirstDriver;
        g_pFirstDriver = g_pFirstDriver->pNext;

        while (pDriverVictim->pFirstDevice)
        {
            D3DEnum_DeviceInfo* pDeviceVictim = pDriverVictim->pFirstDevice;
            pDriverVictim->pFirstDevice = pDeviceVictim->pNext;

            while (pDeviceVictim->pFirstMode)
            {
                D3DEnum_ModeInfo* pModeVictim = pDeviceVictim->pFirstMode;
                pDeviceVictim->pFirstMode = pModeVictim->pNext;
                delete pModeVictim;
            }
            delete pDeviceVictim;
        }
        delete pDriverVictim;
    }
}

// enumerate all drivers, then select a default one.
// DirectDrawEnumerateEx is looked up by name because DirectX 5 does not
// have it; without it only the drivers of the primary display are seen.
HRESULT D3DEnum_EnumerateDevices(HRESULT (*AppConfirmFn)(DDCAPS*, D3DDEVICEDESC*))
{
    g_fnAppConfirmFn     = AppConfirmFn;
    g_bRefRastEnumerated = FALSE;

    HMODULE hDDrawDLL = GetModuleHandle("DDRAW.DLL");
    if (NULL == hDDrawDLL)
        return D3DENUMERR_NODIRECTDRAW;

    LPDIRECTDRAWENUMERATEEX pDDrawEnumFn = (LPDIRECTDRAWENUMERATEEX)
        GetProcAddress(hDDrawDLL, "DirectDrawEnumerateExA");

    if (pDDrawEnumFn)
        pDDrawEnumFn(DriverEnumCallback, NULL,
                     DDENUM_ATTACHEDSECONDARYDEVICES |
                     DDENUM_DETACHEDSECONDARYDEVICES |
                     DDENUM_NONDISPLAYDEVICES);
    else
        DirectDrawEnumerate(DriverEnumCallbackOld, NULL);

    return D3DEnum_SelectDefaultDriver(0);
}

// one DirectDraw driver. Creates it, reads its caps,
// enumerates its Direct3D devices and keeps the driver if it has any.
static BOOL WINAPI DriverEnumCallback(GUID* pGUID, TCHAR* strDesc,
                                      TCHAR* strName, VOID*,
                                      HMONITOR hMonitor)
{
    D3DEnum_DriverInfo* pDriver;
    LPDIRECTDRAW        pDD1;
    LPDIRECT3D3         pD3D3;

    if (FAILED(DirectDrawCreate(pGUID, &pDD1, 0)))
        return D3DENUMRET_OK;

    if (FAILED(pDD1->QueryInterface(IID_IDirectDraw4, (VOID**)&g_pDD)))
    {
        pDD1->Release();
        return D3DENUMRET_OK;
    }
    pDD1->Release();

    if (FAILED(g_pDD->QueryInterface(IID_IDirect3D3, (VOID**)&pD3D3)))
    {
        g_pDD->Release();
        return D3DENUMRET_OK;
    }

    // Bug: this return does not release pD3D3 and g_pDD.
    if (NULL == (pDriver = new D3DEnum_DriverInfo))
        return D3DENUMRET_CANCEL;

    ZeroMemory(pDriver, sizeof(D3DEnum_DriverInfo));
    if (pGUID)
    {
        memcpy(&pDriver->guid, pGUID, sizeof(GUID));
        pDriver->pGUID = &pDriver->guid;
    }
    strncpy(pDriver->strDesc, strDesc, 39);
    strncpy(pDriver->strName, strName, 39);
    pDriver->hMonitor = (HANDLE)hMonitor;

    pDriver->ddDriverCaps.dwSize = sizeof(DDCAPS);
    pDriver->ddHELCaps.dwSize    = sizeof(DDCAPS);
    g_pDD->GetCaps(&pDriver->ddDriverCaps, &pDriver->ddHELCaps);

    pD3D3->EnumDevices(DeviceEnumCallback, pDriver);

    if (pDriver->pFirstDevice)
    {
        D3DEnum_DriverInfo** ppDriver = &g_pFirstDriver;
        while (*ppDriver)
            ppDriver = &(*ppDriver)->pNext;
        (*ppDriver) = pDriver;

        // The primary display (no GUID) becomes the current driver.
        if (NULL == pGUID)
            g_pCurrentDriver = pDriver;
    }
    else
        delete pDriver;

    pD3D3->Release();
    g_pDD->Release();
    return DDENUMRET_OK;
}

// one Direct3D device of the driver in pvContext.
static HRESULT WINAPI DeviceEnumCallback(GUID* pGUID, LPSTR strDesc,
                                         LPSTR strName,
                                         D3DDEVICEDESC* pHALDesc,
                                         D3DDEVICEDESC* pHELDesc,
                                         VOID* pvContext)
{
    D3DEnum_DriverInfo* pDriver = (D3DEnum_DriverInfo*)pvContext;
    D3DEnum_DeviceInfo* pNewDevice;
    BOOL                bIsHardware;
    D3DDEVICEDESC*      pDesc;
    DDSURFACEDESC2      ddsd;
    DWORD               dwDisplayBPP;

    if (NULL == pGUID || NULL == pHALDesc || NULL == pHELDesc || NULL == pDriver)
        return D3DENUMRET_CANCEL;

    // The null device renders nothing.
    if (IsEqualGUID(*pGUID, IID_IDirect3DNullDevice))
        return D3DENUMRET_OK;

    g_bDevicesEnumerated = TRUE;

    bIsHardware = (0 != pHALDesc->dwFlags);
    pDesc       = bIsHardware ? pHALDesc : pHELDesc;

    // A secondary driver (a 3D-only card) is only of use with its
    // hardware device.
    if (pDriver->pGUID && !bIsHardware)
        return D3DENUMRET_OK;

    // The application may reject the device.
    if (g_fnAppConfirmFn)
        if (FAILED(g_fnAppConfirmFn(&pDriver->ddDriverCaps, pDesc)))
            return D3DENUMRET_OK;

    if (NULL == (pNewDevice = new D3DEnum_DeviceInfo))
        return D3DENUMRET_CANCEL;

    ZeroMemory(pNewDevice, sizeof(D3DEnum_DeviceInfo));
    memcpy(&pNewDevice->guid, pGUID, sizeof(GUID));
    pNewDevice->pGUID = &pNewDevice->guid;
    strncpy(pNewDevice->strName, strName, 39);
    memcpy(&pNewDevice->ddDesc, pDesc, sizeof(D3DDEVICEDESC));
    pNewDevice->bIsHardware = bIsHardware;

    // The hardware device is preferred; failing that, the first
    // software device that renders in RGB colour. Bug: this is
    // set before the modes are known, and stays set when the device is
    // deleted below for having none.
    if (pNewDevice->bIsHardware)
        pDriver->pCurrentDevice = pNewDevice;
    else if (NULL == pDriver->pCurrentDevice)
        if (D3DCOLOR_RGB & pHELDesc->dcmColorModel)
            pDriver->pCurrentDevice = pNewDevice;

    g_pDD->EnumDisplayModes(0, NULL, pNewDevice, ModeEnumCallback);

    // A mode with the bit depth of the desktop allows a window, if the
    // driver can render into one.
    ddsd.dwSize = sizeof(DDSURFACEDESC2);
    g_pDD->GetDisplayMode(&ddsd);
    dwDisplayBPP = ddsd.ddpfPixelFormat.dwRGBBitCount;

    if (pDriver->ddDriverCaps.dwCaps2 & DDCAPS2_CANRENDERWINDOWED)
    {
        for (D3DEnum_ModeInfo* pMode = pNewDevice->pFirstMode; pMode; pMode = pMode->pNext)
        {
            if (pMode->ddsd.ddpfPixelFormat.dwRGBBitCount == dwDisplayBPP)
            {
                pNewDevice->bCompatibleWithDesktop = TRUE;
                if (NULL == pDriver->pGUID)
                    pNewDevice->bWindowed = TRUE;
            }
        }
    }

    // Keep the device only if it has a usable mode.
    if (pNewDevice->pFirstMode)
    {
        D3DEnum_DeviceInfo** ppDevice = &pDriver->pFirstDevice;
        while (*ppDevice)
            ppDevice = &(*ppDevice)->pNext;
        (*ppDevice) = pNewDevice;
    }
    else
        delete pNewDevice;

    if (IsEqualGUID(*pGUID, IID_IDirect3DRefDevice))
        g_bRefRastEnumerated = TRUE;

    return D3DENUMRET_OK;
}

// one display mode of the device in pvContext. Only modes the
// device can render in and of at least 640 x 480 are kept.
static HRESULT WINAPI ModeEnumCallback(DDSURFACEDESC2* pddsd, VOID* pvContext)
{
    D3DEnum_ModeInfo**  ppModeList;
    D3DEnum_ModeInfo*   pMode;
    D3DEnum_DeviceInfo* pDevice;
    DWORD               dwBitDepth;
    DWORD               dwModeDepth;

    if (NULL == pddsd || NULL == pvContext)
        return DDENUMRET_CANCEL;

    pDevice     = (D3DEnum_DeviceInfo*)pvContext;
    dwBitDepth  = pDevice->ddDesc.dwDeviceRenderBitDepth;
    dwModeDepth = pddsd->ddpfPixelFormat.dwRGBBitCount;

    if (32 == dwModeDepth && !(dwBitDepth & DDBD_32)) return DDENUMRET_OK;
    if (24 == dwModeDepth && !(dwBitDepth & DDBD_24)) return DDENUMRET_OK;
    if (16 == dwModeDepth && !(dwBitDepth & DDBD_16)) return DDENUMRET_OK;
    if ( 8 == dwModeDepth)                            return DDENUMRET_OK;
    if (pddsd->dwWidth  < 640)                        return DDENUMRET_OK;
    if (pddsd->dwHeight < 480)                        return DDENUMRET_OK;

    if (NULL == (pMode = new D3DEnum_ModeInfo))
        return DDENUMRET_CANCEL;

    ZeroMemory(pMode, sizeof(D3DEnum_ModeInfo));
    memcpy(&pMode->ddsd, pddsd, sizeof(DDSURFACEDESC2));
    sprintf(pMode->strDesc, TEXT("%ld x %ld x %ld"), pddsd->dwWidth,
            pddsd->dwHeight, dwModeDepth);

    ppModeList = &pDevice->pFirstMode;
    while (*ppModeList)
        ppModeList = &(*ppModeList)->pNext;
    (*ppModeList) = pMode;

    // 640 x 480 x 16 is the default mode; otherwise the first one.
    if (pddsd->dwWidth == 640 && pddsd->dwHeight == 480 &&
        pddsd->ddpfPixelFormat.dwRGBBitCount == 16)
        pDevice->pCurrentMode = pMode;
    if (NULL == pDevice->pCurrentMode)
        pDevice->pCurrentMode = pMode;

    return DDENUMRET_OK;
}

// the callback for the DirectX 5 DirectDrawEnumerate, which
// has no monitor handle.
static BOOL WINAPI DriverEnumCallbackOld(GUID* pGUID, TCHAR* strDesc,
                                         TCHAR* strName, VOID*)
{
    return DriverEnumCallback(pGUID, strDesc, strName, NULL, NULL);
}

// select the current driver and device. With one of the
// device flags, the first device that matches is taken. Without, the
// first hardware device is taken (unless D3DENUM_SOFTWAREONLY is set),
// then the first software device.
HRESULT D3DEnum_SelectDefaultDriver(DWORD dwFlags)
{
    if (dwFlags & (D3DENUM_RGBEMULATION | D3DENUM_REFERENCERAST |
                   D3DENUM_PRIMARYHAL | D3DENUM_SECONDARYHAL))
    {
        for (D3DEnum_DriverInfo* pDriver = g_pFirstDriver; pDriver; pDriver = pDriver->pNext)
        {
            for (D3DEnum_DeviceInfo* pDevice = pDriver->pFirstDevice; pDevice; pDevice = pDevice->pNext)
            {
                BOOL bFound = FALSE;

                if (IsEqualGUID(*pDevice->pGUID, IID_IDirect3DRGBDevice))
                {
                    if (dwFlags & D3DENUM_RGBEMULATION)
                        bFound = TRUE;
                }
                else if (IsEqualGUID(*pDevice->pGUID, IID_IDirect3DRefDevice))
                {
                    if (dwFlags & D3DENUM_REFERENCERAST)
                        bFound = TRUE;
                }
                else
                {
                    if (dwFlags & D3DENUM_PRIMARYHAL)
                        if (pDriver == g_pFirstDriver)
                            bFound = TRUE;
                    if (dwFlags & D3DENUM_SECONDARYHAL)
                        if (pDriver != g_pFirstDriver)
                            bFound = TRUE;
                }

                if (bFound)
                {
                    g_pCurrentDriver = pDriver;
                    g_pCurrentDriver->pCurrentDevice = pDevice;
                    return S_OK;
                }
            }
        }
        return D3DENUMERR_NOTFOUND;
    }

    // Two passes: hardware devices first, then software devices.
    for (WORD wPass = 0; wPass < 2; wPass++)
    {
        BOOL bSeekHardware = !(wPass & 1);

        // Skip the hardware pass if only software devices are wanted.
        if (bSeekHardware && (dwFlags & D3DENUM_SOFTWAREONLY))
            continue;

        for (D3DEnum_DriverInfo* pDriver = g_pFirstDriver; pDriver; pDriver = pDriver->pNext)
        {
            DDCAPS* pDDCaps = &pDriver->ddDriverCaps;   // never read

            for (D3DEnum_DeviceInfo* pDevice = pDriver->pFirstDevice; pDevice; pDevice = pDevice->pNext)
            {
                if (bSeekHardware != pDevice->bIsHardware)
                    continue;

                pDevice->bWindowed = FALSE;
                g_pCurrentDriver = pDriver;
                g_pCurrentDriver->pCurrentDevice = pDevice;
                return S_OK;
            }
        }
    }

    // Nothing fits. Say why, as far as can be told.
    if (FALSE == g_bDevicesEnumerated)
        return D3DENUMERR_NODEVICES;
    if (FALSE == g_bRefRastEnumerated)
        return D3DENUMERR_SUGGESTREFRAST;
    return D3DENUMERR_NOCOMPATIBLEDEVICES;
}

// Show the "Select driver" dialog (display_2.cpp). Returns IDOK,
// IDCANCEL, or -1 when there is nothing to choose from or the template
// cannot be built.
INT D3DEnum_UserDlgSelectDriver(HWND hwndParent, BOOL bCurrentlyWindowed)
{
    HINSTANCE    hInstance;
    DLGTEMPLATE* pDlgSelect;
    INT          nResult = -1;

    if (NULL == g_pCurrentDriver)
        return -1;

    UpdateDesktopCompatibility();
    g_pCurrentDriver->pCurrentDevice->bWindowed = bCurrentlyWindowed;

    hInstance  = (HINSTANCE)GetWindowLong(hwndParent, GWL_HINSTANCE);
    pDlgSelect = _BuildDriverSelectTemplate();
    if (pDlgSelect)
    {
        nResult = DialogBoxIndirectParam(hInstance, pDlgSelect, hwndParent,
                                         (DLGPROC)_DriverSelectProc, 0L);
        delete pDlgSelect;
    }
    return nResult;
}

// the desktop may have changed bit depth since the
// enumeration. Mark again which devices have a mode of the current
// depth. This uses a DirectDraw 1 object and the old DDSURFACEDESC.
static VOID UpdateDesktopCompatibility()
{
    LPDIRECTDRAW  pDD;
    DDSURFACEDESC ddsd;
    DWORD         dwDisplayBPP;

    if (FAILED(DirectDrawCreate(NULL, &pDD, NULL)))
        return;

    ddsd.dwSize = sizeof(DDSURFACEDESC);
    pDD->GetDisplayMode(&ddsd);
    pDD->Release();
    dwDisplayBPP = ddsd.ddpfPixelFormat.dwRGBBitCount;

    for (D3DEnum_DriverInfo* pDriver = g_pFirstDriver; pDriver; pDriver = pDriver->pNext)
    {
        for (D3DEnum_DeviceInfo* pDevice = pDriver->pFirstDevice; pDevice; pDevice = pDevice->pNext)
        {
            pDevice->bCompatibleWithDesktop = FALSE;

            for (D3DEnum_ModeInfo* pMode = pDevice->pFirstMode; pMode; pMode = pMode->pNext)
            {
                if (pMode->ddsd.ddpfPixelFormat.dwRGBBitCount == dwDisplayBPP)
                    pDevice->bCompatibleWithDesktop = TRUE;
            }
        }
    }
}

// the GUIDs of the selected driver and device, and on request
// its mode and two of its flags.
HRESULT D3DEnum_GetSelectedDriver(LPGUID* ppDriverGUID, LPGUID* ppDeviceGUID,
                                  LPDDSURFACEDESC2* ppddsd, BOOL* pbWindowed,
                                  BOOL* pbIsHardware)
{
    if ((!ppDriverGUID) || (!ppDeviceGUID))
        return E_INVALIDARG;

    if (NULL == g_pCurrentDriver)
        return D3DENUMERR_NODEVICES;

    (*ppDriverGUID) = g_pCurrentDriver->pGUID;
    (*ppDeviceGUID) = g_pCurrentDriver->pCurrentDevice->pGUID;

    if (ppddsd)
        (*ppddsd) = &g_pCurrentDriver->pCurrentDevice->pCurrentMode->ddsd;
    if (pbWindowed)
        (*pbWindowed) = g_pCurrentDriver->pCurrentDevice->bWindowed;
    if (pbIsHardware)
        (*pbIsHardware) = g_pCurrentDriver->pCurrentDevice->bIsHardware;

    return S_OK;
}

// the records of the selected driver and device.
HRESULT D3DEnum_GetSelectedDriver(D3DEnum_DriverInfo** ppDriverInfo,
                                  D3DEnum_DeviceInfo** ppDeviceInfo)
{
    if (NULL == g_pCurrentDriver)
        return D3DENUMERR_NODEVICES;

    if (ppDriverInfo)
        (*ppDriverInfo) = g_pCurrentDriver;
    if (ppDeviceInfo)
        (*ppDeviceInfo) = g_pCurrentDriver->pCurrentDevice;

    return S_OK;
}

// The head of the driver list, for the dialog (display_2.cpp).
D3DEnum_DriverInfo* D3DEnum_GetFirstDriver()
{
    return g_pFirstDriver;
}
