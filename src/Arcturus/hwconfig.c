#include "hwconfig.h"
#include "bmp.h"
#include "dx_enum.h"
#include "settings.h"
#include "videomode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <new.h>
#pragma warning(disable: 4234)

typedef BOOL (FAR PASCAL *LPDDENUMCALLBACKEXA)(
    GUID FAR *lpGUID,
    LPSTR lpDriverDescription,
    LPSTR lpDriverName,
    LPVOID lpContext,
    void *hm);

extern "C" HRESULT WINAPI DirectDrawEnumerateExA(
    LPDDENUMCALLBACKEXA lpCallback,
    LPVOID lpContext,
    DWORD dwFlags);

/*
 * hwconfig.c - the launcher's Hardware Config dialog: the 3D device and
 * video mode lists, the rendering options, and the DirectDraw/Direct3D
 * enumeration that fills the lists.
 *
 * The code uses raw message and control numbers:
 *   0x110 WM_INITDIALOG, 0x111 WM_COMMAND, 0x4e WM_NOTIFY, 0x2b WM_DRAWITEM
 *   1000   device combo            0x3f4  wFogRender
 *   0x3e9  mode combo              0x3f5  TexelShift
 *   0x3f2  Filtering               0x3f7  zBufferSort
 *   0x3f3  SprFiltering            0x3f9  detail trackbar
 *   0x3fa  Default button          0x3fe  preview (owner-drawn)
 *   1 / 2  OK / Cancel
 *
 * BM_GETCHECK is 0xf0, BM_SETCHECK is 0xf1. The combo messages are
 * CB_ADDSTRING 0x143, CB_GETCURSEL 0x147, CB_GETLBTEXT 0x148,
 * CB_INSERTSTRING 0x14a, CB_RESETCONTENT 0x14b, CB_FINDSTRING 0x14c,
 * CB_SELECTSTRING 0x14d, CB_SETCURSEL 0x14e, CB_SETLOCALE 0x159. The
 * trackbar messages are TBM_GETPOS 0x400, TBM_SETPOS 0x405 and
 * TBM_SETRANGE 0x406; 0x50000 is MAKELONG(0, 5).
 */

static Settings g_settings;

/* The last device-combo selection, or -1 to force a refresh. Initialised,
   because the original keeps it in .data next to g_preview_names. */
static long g_device_sel = -1;

/* The four preview pictures, one per Filtering / SprFiltering pair. */
static unsigned char *g_previews[4];
static int g_preview_w;
static int g_dlg_preview_cy;

