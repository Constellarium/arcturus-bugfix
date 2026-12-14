// res_spr.cpp - CSprRes and CBitmapRes (004221C0 (trial 00421BC0)-00424700).

#include "Common.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "ResMgr.h"
#include "ResPal.h"
#include "FileStream.h"
#include "window.h"

IMPLEMENT_RESOURCE(CSprRes, "spr")                  // static registrar 004A6A38
IMPLEMENT_RESOURCE(CBitmapRes, "ico")
IMPLEMENT_RESOURCE_EXT(CBitmapRes, Bmp, "bmp")

void CSprRes::Clear()
{
    // retail steps before the delete (as CResMgr::Clear): delete *it++
    std::vector<CSprRgbaFrame*>::iterator it = m_frames.begin();
    while (it != m_frames.end())
        delete *it++;
    m_frames.erase(m_frames.begin(), m_frames.end());
}

// 00422380 (trial 00421D80)
CSprRgbaFrame::~CSprRgbaFrame()
{
    m_decal.Release();
}

bool CSprRes::Load(const char* name)
{
    CFileStream file;
    if (!file.Open(name, 0))
    {
        ErrorBox((std::string("Spr : Cannot find File : ") + std::string(name)).c_str());
        return false;
    }

    WORD header[3];
    file.Read(header, 6);
    if (header[0] != 0x5053)
    {
        ErrorBox("Illegal File Format");
        ErrorBox(name);
        return false;
    }
    if (header[1] > 0x101)
        ErrorBox("Unsupported Version. Content may be corrupted");

    m_count = header[2];
    if (header[1] > 0x100)
    {
        // The file carries its own palette in its last 0x400 bytes.
        file.Seek(-0x400, 2);
        file.Read(g_palette, 0x400);
        file.Seek(6, 0);
    }

    for (int n = 0; n < m_count; n++)
    {
        WORD size[2];
        file.Read(size, 4);
        CSprRgbaFrame* frame = new CSprRgbaFrame;
        frame->m_width = size[0];
        frame->m_height = size[1];

        WORD* pixels = (WORD*)operator new(frame->m_height * frame->m_width * 2);
        BYTE* indices = (BYTE*)operator new(frame->m_height * frame->m_width);
        file.Read(indices, frame->m_height * frame->m_width);
        for (int y = 0; y < frame->m_height; y++)
        {
            for (int x = 0; x < frame->m_width; x++)
            {
                int i = indices[frame->m_width * y + x];
                if (i == 0)
                {
                    pixels[frame->m_width * y + x] = 0;
                    continue;
                }
                // g_palette entries are r, g, b, a bytes; ARGB1555.
                const BYTE* c = (const BYTE*)&g_palette[i];
                WORD v = (WORD)((((c[0] & 0xF8) << 5) | (c[1] & 0xF8)) << 2 | (c[2] >> 3));
                if (v == 0)
                    pixels[frame->m_width * y + x] = 0x8001;
                else
                    pixels[frame->m_width * y + x] = v | 0x8000;
            }
        }
        frame->m_decal.Create(frame->m_width, frame->m_height);
        frame->m_decal.Upload(frame->m_width, frame->m_height, pixels);
        operator delete(pixels);
        operator delete(indices);
        m_frames.push_back(frame);
    }
    file.Close();
    return true;
}

// ---------------------------------------------------------------------

void CBitmapRes::Clear()
{
    m_width = 0;
    m_height = 0;
    for (unsigned int i = 0; i < m_rows.size(); i++)
        operator delete(m_rows[i]);
    m_rows.erase(m_rows.begin(), m_rows.end());
}

