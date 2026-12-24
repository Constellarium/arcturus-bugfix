#include "ui.h"
#include "bmp.h"
#include "path.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>
#pragma warning(disable: 4234)
/*
 * Launcher UI objects: buttons, their click actions and path expansion.
 *
 * Uninstall_Read and the expansion code sit between ButtonObj::Hit and
 * ButtonObj::Click in the original, and their string literals sit
 * between the constructor's and Click's in the data. Expand is only
 * called from Click, as thiscall.
 */

extern HWND g_hwnd;
extern HINSTANCE g_instance;

void HwConfig_Open(void);

unsigned char *g_button_images[3]; /* DAT_00414430, DAT_00414434, DAT_00414438 */
int g_button_stride;            /* DAT_0041443c */
int g_button_total;             /* DAT_00414440 */
#if defined(ARC_RELEASE_KOREAN)
ButtonObj::ButtonObj(long a_left, long a_top, long a_right, long a_bottom,
    const char *a_keyword, unsigned long a_visible)
    : UiObj()
{
    left = a_left;
    top = a_top;
    right = a_right;
    bottom = a_bottom;
    visible = a_visible;
    fade = 0.0f;
    fade_speed = 0.0f;
    strcpy(keyword, a_keyword);
    if (g_button_images[0] == 0)
        CacheBitmaps("images/normal.bmp", "images/selected.bmp",
            "images/hide.bmp");
    g_button_total = g_button_total + 1;
}
#else

ButtonObj::ButtonObj(long a_left, long a_top, long a_right, long a_bottom,
    const char *a_keyword, unsigned long a_visible)
    : UiObj()
{
    char c;
    const char *src;
    char *dst;
    long l;
    long t;
    long r;
    long b;
    unsigned long vis;

    l = a_left;
    t = a_top;
    r = a_right;
    left = l;
    b = a_bottom;
    top = t;
    vis = a_visible;
    right = r;
    bottom = b;
    visible = vis;
    fade = 0.0f;
    fade_speed = 0.0f;
    src = a_keyword;
    dst = keyword;
    do {
        c = *src;
        *dst = c;
        src = src + 1;
        dst = dst + 1;
    } while (c != 0);
    if (g_button_images[0] == 0)
        CacheBitmaps("images/normal.bmp", "images/selected.bmp",
            "images/hide.bmp");
    g_button_total = g_button_total + 1;
}
#endif

ButtonObj::~ButtonObj()
{
    g_button_total = g_button_total - 1;
    if (g_button_total <= 0) {
        ::operator delete(g_button_images[0]);
        ::operator delete(g_button_images[1]);
        ::operator delete(g_button_images[2]);
        g_button_images[0] = 0;
    }
}

/* Inside sets the speed to 2.0, outside to -3.3333333. The compare
   with 0.0 stays. */
unsigned char ButtonObj::Hit(long x, long y)
{
    float speed;

    if (left <= x && x < right && top <= y && y < bottom)
        speed = 2.0f;
    else
        speed = -3.3333333f;
    fade_speed = speed;
    if (visible != 0) {
        if (speed > 0.0f)
            return 1;
        return 0;
    }
    return 0;
}
#if !defined(ARC_RELEASE_KOREAN)

/*
   product is copied with strncpy of 0x26 bytes into a zeroed 0x40-byte
   buffer, so a longer id is still NUL-terminated. The key is
   SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\<product>.
   lpType is NULL. lpcbData is the address of the caller's size argument;
   Path_Expand passes a literal and discards the write-back. The return
   is a char, so only AL is set. */
char Uninstall_Read(char *dst, unsigned long dst_size, const char *product)
{
    HKEY key;
    char product_buf[0x40];
    char key_path[0x100];
    LONG status;

    memset(key_path, 0, sizeof(key_path));
    memset(product_buf, 0, sizeof(product_buf));
    strncpy(product_buf, product, 0x26);
    sprintf(key_path,
        "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\%s",
        product_buf);
    status = RegOpenKeyExA(HKEY_LOCAL_MACHINE, key_path, 0, 0x20019, &key);
    if (status == 0) {
        status = RegQueryValueExA(key, "UninstallString", NULL, NULL,
            (LPBYTE)dst, &dst_size);
        if (status == 0) {
            RegCloseKey(key);
            return 1;
        }
        RegCloseKey(key);
    }
    return 0;
}
#endif

