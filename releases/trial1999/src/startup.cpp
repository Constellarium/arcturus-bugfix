// startup.cpp - RunGame (00459A50) and the program's entry function
// (00459E40, WinMain) of the 1999 trial, with the one callback (00459E30).
//
// The trial has no setup program and no registry settings. It lists the
// DirectDraw drivers itself, picks one (a dialog if there is a choice),
// mounts data.pak, runs the scene loop in RunGame and takes everything down
// again. The later game's WinMain (src/ArcExe/winmain.cpp) has the same
// shape with a ReadSetup in place of the driver dialog.
//
// The Direct3D enumeration (0042AF60-0042B5F0) is the DirectX 7 sample's
// d3denum code and is not written out here (kind sdk in the inventory);
// the few entry points that WinMain uses are declared below with what they
// do. A device record is 0x4D0 bytes; the fields used are
//   +0x28   the device GUID pointer     +0x11C  the driver GUID pointer
//   +0x418  its DDSURFACEDESC2          +0x494  windowed: nonzero if the
//   device cannot go full screen (flags below)

#include "Common.h"
#include "Frame3d.h"
#include "Input.h"
#include "ResMgr.h"
#include "RC.h"
#include "SprMgr.h"
#include "TextureMgr.h"
#include "TitleFrame.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "ArcturusContext.h"
#include "GameData.h"
#include "UI.h"
#include "SceneManager.h"
#include "FileStream.h"
#include "audio.h"
#include "window.h"

struct CDeviceInfo;

// 0042AF60: list the DirectDraw drivers and their Direct3D devices, asking
// `confirm` about each. Negative when there is none.
int __cdecl EnumerateDevices(HRESULT (__cdecl* confirm)());
// 0042BA70: the device to use (`flags` bit 0 asks for a full-screen one).
HRESULT __cdecl ChooseDevice(CDeviceInfo** device, DWORD flags);
// 0042B4F0: the device dialog (resource 0x90). 2 = the player cancelled.
int __cdecl RunDeviceDialog(CDeviceInfo** device);
// 0042B490: free what the enumeration allocated.
void __cdecl FreeEnumeration();
// 0040B9F0: open a pak file (src/vfs.cpp). __cdecl in the trial: pushed
// "data.pak" (the 2001 game has it __fastcall).
void MountPak(const char* path);

// 00459E30: every device is acceptable.
static HRESULT __cdecl ConfirmDevice()
{
    return 0;
}

// 00459A50: bind the keys, load the global script and the tables, make the
// three scenes and run the game from the logo.
static void RunGame()
{
    g_keyPad = g_pads.AddKeyPad();
    // build fix: Bind is CKeyPad's; g_keyPad is declared as the base class
    ((CKeyPad*)g_keyPad)->Bind(0, VK_UP);
    ((CKeyPad*)g_keyPad)->Bind(3, VK_DOWN);
    ((CKeyPad*)g_keyPad)->Bind(1, VK_LEFT);
    ((CKeyPad*)g_keyPad)->Bind(2, VK_RIGHT);
    ((CKeyPad*)g_keyPad)->Bind(4, VK_CONTROL);
    ((CKeyPad*)g_keyPad)->Bind(5, VK_MENU);
    ((CKeyPad*)g_keyPad)->Bind(6, 'Q');
    ((CKeyPad*)g_keyPad)->Bind(7, 'W');
    ((CKeyPad*)g_keyPad)->Bind(8, 'A');
    ((CKeyPad*)g_keyPad)->Bind(9, 'Z');

    GetGlobalResMgr()->RunScript(std::string("global.ini"));
    LoadItems("item/item.itm");
    LoadMonsters("arcturus.mon");

    // A scene type is a frame, a view and a context class.
    g_sceneManager.Register(std::string("village"), &typeid(CArcturusFrame),
                            &typeid(CArcturusView), &typeid(CArcturusContext));
    g_sceneManager.Register(std::string("title"), &typeid(CTitleFrame),
                            &typeid(C3dView), &typeid(C3dContext));
    g_sceneManager.Register(std::string("logo"), &typeid(CLogoFrame),
                            &typeid(C3dView), &typeid(C3dContext));
    g_sceneManager.Build(std::string("title"), std::string("title"));
    g_sceneManager.Build(std::string("logo"), std::string("logo"));
    // Every other scene name (the maps) is built as a "village".
    g_sceneManager.SetDefaultType(std::string("village"));

    g_gameData.Reset();
    g_menuPages.BuildCommandMenus();

    g_sceneManager.Run(std::string("logo"));

    g_sceneManager.Clear();
    GetGlobalResMgr()->Clear();
}

// 00459E40
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    CDeviceInfo* device;

    if (EnumerateDevices(ConfirmDevice) < 0)
    {
        ErrorBox("Cannot enumerate DD");
        return 0;
    }
    ChooseDevice(&device, 0);
    MountPak("data.pak");
    if (InitWindow(hInstance, nCmdShow) == 0)
        return 0;

    if (RunDeviceDialog(&device) == 2)
        return 0;
    // flags: 4, and bit 0 (full screen) when the device is not a windowed one
    DWORD flags = 4;
    if (*(int*)((char*)device + 0x494) == 0)
        flags = 5;
    if (g_framework.Initialize(g_hWnd, *(GUID**)((char*)device + 0x11C),
                               *(GUID**)((char*)device + 0x28),
                               (DDSURFACEDESC2*)((char*)device + 0x418), flags) < 0)
    {
        ErrorBox("Cannot init d3d");
        return 0;
    }

    SetBasePath(g_currentDir);
    StartFrameTimer(60);
    CRC::LoadHangulFont("arcfont.dat");
    CRC::LoadAsciiFont("arcfonte.dat");
    SetFocus(g_hWnd);
    ShowCursor(FALSE);
    g_mouse.Create();
    InitDirectSound();

    RunGame();

    // Shutdown.
    ReleaseDirectSound();
    g_sprMgr.Clear();
    g_textures.Clear();
    g_framework.Destroy();
    FreeEnumeration();
    g_mouse.Release();
    EmptyVirtual();
    ShutdownWindow();
    return 0;
}
