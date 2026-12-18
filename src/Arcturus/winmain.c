#include "bmp.h"
#include "path.h"
#include "stream.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/*
 * Launcher entry. stdcall, ret 0x10. Only hInstance is
 * read. The command line comes from GetCommandLineA, not lpCmdLine.
 *
 * command_line_is_autorun copies that command line through the terminating NUL,
 * calls strlwr (the OLDNAMES name), and returns whether strstr finds
 * "autorun.exe". The return is a char, so only AL is set.
 *
 * The class name is a pointer that holds the
 * address of "Arcturus Launcher". A quoted module path is strchr
 * twice and a rep movs of the bytes between the quotes, with no
 * length cap and no test for a missing quote. An unquoted path is
 * sscanf("%s"). The joined game path is the same slash rule as
 * Check_Install, in line, then WinExec with show command 1.
 */

#if defined(_MSC_VER)
#define WINMAIN_STDCALL __stdcall
#elif defined(__GNUC__) && defined(__i386__)
#define WINMAIN_STDCALL __attribute__((stdcall))
#else
#define WINMAIN_STDCALL
#endif

HWND g_hwnd;             /* DAT_00414398 */
HINSTANCE g_instance;    /* DAT_0041439c */
int g_active;            /* DAT_004143a0 */
int g_launcher_is_animating;         /* DAT_004143a4 */
#if !defined(ARC_RELEASE_KOREAN)
char g_install_dir[0x104];        /* DAT_00414268 */
#endif

/* Three loads, not the string immediate. */
char *g_launcher_class = "Arcturus Launcher";

long WINMAIN_STDCALL Launcher_WndProc(HWND hwnd, unsigned int msg,
    unsigned int wp, long lp);

void Launcher_MountPack(const char *path);  /* FUN_00404300, C++ linkage */
#if !defined(ARC_RELEASE_KOREAN)

/* Frame is sub esp, 104h. Both cdecl calls stay pushed
   until add esp, 110h. */
char command_line_is_autorun(void)
{
    char line[0x104];
    char *src;
    char *dst;
    char c;

    src = GetCommandLineA();
    dst = line;
    do {
        c = *src++;
        *dst++ = c;
    } while (c != 0);
    strlwr(line);
    if (strstr(line, "autorun.exe") != 0)
        return 1;
    return 0;
}
#endif

