// d3denum.cpp - the part of the DirectX 6 SDK sample enumeration (d3denum.cpp,
// later game's src/ArcExe/d3denum.cpp) that the Korean Beta links: only
// D3DEnum_FreeResources (0042B970), called at shut-down. The Beta reads the driver
// and device GUIDs from the registry ("GuidDevice", "DeviceName"), so the
// enumeration lists stay empty.

#include "D3DEnum.h"                    // src/ArcExe (declarations; the same records)

D3DEnum_DriverInfo* g_pFirstDriver   = NULL;    // as the later game (placement not checked)
D3DEnum_DriverInfo* g_pCurrentDriver = NULL;

// 0042B970: from src/ArcExe d3denum.cpp; Beta bytes identical (evidence: 0042b970
// ?D3DEnum_FreeResources@@YIXXZ game:jewel-sp5-o2:d3denum.obj exact). Free the
// three lists; each record is unlinked before it is deleted.
VOID __fastcall D3DEnum_FreeResources()   // __fastcall as the header (no arguments: the same bytes)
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
