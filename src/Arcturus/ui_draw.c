#include "ui.h"
#include "bmp.h"

#include <string.h>
#include <windows.h>
#pragma warning(disable: 4234)
#if !defined(ARC_RELEASE_ROTP)
/*
 * Second half of the launcher UI code: ButtonObj::Blit, CacheBitmaps and
 * the wallpaper. Compiled in one translation unit with bmp.c. ui.c ends
 * at ButtonObj::Click so that the UiObj template members, which this
 * compiler instantiates at the end of a translation unit, land in the
 * original order.
 */

/* The bitmap tests compare the clamped fade, not the scaled weight.
   fade == 255 would select the solid selected bitmap, but the clamp to
   1 makes that case unreachable, and a fully faded button still blends.
   The fade clamp is Max(0, Min(sum, 1)); passing the float to the inline
   helpers is what spills it. */
/* The smaller and the larger of two values, as in the stream library
   (stream.c, from the game's File.h). */
template<class T> inline T __fastcall Min(T a, T b) { return a > b ? b : a; }
template<class T> inline T __fastcall Max(T a, T b) { return a < b ? b : a; }
#endif

#if !defined(ARC_RELEASE_KOREAN)

int ButtonObj::Blit(unsigned char *dest, int dest_stride, int extra, float dt)
{
    float kept;
    register int weight;
    int mode;
    int y;
    int x;
    int src_off;
    int dest_off;
    int bot;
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

    /* dest_off is a running row offset, not a pointer. The compiler turns
       dest + dest_off into the row pointer itself. */
    dest_off = top * dest_stride;
    src_off = top * g_button_stride;
    bot = bottom;
    y = top;
    if (top >= bot)
        goto done;
    do {
        x = left * 3;
        if (x < right * 3) {
            do {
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
                x = x + 1;
            } while (x < right * 3);
        }
        y = y + 1;
        dest_off += dest_stride;
        src_off += g_button_stride;
    } while (y < bottom);

done:
    /* Still moving toward the limit in the current direction. */
    if (this->fade > 0.0f && this->fade_speed < 0.0f)
        goto yes;
    if (this->fade < 1.0f && this->fade_speed > 0.0f)
        goto yes;
    return 0;
yes:
    return 1;
}
#endif

/* The button is not read. The width out-pointer is the normal-path
   argument slot, so a failed load leaves the previous bits there. The
   height out-pointer is the spilled this. */
void ButtonObj::CacheBitmaps(const char *normal_path,
    const char *selected_path, const char *hide_path)
{
    int height;

    g_button_images[0] = (unsigned char *)Bmp_Load(normal_path,
        (int *)&normal_path, &height);
    g_button_images[1] = (unsigned char *)Bmp_Load(selected_path,
        (int *)&normal_path, &height);
    g_button_images[2] = (unsigned char *)Bmp_Load(hide_path,
        (int *)&normal_path, &height);
    g_button_stride = *(int *)&normal_path * 3;
}

WallpaperObj::WallpaperObj(const char *path)
{
    pixels = (unsigned char *)Bmp_Load(path, &width, &height);
    stride = width * 3;
}

WallpaperObj::~WallpaperObj()
{
    ::operator delete(pixels);
}

/* dt is not read. */
int WallpaperObj::Blit(unsigned char *dest, int dest_stride, int rows,
    float dt)
{
    int y;

    (void)dt;
    y = 0;
    if (rows > 0) {
        do {
            /* y++ before dest advances. The other order leaves inc
               after the stride add and reloads that add through edi. */
            memcpy(dest, pixels + y * stride, (size_t)stride);
            y++;
            dest += dest_stride;
        } while (y < rows);
    }
    return 0;
}