/* Byte copy. strcpy's intrinsic is rep movs; the original walks bytes.
   Written at each site: /Ob1 does not inline a static function. */
#define path_move(at, from) \
    do { \
        char *move_s = (char *)(from); \
        char *move_d = (char *)(at); \
        char move_c; \
        do { \
            move_c = *move_s; \
            *move_d = move_c; \
            move_s = move_s + 1; \
            move_d = move_d + 1; \
        } while (move_c != 0); \
    } while (0)
#if defined(ARC_RELEASE_KOREAN)
int ButtonObj::Expand(const char *src, char *dst)
{
    char temp[0x104];
    char *mark;
    char *from;
    int drive;

    strcpy(dst, src);
    /* BUG-LNCH-003: continue after the '%' just handled. */
    from = dst;
    while ((mark = strchr(from, '%')) != 0) {
        from = mark + 1;
        if (memcmp(mark, "%GAMEDIR", 8) == 0) {
            InstallPath_Read(temp, 0x104);
            from = mark + strlen(temp);
            strcat(temp, mark + 8);
            strcpy(mark, temp);
        }
        if (memcmp(mark, "%DISK", 5) == 0) {
            drive = Disc_Find((int)(signed char)mark[5] - 0x30);
            while (drive < 0) {
                sprintf(temp, "%c \xb9\xf8 \xb5\xf0\xbd\xba\xc5\xa9\xb8\xa6 \xb3\xd6\xbe\xee\xc1\xd6\xbc\xbc\xbf\xe4.",
                    (int)(signed char)mark[5]);
                if (MessageBoxA(g_hwnd, temp, "\xbe\xcb\xb8\xb2",
                        MB_OKCANCEL) == IDCANCEL)
                    return 0;
                drive = Disc_Find((int)(signed char)mark[5] - 0x30);
            }
            sprintf(temp, "%c:", drive);
            from = mark + strlen(temp);
            strcat(temp, mark + 6);
            strcpy(mark, temp);
        }
        if (memcmp(mark, "%WINDIR", 7) == 0) {
            GetWindowsDirectoryA(temp, 0x104);
            from = mark + strlen(temp);
            strcat(temp, mark + 7);
            strcpy(mark, temp);
        }
    }
    return 1;
}
#else

/* thiscall, ret 8. this is never read.
   Each '%' is tested against every token, in order, on the same address.
   A replacement is written back over that '%', so a later test in the same
   pass can see the new text. The next search starts again at the front of
   dst. A '%' that matches nothing is found again, and the loop does not
   advance: an unknown placeholder does not return. temp is not cleared
   between tokens, so a failed read leaves the previous scratch in place. */