#if defined(ARC_RELEASE_KOREAN)
EXTERN_C int WINMAIN_STDCALL WinMain(HINSTANCE instance, HINSTANCE previous,
    char *command_line, int show)
{
    WNDCLASSA window_class;
    RECT rect;
    MSG message;
    char module_path[0x104];
    int height;
    int width;
    HWND hwnd;
    void *pixels;
    register char *cmd;

    (void)previous;
    (void)command_line;
    (void)show;

    if (FindWindowA(g_launcher_class, 0) != 0)
        goto fail;
    if (FindWindowA("GfxApp", "Arcturus") != 0)
        goto fail;

    window_class.style = 0;
    window_class.lpfnWndProc = Launcher_WndProc;
    window_class.cbClsExtra = 0;
    window_class.cbWndExtra = 0;
    window_class.hInstance = instance;
    window_class.hIcon = LoadIconA(instance, (LPCSTR)0x65);
    window_class.hCursor = LoadCursorA(instance, (LPCSTR)0x66);
    window_class.hbrBackground = (HBRUSH)GetStockObject(4);
    window_class.lpszMenuName = 0;
    window_class.lpszClassName = g_launcher_class;

    cmd = GetCommandLineA();
    if (cmd[0] == '"') {
        memcpy(module_path, cmd + 1,
            (size_t)(strchr(cmd + 1, '"') - cmd - 1));
        module_path[strchr(cmd + 1, '"') - cmd - 1] = '\0';
    } else {
        sscanf(cmd, "%s", module_path);
    }
#if defined(ARC_RELEASE_E3)
    Launcher_MountPack(module_path);
#elif defined(ARC_RELEASE_CHINA)
    Pack_Catalog(Stream_Open("launcher.pak", -1));
#else
    Pack_Catalog(Stream_Open(module_path, -1));
#endif
    if (RegisterClassA(&window_class) != 0) {
        pixels = Bmp_Load("images/selected.bmp", &width, &height);
        if (pixels == 0)
            return 0;
        rect.top = 0;
        rect.left = 0;
        rect.right = width;
        rect.bottom = height;
        ::operator delete(pixels);
        AdjustWindowRectEx(&rect, 0x80880000, 0, 0);
        width = rect.right - rect.left;
        height = rect.bottom - rect.top;
        hwnd = CreateWindowExA(0, g_launcher_class, "Arcturus", 0x90880000,
            (GetSystemMetrics(0x10) - width) / 2,
            (GetSystemMetrics(0x11) - height) / 2,
            width, height, 0, 0, instance, 0);
        SetForegroundWindow(hwnd);
        g_instance = instance;
        g_hwnd = hwnd;

        for (;;) {
            while (PeekMessageA(&message, 0, 0, 0, 0) == 0) {
                if (g_active == 0 || g_launcher_is_animating == 0)
                    break;
                InvalidateRect(hwnd, 0, 0);
                UpdateWindow(hwnd);
            }
            if (GetMessageA(&message, 0, 0, 0) == 0) {
#if !defined(ARC_RELEASE_E3)
                Pack_UnmountAll();
#endif
                return (int)message.wParam;
            }
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
fail:
    return -1;
}
#else

EXTERN_C int WINMAIN_STDCALL WinMain(HINSTANCE instance, HINSTANCE previous,
    char *command_line, int show)
{
    WNDCLASSA window_class;
    RECT rect;
    MSG message;
    char module_path[0x104];
    int height;
    int width;
    HWND hwnd;
    void *pixels;
    const char *suffix;
    register char *cmd; /* ebx, so the quoted copy is lea esi,[ebx+1] */

    (void)previous;
    (void)command_line;
    (void)show;

    if (FindWindowA(g_launcher_class, 0) != 0)
        goto fail;
    if (FindWindowA("GfxApp", "Arcturus") != 0)
        goto fail;

    if (Check_Install() != 0) {
        InstallPath_Read(g_install_dir, 0x104);
        SetCurrentDirectoryA(g_install_dir);
    }

    if (command_line_is_autorun() != 0 && Check_Install() != 0) {
        if (g_install_dir[0] == '\0' ||
            g_install_dir[strlen(g_install_dir) - 1] == '\\')
            suffix = "arcturus.exe";
        else
            suffix = "\\arcturus.exe";
        strcat(g_install_dir, suffix);
        WinExec(g_install_dir, 1);
    fail:
        return -1;
    }

    window_class.style = 0;
    window_class.lpfnWndProc = Launcher_WndProc;
    window_class.cbClsExtra = 0;
    window_class.cbWndExtra = 0;
    window_class.hInstance = instance;
    window_class.hIcon = LoadIconA(instance, (LPCSTR)0x65);
    window_class.hCursor = LoadCursorA(instance, (LPCSTR)0x66);
    window_class.hbrBackground = (HBRUSH)GetStockObject(4);
    window_class.lpszMenuName = 0;
    window_class.lpszClassName = g_launcher_class;

    cmd = GetCommandLineA();
    if (cmd[0] == '"') {
        memcpy(module_path, cmd + 1,
            (size_t)(strchr(cmd + 1, '"') - cmd - 1));
        module_path[strchr(cmd + 1, '"') - cmd - 1] = '\0';
    } else {
        sscanf(cmd, "%s", module_path);
    }
    Launcher_MountPack(module_path);
    /* Failure has to be the false side of this test. A goto to the
       return above is cloned into a second epilogue on this compiler. */
    if (RegisterClassA(&window_class) != 0) {
        pixels = Bmp_Load("images/selected.bmp", &width, &height);
        if (pixels == 0)
            return 0;
        rect.top = 0;
        rect.left = 0;
        rect.right = width;
        rect.bottom = height;
        /* operator delete here and for g_pixels below,
           as in the original; free is only reached through it. */
        ::operator delete(pixels);
        AdjustWindowRectEx(&rect, 0x80880000, 0, 0);
        width = rect.right - rect.left;
        height = rect.bottom - rect.top;
        hwnd = CreateWindowExA(0, g_launcher_class, "Arcturus", 0x90880000,
            (GetSystemMetrics(0x10) - width) / 2,
            (GetSystemMetrics(0x11) - height) / 2,
            width, height, 0, 0, instance, 0);
        SetForegroundWindow(hwnd);
        g_instance = instance;
        g_hwnd = hwnd;

        for (;;) {
            if (PeekMessageA(&message, 0, 0, 0, 0) != 0)
                goto got_message;
        check_flags:
            if (g_active == 0)
                goto got_message;
            if (g_launcher_is_animating == 0)
                goto got_message;
            InvalidateRect(hwnd, 0, 0);
            UpdateWindow(hwnd);
            if (PeekMessageA(&message, 0, 0, 0, 0) == 0)
                goto check_flags;
        got_message:
            if (GetMessageA(&message, 0, 0, 0) == 0)
                return (int)message.wParam;
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
    goto fail;
}
#endif

/*
 * Launcher window procedure. stdcall, ret 0x10.
 * C++ linkage, as winmain.c (compiled as C++) declares it. extern "C" would
 * drop the /GX frame: under /GX a C function is assumed not to throw, and
 * the original has the fs:[0] frame (7 bytes differ with it, 1260 without).
 *
 * The original frame is sub esp, 928h. This compiler emits 92Ch: the
 * create loop keeps both the index and a walking pointer. ebp is not a
 * frame pointer. States 0, 1,
 * and 2 guard the wallpaper, select, and unselect allocations. Every path
 * except a click that returns nonzero falls through to DefWindowProcA.
 * That click calls DestroyWindow and returns 0.
 *
 * Objects are stored in g_controls with no 32-slot test. Index 32 is
 * g_pixels, the off-screen buffer. Paint and destroy walk a byte
 * offset and stop at 0x80. The mouse walk uses an element index and
 * stops at 0x20. Paint calls blit with no null test. Destroy tests it.
 */

extern "C" {
extern int Ini_ReadLine(Stream *stream, char *dst, int cap); /* FUN_00402050 */
extern int Ini_SplitArgs(const char *line, const char *key, char *out); /* FUN_004020b0 */
extern unsigned long DxCheck(void); /* FUN_004012c0 */
extern int Html_HandlerExists(void); /* FUN_00401000 */
extern int Check_Install(void); /* FUN_004010c0 */
__declspec(dllimport) unsigned long __stdcall timeGetTime(void);
}
void close_stream(void *stream); /* FUN_004049a0 */

void *g_controls[0x20];          /* DAT_004143a8 */
unsigned char *g_pixels;        /* DAT_00414428 */
int g_ui_selected = -1;            /* DAT_0041121c */

static unsigned long g_paint_tick; /* DAT_00414264 */
static int g_line_bytes;     /* DAT_00414260 */
static int g_client_h;        /* DAT_0041436c */

struct UiBitmapInfo {
    unsigned long biSize;
    long biWidth;
    long biHeight;
    unsigned short biPlanes;
    unsigned short biBitCount;
    unsigned long biCompression;
    unsigned long biSizeImage;
    long biXPelsPerMeter;
    long biYPelsPerMeter;
    unsigned long biClrUsed;
    unsigned long biClrImportant;
};

static struct UiBitmapInfo g_dib_header;
#if defined(ARC_RELEASE_KOREAN)
long __stdcall Launcher_WndProc(HWND hwnd, unsigned int msg,
    unsigned int wp, long lp)
{
    int count;
    void *stream;
    int left;
    int top;
    int right;
    int bottom;
    char args[0xc0];
    PAINTSTRUCT paint;
    char line[0x800];

    (void)g_line_bytes;

    switch (msg) {
    case 0x0f: {
        unsigned long now;
        int delta;
        float dt;
        unsigned int offset;

        BeginPaint(hwnd, &paint);
        now = timeGetTime();
        delta = (int)(now - g_paint_tick);
        g_paint_tick = now;
        dt = (float)delta * 0.001f;
        g_launcher_is_animating = 0;
        for (offset = 0; g_controls[offset] != 0 && offset < 32; offset++) {
            if (((UiObj *)g_controls[offset])->Blit(g_pixels, g_line_bytes,
                    g_client_h, dt) != 0)
                g_launcher_is_animating = 1;
        }
        {
            int height;
            height = (int)(-g_dib_header.biHeight);
            SetDIBitsToDevice(paint.hdc, 0, 0, (DWORD)g_dib_header.biWidth,
                (DWORD)height, 0, height, (UINT)height, (UINT)height,
                g_pixels, (BITMAPINFO *)&g_dib_header, 0);
        }
        EndPaint(hwnd, &paint);
        break;
    }
    case 1:
        count = 0;
        stream = Stream_Open("launcher.ini", 0x8000);
        while (Ini_ReadLine((Stream *)stream, line, 0x800) != 0) {
            if (Ini_SplitArgs(line, "check", args) > 0) {
                int inverted;
                const char *text;

                inverted = args[0] == '!';
                text = args + inverted;
                if (strcmp(text, "dxver7") == 0) {
                    if ((DxCheck() < 0x700UL) == inverted)
                        continue;
                }
                if (strcmp(text, "html") == 0) {
                    if ((Html_HandlerExists() != 0) == inverted)
                        continue;
                }
                if (strcmp(text, "install") == 0) {
                    if ((Check_Install() != 0) == inverted)
                        continue;
                }
            }
            if (Ini_SplitArgs(line, "class", args) > 0) {
                if (strcmp(args, "wallpaper") == 0) {
                    WallpaperObj *obj;

                    obj = new WallpaperObj(args + 0x40);
                    g_controls[count] = obj;
                    count = count + 1;
                }
                if (strcmp(args, "select") == 0) {
                    ButtonObj *obj;

                    sscanf(args + 0x40, "%d %d %d %d", &left, &top, &right,
                        &bottom);
                    obj = new ButtonObj(left, top, right, bottom, args + 0x80, 1);
                    g_controls[count] = obj;
                    count = count + 1;
                }
                if (strcmp(args, "unselect") == 0) {
                    UnselObj *obj;
                    int u_left;
                    int u_top;
                    int u_right;
                    int u_bottom;

                    sscanf(args + 0x40, "%d %d %d %d", &u_left, &u_top,
                        &u_right, &u_bottom);
                    obj = new UnselObj(u_left, u_top, u_right, u_bottom);
                    g_controls[count] = obj;
                    count = count + 1;
                }
            }
        }
        g_controls[count] = 0;
        close_stream(stream);
        break;
    case 2: {
        unsigned int offset;

        PostQuitMessage(0);
        for (offset = 0; g_controls[offset] != 0 && offset < 32; offset++)
            delete (UiObj *)g_controls[offset];
        if (g_pixels != 0) {
            ::operator delete(g_pixels);
            g_pixels = 0;
        }
        break;
    }
    case 5: {
        unsigned long bits;
        int width;
        int height;
        unsigned char *pixels;

        bits = (unsigned long)lp;
        width = (int)(bits & 0xffff);
        g_dib_header.biSize = 0x28;
        height = (int)(bits >> 16);
        g_dib_header.biWidth = width;
        height = -height;
        g_dib_header.biHeight = height;
        width = (width * 3 + 3) & ~3;
        height = -height;
        g_dib_header.biPlanes = 1;
        g_dib_header.biCompression = 0;
        g_dib_header.biSizeImage = 0;
        g_dib_header.biClrUsed = 0;
        g_dib_header.biBitCount = 0x18;
        g_line_bytes = width;
        g_client_h = height;
        {
            unsigned int rows;
            unsigned int stride;

            if (g_pixels != 0) {
                ::operator delete(g_pixels);
                stride = (unsigned int)g_line_bytes;
                rows = (unsigned int)g_client_h;
            } else {
                stride = (unsigned int)width;
                rows = (unsigned int)height;
            }
            pixels = (unsigned char *)::operator new(rows * stride);
        }
        g_pixels = pixels;
        memset(pixels, 0,
            (unsigned int)g_line_bytes * (unsigned int)g_client_h);
        break;
    }
    case 0x1c:
        g_active = wp != 0;
        break;
    case 0x200: {
        unsigned long bits;
        int x;
        int y;
        unsigned int index;
        int hit;
        int cursor;

        bits = (unsigned long)lp;
        index = 0;
        x = (int)(bits & 0xffff);
        hit = -1;
        y = (int)(bits >> 16);
        for (index = 0; g_controls[index] != 0 && index < 32; index++) {
            if (((UiObj *)g_controls[index])->Hit(x, y) != 0)
                hit = (int)index;
        }
        if (hit == g_ui_selected)
            break;
        if (g_ui_selected >= 0 && hit < 0)
            cursor = 0x66;
        else
            cursor = 0x68;
        SetCursor(LoadCursorA((HINSTANCE)GetWindowLongA(hwnd, -6),
            (LPCSTR)cursor));
        if (g_ui_selected >= 0 && hit < 0)
            ReleaseCapture();
        if (hit >= 0 && g_ui_selected < 0)
            SetCapture(hwnd);
        g_ui_selected = hit;
        g_paint_tick = timeGetTime();
        InvalidateRect(hwnd, 0, 0);
        UpdateWindow(hwnd);
        break;
    }
    case 0x201:
        if (g_ui_selected >= 0) {
            UiObj *obj;

            obj = (UiObj *)g_controls[g_ui_selected];
            if (obj->Click() != 0) {
                DestroyWindow(hwnd);
                return 0;
            }
        }
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}
#else

long __stdcall Launcher_WndProc(HWND hwnd, unsigned int msg,
    unsigned int wp, long lp)
{
    int count;
    void *stream;
    int left;
    int top;
    int right;
    int bottom;
    int u_left;
    int u_top;
    int u_right;
    int u_bottom;
    char args[0xc0];
    PAINTSTRUCT paint;
    char line[0x800];

    /* No code: puts g_line_bytes ahead of g_client_h in this function's
       symbol order, so the case-5 memset size is mov ecx,[0041436C] /
       imul ecx,[00414260] as in retail (else the operands swap). */
    (void)g_line_bytes;

    switch (msg) {
    case 0x0f: {
        unsigned long now;
        int delta;
        float dt;
        unsigned int offset;

        BeginPaint(hwnd, &paint);
        now = timeGetTime();
        delta = (int)(now - g_paint_tick);
        g_paint_tick = now;
        dt = (float)delta * 0.001f;
        g_launcher_is_animating = 0;
        if (g_controls[0] != 0) {
            void *next;

            offset = 0;
paint_test:
            if (offset >= 0x80)
                goto paint_done;
            {
                UiObj *obj;
                int anim;

                obj = *(UiObj **)((unsigned char *)g_controls + offset);
                anim = obj->Blit(g_pixels, g_line_bytes,
                    g_client_h, dt);
                if (anim != 0)
                    g_launcher_is_animating = 1;
                next = *(void **)((unsigned char *)g_controls + offset + 4);
            }
            offset = offset + 4;
            if (next != 0)
                goto paint_test;
        }
paint_done:
        ;
        {
            int height;
            height = (int)(-g_dib_header.biHeight);
            SetDIBitsToDevice(paint.hdc, 0, 0, (DWORD)g_dib_header.biWidth,
                (DWORD)height, 0, height, (UINT)height, (UINT)height,
                g_pixels, (BITMAPINFO *)&g_dib_header, 0);
        }
        EndPaint(hwnd, &paint);
        break;
    }
    case 1:
        count = 0;
        stream = Stream_Open("launcher.ini", 0x8000);
        while (Ini_ReadLine((Stream *)stream, line, 0x800) != 0) {
            if (Ini_SplitArgs(line, "check", args) > 0) {
                int inverted;
                const char *text;

                inverted = args[0] == '!';
                text = args + inverted;
                if (strcmp(text, "dxver7") == 0) {
                    if ((DxCheck() < 0x700UL) == inverted)
                        continue;
                }
                if (strcmp(text, "html") == 0) {
                    if ((Html_HandlerExists() != 0) == inverted)
                        continue;
                }
                if (strcmp(text, "install") == 0) {
                    if ((Check_Install() != 0) == inverted)
                        continue;
                }
            }
            if (Ini_SplitArgs(line, "class", args) > 0) {
                /* strcmp is `repe cmpsb` with a count of strlen+1.
                   memcmp of an even count is `repe cmpsd` or `repe cmpsw`. */
                if (strcmp(args, "wallpaper") == 0) {
                    WallpaperObj *obj;

                    obj = new WallpaperObj(args + 0x40);
                    g_controls[count] = obj;
                    count = count + 1;
                }
                if (strcmp(args, "select") == 0) {
                    ButtonObj *obj;

                    sscanf(args + 0x40, "%d %d %d %d", &left, &top, &right,
                        &bottom);
                    obj = new ButtonObj(left, top, right, bottom, args + 0x80, 1);
                    g_controls[count] = obj;
                    count = count + 1;
                }
                if (strcmp(args, "unselect") == 0) {
                    UnselObj *obj;

                    sscanf(args + 0x40, "%d %d %d %d", &u_left, &u_top,
                        &u_right, &u_bottom);
                    obj = new UnselObj(u_left, u_top, u_right, u_bottom);
                    g_controls[count] = obj;
                    count = count + 1;
                }
            }
        }
        g_controls[count] = 0;
        close_stream(stream);
        break;
    case 2: {
        unsigned int offset;

        PostQuitMessage(0);
        if (g_controls[0] != 0) {
            void *next;

            offset = 0;
destroy_test:
            if (offset >= 0x80)
                goto destroy_done;
            {
                UiObj *obj;

                obj = *(UiObj **)((unsigned char *)g_controls + offset);
                if (obj != 0)
                    delete obj;
                next = *(void **)((unsigned char *)g_controls + offset + 4);
            }
            offset = offset + 4;
            if (next != 0)
                goto destroy_test;
        }
destroy_done:
        ;
        if (g_pixels != 0) {
            ::operator delete(g_pixels);
            g_pixels = 0;
        }
        break;
    }
    case 5: {
        unsigned long bits;
        int width;
        int height;
        unsigned char *pixels;

        bits = (unsigned long)lp;
        width = (int)(bits & 0xffff);
        g_dib_header.biSize = 0x28;
        height = (int)(bits >> 16);
        g_dib_header.biWidth = width;
        height = -height;
        g_dib_header.biHeight = height;
        width = (width * 3 + 3) & ~3;
        height = -height;
        g_dib_header.biPlanes = 1;
        g_dib_header.biCompression = 0;
        g_dib_header.biSizeImage = 0;
        g_dib_header.biClrUsed = 0;
        g_dib_header.biBitCount = 0x18;
        g_line_bytes = width;
        g_client_h = height;
        /* g_pixels is read again at the test rather than copied
           first; a local copy swaps esi and edx with the zero. */
        /* The null path keeps height in eax and the stride in ecx, so
           the je lands on imul. The free path reloads both between the
           call and add esp. A height reload after the if is on both paths. */
        {
            unsigned int rows;
            unsigned int stride;

            if (g_pixels != 0) {
                ::operator delete(g_pixels);
                stride = (unsigned int)g_line_bytes;
                rows = (unsigned int)g_client_h;
            } else {
                stride = (unsigned int)width;
                rows = (unsigned int)height;
            }
            pixels = (unsigned char *)::operator new(rows * stride);
        }
        g_pixels = pixels;
        memset(pixels, 0,
            (unsigned int)g_line_bytes * (unsigned int)g_client_h);
        break;
    }
    case 0x1c:
        g_active = wp != 0;
        break;
    case 0x200: {
        unsigned long bits;
        int x;
        int y;
        unsigned int index;
        int hit;
        int cursor;

        bits = (unsigned long)lp;
        index = 0;
        x = (int)(bits & 0xffff);
        hit = -1;
        y = (int)(bits >> 16);
        if (g_controls[index] != 0) {
            void *next;

mouse_test:
            if (index >= 0x20)
                goto mouse_done;
            {
                UiObj *obj;

                obj = (UiObj *)g_controls[index];
                if (obj->Hit(x, y) != 0)
                    hit = (int)index;
                next = g_controls[index + 1];
            }
            index = index + 1;
            if (next != 0)
                goto mouse_test;
        }
mouse_done:
        if (hit == g_ui_selected)
            break;
        if (g_ui_selected >= 0 && hit < 0)
            cursor = 0x66;
        else
            cursor = 0x68;
        SetCursor(LoadCursorA((HINSTANCE)GetWindowLongA(hwnd, -6),
            (LPCSTR)cursor));
        if (g_ui_selected >= 0 && hit < 0)
            ReleaseCapture();
        if (hit >= 0 && g_ui_selected < 0)
            SetCapture(hwnd);
        g_ui_selected = hit;
        g_paint_tick = timeGetTime();
        InvalidateRect(hwnd, 0, 0);
        UpdateWindow(hwnd);
        break;
    }
    case 0x201:
        if (g_ui_selected >= 0) {
            UiObj *obj;

            obj = (UiObj *)g_controls[g_ui_selected];
            if (obj->Click() != 0) {
                DestroyWindow(hwnd);
                return 0;
            }
        }
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}
#endif

#if defined(ARC_RELEASE_ROTP)
extern "C" {
#include "ini_line.c"
}
#endif

inline UnselObj::UnselObj(long a_left, long a_top, long a_right,
    long a_bottom)
    : ButtonObj(a_left, a_top, a_right, a_bottom, "", 0)
{
}