struct PreviewInfo {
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

static struct PreviewInfo g_preview_header;

static const char *g_preview_names[4] = {
    "images/t0s0.bmp",
    "images/t0s1.bmp",
    "images/t1s0.bmp",
    "images/t1s1.bmp"
};

/* Defined in winmain.c. */
extern HWND g_hwnd;
extern HINSTANCE g_instance;

void HwConfig_Open(void)
{
    DialogBoxParamA(g_instance, (LPCSTR)0x67, g_hwnd,
        (DLGPROC)HwConfig_DlgProc, 0);
}

/* Defined after HwConfig_DlgProc, to keep the original function order. */
void Device_Enumerate(void);
void VideoModes_Free(void);

/* The detail trackbar position comes from a table indexed by the three
   detail flags. The table is a stack temporary in the original, and slot 8
   is never read. */
void Settings_PushControls(HWND hwnd, Settings *self)
{
    int detail_pos[9];
    int index;

    detail_pos[1] = 3;
    detail_pos[2] = 3;
    detail_pos[3] = 3;
    detail_pos[4] = 3;
    detail_pos[7] = 3;
    detail_pos[8] = 3;
    /* These three stores come last to match the original's instruction
       order. */
    detail_pos[0] = 5;
    detail_pos[5] = 1;
    detail_pos[6] = 0;
    index = (self->SingleDecal != 0)
        | (self->isLowResSprite ? 2 : 0)
        | (self->isLowResTexture ? 4 : 0);
    SendDlgItemMessageA(hwnd, 0x3f9, 0x406, 1, 0x50000);
    SendDlgItemMessageA(hwnd, 0x3f9, 0x405, 1, detail_pos[index]);
    SendDlgItemMessageA(hwnd, 0x3f2, 0xf1, self->Filtering, 0);
    SendDlgItemMessageA(hwnd, 0x3f3, 0xf1, self->SprFiltering, 0);
    SendDlgItemMessageA(hwnd, 0x3f7, 0xf1, self->zBufferSort, 0);
    SendDlgItemMessageA(hwnd, 0x3f4, 0xf1, self->wFogRender, 0);
    SendDlgItemMessageA(hwnd, 0x3f5, 0xf1, self->TexelShift, 0);
}
#if defined(ARC_RELEASE_KOREAN) && !defined(ARC_RELEASE_E3)
EXTERN_C int _access(const char *path, int mode);

static char g_dxdiag_path[0x80];

char *DxDiag_Path(void)
{
    GetSystemDirectoryA(g_dxdiag_path, 0x80);
    if (strlen(g_dxdiag_path) != 0 &&
        g_dxdiag_path[strlen(g_dxdiag_path) - 1] != '\\')
        strcat(g_dxdiag_path, "\\");
    strcat(g_dxdiag_path, "dxdiag.exe");
    if (_access(g_dxdiag_path, 0) == 0)
        return g_dxdiag_path;
    return 0;
}

#endif

#if defined(ARC_RELEASE_KOREAN)
extern "C" int HWCONFIG_STDCALL HwConfig_DlgProc(void *hwnd_arg,
    unsigned int msg, unsigned long wp, long lp)
{
    char device_name[0x80];
    char mode_text[0x80];
    int detail[6];
    char mark;
    HWND hwnd;
    struct VideoMode *mode;
    struct NameNode *driver;
    LRESULT sel;
    LRESULT found;
    int id;
    int off;
    unsigned long packed;
    char *tl;

    switch (msg) {
    case 0x110:
        hwnd = (HWND)hwnd_arg;
#if !defined(ARC_RELEASE_E3)
        if (DxDiag_Path() == 0)
            SendDlgItemMessageA(hwnd, 3, WM_CLOSE, 0, 0);
#endif
        g_device_sel = -1;
        g_settings.Reset();
        g_settings.Load(
            "HKEY_LOCAL_MACHINE\\Software\\ProjectArcturus\\Arcturus");
        if (g_modes == 0)
            Device_Enumerate();
        Settings_PushControls(hwnd, &g_settings);
        for (mode = g_modes; mode != 0; mode = mode->next) {
            found = SendDlgItemMessageA(hwnd, 1000, 0x14c, (WPARAM)-1,
                (LPARAM)mode->name);
            if (found == -1) {
                SendDlgItemMessageA(hwnd, 1000, 0x143, 0,
                    (LPARAM)mode->name);
            }
        }
        SendDlgItemMessageA(hwnd, 1000, 0x14e, 0, 0);
        SendDlgItemMessageA(hwnd, 1000, 0x14d, (WPARAM)-1,
            (LPARAM)g_settings.deviceName);
        SendMessageA(hwnd, 0x111, 1000, 0);
        if (g_settings.isFullScreenMode == 0) {
            SendDlgItemMessageA(hwnd, 0x3e9, 0x14d, (WPARAM)-1,
                (LPARAM)"Window Mode");
        } else {
            sprintf(mode_text, "%d x %d x %d",
                (int)g_settings.Width,
                (int)g_settings.Height,
                (int)g_settings.BitPerPixel);
            SendDlgItemMessageA(hwnd, 0x3e9, 0x14d, (WPARAM)-1,
                (LPARAM)mode_text);
        }
        for (off = 0; off < 0x10; off += 4) {
            *(unsigned char **)((char *)g_previews + off) =
                (unsigned char *)Bmp_Load(
                    *(const char **)((char *)g_preview_names + off),
                    &g_preview_w, &g_dlg_preview_cy);
        }
        g_preview_header.biCompression = 0;
        g_preview_header.biSizeImage = 0;
        g_preview_header.biClrUsed = 0;
        g_preview_header.biSize = 0x28;
        g_preview_header.biPlanes = 1;
        g_preview_header.biBitCount = 0x18;
        g_preview_header.biWidth = g_preview_w;
        g_preview_header.biHeight = -g_dlg_preview_cy;
        goto ret1;

    case 0x2b:
        if (wp == 0x3fe) {
            int index;
            long height;
            HDC hdc;

            hwnd = (HWND)hwnd_arg;
            index = SendDlgItemMessageA(hwnd, 0x3f2, 0xf0, 0, 0) ? 2 : 0;
            index |= SendDlgItemMessageA(hwnd, 0x3f3, 0xf0, 0, 0) ? 1 : 0;
            height = -g_preview_header.biHeight;
            hdc = *(HDC *)((char *)lp + 0x18);
            SetDIBitsToDevice(hdc, 0, 0,
                (DWORD)g_preview_header.biWidth, (DWORD)height,
                0, (int)height, (UINT)height, (UINT)height,
                g_previews[index], (BITMAPINFO *)&g_preview_header, 0);
        }
    default:
        return 0;

    case 0x4e:
        hwnd = (HWND)hwnd_arg;
        if (*(int *)((char *)lp + 4) != 0x3f9 ||
            *(int *)((char *)lp + 8) != -16)
            goto ret1;
        sel = SendDlgItemMessageA(hwnd, 0x3f9, 0x400, 0, 0);
        if (sel != 2 && sel != 4)
            goto ret1;
        SendDlgItemMessageA(hwnd, 0x3f9, 0x405, 1, sel + 1);
        return 1;

    case 0x111:
        hwnd = (HWND)hwnd_arg;
        id = (int)(wp & 0xffff);
        switch (id) {
        case 1:
            goto ok_button;
        case 2:
            VideoModes_Free();
            EndDialog(hwnd, 0);
            return 1;
#if !defined(ARC_RELEASE_E3)
        case 3:
            WinExec(DxDiag_Path(), SW_SHOWNORMAL);
            return 1;
#endif
        case 1000:
            goto device_change;
        case 0x3fa:
            g_device_sel = -1;
            g_settings.Reset();
            Settings_PushControls(hwnd, &g_settings);
            SendMessageA(hwnd, 0x111, 1000, 0);
            return 1;
        case 0x3f2:
        case 0x3f3:
            InvalidateRect(hwnd, 0, 1);
            break;
        }
ret1:
        return 1;

ok_button:
        sel = SendDlgItemMessageA(hwnd, 1000, 0x147, 0, 0);
        SendDlgItemMessageA(hwnd, 1000, 0x148, (WPARAM)sel,
            (LPARAM)device_name);
        sel = SendDlgItemMessageA(hwnd, 0x3e9, 0x147, 0, 0);
        SendDlgItemMessageA(hwnd, 0x3e9, 0x148, (WPARAM)sel,
            (LPARAM)mode_text);
        mode = g_modes;
        if (g_modes != 0)
        for (; mode != 0; mode = mode->next) {
            if (strcmp(mode->name, device_name) != 0)
                continue;
            if (strcmp(mode->mode, mode_text) != 0)
                continue;
            if (strstr(mode->description, "T&L") != 0)
                continue;
            memcpy(g_settings.guidDevice, mode->guidDevice, 16);
            memcpy(g_settings.guidDriver, mode->guidDriver, 16);
            /* BUG-LNCH-002: deviceName holds 0x28 bytes. */
            strncpy(g_settings.deviceName, mode->name, 0x27);
            g_settings.deviceName[0x27] = 0;
            if (strstr(mode_text, "ode") != 0) {
                g_settings.isFullScreenMode = 0;
                g_settings.Width = 0x280;
                g_settings.Height = 0x1e0;
                g_settings.BitPerPixel = 0x10;
            } else {
                g_settings.isFullScreenMode = 1;
                sscanf(mode_text, "%d %c %d %c %d",
                    (int *)&g_settings.Width, &mark,
                    (int *)&g_settings.Height, &mark,
                    (int *)&g_settings.BitPerPixel);
            }
        }
        g_settings.Filtering = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f2, 0xf0, 0, 0);
        g_settings.SprFiltering = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f3, 0xf0, 0, 0);
        g_settings.zBufferSort = (unsigned long)(
            SendDlgItemMessageA(hwnd, 0x3f7, 0xf0, 0, 0) == 0);
        g_settings.wFogRender = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f4, 0xf0, 0, 0);
        g_settings.TexelShift = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f5, 0xf0, 0, 0);
        sel = SendDlgItemMessageA(hwnd, 0x3f9, 0x400, 0, 0);
        {
            int *row;

            row = detail;
            row[0] = 6;
            row[1] = 5;
            row[2] = 0;
            row[3] = 4;
            row[4] = 0;
            row[5] = 0;
            packed = (unsigned long)row[sel];
        }
        g_settings.SingleDecal = packed & 1;
        g_settings.isLowResTexture = (packed >> 2) & 1;
        g_settings.isLowResSprite = (packed >> 1) & 1;
        g_settings.Save(
            "HKEY_LOCAL_MACHINE\\Software\\ProjectArcturus\\Arcturus");
        VideoModes_Free();
        EndDialog(hwnd, 1);
        return 1;

