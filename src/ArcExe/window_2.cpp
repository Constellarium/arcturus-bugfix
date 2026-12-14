// window_2.cpp - the main window, the frame timer and the error
// boxes.
//
// WinMain calls InitWindow first. The window is a fixed
// 640 x 480 client area of the class "GfxApp"; in fullscreen the
// DirectDraw surfaces cover it. The window procedure keeps one flag,
// g_active, which the message pump and the input code follow: while it
// is 0 the pump blocks in GetMessageA and the game stands still.
//
// The frame timer paces the run loops: every state calls WaitFrame once
// a frame and draws only when it returns 1.


#include "Common.h"
#include "App.h"
#include "Device.h"
#include "Input.h"
#include "Music.h"
#include "MovieFrame.h"
#include "DataFile.h"

// All globals here are written with an initializer, so .bss keeps them in
// source order. g_unused6BA100 and g_unusedPath are never referenced.

// The frame timer. All times are timeGetTime() milliseconds.
DWORD g_lastFrame     = 0;      // 006BA0E4: when the last drawn frame began
DWORD g_frameDelta    = 0;      // 006BA0E8: ms between the last two drawn frames
int   g_framesDrawn   = 0;      // 006BA0EC
int   g_framesSkipped = 0;      // 006BA0F0
int   g_frameSkip     = 0;      // 006BA0F4: 0 = draw whenever on time
DWORD g_frameTime     = 0;      // 006BA0F8: ms per frame (1000 / rate)
DWORD g_frameStart    = 0;      // 006BA0FC: when the current frame is due
int   g_unused6BA100  = 0;      // 006BA100 never referenced

int       g_active    = 0;      // 006BA104

char g_texturePath[80] = "";    // 006BA108
char g_modelPath[80]   = "";    // 006BA158
char g_spritePath[80]  = "";    // 006BA1A8
char g_bmpPath[80]     = "";    // 006BA1F8
char g_wavPath[80]     = "";    // 006BA248
char g_dataPath[80]    = "";    // 006BA298
char g_basePath[80]    = "";    // 006BA2E8
char g_unusedPath[80]  = "";    // 006BA338 never referenced

HWND      g_hWnd      = 0;      // 006BA388
HINSTANCE g_hInstance = 0;      // 006BA38C
int       g_quit      = 0;      // 006BA390
int   g_skipCount     = 0;      // 006BA394: frames since the last drawn one

// Handle the waiting window messages, then top up the music.
// While the game is inactive, GetMessageA blocks until a message arrives;
// the loop leaves only when a message makes the game active again.
void PumpMessages()
{
    MSG msg;

    do
    {
        while (g_active == 1 && PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        while (g_active == 0 && GetMessageA(&msg, NULL, 0, 0))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        // Bug: this test removes the message it finds, and the
        // loops above then read the next one into the same buffer, so
        // that message is never dispatched.
    } while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE));

#if !defined(ARC_RELEASE_LIMITED)
    // Limited Edition ends here, without topping up streamed music.
    g_adpcm.Refill();
#endif
}

// The window procedure.
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_MOVE:
    case WM_PAINT:
        // Inactive and windowed: show the last frame again.
        if (g_active == 0 && !g_h.IsFullScreen())
            g_h.ShowFrame();
        break;

    case WM_SYSKEYDOWN:
        // Only Alt+F4 reaches DefWindowProcA while the game is active.
        if (g_active == 1 && wParam != VK_F4)
            return 0;
        break;

    case WM_ACTIVATE:
        // Bug: wParam also holds WA_CLICKACTIVE (2) and the
        // "minimised" flag in its high word; only exactly 1 counts as
        // activation here.
        if (wParam != WA_ACTIVE)
        {
            if (g_mmStream)
                g_mmStream->SetState(STREAMSTATE_STOP);
            g_active = 0;
        }
        else
        {
            if (g_mmStream)
                g_mmStream->SetState(STREAMSTATE_RUN);
            g_active = 1;
            ResetFrameTimer();
        }
        if (g_h.IsFullScreen() == 1)
            ShowWindow(hWnd, g_active ? SW_MAXIMIZE : SW_MINIMIZE);
        AcquireMouse(g_active);
        return 1;

    case WM_ENTERMENULOOP:
    case WM_ENTERSIZEMOVE:
        g_active = 0;
        AcquireMouse(g_active);
        break;

    case WM_EXITMENULOOP:
    case WM_EXITSIZEMOVE:
        if (GetActiveWindow() == hWnd || !IsIconic(hWnd))
            g_active = 1;
        else
            g_active = 0;
        AcquireMouse(g_active);
        break;

    case WM_KEYDOWN:
        AcquireMouse(1);
        break;

    case WM_CLOSE:
        g_quit = 1;
        return 0;
    }

    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// Create the window and set the resource folders.
