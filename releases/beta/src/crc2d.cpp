// crc2d.cpp - the 2D drawing of CRC (004310C0 (trial 00430A70)-00432A00 (trial 00432360)): the immediate
// Direct3D quads and sprites, and the software layer that writes 16 bit
// pixels straight into the locked back buffer (text, run-length coded
// bitmaps, the screenshot).
//
// The back buffer is 16 bit 5-5-5 with red in bits 11-15 and green in
// bits 6-10 (the masks 0xF800 and 0x07C0 in the blitters; blue 0x001F).

#include "Common.h"
#include "RC.h"
#include "ResSpr.h"
#include "FileStream.h"
#include "window.h"
#include "ActRes.h"
#include <math.h>
#include <string.h>

extern const DWORD FVF_FLAT;

// ---------------------------------------------------------------------
// Direct3D 2D

// The depth of a sprite that is drawn straight to the screen: just in
// front of everything (bit pattern 3F7FFFEF: 0.999999f; 0.9999f, used here before, is
// 3F7FF972).
#define SPRITE_DEPTH 0.999999f
// a literal (see BUILD.md)
void CRC::DrawFlippedTexture(const RECT* rect, CTexture* texture, float alpha)
{
    CTlVertex v[4];
    // retail: shl 24 / add 0xFFFFFF; VC6 gives mov 0xFFFFFF / sub for every spelling tried (parked)
    DWORD color = ((int)(alpha * 255.0f) << 24) + 0xFFFFFF;
    v[0].x = (float)rect->left;  v[0].y = (float)rect->top;    v[0].z = 1.0f; v[0].rhw = 1.0f;
    v[0].color = color; v[0].u = 0;    v[0].v = 1.0f;
    v[1].x = (float)rect->right; v[1].y = (float)rect->top;    v[1].z = 1.0f; v[1].rhw = 1.0f;
    v[1].color = color; v[1].u = 1.0f; v[1].v = 1.0f;
    v[2].x = (float)rect->left;  v[2].y = (float)rect->bottom; v[2].z = 1.0f; v[2].rhw = 1.0f;
    v[2].color = color; v[2].u = 0;    v[2].v = 0;
    v[3].x = (float)rect->right; v[3].y = (float)rect->bottom; v[3].z = 1.0f; v[3].rhw = 1.0f;
    v[3].color = color; v[3].u = 1.0f; v[3].v = 0;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    m_device->SetTexture(0, texture->m_texture);
    m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
}

void CRC::DrawTriangle(const CTlVertex* vertices)
{
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    m_device->SetTexture(0, 0);
    m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, (void*)vertices, 3, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
}

void CRC::FillRectGradient(const RECT* rect, DWORD leftColor, DWORD rightColor)
{
    CTlVertex v[4];
    v[0].x = (float)rect->left;  v[0].y = (float)rect->top;    v[0].z = 1.0f; v[0].rhw = 1.0f;
    v[0].u = 0; v[0].v = 0; v[0].color = leftColor;
    v[1].x = (float)rect->right; v[1].y = (float)rect->top;    v[1].z = 1.0f; v[1].rhw = 1.0f;
    v[1].u = 0; v[1].v = 0; v[1].color = rightColor;
    v[2].x = (float)rect->left;  v[2].y = (float)rect->bottom; v[2].z = 1.0f; v[2].rhw = 1.0f;
    v[2].u = 0; v[2].v = 0; v[2].color = leftColor;
    v[3].x = (float)rect->right; v[3].y = (float)rect->bottom; v[3].z = 1.0f; v[3].rhw = 1.0f;
    v[3].u = 0; v[3].v = 0; v[3].color = rightColor;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    m_device->SetTexture(0, 0);
    m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
}

void CRC::DrawQuad(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3,
                   CSprRgbaFrame* frame, DWORD color)
{
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
    m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFN_POINT);
    frame->m_decal.Bind();

    // The corners come in the order top left, top right, bottom right,
    // bottom left; the strip wants bottom left before bottom right.
    CTlVertex v[4];
    v[0].x = (float)x0; v[0].y = (float)y0; v[0].z = SPRITE_DEPTH; v[0].rhw = SPRITE_DEPTH;
    v[0].u = 0; v[0].v = 0; v[0].color = color;
    v[1].x = (float)x1; v[1].y = (float)y1; v[1].z = SPRITE_DEPTH; v[1].rhw = SPRITE_DEPTH;
    v[1].u = (float)frame->m_width / frame->m_decal.m_width; v[1].v = 0; v[1].color = color;
    v[2].x = (float)x3; v[2].y = (float)y3; v[2].z = SPRITE_DEPTH; v[2].rhw = SPRITE_DEPTH;
    v[2].u = 0; v[2].v = (float)frame->m_height / frame->m_decal.m_height; v[2].color = color;
    v[3].x = (float)x2; v[3].y = (float)y2; v[3].z = SPRITE_DEPTH; v[3].rhw = SPRITE_DEPTH;
    v[3].u = (float)frame->m_width / frame->m_decal.m_width;
    v[3].v = (float)frame->m_height / frame->m_decal.m_height; v[3].color = color;
    m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
}

