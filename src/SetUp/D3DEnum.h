//-----------------------------------------------------------------------------
// File: D3DEnum.h
//
// Desc: Functions to enumerate DDraw/D3D drivers, devices, and modes.
//
// The DirectX 7 SDK sample framework's d3denum.h (inferred: the record below
// is the one SetUp.exe fills, 0x4D0 bytes, the SDK's field order), with the
// three accessors SetUp.exe calls added next to the SDK's functions.
//-----------------------------------------------------------------------------
#ifndef D3DENUM_H
#define D3DENUM_H
#include <ddraw.h>
#include <d3d.h>


//-----------------------------------------------------------------------------
// Name: struct D3DEnum_DeviceInfo
// Desc: Structure to hold info about the enumerated Direct3D devices.
//-----------------------------------------------------------------------------
struct D3DEnum_DeviceInfo
{
    // D3D Device info
    TCHAR          strDesc[40];
    GUID*          pDeviceGUID;
    D3DDEVICEDESC7 ddDeviceDesc;
    BOOL           bHardware;

    // DDraw Driver info
    GUID*          pDriverGUID;
    DDCAPS         ddDriverCaps;
    DDCAPS         ddHELCaps;

    // DDraw Mode Info
    DDSURFACEDESC2 ddsdFullscreenMode;
    BOOL           bWindowed;
    BOOL           bStereo;

    // For internal use (apps should not need to use these)
    GUID            guidDevice;
    GUID            guidDriver;
    DDSURFACEDESC2* pddsdModes;
    DWORD           dwNumModes;
    DWORD           dwCurrentMode;
    BOOL            bDesktopCompatible;
    BOOL            bStereoCompatible;
};


// For code not yet switched to new struct name
typedef D3DEnum_DeviceInfo D3DDEVICEINFO;


//-----------------------------------------------------------------------------
// Name: D3DEnum_EnumerateDevices()
// Desc: Enumerates all drivers, devices, and modes. The callback function is
//       called each device, to confirm that the device supports the feature
//       set required by the app.
//-----------------------------------------------------------------------------
HRESULT D3DEnum_EnumerateDevices( HRESULT (*fn)(DDCAPS*, D3DDEVICEDESC7*) );


//-----------------------------------------------------------------------------
// Accessors (inferred names): the device array, the number of devices
// enumerated, the number accepted.
//-----------------------------------------------------------------------------
D3DEnum_DeviceInfo* D3DEnum_GetDevices();
DWORD               D3DEnum_GetNumEnumerated();
DWORD               D3DEnum_GetNumDevices();


//-----------------------------------------------------------------------------
// The SDK's other functions (d3denum.h of the DirectX 7 SDK). None is called
// in SetUp.exe (/OPT:REF drops them).
//-----------------------------------------------------------------------------
#define D3DENUM_SOFTWAREONLY           0x00000001 // Software-devices only flag
VOID    D3DEnum_FreeResources();
VOID    D3DEnum_GetDevices( D3DEnum_DeviceInfo** ppDevices, DWORD* pdwCount );
HRESULT D3DEnum_SelectDefaultDevice( D3DEnum_DeviceInfo** pDevice,
                                     DWORD dwFlags = 0L );
HRESULT D3DEnum_UserChangeDevice( D3DEnum_DeviceInfo** ppDevice );


//-----------------------------------------------------------------------------
// Error codes
//-----------------------------------------------------------------------------
#define D3DENUMERR_NODIRECTDRAW          0x81000001
#define D3DENUMERR_ENUMERATIONFAILED     0x81000002
#define D3DENUMERR_SUGGESTREFRAST        0x81000003
#define D3DENUMERR_NOCOMPATIBLEDEVICES   0x81000004




#endif // D3DENUM_H