device_change:
        sel = SendDlgItemMessageA(hwnd, 1000, 0x147, 0, 0);
        if (g_device_sel == (long)sel)
            goto ret1;
        g_device_sel = (long)sel;
        SendDlgItemMessageA(hwnd, 1000, 0x148, (WPARAM)sel,
            (LPARAM)mode_text);
        SendDlgItemMessageA(hwnd, 0x3e9, 0x14b, 0, 0);
        driver = g_driver_list;
        if (g_driver_list != 0)
            for (; driver != 0; driver = driver->next)
                if (strcmp(driver->name, mode_text) == 0)
                    break;
        SendDlgItemMessageA(hwnd, 0x3f7, 0xf1, (WPARAM)(driver != 0), 0);
        mode = g_modes;
        if (g_modes != 0)
        for (; mode != 0; mode = mode->next) {
            if (strcmp(mode->name, mode_text) != 0)
                continue;
            tl = strstr(mode->description, "T&L");
            if (tl != 0)
                continue;
            SendDlgItemMessageA(hwnd, 0x3e9, 0x14a, (WPARAM)tl,
                (LPARAM)mode->mode);
        }
        found = SendDlgItemMessageA(hwnd, 0x3e9, 0x14c, (WPARAM)-1,
            (LPARAM)"640 x 480 x 16");
        found = found < 0 ? 0 : found;
        SendDlgItemMessageA(hwnd, 0x3e9, 0x14e, (WPARAM)found, 0);
        return 1;
    }
}
#else

/* WM_DRAWITEM falls through into the default return 0. The handlers are
   written inline because this compiler (/Ob1) would not inline them from
   separate static functions. */
