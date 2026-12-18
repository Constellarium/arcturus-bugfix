/* Romance of the Package only: ini.c, ui.c, ui_draw.c and bmp.c as one
   translation unit, compiled with VC6 SP5 + Processor Pack (9044) while
   the other six objects are VC6 SP6 (9782).
   Evidence (inferred grouping, no file names survive):
   - The Rich header has exactly one Utc12_2_CPP 9044 object and fourteen
     Utc12_CPP 9782 objects (eight of them LIBC's), so seven launcher
     objects, one of them 9044.
   - Both the button code (ButtonObj ctor, Hit, Expand, Blit: exact only
     under 9044, e.g. the and eax,4100h float test) and the wallpaper and
     bitmap code (WallpaperObj::Blit's shared return, Bmp_Load's length,
     the 9044 FuncInfo layout of their EH data in .xdata$x) are 9044 code,
     so they share that one object.
   - The seven objects are then path, dx_check, winmain, this file,
     settings, hwconfig and stream (releases/rotp/Arcturus).
   Ini_ReadLine is not in this unit: in this release it follows the window
   procedure in the winmain unit (winmain.c, ini_line.c), which also puts
   ??_GUnselObj after it, where retail has it.
   Not reproduced: retail places UiObj's members after the WallpaperObj
   constructor; here they stay at the end of this unit (notes/matching/
   Arcturus/rotp-launcher.md). */
#include "ini_ui.c"
#include "bmp.c"