int __fastcall InitWindow(HINSTANCE hInstance, int nCmdShow)
{
    // The names are chosen so that VC6 lays the frame out as in the
    // original; the three locals of bucket 10 are declared in
    // reverse frame order.
    int       cyWindow;
    int       cxWindow;
    WNDCLASSA windowClass;
    int       clientHeight;
    RECT      clientRc;
    int       clientWidth;
    RECT      rcWindow;

    g_hInstance = hInstance;

    // Only one copy of the game may run.
    if (FindWindowA("GfxApp", "Arcturus"))
        return 0;

    windowClass.style         = 0;
    windowClass.lpfnWndProc   = WndProc;
    windowClass.cbClsExtra    = 0;
    windowClass.cbWndExtra    = 0;
    windowClass.hInstance     = hInstance;
    windowClass.hIcon         = LoadIconA(hInstance, MAKEINTRESOURCE(101));
    windowClass.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    windowClass.hbrBackground = NULL;
    windowClass.lpszMenuName  = NULL;
    windowClass.lpszClassName = "GfxApp";
    RegisterClassA(&windowClass);

    g_hWnd = CreateWindowExA(0, "GfxApp", "Arcturus",
                             WS_SYSMENU | WS_MINIMIZEBOX,
                             (GetSystemMetrics(SM_CXSCREEN) - 640) / 2,
                             (GetSystemMetrics(SM_CYSCREEN) - 480) / 2,
                             640, 480, NULL, NULL, hInstance, NULL);

    // Grow the window so that the client area is 640 x 480.
    GetWindowRect(g_hWnd, &rcWindow);
    cxWindow = rcWindow.right - rcWindow.left;
    cyWindow = rcWindow.bottom - rcWindow.top;
    GetClientRect(g_hWnd, &clientRc);
    clientWidth  = clientRc.right - clientRc.left;
    clientHeight = clientRc.bottom - clientRc.top;
    MoveWindow(g_hWnd, rcWindow.left, rcWindow.top,
               cxWindow - clientWidth + 640,
               cyWindow - clientHeight + 480, FALSE);

    // The handle is tested only after it has been used above. The calls
    // above fail harmlessly on NULL, so this is not a defect.
    if (!g_hWnd)
    {
        MessageBoxA(NULL, "Window Creation Failed", "ERROR", MB_OK);
        return 0;
    }

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);
    CoInitialize(NULL);

    // The base folder is appended to the (empty) global, not copied.
    strcat(g_basePath, "\\");
    strcpy(g_spritePath, g_basePath);
    strcat(g_spritePath, "sprite\\");
    strcpy(g_modelPath, g_basePath);
    strcat(g_modelPath, "model\\");
    strcpy(g_texturePath, g_basePath);
    strcat(g_texturePath, "texture\\");
    strcpy(g_wavPath, g_basePath);
    strcat(g_wavPath, "wav\\");
    strcpy(g_bmpPath, g_basePath);
    strcat(g_bmpPath, "bmp\\");
    SetCurrentDir(g_basePath);

    GetCurrentDirectoryA(80, g_dataPath);    // BUG-SAVE-015: save paths add 18 + digits (notes/game/ArcExe/bugs.md)
    strcat(g_dataPath, "\\data\\");
    return 1;
}

void ShutdownWindow()
{
    CoUninitialize();
    DestroyWindow(g_hWnd);
}

// With skip > 0, draw one frame in every skip frames.
void __fastcall SetFrameSkip(int skip)
{
    g_frameSkip = skip;
    ResetFrameTimer();
}

// Start timing from now, so time spent loading is not caught
// up afterwards.
void ResetFrameTimer()
{
    g_frameStart = timeGetTime();
    g_lastFrame = g_frameStart;
    g_skipCount = 0;
}

void __fastcall SetFrameRate(DWORD fps)
{
    g_frameTime = 1000 / fps;
    g_frameDelta = 0;
}

DWORD GetFrameElapsed()
{
    return timeGetTime() - g_frameStart;
}

// Wait until the current frame is due. Returns 1 when the
// caller should draw this frame and 0 when it is late and should only
// update. After a pause of a second or more the timer starts again.
int WaitFrame()
{
    DWORD now = timeGetTime();

    if (now - g_lastFrame >= 1000)
    {
        ResetFrameTimer();
        return 1;
    }

    if (g_frameSkip == 0)
    {
        if (GetFrameElapsed() <= g_frameTime)
        {
            while (GetFrameElapsed() < g_frameTime)
                ;
            g_frameStart += g_frameTime;
            g_framesDrawn++;
            g_frameDelta = now - g_lastFrame;
            g_lastFrame = now;
            return 1;
        }
        g_frameStart += g_frameTime;
        g_framesSkipped++;
        return 0;
    }

    g_skipCount++;
    if (g_skipCount >= g_frameSkip)
    {
        while (GetFrameElapsed() < g_frameTime)
            ;
        g_frameStart += g_frameTime;
        g_skipCount = 0;
        g_framesDrawn++;
        g_frameDelta = now - g_lastFrame;
        g_lastFrame = now;
        return 1;
    }
    g_frameStart += g_frameTime;
    g_framesSkipped++;
    return 0;
}

// Called once at start-up; empty in this build.
void StartupHook()
{
}

// A modal error box (for data errors).
void __fastcall ShowError(const char* text)
{
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    // In the 2001 family every ShowError call goes to an empty
    // body the linker shares with Trace and the other empty functions.
    // RotP, built without optimisation, spills the fastcall argument and returns.
#else
    PrepareMessageBox();
    if (!g_backBufferLocked)
        MessageBoxA(g_hWnd, text, "Error", MB_OK);
#endif
}

// The same with one formatted value.
void __fastcall ShowErrorF(const char* format, int value)
{
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    // The 2001 family is empty here as well.
    // RotP spills the format and the value, then returns.
#else
    char text[256];

    wsprintfA(text, format, value);
    PrepareMessageBox();
    if (!g_backBufferLocked)
        MessageBoxA(g_hWnd, text, "Error", MB_OK);
#endif
}

// A debug print; its body is empty in this build.
void __fastcall Trace(int value)
{
}