extern "C" int HWCONFIG_STDCALL HwConfig_DlgProc(void *hwnd_arg,
    unsigned int msg, unsigned long wp, long lp)
{
    char device_name[0x80];
    char mode_text[0x80];
    int detail[6];
    char mark;
    HWND hwnd;
    struct VideoMode *mode;
    struct NameNode *driver;
    LRESULT sel;
    LRESULT found;
    int id;
    int off;
    unsigned long packed;
    char *src;
    char *dst;
    char ch;
    char *tl;

    switch (msg) {
    case 0x110:
        hwnd = (HWND)hwnd_arg;
        g_device_sel = -1;
        g_settings.Reset();
        g_settings.Load(
            "HKEY_LOCAL_MACHINE\\Software\\ProjectArcturus\\Arcturus");
        if (g_modes == 0)
            Device_Enumerate();
        Settings_PushControls(hwnd, &g_settings);
        SendDlgItemMessageA(hwnd, 1000, 0x159, 0x400, 0);
        for (mode = g_modes; mode != 0; mode = mode->next) {
            found = SendDlgItemMessageA(hwnd, 1000, 0x14c, (WPARAM)-1,
                (LPARAM)mode->name);
            if (found == -1) {
                SendDlgItemMessageA(hwnd, 1000, 0x143, 0,
                    (LPARAM)mode->name);
            }
        }
        SendDlgItemMessageA(hwnd, 1000, 0x14e, 0, 0);
        SendDlgItemMessageA(hwnd, 1000, 0x14d, (WPARAM)-1,
            (LPARAM)g_settings.deviceName);
        SendMessageA(hwnd, 0x111, 1000, 0);
        if (g_settings.isFullScreenMode == 0) {
            SendDlgItemMessageA(hwnd, 0x3e9, 0x14d, (WPARAM)-1,
                (LPARAM)"Window Mode");
        } else {
            sprintf(mode_text, "%d x %d x %d",
                (int)g_settings.Width,
                (int)g_settings.Height,
                (int)g_settings.BitPerPixel);
            SendDlgItemMessageA(hwnd, 0x3e9, 0x14d, (WPARAM)-1,
                (LPARAM)mode_text);
        }
        for (off = 0; off < 0x10; off += 4) {
            *(unsigned char **)((char *)g_previews + off) =
                (unsigned char *)Bmp_Load(
                    *(const char **)((char *)g_preview_names + off),
                    &g_preview_w, &g_dlg_preview_cy);
        }
        g_preview_header.biCompression = 0;
        g_preview_header.biSizeImage = 0;
        g_preview_header.biClrUsed = 0;
        g_preview_header.biSize = 0x28;
        /* The case ends with goto ret1, not its own return: a separate
           return reorders these stores. */
        g_preview_header.biPlanes = 1;
        g_preview_header.biBitCount = 0x18;
        g_preview_header.biWidth = g_preview_w;
        g_preview_header.biHeight = -g_dlg_preview_cy;
        goto ret1;

    case 0x2b:
        if (wp == 0x3fe) {
            int index;
            long height;
            HDC hdc;

            hwnd = (HWND)hwnd_arg;
            index = SendDlgItemMessageA(hwnd, 0x3f2, 0xf0, 0, 0) ? 2 : 0;
            index |= SendDlgItemMessageA(hwnd, 0x3f3, 0xf0, 0, 0) ? 1 : 0;
            height = -g_preview_header.biHeight;
            hdc = *(HDC *)((char *)lp + 0x18);
            SetDIBitsToDevice(hdc, 0, 0,
                (DWORD)g_preview_header.biWidth, (DWORD)height,
                0, (int)height, (UINT)height, (UINT)height,
                g_previews[index], (BITMAPINFO *)&g_preview_header, 0);
        }
    default:
        return 0;

    case 0x4e:
        hwnd = (HWND)hwnd_arg;
        /* NM_RELEASEDCAPTURE (-16) from the trackbar: positions 2 and 4
           snap to the next one. */
        if (*(int *)((char *)lp + 4) != 0x3f9 ||
            *(int *)((char *)lp + 8) != -16)
            goto ret1;
        sel = SendDlgItemMessageA(hwnd, 0x3f9, 0x400, 0, 0);
        if (sel != 2 && sel != 4)
            goto ret1;
        SendDlgItemMessageA(hwnd, 0x3f9, 0x405, 1, sel + 1);
        return 1;

    case 0x111:
        hwnd = (HWND)hwnd_arg;
        id = (int)(wp & 0xffff);
        if (id <= 1000) {
            if (id != 1000) {
                if (--id != 0) {
                    id = id - 1;
                    if (id != 0)
                        goto ret1;
                    VideoModes_Free();
                    /* id is 0 here (Cancel). Passing it instead of a
                       literal 0 matches the original's code. */
                    EndDialog(hwnd, id);
                    return 1;
                }
                goto ok_button;
            }
            goto device_change;
        }
        if (id < 0x3f2)
            goto ret1;
        if (id > 0x3f3)
            goto check_fa;
        InvalidateRect(hwnd, 0, 1);
ret1:
        return 1;
check_fa:
        if (id != 0x3fa)
            goto ret1;
        g_device_sel = -1;
        g_settings.Reset();
        Settings_PushControls(hwnd, &g_settings);
        SendMessageA(hwnd, 0x111, 1000, 0);
        return 1;

ok_button:
        sel = SendDlgItemMessageA(hwnd, 1000, 0x147, 0, 0);
        SendDlgItemMessageA(hwnd, 1000, 0x148, (WPARAM)sel,
            (LPARAM)device_name);
        sel = SendDlgItemMessageA(hwnd, 0x3e9, 0x147, 0, 0);
        SendDlgItemMessageA(hwnd, 0x3e9, 0x148, (WPARAM)sel,
            (LPARAM)mode_text);
        /* The separate test of the global before the loop matches the
           original's code (also in the two loops below). */
        mode = g_modes;
        if (g_modes != 0)
        for (; mode != 0; mode = mode->next) {
            if (strcmp(mode->name, device_name) != 0)
                continue;
            if (strcmp(mode->mode, mode_text) != 0)
                continue;
            if (strstr(mode->description, "T&L") != 0)
                continue;
            memcpy(g_settings.guidDevice, mode->guidDevice, 16);
            memcpy(g_settings.guidDriver, mode->guidDriver, 16);
            src = mode->name;
            dst = g_settings.deviceName;
            do {
                ch = *src;
                src++;
                /* BUG-LNCH-002: stop at the end of deviceName. */
                if (dst == g_settings.deviceName + 0x27)
                    ch = 0;
                *dst = ch;
                dst++;
            } while (ch != 0);
            /* "ode" matches "Window Mode". */
            if (strstr(mode_text, "ode") != 0) {
                g_settings.isFullScreenMode = 0;
                g_settings.Width = 0x280;
                g_settings.Height = 0x1e0;
                g_settings.BitPerPixel = 0x10;
            } else {
                g_settings.isFullScreenMode = 1;
                sscanf(mode_text, "%d %c %d %c %d",
                    (int *)&g_settings.Width, &mark,
                    (int *)&g_settings.Height, &mark,
                    (int *)&g_settings.BitPerPixel);
            }
        }
        g_settings.Filtering = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f2, 0xf0, 0, 0);
        g_settings.SprFiltering = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f3, 0xf0, 0, 0);
        /* Stored inverted: a checked box saves 0. The box itself is set
           from g_driver_list on every device change, which also runs when
           the dialog opens, so the saved value is never shown. */
        g_settings.zBufferSort = (unsigned long)(
            SendDlgItemMessageA(hwnd, 0x3f7, 0xf0, 0, 0) == 0);
        g_settings.wFogRender = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f4, 0xf0, 0, 0);
        g_settings.TexelShift = (unsigned long)SendDlgItemMessageA(
            hwnd, 0x3f5, 0xf0, 0, 0);
        sel = SendDlgItemMessageA(hwnd, 0x3f9, 0x400, 0, 0);
        /* The stores go through `row` to match the original's
           instruction order. */
        {
            int *row;

            row = detail;
            row[0] = 6;
            row[1] = 5;
            row[2] = 0;
            row[3] = 4;
            row[4] = 0;
            row[5] = 0;
            packed = (unsigned long)row[sel];
        }
        /* This store order matches the original's register use. */
        g_settings.SingleDecal = packed & 1;
        g_settings.isLowResTexture = (packed >> 2) & 1;
        g_settings.isLowResSprite = (packed >> 1) & 1;
        g_settings.Save(
            "HKEY_LOCAL_MACHINE\\Software\\ProjectArcturus\\Arcturus");
        VideoModes_Free();
        EndDialog(hwnd, 1);
        return 1;

