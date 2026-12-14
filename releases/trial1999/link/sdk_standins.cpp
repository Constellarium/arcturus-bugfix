// sdk_standins.cpp - NOT the original code. Link stand-ins for the DirectX 7
// sample framework functions the trial calls (kind `sdk` in the inventory:
// d3dframe/d3denum code at 0042A340-0042B7A0, Microsoft's sample source,
// which this tree does not reproduce). They exist only so that
// tools/build.sh can link a complete exe; each one fails, so the exe stops
// at start-up. They are not scored. Replace them with the SDK sample source
// (DX7 SDK samples/multimedia/d3dim/src/d3dframe) when the framework is
// taken on.

#include "Common.h"
#include "RC.h"

struct CDeviceInfo;

int __cdecl EnumerateDevices(HRESULT (__cdecl* confirm)())           // 0042AF60
{
    return -1;
}

HRESULT __cdecl ChooseDevice(CDeviceInfo** device, DWORD flags)      // 0042BA70
{
    *device = 0;
    return E_FAIL;
}

int __cdecl RunDeviceDialog(CDeviceInfo** device)                    // 0042B4F0
{
    return 2;
}

void __cdecl FreeEnumeration()                                       // 0042B490
{
}

HRESULT CD3DFramework::Initialize(HWND hWnd, GUID* pDriverGUID, GUID* pDeviceGUID,
                                  DDSURFACEDESC2* pddsd, DWORD dwFlags)  // 0042A4F0
{
    return E_FAIL;
}

void CD3DFramework::Destroy()                                        // 0042A430
{
}
