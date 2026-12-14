// window.h - the window, the message box and the Direct3D framework
// calls of the trial (00413370-00413960 and the DirectDraw/Direct3D
// framework at 0042A340-0042B7A0).

#ifndef TRIAL_WINDOW_H
#define TRIAL_WINDOW_H

#include "Common.h"

extern HWND g_hWnd;                 // 004A2208

// 00413760 and 0042A3B0: the same bytes as src/ArcExe/window_2.cpp's
// ShutdownWindow and src/ArcExe/window.cpp's PrepareMessageBox (exact
// matches against the Limited Edition and Jewel builds).
void __fastcall ShutdownWindow();
void __fastcall PrepareMessageBox();    // takes the Direct3D device off exclusive mode

// 00413900: message box titled "Error".
void __cdecl ErrorBox(const char* text);
// 00413920: the same for a number: the text is wsprintf("%d\n", value).
void __cdecl ErrorBoxCaption(unsigned int value);

// 00467B70: an empty function that the game calls where debug output was
// compiled out (it is also the empty virtual of several classes). Variadic
// __cdecl like title.cpp's EmptyHook: some callers pass a value and pop it
// themselves (the CD track in StartBattle/EndBattle, CArcturusFrame::Begin,
// RunMacro and RunScript).
void __cdecl EmptyVirtual(...);

// Game-wide window state (placeholder names; the binary has none).
extern HINSTANCE g_hInstance;       // 004A220C
extern int  g_quit;                 // 004A2210 set by WM_CLOSE
extern int  g_active;               // 004A2074 the window has the focus
extern char g_currentDir[0x50];     // 004A2168 the game folder
extern char g_spriteDir[0x50];      // 004A2118 <game folder>\sprite\ folder
extern char g_modelDir[0x50];       // 004A20C8 <game folder>\model\ folder (build fix: a comment ending in \ swallowed the next line)
extern char g_textureDir[0x50];     // 004A2078 <game folder>\texture\ folder

// 004134B0: register the "GfxApp" class, make the 640x480 client-sized
// window in the middle of the screen, set the folders. 0 on failure.
int __cdecl InitWindow(HINSTANCE instance, int showCommand);
// 004133A0: handle at most one pending message.
void PumpMessage();

// Frame limiter (004137B0-004138B0). The game aims for a fixed rate and
// skips drawing (not updating) when it falls behind.
void StartFrameTimer(unsigned int fps);         // 004137B0
void RestartFrameTimer();                       // 00413780
int  FrameElapsed();                            // 004137F0 ms since the timer start
int  FrameOnTime();                             // 00413800 1 = draw this frame
void WaitForNextFrame();                        // 004138B0

// 00467900: play the wave `name` (title.cpp).
void PlaySound(const char* name);

#endif // TRIAL_WINDOW_H