int ButtonObj::Expand(const char *src, char *dst)
{
    char temp[0x208];
    char *mark;
    char *from;
    int drive;
    const char *uninstall;
    unsigned uninstall_len;

    /* No code: an early mention of uninstall_len changes the order the
       compiler assigns registers and stack slots around the %UNINSTALL
       call. */
    (void)uninstall_len;
    memset(temp, 0, 0x208);
    path_move(dst, src);
    /* BUG-LNCH-003: continue after the '%' just handled. */
    from = dst;
    for (;;) {
        mark = strchr(from, '%');
        if (mark == 0)
            return 1;
        from = mark + 1;
        if (memcmp(mark, "%GAMEDIR", 8) == 0) {
            InstallPath_Read(temp, 0x208);
            from = mark + strlen(temp);
            strcat(temp, mark + 8);
            path_move(mark, temp);
        }
        if (memcmp(mark, "%DISK", 5) == 0) {
            drive = Disc_Find((int)(signed char)mark[5] - 0x30);
            while (drive < 0) {
                sprintf(temp, "Please insert disc #%c.",
                    (int)(signed char)mark[5]);
                if (MessageBoxA(g_hwnd, temp, "Inform",
                        MB_OKCANCEL) == IDCANCEL)
                    return 0;
                drive = Disc_Find((int)(signed char)mark[5] - 0x30);
            }
            sprintf(temp, "%c:", drive);
            from = mark + strlen(temp);
            strcat(temp, mark + 6);
            path_move(mark, temp);
        }
        if (memcmp(mark, "%WINDIR", 7) == 0) {
            GetWindowsDirectoryA(temp, 0x208);
            from = mark + strlen(temp);
            strcat(temp, mark + 7);
            path_move(mark, temp);
        }
        uninstall = "%UNINSTALL";
        uninstall_len = strlen(uninstall);
        if (memcmp(mark, uninstall, uninstall_len) == 0) {
            Uninstall_Read(temp, 0x208, mark + uninstall_len);
            from = mark + strlen(temp);
            path_move(mark, temp);
        }
    }
}
#endif

#if defined(ARC_RELEASE_KOREAN)
int ButtonObj::Click(void)
{
    char expanded[0x104];
    char scratch[0x104];
    HKEY key;
    LONG status;
    LONG size;

    if (memcmp(keyword, "url::", 5) == 0) {
        status = RegOpenKeyExA(HKEY_CLASSES_ROOT,
            "htmlfile\\shell\\open\\command", 0, 0x20019, &key);
        if (status != 0)
            return 0;
        size = 0x104;
        if (RegQueryValueA(key, NULL, scratch, &size) == 0) {
            sprintf(expanded, "%s %s", scratch, keyword + 5);
            WinExec(expanded, SW_SHOWNORMAL);
        }
        RegCloseKey(key);
        return 0;
    }

    if (memcmp(keyword, "exec::", 6) == 0) {
        if (Expand(keyword + 6, expanded) == 0)
            return 0;
#if defined(ARC_RELEASE_ROTP)
        {
            size_t len;

            len = strlen(expanded) - strlen(strrchr(expanded, '\\')) + 1;
            memcpy(scratch, expanded, len);
        }
        SetCurrentDirectoryA(scratch);
#endif
        WinExec(expanded, SW_SHOWNORMAL);
        return 1;
    }

    if (memcmp(keyword, "exit", 4) == 0)
        return 1;

    if (memcmp(keyword, "open::", 6) == 0) {
        if (Expand(keyword + 6, expanded) == 0)
            return 0;
        ShellExecuteA(g_hwnd, "open", expanded, NULL, NULL,
            SW_SHOWNORMAL);
        return 0;
    }

    if (memcmp(keyword, "hwconfig", 8) == 0) {
        HwConfig_Open();
        return 0;
    }

    MessageBoxA(NULL, keyword, "click", MB_OK);
    return 0;
}
#else

/* thiscall, no stack args. Vtable slot of ButtonObj
   and UnselObj. */