void CRC::DrawSprite(int x, int y, CSprRgbaFrame* frame, float scale, int angle, DWORD color)
{
    if (angle != 0)
    {
        // About the centre, in whole pixels (each corner is truncated).
        float radians = (float)angle * 0.017453289f;
        float c = (float)cos(radians);
        float s = (float)sin(radians);
        int left   = (int)((float)(-(frame->m_width / 2)) * scale);
        int top    = (int)((float)(-(frame->m_height / 2)) * scale);
        int right  = (int)((float)(frame->m_width / 2) * scale);
        int bottom = (int)((float)(frame->m_height / 2) * scale);
        DrawQuad((int)(left * c - top * s + x),     (int)((float)y + (top * c + left * s)),
                 (int)(right * c - top * s + x),    (int)((float)y + (top * c + right * s)),
                 (int)(right * c - bottom * s + x), (int)((float)y + (right * s + bottom * c)),
                 (int)(left * c - bottom * s + x),  (int)((float)y + (left * s + bottom * c)),
                 frame, color);
        return;
    }

    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
    m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFN_POINT);
    frame->m_decal.Bind();

    CTlVertex v[4];
    v[0].x = (float)x; v[0].y = (float)y; v[0].z = SPRITE_DEPTH; v[0].rhw = SPRITE_DEPTH;
    v[0].u = 0; v[0].v = 0; v[0].color = color;
    v[1].x = (float)frame->m_width * scale + x; v[1].y = (float)y;
    v[1].z = SPRITE_DEPTH; v[1].rhw = SPRITE_DEPTH;
    v[1].u = (float)frame->m_width / frame->m_decal.m_width; v[1].v = 0; v[1].color = color;
    v[2].x = (float)x; v[2].y = (float)frame->m_height * scale + y;
    v[2].z = SPRITE_DEPTH; v[2].rhw = SPRITE_DEPTH;
    v[2].u = 0; v[2].v = (float)frame->m_height / frame->m_decal.m_height; v[2].color = color;
    v[3].x = (float)frame->m_width * scale + x; v[3].y = (float)frame->m_height * scale + y;
    v[3].z = SPRITE_DEPTH; v[3].rhw = SPRITE_DEPTH;
    v[3].u = (float)frame->m_width / frame->m_decal.m_width;
    v[3].v = (float)frame->m_height / frame->m_decal.m_height; v[3].color = color;
    m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
}

void CRC::DrawSpriteIndex(int x, int y, CSprRes* sprites, int index, DWORD color)
{
    DrawSprite(x, y, sprites->m_frames[index], 1.0f, 0, color);
}

void CRC::DrawActFrame(int x, int y, CActRes* act, CSprRes* sprites, int action, int frame,
                       float scale, int angle, DWORD color)
{
    CActFrame* f = act->m_actions[action]->m_frames[frame];
    for (int i = 0; i < f->m_layerCount; i++)
    {
        const CActLayer* layer = f->m_layers[i];
        CSprRgbaFrame* image = sprites->m_frames[layer->values[2]];
        if (angle != 0)
        {
            // The layer's rectangle, relative to (x, y), turned about (x, y). (Beta: the
            // bottom edge comes from the image height; the trial read the width there.)
            float radians = (float)angle * 0.017453289f;
            float c = (float)cos(radians);
            float s = (float)sin(radians);
            int left   = (int)((float)layer->values[0] * scale);
            int top    = (int)((float)layer->values[1] * scale);
            int right  = (int)((float)(image->m_width + layer->values[0] - 1) * scale);
            int bottom = (int)((float)(image->m_height + layer->values[1] - 1) * scale);
            DrawQuad((int)((float)x + (left * c - top * s)),     (int)((float)y + (top * c + left * s)),
                     (int)((float)x + (right * c - top * s)),    (int)((float)y + (top * c + right * s)),
                     (int)((float)x + (right * c - bottom * s)), (int)((float)y + (right * s + bottom * c)),
                     (int)((float)x + (left * c - bottom * s)),  (int)((float)y + (left * s + bottom * c)),
                     image, color);
        }
        else
        {
            // values[0] and values[1] are the layer's offset from (x, y).
            DrawSprite((int)((float)layer->values[0] * scale + x),
                       (int)((float)layer->values[1] * scale + y),
                       image, scale, 0, color);
        }
    }
}