device_change:
        sel = SendDlgItemMessageA(hwnd, 1000, 0x147, 0, 0);
        if (g_device_sel == (long)sel)
            goto ret1;
        g_device_sel = (long)sel;
        SendDlgItemMessageA(hwnd, 1000, 0x148, (WPARAM)sel,
            (LPARAM)mode_text);
        SendDlgItemMessageA(hwnd, 0x3e9, 0x14b, 0, 0);
        driver = g_driver_list;
        if (g_driver_list != 0)
            for (; driver != 0; driver = driver->next)
                if (strcmp(driver->name, mode_text) == 0)
                    break;
        SendDlgItemMessageA(hwnd, 0x3f7, 0xf1, (WPARAM)(driver != 0), 0);
        mode = g_modes;
        if (g_modes != 0)
        for (; mode != 0; mode = mode->next) {
            if (strcmp(mode->name, mode_text) != 0)
                continue;
            tl = strstr(mode->description, "T&L");
            if (tl != 0)
                continue;
            SendDlgItemMessageA(hwnd, 0x3e9, 0x14a, (WPARAM)tl,
                (LPARAM)mode->mode);
        }
        found = SendDlgItemMessageA(hwnd, 0x3e9, 0x14c, (WPARAM)-1,
            (LPARAM)"640 x 480 x 16");
        found = found < 0 ? 0 : found;
        SendDlgItemMessageA(hwnd, 0x3e9, 0x14e, (WPARAM)found, 0);
        return 1;
    }
}
#endif

/* Hand-written copy loops: strcpy would compile to rep movs here. */

