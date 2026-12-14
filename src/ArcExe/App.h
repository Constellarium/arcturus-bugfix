// App.h - the window, frame timer and error boxes.

#ifndef ARC_APP_H
#define ARC_APP_H

#include <windows.h>
#include <dsound.h>

// The window.
void PumpMessages();        // 00433290: Windows message pump
// The window procedure of the class "GfxApp".
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
// Register the class, create the 640 x 480 window and set the resource
// folders. Returns 0 if the game already runs or the window fails.
int  __fastcall InitWindow(HINSTANCE hInstance, int nCmdShow);
void ShutdownWindow();      // 004338CD: CoUninitialize, DestroyWindow

// The frame timer.
void __fastcall SetFrameSkip(int skip);     // 004338E4: draw 1 frame in skip
void ResetFrameTimer();     // 004338FC: forget the time spent so far
void __fastcall SetFrameRate(DWORD fps);    // 00433920: "setframerate"
DWORD GetFrameElapsed();    // 00433944: ms since the current frame began
// The frame pacer, 60 frames a second. Waits for the next frame and
// returns 0 when the frame is late and should not be drawn.
int  WaitFrame();

// Error boxes.
void StartupHook();                         // 00433AAC: empty
void __fastcall ShowError(const char* text);            // 00433AB1
void __fastcall ShowErrorF(const char* format, int value); // 00433AE2
// A debug print of a number, empty in this build. It is one out-of-line
// function, not an inline: every caller passes an int, and the ground
// code reaches it straight from GetCellColour.
void __fastcall Trace(int value);

extern LPDIRECTSOUND g_directSound;     // 00E023E0, made at start-up
extern HINSTANCE     g_hInstance;       // 006BA38C, the program instance
extern HWND          g_hWnd;            // 006BA388, the main window
extern int           g_active;          // 006BA104: 1 while in the foreground
extern int           g_quit;            // 006BA390: set by WM_CLOSE
// 1 while the back buffer is locked. No dialog or message box can be
// shown then.
extern int           g_backBufferLocked;

// The resource folders, filled by InitWindow.
extern char g_basePath[80];     // 006BA2E8 "\"
extern char g_spritePath[80];   // 006BA1A8 "\sprite\"
extern char g_modelPath[80];    // 006BA158 "\model\"
extern char g_texturePath[80];  // 006BA108 "\texture\"
extern char g_wavPath[80];      // 006BA248 "\wav\"
extern char g_bmpPath[80];      // 006BA1F8 "\bmp\"
extern char g_dataPath[80];     // 006BA298 current directory + "\data\"

#endif // ARC_APP_H