// ---------------------------------------------------------------------
// Software 2D layer

BYTE g_koreanGlyphs[2350 * 18 * 18];    // 004B5A64
BYTE g_asciiGlyphs[128 * 270];          // 004AD364
int  g_asciiWidths[128];                // 004AD164
WORD* g_backBits;                       // 0056F8A0
int   g_backPitch;                      // 0056F89C

int CRC::LockBackBuffer()
{
    LPDIRECTDRAWSURFACE4 back = g_h.m_pddsBackBuffer;  // one load (retail edx)
    m_backBuffer = back;

    DDSURFACEDESC2 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    HRESULT hr = back->Lock(0, &desc, DDLOCK_WAIT, 0);
    if (hr == DD_OK)
    {
        g_backBits = (WORD*)desc.lpSurface;
        g_backPitch = desc.lPitch / 2;
        return 1;
    }
    switch (hr)
    {
    case DDERR_SURFACELOST:
        return 0;
    case DDERR_SURFACEBUSY:
        ErrorBox("DDERR_SURFACEBUSY");
        break;
    case DDERR_OUTOFMEMORY:
        ErrorBox("DDERR_OUTOFMEMORY");
        break;
    case DDERR_INVALIDPARAMS:
        ErrorBox("DDERR_INVALIDPARAMS");
        break;
    case DDERR_INVALIDOBJECT:
        ErrorBox("DDERR_INVALIDOBJECT");
        break;
    case DDERR_WASSTILLDRAWING:
        ErrorBox("DDERR_WASSTILLDRAWING");
        break;
    default:
        ErrorBox("unknown error");
    }
    return 1;
}

void CRC::Present()
{
    m_frameCount++;                     // Beta: counts the frames shown (+0x2C)
    g_h.ShowFrame();
}

void CRC::UnlockBackBuffer()
{
    m_backBuffer->Unlock(0);
}

void CRC::LoadHangulFont(const char* file)
{
    CFileStream f;
    f.Open(file, 0);
    f.Read(g_koreanGlyphs, 0xB9E38);
    f.Close();
}

void CRC::LoadAsciiFont(const char* file)
{
    CFileStream f;
    f.Open(file, 0);
    f.Read(g_asciiGlyphs, 0x8700);
    f.Read(g_asciiWidths, 0x200);
    f.Close();
}

// One pixel of a glyph over the screen: the alpha `a` (0..255) of the glyph
// blends the colour (r, g, b) into the 5-5-5 pixel `dst`.
static inline WORD BlendGlyphPixel(int dst, int a, int r, int g, int b)   // dst as int: retail xor/mov si, sar
{
    int inv = 0xFF - a;
    int red   = ((dst >> 8) & 0xF8) * inv / 0xFF + a * r / 0xFF;
    int green = ((dst >> 3) & 0xF8) * inv / 0xFF + a * g / 0xFF;
    int blue  = a * b / 0xFF + (int)(((dst & 0x1F) << 3) * inv) / 0xFF;   // a shift (retail shl before the imul)
    return (WORD)(((green * 8) & 0x7C0) | ((red * 0x100) & 0xF800) | ((blue >> 3) & 0x1F));
}

// The text is Korean (KS X 1001) with two byte characters; a character
// below 0x80 is ASCII. "&" and a letter change the colour.

void CRC::DrawText(int x, int y, const char* text, int clipToBottom)
{
    // (the loop is written out in both text functions, as retail)
    int r = 0xFF;
    int g = 0xFF;
    int b = 0xFF;
    while (*text != 0)
    {
        BYTE c = *text++;
        if (c & 0x80)
        {
            BYTE second = *text++;
            DrawHangulGlyph(x, y, second + c * 0x5E - 0x4141, r, g, b, clipToBottom);
            x += 0x11;
        }
        else if (c == '&')
        {
            switch (*text++)
            {
            case 'r': r = 0xFF; g = 0;    b = 0;    break;    // retail case order
            case 'g': r = 0;    g = 0xFF; b = 0;    break;
            case 'b': r = 0;    g = 0;    b = 0xFF; break;
            case 'y': r = 0xFF; g = 0xFF; b = 0;    break;
            case 'w': r = 0xFF; g = 0xFF; b = 0xFF; break;
            }
        }
        else
        {
            DrawAsciiGlyph(x, y, c, r, g, b, clipToBottom);
            x += g_asciiWidths[c];
        }
    }
}