struct VideoMode *g_modes;
#if defined(ARC_RELEASE_KOREAN)
void VideoMode_Add(const char *name, const unsigned char *guid_driver,
    const char *description, const unsigned char *guid_device,
    const char *mode)
{
    struct VideoMode *node;

    node = (struct VideoMode *)operator new(0x30);
    node->name = (char *)operator new(strlen(name) + 1);
    strcpy(node->name, name);
    node->description = (char *)operator new(strlen(description) + 1);
    strcpy(node->description, description);
    node->mode = (char *)operator new(strlen(mode) + 1);
    strcpy(node->mode, mode);
    memcpy(node->guidDevice, guid_device, 16);
    if (guid_driver != 0)
        memcpy(node->guidDriver, guid_driver, 16);
    else
        memset(node->guidDriver, 0, 16);
    node->next = g_modes;
    g_modes = node;
}
#else

void VideoMode_Add(const char *name, const unsigned char *guid_driver,
    const char *description, const unsigned char *guid_device,
    const char *mode)
{
    struct VideoMode *node;
    const char *src;
    char *dst;
    char *out;
    char ch;

    node = (struct VideoMode *)operator new(0x30);

    out = (char *)operator new(strlen(name) + 1);
    node->name = out;
    src = name;
    dst = out;
    do {
        ch = *src;
        src++;
        *dst = ch;
        dst++;
    } while (ch != 0);

    out = (char *)operator new(strlen(description) + 1);
    node->description = out;
    src = description;
    dst = out;
    do {
        ch = *src;
        src++;
        *dst = ch;
        dst++;
    } while (ch != 0);

    out = (char *)operator new(strlen(mode) + 1);
    node->mode = out;
    src = mode;
    dst = out;
    do {
        ch = *src;
        src++;
        *dst = ch;
        dst++;
    } while (ch != 0);

    memcpy(node->guidDevice, guid_device, 16);
    if (guid_driver != 0) {
        memcpy(node->guidDriver, guid_driver, 16);
        node->next = g_modes;
        g_modes = node;
        return;
    }
    memset(node->guidDriver, 0, 16);
    node->next = g_modes;
    g_modes = node;
}
#endif

/* Not exact with compiler build 8168, which stores the zeroed next
   pointer on the loop exit and duplicates the empty-list epilogue. The
   original has a single store of 0. */
void VideoModes_Free(void)
{
    struct VideoMode *mode;
    struct VideoMode *next;

    /* operator delete, not free, as in the original. */
    mode = g_modes;
    while (mode != 0) {
        next = mode->next;
        ::operator delete(mode->name);
        ::operator delete(mode->description);
        ::operator delete(mode->mode);
        ::operator delete(mode);
        mode = next;
    }
    g_modes = 0;
}

/* 7 is the three DDENUM flags: attached and detached secondary devices,
   and non-display devices. */
void Device_Enumerate(void)
{
    DirectDrawEnumerateExA((LPDDENUMCALLBACKEXA)Device_EnumEx, 0, 7);
}

#ifndef EXTERN_C
#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C extern
#endif
#endif
#pragma warning(disable: 4234)
/*
 * The DirectDrawEnumerateExA callback: creates each DirectDraw driver,
 * queries IDirect3D7 and enumerates its 3D devices with
 * Device_EnumDevices. Returns 1 (continue) either way.
 */

#if defined(_MSC_VER)
#define DXENUM_WINAPI __stdcall
#elif defined(__GNUC__) && defined(__i386__)
#define DXENUM_WINAPI __attribute__((stdcall))
#else
#define DXENUM_WINAPI
#endif

struct DxGuid {
    unsigned long data1;
    unsigned short data2;
    unsigned short data3;
    unsigned char data4[8];
};

/* From dxguid.lib. */
EXTERN_C const struct DxGuid IID_IDirectDraw7;
EXTERN_C const struct DxGuid IID_IDirect3D7;

typedef int (DXENUM_WINAPI *DxCreateExFn)(void *guid, void **out,
    const struct DxGuid *iid, void *unknown);
typedef int (DXENUM_WINAPI *DxQueryFn)(void *self, const struct DxGuid *iid,
    void **out);
typedef unsigned long (DXENUM_WINAPI *DxReleaseFn)(void *self);
typedef int (DXENUM_WINAPI *DxEnumDevicesCb)(char *description, char *name,
    void *desc, void *context);
typedef int (DXENUM_WINAPI *DxEnumDevicesFn)(void *self, DxEnumDevicesCb callback,
    void *context);

EXTERN_C int DXENUM_WINAPI DirectDrawCreateEx(void *guid, void **out,
    const struct DxGuid *iid, void *unknown);

/* The driver guid being enumerated (a pointer, not a copy). */
void *g_enum_guid;
/* Its description string. */
char *g_enum_description;

/* QueryInterface writes the IDirect3D7 pointer over the `guid` parameter,
   as in the original; `saved` keeps the guid. */