int ButtonObj::Click(void)
{
    char expanded[0x104];
    char scratch[0x104];
    HKEY key;
    LONG status;
    LONG size;

    memset(expanded, 0, sizeof(expanded));

    if (memcmp(keyword, "url::", 5) == 0) {
        /* The default value of the htmlfile open command. */
        status = RegOpenKeyExA(HKEY_CLASSES_ROOT,
            "htmlfile\\shell\\open\\command", 0, 0x20019, &key);
        if (status != 0)
            return 0;
        size = 0x104;
        if (RegQueryValueA(key, NULL, scratch, &size) == 0) {
            sprintf(expanded, "%s %s", scratch, keyword + 5);
            WinExec(expanded, SW_SHOWNORMAL);
        }
        RegCloseKey(key);
        return 0;
    }

    if (memcmp(keyword, "exec::", 6) == 0) {
        if (Expand(keyword + 6, expanded) == 0)
            return 0;
        /* FindResourceA with resource name 0x6a and type "INSERT". The integer
           is the name and the string is the type. Handles are not checked.
           The locked bytes are copied through the terminating NUL.
           MB_OKCANCEL is 1, and so is SW_SHOWNORMAL. */
        {
            HRSRC found;
            const char *text;
            char *dst;
            char c;

            found = FindResourceA(g_instance, (LPCSTR)0x6a, "INSERT");
            text = (const char *)LockResource(
                LoadResource(g_instance, found));
            dst = scratch;
            do {
                c = *text;
                text = text + 1;
                *dst = c;
                dst = dst + 1;
            } while (c != 0);
            /* MB_OKCANCEL and SW_SHOWNORMAL are both 1. A while rotates
               this loop. The not-equal test leaves cancel as the
               fall-through return, and the 1 is pushed before the jne. */
            for (;;) {
                if (Disc_Find(0) != -1)
                    break;
                if (MessageBoxA(g_hwnd, scratch, "Warning",
                        MB_OKCANCEL) != IDCANCEL)
                    continue;
                return 0;
            }
            WinExec(expanded, SW_SHOWNORMAL);
            return 1;
        }
    }

    if (memcmp(keyword, "doit::", 6) == 0) {
        if (Expand(keyword + 6, expanded) == 0)
            return 0;
        if (strlen(expanded) != 0)
            WinExec(expanded, SW_SHOWNORMAL);
        return 1;
    }

    if (memcmp(keyword, "exit", 4) == 0)
        return 1;

    if (memcmp(keyword, "open::", 6) == 0) {
        if (Expand(keyword + 6, expanded) == 0)
            return 0;
        ShellExecuteA(g_hwnd, "open", expanded, NULL, NULL,
            SW_SHOWNORMAL);
        return 0;
    }

    if (memcmp(keyword, "hwconfig", 8) == 0) {
        HwConfig_Open();
        return 0;
    }

    /* hwnd is 0 and the keyword itself is the message text. */
    MessageBoxA(NULL, keyword, "click", MB_OK);
    return 0;
}
#endif

#if defined(ARC_RELEASE_KOREAN)
template<class T> inline T __fastcall Min(T a, T b) { return a > b ? b : a; }
template<class T> inline T __fastcall Max(T a, T b) { return a < b ? b : a; }

int ButtonObj::Blit(unsigned char *dest, int dest_stride, int extra, float dt)
{
    float kept;
    register int weight;
    int mode;
    int y;
    int x;
    int src_off;
    int dest_off;
    int pixel;

    (void)extra;

    mode = -1;

    kept = Max(0.0f, Min(this->fade + dt * this->fade_speed, 1.0f));
    this->fade = kept;

    weight = (int)(255.0f * kept);

    if (kept == 0.0f || kept == 255.0f || visible == 0) {
        if (visible != 0) {
            if (kept == 0.0f)
                mode = 0;
            else
                mode = 1;
        } else
            mode = 2;
    }

    dest_off = top * dest_stride;
    src_off = top * g_button_stride;
    for (y = top; y < bottom; y++, dest_off += dest_stride, src_off += g_button_stride) {
        for (x = left * 3; x < right * 3; x++) {
            if (mode >= 0)
                pixel = g_button_images[mode][src_off + x];
            else {
                int normal_byte;
                int selected_byte;

                normal_byte = g_button_images[0][src_off + x];
                selected_byte = g_button_images[1][src_off + x];
                pixel = (normal_byte * (255 - weight) +
                    selected_byte * weight) >> 8;
            }
            dest[dest_off + x] = (unsigned char)pixel;
        }
    }

    if (this->fade > 0.0f && this->fade_speed < 0.0f)
        goto yes;
    if (this->fade < 1.0f && this->fade_speed > 0.0f)
        goto yes;
    return 0;
yes:
    return 1;
}
#endif


/* ButtonObj::Blit, CacheBitmaps and the wallpaper continue in ui_draw.c
   (built with bmp.c): this translation unit has to end here, see the
   UiObjT note in ui.h. */