void CRC::DrawTextInverse(int x, int y, const char* text, int clipToBottom)
{
    // (the loop is written out in both text functions, as retail)
    int r = 0xFF;
    int g = 0xFF;
    int b = 0xFF;
    while (*text != 0)
    {
        BYTE c = *text++;
        if (c & 0x80)
        {
            BYTE second = *text++;
            DrawHangulGlyphInverse(x, y, second + c * 0x5E - 0x4141, 0xFF - r, 0xFF - g, 0xFF - b, clipToBottom);
            x += 0x11;
        }
        else if (c == '&')
        {
            switch (*text++)
            {
            case 'r': r = 0xFF; g = 0;    b = 0;    break;    // retail case order
            case 'g': r = 0;    g = 0xFF; b = 0;    break;
            case 'b': r = 0;    g = 0;    b = 0xFF; break;
            case 'y': r = 0xFF; g = 0xFF; b = 0;    break;
            case 'w': r = 0xFF; g = 0xFF; b = 0xFF; break;
            }
        }
        else
        {
            DrawAsciiGlyphInverse(x, y, c, 0xFF - r, 0xFF - g, 0xFF - b, clipToBottom);
            x += g_asciiWidths[c];
        }
    }
}

// 00431970 (trial 004312D0) / 00431B20 (trial 00431480) draw for DrawText, 00431CF0 (trial 00431650) / 00431EA0 (trial 00431800) (the same code) for
// DrawTextInverse: retail has the two pairs as separate members (ret 0x1C, ecx = this).
// The Korean glyphs are 18 x 18 and stored by column (the pixel of column
// c, row r is at c * 18 + r); only the 17 pixel advance is used by the text.
// The ASCII glyphs are as tall as 18 rows and as wide as their advance
// (g_asciiWidths), 15 columns at the most. With clip set only the rows of
// the bottom 117 lines of the screen are drawn.
void CRC::DrawHangulGlyph(int x, int y, int glyph, int r, int g, int b, int clip) const
{
    for (int row = 0; row < 18; row++)
    {
        if (clip != 0 && row + y < m_height - 0x75)
            continue;
        WORD* dst = g_backBits + (row + y) * g_backPitch + x;
        const BYTE* src = g_koreanGlyphs + glyph * 0x144 + row;
        for (int col = 0; col < 18; col++)
        {
            *dst = BlendGlyphPixel(*dst, *src, r, g, b);
            dst++;
            src += 18;
        }
    }
}

void CRC::DrawAsciiGlyph(int x, int y, int ch, int r, int g, int b, int clip) const
{
    for (int row = 0; row < 18; row++)
    {
        WORD* dst = g_backBits + (y + row) * g_backPitch + x;
        if (clip != 0 && y + row < m_height - 0x75)
            continue;
        // Indexed, not a stepped source pointer (the Beta tests the width
        // before it forms the column pointer; 00431B20).
        for (int col = 0; col < g_asciiWidths[ch]; col++)
        {
            *dst = BlendGlyphPixel(*dst, g_asciiGlyphs[ch * 0x10E + col * 18 + row], r, g, b);
            dst++;
        }
    }
}

void CRC::DrawHangulGlyphInverse(int x, int y, int glyph, int r, int g, int b, int clip) const
{
    for (int row = 0; row < 18; row++)
    {
        if (clip != 0 && row + y < m_height - 0x75)
            continue;
        WORD* dst = g_backBits + (row + y) * g_backPitch + x;
        const BYTE* src = g_koreanGlyphs + glyph * 0x144 + row;
        for (int col = 0; col < 18; col++)
        {
            *dst = BlendGlyphPixel(*dst, *src, r, g, b);
            dst++;
            src += 18;
        }
    }
}

void CRC::DrawAsciiGlyphInverse(int x, int y, int ch, int r, int g, int b, int clip) const
{
    for (int row = 0; row < 18; row++)
    {
        WORD* dst = g_backBits + (y + row) * g_backPitch + x;
        if (clip != 0 && y + row < m_height - 0x75)
            continue;
        // Indexed, not a stepped source pointer (the Beta tests the width
        // before it forms the column pointer; 00431B20).
        for (int col = 0; col < g_asciiWidths[ch]; col++)
        {
            *dst = BlendGlyphPixel(*dst, g_asciiGlyphs[ch * 0x10E + col * 18 + row], r, g, b);
            dst++;
        }
    }
}