int DXENUM_STDCALL Device_EnumEx(void *guid, char *description,
    char *driver_name, void *context, void *monitor)
{
    void *dd;
    register void *saved;

    (void)driver_name;
    (void)context;
    (void)monitor;

    saved = guid;
    if (DirectDrawCreateEx(saved, &dd, &IID_IDirectDraw7, 0) != 0)
        return 1;

    if (((DxQueryFn)(*(void ***)dd)[0])(dd, &IID_IDirect3D7, &guid) == 0) {
        g_enum_guid = saved;
        g_enum_description = description;
        ((DxEnumDevicesFn)(*(void ***)guid)[3])(guid, Device_EnumDevices, saved);
        ((DxReleaseFn)(*(void ***)guid)[2])(guid);
    }
    ((DxReleaseFn)(*(void ***)dd)[2])(dd);
    return 1;
}

#ifndef EXTERN_C
#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C extern
#endif
#endif
#pragma warning(disable: 4234)
/*
 * The IDirect3D7::EnumDevices callback. Keeps only devices with
 * D3DDEVCAPS_HWRASTERIZATION (0x80000 in dwDevCaps), and for each:
 *
 * - FOGTABLE (0x100) or FOGVERTEX (0x80) in triCaps.dwRasterCaps (+0x44)
 *   puts the description on g_fog_names, which nothing reads.
 * - triCaps.dwAlphaCmpCaps (+0x54) other than exactly 0x80 or exactly 0x01
 *   puts it on g_driver_list, which sets the zBufferSort checkbox.
 * - "Window Mode" is added when dwCaps2 has DDCAPS2_CANRENDERWINDOWED
 *   (0x80000), the desktop is 16-bit, and dwDeviceRenderBitDepth (+0x74)
 *   has DDBD_16 (0x400).
 *
 * Display_EnumModes then adds the 16-bit modes of at least 640 x 480. The
 * results of GetDisplayMode and GetCaps are not checked.
 */

#if defined(_MSC_VER)
#define DXDEV_WINAPI __stdcall
#elif defined(__GNUC__) && defined(__i386__)
#define DXDEV_WINAPI __attribute__((stdcall))
#else
#define DXDEV_WINAPI
#endif

EXTERN_C const struct DxGuid IID_IDirectDraw7;

EXTERN_C int DXDEV_WINAPI DirectDrawCreateEx(void *guid, void **out,
    const struct DxGuid *iid, void *unknown);

typedef int (DXDEV_WINAPI *DxGetDisplayModeFn)(void *self, void *desc);
typedef int (DXDEV_WINAPI *DxGetCapsFn)(void *self, void *driver, void *hel);
typedef int (DXDEV_WINAPI *DxEnumModesCb)(void *surface, void *context);
typedef int (DXDEV_WINAPI *DxEnumModesFn)(void *self, unsigned long flags,
    void *desc, void *context, DxEnumModesCb callback);
typedef unsigned long (DXDEV_WINAPI *DxReleaseFn)(void *self);

/* Read by the device-change handler to set the zBufferSort checkbox. */
struct NameNode *g_driver_list;

/* Written, but nothing reads it. */
static struct NameNode *g_fog_names;

/* The device name from the EnumDevices callback. */
static char *g_enum_name;

/* Points at D3DDEVICEDESC7.deviceGUID (+0xc4), not a copy. */
static unsigned char *g_want_guid;

/* Defined after Device_EnumDevices, to keep the original function order. */
int DXDEV_WINAPI Display_EnumModes(void *surface, void *context);
#if defined(ARC_RELEASE_KOREAN)
int DXENUM_STDCALL Device_EnumDevices(char *description, char *name,
    void *desc, void *context)
{
    void *dd;
    unsigned char surface[0x7c];
    unsigned char caps[0x17c];
    unsigned long raster;
    unsigned long alpha;
    unsigned long caps2;
    struct NameNode *node;

    (void)description;
    if ((*(unsigned long *)desc & 0x80000UL) == 0)
        goto done;
    if (DirectDrawCreateEx(context, &dd, &IID_IDirectDraw7, 0) != 0)
        goto done;

    g_enum_name = name;
    g_want_guid = (unsigned char *)desc + 0xc4;

    *(unsigned long *)caps = 0x17c;
    *(unsigned long *)surface = 0x7c;

    ((DxGetDisplayModeFn)(*(void ***)dd)[12])(dd, surface);
    ((DxGetCapsFn)(*(void ***)dd)[11])(dd, caps, 0);

    raster = ((unsigned long *)desc)[0x11];
    if ((raster & 0x100UL) != 0 || (raster & 0x80UL) != 0) {
        node = (struct NameNode *)::operator new(strlen(g_enum_description) + 8);
        node->next = g_fog_names;
        strcpy((char *)node + 4, g_enum_description);
        g_fog_names = node;
    }

    alpha = ((unsigned long *)desc)[0x15];
    if ((alpha & 0x80UL) != 0) {
        if ((alpha & 0xffffff7fUL) == 0)
            goto no_driver;
    }
    if ((alpha & 1UL) == 0)
        goto push_driver;
    if ((alpha & 0xfffffffeUL) == 0)
        goto no_driver;
push_driver:
    node = (struct NameNode *)::operator new(strlen(g_enum_description) + 8);
    node->next = g_driver_list;
    strcpy((char *)node + 4, g_enum_description);
    g_driver_list = node;
no_driver:
    caps2 = *(unsigned long *)(caps + 8);
    if ((caps2 & 0x80000UL) == 0)
        goto enum_modes;
    if (*(unsigned long *)(surface + 0x54) != 0x10)
        goto enum_modes;
    if ((((unsigned long *)desc)[0x1d] & 0x400UL) == 0)
        goto enum_modes;
    VideoMode_Add(g_enum_description, (const unsigned char *)g_enum_guid,
        g_enum_name, g_want_guid, "Window Mode");
enum_modes:
    ((DxEnumModesFn)(*(void ***)dd)[8])(dd, 0, 0, 0, Display_EnumModes);
    ((DxReleaseFn)(*(void ***)dd)[2])(dd);
done:
    return 1;
}
#else

