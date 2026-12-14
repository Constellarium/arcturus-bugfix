// startup.cpp - RunGame (00461350 (trial 00459A50)) and the program's entry function
// (trial 00459E40, WinMain) of the 1999 trial, with the one callback (trial 00459E30).
//
// The trial has no setup program and no registry settings. It lists the
// DirectDraw drivers itself, picks one (a dialog if there is a choice),
// mounts data.pak, runs the scene loop in RunGame and takes everything down
// again. The later game's WinMain (src/ArcExe/winmain.cpp) has the same
// shape with a ReadSetup in place of the driver dialog.
//
// The Direct3D enumeration (trial 0042AF60-0042B5F0) is the DirectX 7 sample's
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
#include "bgm.h"
#include "TexCache.h"
#include "Device.h"
#include <string.h>
#include "D3DEnum.h"
#include "window.h"

// 0040BC00 (trial 0040B9F0): open a pak file (src/vfs.cpp). __cdecl in the trial: pushed
// "data.pak" (the 2001 game has it __fastcall).
void MountPak(const char* path);

// Beta: the settings the setup program ("Setup.exe") writes to the registry; LoadSetup
// (00461790) reads them. Placeholder names after the registry value names.
GUID g_setupDeviceGuid;             // 0057FFC8 "GuidDevice"
GUID g_setupDriverGuid;             // 0057FFD8 "GuidDriver"
char g_setupDeviceName[0x28];       // 0057FFE8 "DeviceName"
int  g_setupFullScreen;             // 00580010 "isFullScreenMode"
int  g_setupWidth;                  // 00580014 "Width"
int  g_setupHeight;                 // 00580018 "Height"
int  g_setupBpp;                    // 0058001C "BitPerPixel"
int  g_setupFrameSkip;              // 00580028 "FrameSkip"
int  g_setupFiltering;              // 0058002C "Filtering"
int  g_setupUse3dSound;             // 00580030 "Use3dSound"
int  g_setupSoundOutput;            // 00580034 "SoundOutPut"
int  g_setupSoundDriver;            // 00580038 "SoundDriver"
int  g_debugStart;                  // 00580040 set when the command line is "1" (RunGame reads it)

// 00461790 (Beta; placeholder name): read the setup from the registry, start the sound
// and the Direct3D device. 0 (after an error box) when something is missing or fails.
static int LoadSetup()
{
    HKEY root;
    LONG result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus", 0, KEY_QUERY_VALUE, &root);
    RegCloseKey(root);
    if (result == 0)
    {
        HKEY key;
        DWORD type, size;
        if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Video Setup", 0, KEY_QUERY_VALUE, &key) == 0)
        {
            type = REG_DWORD;
            size = 4;
            RegQueryValueEx(key, "isFullScreenMode", 0, &type, (LPBYTE)&g_setupFullScreen, &size);
            RegQueryValueEx(key, "Width", 0, &type, (LPBYTE)&g_setupWidth, &size);
            RegQueryValueEx(key, "Height", 0, &type, (LPBYTE)&g_setupHeight, &size);
            RegQueryValueEx(key, "BitPerPixel", 0, &type, (LPBYTE)&g_setupBpp, &size);
            RegQueryValueEx(key, "FrameSkip", 0, &type, (LPBYTE)&g_setupFrameSkip, &size);
            RegQueryValueEx(key, "Filtering", 0, &type, (LPBYTE)&g_setupFiltering, &size);
            type = REG_SZ;
            size = 0x28;
            RegQueryValueEx(key, "DeviceName", 0, &type, (LPBYTE)g_setupDeviceName, &size);
            type = REG_BINARY;
            size = 0x10;
            RegQueryValueEx(key, "GuidDevice", 0, &type, (LPBYTE)&g_setupDeviceGuid, &size);
            RegQueryValueEx(key, "GuidDriver", 0, &type, (LPBYTE)&g_setupDriverGuid, &size);
            RegCloseKey(key);
        }
        if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Sound Setup", 0, KEY_QUERY_VALUE, &key) == 0)
        {
            type = REG_DWORD;
            size = 4;
            RegQueryValueEx(key, "Use3dSound", 0, &type, (LPBYTE)&g_setupUse3dSound, &size);
            RegQueryValueEx(key, "SoundDriver", 0, &type, (LPBYTE)&g_setupSoundDriver, &size);
            RegQueryValueEx(key, "SoundOutPut", 0, &type, (LPBYTE)&g_setupSoundOutput, &size);
            RegCloseKey(key);
        }

        if (g_setupSoundOutput != 0)
        {
            g_soundOn = 1;
            if (InitSound(g_setupSoundOutput, g_setupSoundDriver, g_setupUse3dSound) == 0)
            {
                ErrorBox("Audio System Init Failed");
                return 0;
            }
            g_soundOn = 1;
        }
        else
            g_soundOn = 0;

        DWORD flags = 6;
        if (g_setupFullScreen != 0)
            flags = 7;
        DDSURFACEDESC2 mode;
        mode.dwWidth = g_setupWidth;
        mode.dwHeight = g_setupHeight;
        mode.ddpfPixelFormat.dwRGBBitCount = g_setupBpp;
        g_limitFrames = g_setupFrameSkip;
        g_m = 1 - g_setupFiltering;
        mode.dwRefreshRate = 0;
        if (g_h.Init(g_hWnd, &g_setupDriverGuid, &g_setupDeviceGuid, &mode, flags) < 0)
        {
            ErrorBox("Cannot init d3d!");
            return 0;
        }
        return 1;
    }
    ErrorBox("Run \"Setup.exe\" First!");
    return 0;
}

// 00461350 (trial 00459A50): bind the keys, load the global script and the tables, make the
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
    g_menuTable.Build();
    // (the trial's menu pages are built by the trial-era RunBattle on first use, battle_frame.cpp)

    // Beta: the command line "1" starts the macro test scene (00499A04) instead of the logo.
    if (g_debugStart)
        g_sceneManager.Run(std::string("testMacro"));
    else
        g_sceneManager.Run(std::string("logo"));

    g_sceneManager.Clear();
    GetGlobalResMgr()->Clear();
}

// trial 00459E40
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    // 00461AC0 (Beta): the registry setup (LoadSetup) in place of the trial's device dialog
    MountPak("data.pak");
    if (InitWindow(hInstance, nCmdShow) != 0 && LoadSetup() != 0)
    {
        SetBasePath(g_currentDir);
        StartFrameTimer(60);
        CRC::LoadHangulFont("arcfont.dat");
        CRC::LoadAsciiFont("arcfonte.dat");
        SetFocus(g_hWnd);
        ShowCursor(FALSE);
        g_mouse.Create();
        if (strcmp(lpCmdLine, "1") == 0)
            g_debugStart = 1;

        RunGame();

        // Shutdown.
        StopBgm();
        CloseSound();
        g_sprMgr.Clear();
        g_textureList.Clear();
        g_textures.Clear();
        g_h.Release();
        D3DEnum_FreeResources();
        g_mouse.Release();
        EmptyVirtual();
        ShutdownWindow();
    }
    return 0;
}
