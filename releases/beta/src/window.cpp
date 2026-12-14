// window.cpp - window creation, the message pump and the frame limiter
// (00414950 (trial 00413370)-004138FF). The window class is called "GfxApp": the code
// follows the layout of Microsoft's DirectX 7 sample framework (class
// name, a fixed 640x480 client area) with the game's own folders added.
//
// The functions ShutdownWindow (00414DE0 (trial 00413760)) and PrepareMessageBox
// (0042AC90 (trial 0042A3B0)) are byte-identical to those of src/ArcExe/window_2.cpp and
// src/ArcExe/window.cpp, so they are shared; they are listed in
// shared-tus.txt, not repeated here.

#include "Common.h"
#include "window.h"
#include "audio.h"
#include "Input.h"
#include "FileStream.h"

HWND      g_hWnd;
HINSTANCE g_hInstance;
int       g_quit;
int       g_active;
char      g_currentDir[0x50];
char      g_spriteDir[0x50];
char      g_modelDir[0x50];
char      g_textureDir[0x50];

int g_limitFrames = 1;                  // 0048EC04 (build fix: defined here; was only declared)

// Frame timer state (004A205C-004A2070).
static int          s_slowFrames;       // 004A205C frames that came in late
static unsigned int s_fps;              // 004A2060 target frames per second
static int          s_skip;             // 004A2068 draw one frame in `s_skip`
static unsigned int s_counter;          // 004A2064
static int          s_interval;         // 004A206C ms per frame
static DWORD        s_start;            // 004A2070



void PumpMessage()
{
    MSG msg;
    if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

// 004149C0 (trial 004133E0). The input devices are released while the window is not
// active and taken again afterwards (SetInputActive, 0042F960 (trial 0042F190)).
LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_ACTIVATE:                       // 6
        g_active = (wParam != 0);
        SetInputActive(g_active);
        return 1;
    case WM_CLOSE:                          // 0x10
        g_quit = 1;
        return 0;
    case WM_ENTERMENULOOP:                  // 0x211
    case WM_ENTERSIZEMOVE:                  // 0x231
        g_active = 0;
        SetInputActive(0);
        break;
    case WM_EXITMENULOOP:                   // 0x212
    case WM_EXITSIZEMOVE:                   // 0x232
        g_active = (GetActiveWindow() == hwnd || !IsIconic(hwnd));
        SetInputActive(g_active);
        break;
    }
    return DefWindowProc(hwnd, message, wParam, lParam);
}

int InitWindow(HINSTANCE instance, int showCommand)
{
    g_hInstance = instance;

    WNDCLASS wc;
    wc.style = 0;
    wc.lpfnWndProc = WindowProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = instance;
    wc.hIcon = LoadIcon(instance, IDI_APPLICATION);     // 0x7F00
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);           // 0x7F00
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "GfxApp";
    RegisterClass(&wc);

    // Centre a 640x480 window, then grow it by the frame so the client
    // area is exactly 640x480.
    int top = (GetSystemMetrics(SM_CYSCREEN) - 480) / 2;
    int left = (GetSystemMetrics(SM_CXSCREEN) - 640) / 2;
    g_hWnd = CreateWindowEx(0, "GfxApp", "Gfc",
                            WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX,    // 0xC60000
                            left, top, 640, 480, NULL, NULL, instance, NULL);
    RECT window, client;
    GetWindowRect(g_hWnd, &window);
    int frameW = window.right - window.left;
    int frameH = window.bottom - window.top;
    GetClientRect(g_hWnd, &client);
    MoveWindow(g_hWnd, window.left, window.top,
               (client.left - client.right) + 640 + frameW,
               (client.top - client.bottom) + 480 + frameH, FALSE);
    if (g_hWnd == NULL)
    {
        MessageBox(NULL, "Window Creation Failed", "ERROR", 0);
        return 0;
    }
    ShowWindow(g_hWnd, showCommand);
    UpdateWindow(g_hWnd);
    CoInitialize(NULL);

    GetCurrentDirectory(0x50, g_currentDir);
    strcat(g_currentDir, "\\data");
    strcpy(g_spriteDir, g_currentDir);
    strcat(g_spriteDir, "\\sprite\\");
    strcpy(g_modelDir, g_currentDir);
    strcat(g_modelDir, "\\model\\");
    strcpy(g_textureDir, g_currentDir);
    strcat(g_textureDir, "\\texture\\");
    SetBasePath(g_currentDir);
    return 1;
}

// ---- frame limiter ---------------------------------------------------

// Beta (00414E00): s_skip between the two zero stores.
void RestartFrameTimer()
{
    s_start = timeGetTime();
    s_counter = 0;
    s_skip = 1;
    s_slowFrames = 0;
}

// Beta (00414E30): no s_fps store, and the stores in this order.
void StartFrameTimer(unsigned int fps)
{
    s_start = timeGetTime();
    s_skip = 1;
    s_interval = 1000 / fps;
    s_counter = 0;
    s_slowFrames = 0;
}


int FrameElapsed()
{
    return timeGetTime() - s_start;
}

// Returns 1 when this frame should be drawn. Every `s_fps / s_skip`
// frames the skip rate is re-tuned: when more than a third of the frames
// came in late it skips one more, when less than a fifth were late it
// skips one fewer (between 1 and 5).
int FrameOnTime()
{
    if (g_limitFrames == 0)
        return 1;
    int elapsed = FrameElapsed();
    unsigned int period = s_fps / s_skip;
    bool atPeriod = (s_counter == period * s_skip);
    s_counter++;
    if (atPeriod)
    {
        if (period / 3 < (unsigned int)s_slowFrames && s_skip < 5)
            s_skip++;
        else if ((unsigned int)s_slowFrames <= period / 5 && 1 < s_skip)
            s_skip--;
        s_counter = 0;
        s_slowFrames = 0;
    }
    if (s_counter % s_skip == 0)
    {
        if (elapsed - s_interval < 1)
            return 1;
        s_slowFrames++;
    }
    return 0;
}

void WaitForNextFrame()
{
    if (g_limitFrames != 0)
    {
        if ((unsigned int)FrameElapsed() < (unsigned int)s_interval)
            s_skip = 1;
        while ((unsigned int)FrameElapsed() < (unsigned int)s_interval)
            ;                           // busy wait for the rest of the frame
        s_start += s_interval;
    }
}

void __cdecl ErrorBox(const char* text)
{
    PrepareMessageBox();
    MessageBox(g_hWnd, text, "Error", 0);
}

void __cdecl ErrorBoxCaption(unsigned int value)
{
    char text[80];
    wsprintf(text, "%d\n", value);
    PrepareMessageBox();
    MessageBox(g_hWnd, text, "Error", 0);
}

// Retail: one copy of the empty functions (0042EED0). A trace that is compiled out.
void __cdecl DebugTrace(const char* text)
{
}