/* `surface` is a DDSURFACEDESC2 (0x7c bytes) and `caps` a DDCAPS
   (0x17c); only their dwSize fields are set before the calls. */
int DXENUM_STDCALL Device_EnumDevices(char *description, char *name,
    void *desc, void *context)
{
    void *dd;
    unsigned char surface[0x7c];
    unsigned char caps[0x17c];
    unsigned long raster;
    unsigned long alpha;
    unsigned long caps2;
    struct NameNode *node;
    const char *src;
    char *dst;
    char ch;

    (void)description;
    if ((*(unsigned long *)desc & 0x80000UL) == 0)
        goto done;
    if (DirectDrawCreateEx(context, &dd, &IID_IDirectDraw7, 0) != 0)
        goto done;

    /* The block keeps the original's store order. */
    {
        unsigned char *guidp;

        guidp = (unsigned char *)desc + 0xc4;
        g_enum_name = name;
        g_want_guid = guidp;
    }

    *(unsigned long *)caps = 0x17c;
    *(unsigned long *)surface = 0x7c;

    ((DxGetDisplayModeFn)(*(void ***)dd)[12])(dd, surface);
    ((DxGetCapsFn)(*(void ***)dd)[11])(dd, caps, 0);

    raster = ((unsigned long *)desc)[0x11];
    /* A mask test, not (signed char)raster < 0, which this compiler
       emits differently. */
    if ((raster & 0x100UL) != 0 || (raster & 0x80UL) != 0) {
        node = (struct NameNode *)::operator new(strlen(g_enum_description) + 8);
        node->next = g_fog_names;
        src = g_enum_description;
        dst = (char *)node + 4;
        do {
            ch = *src;
            src++;
            *dst = ch;
            dst++;
        } while (ch != 0);
        g_fog_names = node;
    }

    alpha = ((unsigned long *)desc)[0x15];
    /* A mask test again, as above. */
    if ((alpha & 0x80UL) != 0) {
        if ((alpha & 0xffffff7fUL) == 0)
            goto no_driver;
    }
    if ((alpha & 1UL) == 0)
        goto push_driver;
    if ((alpha & 0xfffffffeUL) == 0)
        goto no_driver;
push_driver:
    node = (struct NameNode *)::operator new(strlen(g_enum_description) + 8);
    node->next = g_driver_list;
    src = g_enum_description;
    dst = (char *)node + 4;
    do {
        ch = *src;
        src++;
        *dst = ch;
        dst++;
    } while (ch != 0);
    g_driver_list = node;
no_driver:
    caps2 = *(unsigned long *)(caps + 8);
    if ((caps2 & 0x80000UL) == 0)
        goto enum_modes;
    if (*(unsigned long *)(surface + 0x54) != 0x10)
        goto enum_modes;
    if ((((unsigned long *)desc)[0x1d] & 0x400UL) == 0)
        goto enum_modes;
    VideoMode_Add(g_enum_description, (const unsigned char *)g_enum_guid,
        g_enum_name, g_want_guid, "Window Mode");
enum_modes:
    ((DxEnumModesFn)(*(void ***)dd)[8])(dd, 0, 0, 0, Display_EnumModes);
    ((DxReleaseFn)(*(void ***)dd)[2])(dd);
done:
    return 1;
}
#endif

/* In the DDSURFACEDESC2, +0x54 is dwRGBBitCount, +0x0c dwWidth and +0x08
   dwHeight. */
int DXDEV_WINAPI Display_EnumModes(void *surface, void *context)
{
    unsigned long width;
    unsigned long height;
    char text[0x100];

    (void)context;
    if (*(unsigned long *)((unsigned char *)surface + 0x54) != 0x10)
        return 1;
    width = *(unsigned long *)((unsigned char *)surface + 0x0c);
    if (width < 0x280UL)
        return 1;
    height = *(unsigned long *)((unsigned char *)surface + 0x08);
    if (height < 0x1e0UL)
        return 1;
    sprintf(text, "%d x %d x %d", (int)width, (int)height, 0x10);
    VideoMode_Add(g_enum_description, (const unsigned char *)g_enum_guid,
        g_enum_name, g_want_guid, text);
    return 1;
}