// adapted from src/ArcExe res_display.cpp (evidence: 00424C70) CBitmapRes::Load: the later body
// reads through a CMemFile, rounds the width, handles 8 bit pictures and picks the 16 bit
// layout from g_d; the Beta reads the CFileStream directly, takes 24 bit only, packs
// 5:5:5 at bits 11/6/0 always, and its alpha threshold is 5, not 1 (all from the Beta bytes).
bool CBitmapRes::Load(const char* name)
{
    CFileStream file;
    BITMAPFILEHEADER bf;
    BITMAPINFO info;
    int y;
    BYTE* pixels;           // the alpha picture
    BYTE* rgb;              // the 24-bit picture, 3 bytes per pixel
    WORD* packed;           // allocated and freed, never used

    Clear();
    file.Open(name, 0);

    file.Read(&bf, sizeof(BITMAPFILEHEADER));
    if (bf.bfType != 0x4D42)                    // "BM"
        return false;
    file.Read(&info, sizeof(BITMAPINFOHEADER));
    if (info.bmiHeader.biBitCount != 24)
    {
        ErrorBox("Only 16M color format supported");
        return false;
    }

    m_width = info.bmiHeader.biWidth;
    m_height = info.bmiHeader.biHeight;

    // The rows of a .bmp are stored bottom-up.
    rgb = new BYTE[m_width * m_height * 3];
    packed = new WORD[m_width * m_height];
    file.Seek(bf.bfOffBits, 0);
    for (y = m_height - 1; y >= 0; y--)
    {
        memset(rgb + y * m_width * 3, 0, m_width * 3);
        file.Read(rgb + y * m_width * 3, m_width * 3);
    }
    file.Close();

    std::string maskName = std::string("a_") + std::string(name);
    if (!FileExists(maskName.c_str()))
    {
        // Without an alpha picture: magenta is transparent.
        for (y = 0; y < m_height; y++)
        {
            int size = 0;
            BYTE* first;
            BYTE work[2048];
            BYTE* rle;
            int x = 0;
            int k = 0;
            int len;
            BYTE* cur;

        nextRun:
            cur = rgb + (y * m_width + x) * 3;
            for (len = 0; x < m_width; len++, x++)
            {
                int b = cur[0];
                int g = cur[1];
                int r = cur[2];
                if (r != 0xFF || g != 0 || b != 0xFF)
                    break;
                cur += 3;
            }
            if (len > 0)
            {
                work[size++] = 0;
                work[size++] = LOBYTE(len);
                work[size++] = HIBYTE(len);
            }
            if (x >= m_width)
                goto rowDone;

            cur = rgb + (y * m_width + x) * 3;
            first = cur;
            for (len = 0; x < m_width; len++, x++)
            {
                int b = cur[0];
                int g = cur[1];
                int r = cur[2];
                if (r == 0xFF && g == 0 && b == 0xFF)
                    break;
                cur += 3;
            }
            work[size++] = 2;
            work[size++] = LOBYTE(len);
            work[size++] = HIBYTE(len);
            cur = first;
            for (k = 0; k < len; k++)
            {
                WORD col;
                int b = cur[0];
                int g = cur[1];
                int r = cur[2];
                col = ((r << 8) & 0xF800) | ((g << 3) & 0x7C0) | ((b >> 3) & 0x1F);
                work[size++] = LOBYTE(col);
                work[size++] = HIBYTE(col);
                cur += 3;
            }
            if (x < m_width)
                goto nextRun;

        rowDone:
            rle = new BYTE[size];
            memcpy(rle, work, size);
            m_rows.push_back(rle);
        }
    }
    else
    {
        // With an alpha picture "a_" + name (8-bit).
        file.Open(maskName.c_str(), 0);
        file.Read(&bf, sizeof(BITMAPFILEHEADER));
        if (bf.bfType != 0x4D42)
            return false;
        file.Read(&info, sizeof(BITMAPINFOHEADER));
        if (info.bmiHeader.biBitCount != 8)
        {
            ErrorBox("Only 256 color format supported");
            return false;
        }

        // sized from the alpha picture, filled with the colour picture's rows
        pixels = new BYTE[info.bmiHeader.biWidth * info.bmiHeader.biHeight];
        file.Seek(bf.bfOffBits, 0);
        for (y = m_height - 1; y >= 0; y--)
        {
            memset(pixels + y * m_width, 0, m_width);
            file.Read(pixels + y * m_width, m_width);
        }
        file.Close();

        for (y = 0; y < m_height; y++)
        {
            int size = 0;
            BYTE work[2048];
            BYTE* rle;
            int x = 0;

            while (x < m_width)
            {
                BYTE* ap = pixels + y * m_width + x;
                int alpha = *ap;                // Beta: no ++ here, so each run re-reads its first pixel
                WORD count = 0;
                if (alpha < 5)
                {
                    while (alpha < 5 && x + count < m_width)
                    {
                        alpha = *ap++;
                        count++;
                    }
                    work[size++] = 0;
                    work[size++] = LOBYTE(count);
                    work[size++] = HIBYTE(count);
                }
                else if (alpha == 0xFF && x + count < m_width)
                {
                    while (alpha == 0xFF && x + count < m_width)
                    {
                        alpha = *ap++;
                        count++;
                    }
                    work[size++] = 2;
                    work[size++] = LOBYTE(count);
                    work[size++] = HIBYTE(count);
                    BYTE* cur = rgb + (y * m_width + x) * 3;
                    for (int i = 0; i < count; i++)
                    {
                        WORD col;
                        int b = cur[0];
                        int g = cur[1];
                        int r = cur[2];
                        col = ((r << 8) & 0xF800) | ((g << 3) & 0x7C0) | ((b >> 3) & 0x1F);
                        work[size++] = LOBYTE(col);
                        work[size++] = HIBYTE(col);
                        cur += 3;
                    }
                }
                else
                {
                    while (alpha != 0xFF && alpha >= 5 && x + count < m_width)
                    {
                        alpha = *ap++;
                        count++;
                    }
                    work[size++] = 1;
                    work[size++] = LOBYTE(count);
                    work[size++] = HIBYTE(count);
                    BYTE* p2 = rgb + (y * m_width + x) * 3;
                    BYTE* ap2 = pixels + y * m_width + x;
                    for (int i = 0; i < count; i++)
                    {
                        int b = p2[0];
                        int g = p2[1];
                        int r = p2[2];
                        work[size++] = *ap2;
                        work[size++] = (BYTE)b;
                        work[size++] = (BYTE)g;
                        work[size++] = (BYTE)r;
                        p2 += 3;
                        ap2++;
                    }
                }
                x += count;
            }
            rle = new BYTE[size];
            memcpy(rle, work, size);
            m_rows.push_back(rle);
        }
        delete pixels;
    }

    delete rgb;
    delete packed;
    return true;
}

