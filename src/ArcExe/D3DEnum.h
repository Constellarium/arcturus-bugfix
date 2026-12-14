// D3DEnum.h - the Direct3D driver and device enumeration (d3denum).
//
// This code follows the DirectX 6 SDK sample framework (d3denum.cpp).
// The game uses neither the enumeration nor the "Select driver" dialog:
// the driver and device come from the registry instead. Its only call
// into this code is D3DEnum_FreeResources at shutdown, on an empty list.

#ifndef ARC_D3DENUM_H
#define ARC_D3DENUM_H

#include <ddraw.h>
#include <d3d.h>

// One display mode of a device (0xA8 bytes).
struct D3DEnum_ModeInfo
{
    DDSURFACEDESC2      ddsd;               // +0x00
    TCHAR               strDesc[40];        // +0x7C "640 x 480 x 16"
    D3DEnum_ModeInfo*   pNext;              // +0xA4
};

// One Direct3D device of a driver (0x150 bytes).
struct D3DEnum_DeviceInfo
{
    GUID                guid;               // +0x000
    GUID*               pGUID;              // +0x010
    TCHAR               strName[40];        // +0x014
    D3DDEVICEDESC       ddDesc;             // +0x03C
    BOOL                bIsHardware;        // +0x138
    BOOL                bCompatibleWithDesktop; // +0x13C
    BOOL                bWindowed;          // +0x140
    D3DEnum_ModeInfo*   pCurrentMode;       // +0x144
    D3DEnum_ModeInfo*   pFirstMode;         // +0x148
    D3DEnum_DeviceInfo* pNext;              // +0x14C
};

// One DirectDraw driver (0x36C bytes).
struct D3DEnum_DriverInfo
{
    GUID                guid;               // +0x000
    GUID*               pGUID;              // +0x010 NULL for the primary display
    TCHAR               strDesc[40];        // +0x014
    TCHAR               strName[40];        // +0x03C
    DDCAPS              ddDriverCaps;       // +0x064
    DDCAPS              ddHELCaps;          // +0x1E0
    HANDLE              hMonitor;           // +0x35C
    D3DEnum_DeviceInfo* pCurrentDevice;     // +0x360
    D3DEnum_DeviceInfo* pFirstDevice;       // +0x364
    D3DEnum_DriverInfo* pNext;              // +0x368
};

// The flags of D3DEnum_SelectDefaultDriver. The names follow the SDK
// sample.
#define D3DENUM_SOFTWAREONLY    0x00000001  // skip the hardware pass
#define D3DENUM_RGBEMULATION    0x00000004  // the RGB software device
#define D3DENUM_REFERENCERAST   0x00000008  // the reference rasterizer
#define D3DENUM_PRIMARYHAL      0x00000010  // a device of the first driver
#define D3DENUM_SECONDARYHAL    0x00000020  // a device of any other driver

// The error codes. The names describe where each one is returned.
#define D3DENUMERR_NODEVICES        0x81000001  // nothing enumerated, or no driver selected
#define D3DENUMERR_SUGGESTREFRAST   0x81000002  // no device fits, no reference rasterizer seen
#define D3DENUMERR_NOCOMPATIBLEDEVICES 0x81000003 // no device fits
#define D3DENUMERR_NODIRECTDRAW     0x81000004  // DDRAW.DLL is not loaded
#define D3DENUMERR_NOTFOUND         0x81000005  // no device matches the flags

// The head of the driver list and the selected driver, both defined in
// d3denum.cpp.
extern D3DEnum_DriverInfo* g_pFirstDriver;
extern D3DEnum_DriverInfo* g_pCurrentDriver;

// d3denum.cpp was compiled with /Gr, so these functions take their first
// two arguments in ecx and edx; the declarations say __fastcall so that
// callers in other files agree. Only D3DEnum_FreeResources has a caller,
// at shutdown.
VOID    __fastcall D3DEnum_FreeResources();                         // 004107D0
HRESULT __fastcall D3DEnum_EnumerateDevices(
            HRESULT (__fastcall *AppConfirmFn)(DDCAPS*, D3DDEVICEDESC*)); // 00410894
HRESULT __fastcall D3DEnum_SelectDefaultDriver(DWORD dwFlags);      // 00410FF7
INT     __fastcall D3DEnum_UserDlgSelectDriver(HWND hwndParent,
                                               BOOL bCurrentlyWindowed); // 00411212
HRESULT __fastcall D3DEnum_GetSelectedDriver(LPGUID* ppDriverGUID,
                                             LPGUID* ppDeviceGUID,
                                             LPDDSURFACEDESC2* ppddsd,
                                             BOOL* pbWindowed,
                                             BOOL* pbIsHardware);   // 00411371
HRESULT __fastcall D3DEnum_GetSelectedDriver(D3DEnum_DriverInfo** ppDriverInfo,
                                             D3DEnum_DeviceInfo** ppDeviceInfo); // 00411422
D3DEnum_DriverInfo* __fastcall D3DEnum_GetFirstDriver();            // 0041146B

// The "Select driver" dialog. D3DEnum_UserDlgSelectDriver uses the
// template and the procedure; the other three are helpers.
DLGTEMPLATE* __cdecl _BuildDriverSelectTemplate();                  // 004650A0 (explicit: the project is /Gr)
VOID __fastcall _CopyStringToWideChar(WCHAR** pstrOut, TCHAR* strIn); // 0046529F
VOID __fastcall _AddDlgItemTemplate(WORD** ppw, DWORD dwStyle,
                                    SHORT x, SHORT y, SHORT cx, SHORT cy,
                                    WORD id, TCHAR* strClassName,
                                    TCHAR* strTitle);                 // 00465306
BOOL CALLBACK _DriverSelectProc(HWND hDlg, UINT msg, WPARAM wParam,
                                LPARAM lParam);                     // 004653B2
VOID __fastcall _UpdateComboBoxesContent(HWND hDlg,
                                         D3DEnum_DriverInfo** ppCurrentDriver,
                                         D3DEnum_DeviceInfo** ppCurrentDevice,
                                         D3DEnum_ModeInfo** ppCurrentMode,
                                         BOOL bWindowed);           // 00465661

#endif // ARC_D3DENUM_H
