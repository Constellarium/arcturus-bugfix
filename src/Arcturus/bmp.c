/* The UI code after ButtonObj::Click and Bmp_Load are one translation
   unit, so ini_ui ends right after ButtonObj::Click and UiObj's template
   members are instantiated there. */
#include "ui_draw.c"

#include "stream.h"
#include "bmp.h"

#include <new.h>
#include <string.h>

/*
 * Opens through Stream_Open, reads a BMP, and returns a top-down buffer
 * of width*height*3 bytes. The signature check compares the first two
 * bytes of "header" and "bm", which differ, so the reject path never
 * runs and the file signature is not tested.
 */

void close_stream(void *stream);
#if defined(ARC_RELEASE_KOREAN)
void *Bmp_Load(const char *path, int *out_width, int *out_height)
{
    MemStream *stream;
    unsigned char hdr[14];
    int remaining;
    int file_off;
    unsigned char *dib;
    unsigned char *src;
    int width;
    int height;
    BITMAPINFOHEADER *bi;
    int stride;
    unsigned char *pixels;
    int y;
    int x;

    stream = (MemStream *)Stream_Open(path, 0x8000);
    if (stream == 0)
        return 0;
    stream->Read(hdr, 14);
    /* BUG-LNCH-001: the BMP signature check compares two literals, not the header. */
    if (memcmp(hdr, "BM", 2) != 0) {
        close_stream(stream);
        return 0;
    }

    remaining = stream->length;
    remaining = remaining - stream->Tell();
    file_off = *(int *)(hdr + 10) - 14;
    dib = (unsigned char *)operator new((unsigned int)remaining);
    stream->Read(dib, remaining);
#if defined(ARC_RELEASE_ROTP)
    src = dib + file_off;
    width = *(int *)(dib + 4);
    stride = (*(unsigned short *)(dib + 14) / 8 * width + 3) & ~3;
    *out_width = width;
    height = *(int *)(dib + 8);
    *out_height = height;
    pixels = (unsigned char *)operator new((unsigned int)(*out_width * height * 3));
#else
    bi = (BITMAPINFOHEADER *)dib;
    src = dib + file_off;
    width = bi->biWidth;
    stride = (bi->biBitCount / 8 * width + 3) & ~3;
    *out_width = width;
    *out_height = bi->biHeight;
    pixels = (unsigned char *)operator new((unsigned int)(*out_width * *out_height * 3));
#endif

    y = 0;
    if (*out_height > 0) {
        do {
            x = 0;
            if (*out_width > 0) {
                do {
                    if (*(unsigned short *)(dib + 14) <= 8)
                        memcpy(pixels + (*out_width * y + x) * 3,
                            dib + src[(*out_height - y - 1) * stride + x] * 4 + 0x28, 3);
                    else
                        memcpy(pixels + (*out_width * y + x) * 3,
                            src + (*out_height - y - 1) * stride + x * 3, 3);
                    x++;
                } while (x < *out_width);
            }
            y++;
        } while (y < *out_height);
    }

    operator delete(dib);
    close_stream(stream);
    return pixels;
}
#else

/* The pixel copy is one memcpy(dst, sample, 3) per branch, with the
   destination and source expressions written inline. The 3-byte memcpy
   is still an intrinsic when registers are allocated, and its fixed
   registers are passed on as preferences to the variables inside its
   argument expressions: y gets the destination register and stride the
   source register, so dib is left in ebx. */
void *Bmp_Load(const char *path, int *out_width, int *out_height)
{
    MemStream *stream;
    /* Only the final close reads keep. A volatile copy ends stream's
       register live range after the header, so the close reloads it from
       the stack and the registers are free for the pixel loops. */
    MemStream *volatile keep;
    unsigned char hdr[14];
    int remaining;
    int file_off;
    unsigned char *dib;
    unsigned char *src;
    int width;
    int height;
    int stride;
    unsigned char *pixels;
    int y;
    int x;

    keep = stream = (MemStream *)Stream_Open(path, 0x8000);
    if (stream == 0)
        return 0;
    stream->Read(hdr, 14);
    /* BUG-LNCH-001: the BMP signature check compares two literals, not the header. */
    if (memcmp(hdr, "BM", 2) != 0) {
        close_stream(stream);
        return 0;
    }

    remaining = stream->length;
    remaining = remaining - stream->Tell();
    file_off = *(int *)(hdr + 10) - 14;
    dib = (unsigned char *)operator new((unsigned int)remaining);
    stream->Read(dib, remaining);
    src = dib + file_off;
    width = *(int *)(dib + 4);
    /* One expression right after width, computed in place in its own register. */
    stride = (*(unsigned short *)(dib + 14) / 8 * width + 3) & ~3;
    *out_width = width;
    height = *(int *)(dib + 8);
    *out_height = height;
    pixels = (unsigned char *)operator new((unsigned int)(*out_width * height * 3));

    y = 0;
    if (*out_height > 0) {
        do {
            x = 0;
            if (*out_width > 0) {
                do {
                    /* memcpy, not word+byte stores: the copy goes through bp. */
                    if (*(unsigned short *)(dib + 14) <= 8)
                        memcpy(pixels + (*out_width * y + x) * 3,
                            dib + src[(*out_height - y - 1) * stride + x] * 4 + 0x28, 3);
                    else
                        memcpy(pixels + (*out_width * y + x) * 3,
                            src + (*out_height - y - 1) * stride + x * 3, 3);
                    x++;
                } while (x < *out_width);
            }
            y++;
        } while (y < *out_height);
    }

    operator delete(dib);
    close_stream(keep);
    return pixels;
}
#endif