int CRC::TextWidth(const char* text)
{
    int width = 0;
    while (*text != 0)
    {
        BYTE c = *text++;
        if (c & 0x80)
        {
            text++;
            width += 0x11;
        }
        else if (c == '&')
            text++;
        else
            width += g_asciiWidths[c];
    }
    return width;
}

void CRC::DrawBitmap(int x, int y, CBitmapRes* bitmap)
{
    // 00432070, written from the Beta bytes: the runs are read with 16 bit positions;
    // type 0 skips n pixels, 1 blends n pixels (alpha, blue, green, red), 2 copies n
    // opaque 16 bit pixels.
    for (int row = 0, line = y; row < bitmap->m_height; row++, line++)
    {
        if (line >= m_height)
            return;
        WORD* dst = g_backBits + line * g_backPitch + x;
        const BYTE* run = bitmap->m_rows[row];
        WORD pos = 0;
        for (WORD done = 0; done < bitmap->m_width; )
        {
            BYTE type = run[pos++];
            BYTE lo = run[pos++];
            BYTE hi = run[pos++];
            WORD n = MAKEWORD(lo, hi);
            switch (type)
            {
            case 0:
                dst += n;
                break;
            case 1:
            {
                for (int i = 0; i < n; i++)
                {
                    int d = *dst;
                    int a = run[pos++];
                    int blue = run[pos++];
                    int green = run[pos++];
                    int red = run[pos++];
                    int rr = ((((d >> 8) & 0xF8) * (0xFF - a) + red * a) / 0xFF & 0xFFF8) << 5;
                    int gg = (((d >> 3) & 0xF8) * (0xFF - a) + green * a) / 0xFF & 0xF8;
                    int bb = (((d & 0x1F) << 3) * (0xFF - a) + blue * a) / 0xFF >> 3;
                    *dst++ = (WORD)(((rr | gg) << 3) | (bb & 0x1F));
                }
                break;
            }
            case 2:
                memcpy(dst, run + pos, n * 2);
                pos += n * 2;
                dst += n;
                break;
            }
            done += n;
        }
    }
}

// adapted from src/ArcExe display.cpp (evidence: 00432A00) CRC565::SaveScreenshot:
// its 2001 form (a BITMAPINFO, 4 bytes more frame), CFileStream for CDataFile, and the Beta's
// green mask 0x07C0 ((v >> 3) & 0xF8).
int CRC::SaveScreenshot(const char* file)
{
    CFileStream ofile;
    BITMAPFILEHEADER bf;
    BITMAPINFO bmi;
    BYTE  line[1024 * 3];
    int   w;
    int   yRow;
    WORD* in;
    int   i;
    int   pixel;
    int   r0;
    int   green;
    int   blue;

    if (!ofile.Open(file, 0x1001))
    {
        ErrorBox("open failed");
        return 0;
    }
    bf.bfType      = 0x4D42;            // "BM"
    bf.bfReserved1 = 0;
    bf.bfReserved2 = 0;
    bf.bfSize      = m_width * m_height * 3 + 0x36;
    bf.bfOffBits   = 0x36;
    ofile.Write(&bf, sizeof(BITMAPFILEHEADER));
    bmi.bmiHeader.biPlanes        = 1;
    bmi.bmiHeader.biXPelsPerMeter = 0;
    bmi.bmiHeader.biYPelsPerMeter = 0;
    bmi.bmiHeader.biSize          = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biCompression   = 0;
    bmi.bmiHeader.biSizeImage     = 0;
    bmi.bmiHeader.biClrImportant  = 0;
    bmi.bmiHeader.biClrUsed       = 0;
    bmi.bmiHeader.biBitCount      = 24;
    bmi.bmiHeader.biWidth         = m_width;
    bmi.bmiHeader.biHeight        = m_height;
    ofile.Write(&bmi, sizeof(BITMAPINFOHEADER));

    LockBackBuffer();
    for (yRow = m_height - 1; yRow >= 0; yRow--)
    {
        in = g_backBits + yRow * g_backPitch;
        for (i = 0; i < m_width; i++)
        {
            pixel = *in;
            r0 = (pixel & 0xF800) >> 8;
            green = (pixel & 0x07C0) >> 3;
            blue = (pixel & 0x001F) << 3;
            line[i * 3]     = blue;
            line[i * 3 + 1] = green;
            line[i * 3 + 2] = r0;
            in++;
        }
        ofile.Write(line, m_width * 3);
    }
    UnlockBackBuffer();
    ofile.Close();
    return 1;
}