// 00424B70 (trial 004245A0) (Create calls it, so it is not inline)
CBitmapRes::CBitmapRes()
{
}

// 00422280 (trial 00421C80) (Create calls it, so it is not inline)
CSprRes::CSprRes()
{
    m_count = 0;
}

// ---- the sprite manager -------------------------------------------------------------
// CSprMgr (004227E0-00423110) is in this unit, as in the Beta: its rows sit inside
// res_spr's range (module "sprres"), and GetSprite 00422B40 keeps no EH state around
// new CSprRes, which VC6 does only when the constructor's body (00422280, above) is in the
// same unit. (spr_mgr.cpp is gone.)

CSprMgr g_sprMgr;                           // 004A6A18

void CSprMgr::Clear()
{
    std::map<std::string, CSprRes*>::iterator s = m_sprites.begin();
    while (s != m_sprites.end())
    {
        if (s->second != 0)
            delete s->second;
        s++;
    }
    m_sprites.erase(m_sprites.begin(), m_sprites.end());

    std::map<std::string, CActRes*>::iterator a = m_acts.begin();
    while (a != m_acts.end())
    {
        if (a->second != 0)
            delete a->second;
        a++;
    }
    m_acts.erase(m_acts.begin(), m_acts.end());
}

CSprRes* CSprMgr::GetSprite(std::string name)
{
    std::map<std::string, CSprRes*>::iterator it = m_sprites.find(name);
    if (it != m_sprites.end())
        return it->second;

    SetBasePath(g_spriteDir);
    CSprRes* sprite = new CSprRes;
    BOOL ok = sprite->Load(name.c_str());
    if (ok)
    {
        m_sprites.insert(std::pair<std::string, CSprRes*>(name, sprite));
        return sprite;
    }
    delete sprite;
    ErrorBox("Sprite Not found");
    ErrorBox(name.c_str());
    return 0;
}

CActRes* CSprMgr::GetAct(std::string name)
{
    std::map<std::string, CActRes*>::iterator it = m_acts.find(name);
    if (it != m_acts.end())
        return it->second;

    CActRes* act = new CActRes;
    SetBasePath(g_spriteDir);
    BOOL ok = act->Load(name.c_str());
    if (ok)
    {
        m_acts.insert(std::pair<std::string, CActRes*>(name, act));
        return act;
    }
    delete act;
    ErrorBox("Actite Not found");
    ErrorBox(name.c_str());
    return 0;
}
