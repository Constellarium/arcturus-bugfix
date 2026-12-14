// res_spr.cpp - CSprRes and CBitmapRes (00421BC0-00424700).

#include "Common.h"
#include "ResSpr.h"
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

// 00421D80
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

// (the run headers and the 16 bit pixels are written in place at each use, as retail)

bool CBitmapRes::Load(const char* name)
{
    CFileStream file;
    Clear();
    file.Open(name, 0);

    BYTE fileHeader[14];
    file.Read(fileHeader, 14);
    if (*(WORD*)fileHeader != 0x4D42)
        return false;

    BYTE info[0x28];
    file.Read(info, 0x28);
    if (*(WORD*)(info + 14) != 0x18)
    {
        ErrorBox("Only 16M color format supported");
        return false;
    }
    m_height = *(int*)(info + 8);
    m_width = *(int*)(info + 4);
    BYTE* rgb = (BYTE*)operator new(m_height * m_width * 3);
    BYTE* unused = (BYTE*)operator new(m_width * m_height * 2);     // allocated and freed, never used

    // The rows are stored bottom up; keep them top down.
    file.Seek(*(int*)(fileHeader + 10), 0);
    for (int y = m_height - 1; y >= 0; y--)
        file.Read(rgb + m_width * y * 3, m_width * 3);
    file.Close();

    std::string alphaName = std::string("a_") + std::string(name);
    BYTE run[2048];

    if (!FileExists(alphaName.c_str()))
    {
        // No alpha file: magenta (255, 0, 255) is transparent, the rest opaque.
        for (int y = 0; y < m_height; y++)
        {
            unsigned int pos = 0;
            int x = 0;
            int width = m_width;
            int rowStart = width * y;
            do
            {
                const BYTE* p = rgb + (rowStart + x) * 3;
                int n = 0;
                if (width <= x)
                    break;
                do
                {
                    if (p[2] != 0xFF || p[1] != 0 || p[0] != 0xFF)
                        break;
                    p += 3;
                    n++;
                    x++;
                } while (x < width);
                if (n > 0)
                {
                    run[pos] = 0;
                    run[pos + 1] = (BYTE)n;
                    run[pos + 2] = (BYTE)(n >> 8);
                    pos += 3;
                }
                if (width <= x)
                    break;
                const BYTE* start = rgb + (rowStart + x) * 3;
                n = 0;
                p = start;
                do
                {
                    if (p[2] == 0xFF && p[1] == 0 && p[0] == 0xFF)
                        break;
                    p += 3;
                    n++;
                    x++;
                } while (x < width);
                run[pos] = 2;
                run[pos + 1] = (BYTE)n;
                run[pos + 2] = (BYTE)(n >> 8);
                pos += 3;
                for (int i = 0; i < n; i++)
                {
                    WORD v = (WORD)(((((start + i * 3)[2] & 0xF8) << 5 | ((start + i * 3)[1] & 0xF8)) << 3) | ((start + i * 3)[0] >> 3));
                    run[pos] = (BYTE)v;
                    run[pos + 1] = (BYTE)(v >> 8);
                    pos += 2;
                }
            } while (x < width);
            BYTE* row = (BYTE*)operator new(pos);
            memcpy(row, run, pos);
            m_rows.push_back(row);
        }
        operator delete(rgb);
        operator delete(unused);
        return true;
    }

    // The alpha file: an 8 bit .bmp of the same size.
    file.Open(alphaName.c_str(), 0);
    file.Read(fileHeader, 14);
    if (*(WORD*)fileHeader != 0x4D42)
        return false;
    file.Read(info, 0x28);
    if (*(WORD*)(info + 14) != 8)
    {
        ErrorBox("Only 256 color format supported");
        return false;
    }
    BYTE* alpha = (BYTE*)operator new(*(int*)(info + 8) * *(int*)(info + 4));
    file.Seek(*(int*)(fileHeader + 10), 0);
    for (y = m_height - 1; y >= 0; y--)   // build fix: VC6 keeps the earlier for-variable in scope
        file.Read(alpha + m_width * y, m_width);
    file.Close();

    // The run loops below are transcribed as they are: each run counts the
    // pixel that ends it as well (so a run of transparent pixels also
    // skips the first visible one, and an opaque run takes the first
    // blended one as opaque).
    for (y = 0; y < m_height; y++)   // build fix: VC6 keeps the earlier for-variable in scope
    {
        unsigned int pos = 0;
        int width = m_width;
        int rowStart = width * y;
        int x = 0;
        while (x < width)
        {
            const BYTE* a = alpha + rowStart + x;
            unsigned int n = 0;
            BYTE first = *a;
            const BYTE* color = rgb + (rowStart + x) * 3;
            if (first < 5)
            {
                // transparent
                do
                {
                    if (width <= x + (int)(n & 0xFFFF))
                        break;
                    first = *a++;
                    n++;
                } while (first < 5);
                run[pos] = 0;
                run[pos + 1] = (BYTE)n;
                run[pos + 2] = (BYTE)(n >> 8);
                pos += 3;
            }
            else
            {
                const BYTE* b = a;
                if (first == 0xFF)
                {
                    // opaque
                    do
                    {
                        if (width <= x + (int)(n & 0xFFFF))
                            break;
                        first = *a++;
                        n++;
                    } while (first == 0xFF);
                    run[pos] = 2;
                    run[pos + 1] = (BYTE)n;
                    run[pos + 2] = (BYTE)(n >> 8);
                    pos += 3;
                    for (unsigned int i = 0; i < (n & 0xFFFF); i++)
                    {
                        WORD v = (WORD)(((((color + i * 3)[2] & 0xF8) << 5 | ((color + i * 3)[1] & 0xF8)) << 3) | ((color + i * 3)[0] >> 3));
                        run[pos] = (BYTE)v;
                        run[pos + 1] = (BYTE)(v >> 8);
                        pos += 2;
                    }
                    x += n & 0xFFFF;
                    continue;
                }
                // partially transparent
                do
                {
                    if (first < 5 || width <= x + (int)(n & 0xFFFF))
                        break;
                    first = *b++;
                    n++;
                } while (first != 0xFF);
                run[pos] = 1;
                run[pos + 1] = (BYTE)n;
                run[pos + 2] = (BYTE)(n >> 8);
                pos += 3;
                for (unsigned int i = 0; i < (n & 0xFFFF); i++)
                {
                    run[pos] = alpha[rowStart + x + i];
                    run[pos + 1] = color[i * 3];
                    run[pos + 2] = color[i * 3 + 1];
                    run[pos + 3] = color[i * 3 + 2];
                    pos += 4;
                }
            }
            x += n & 0xFFFF;
        }
        BYTE* row = (BYTE*)operator new(pos);
        memcpy(row, run, pos);
        m_rows.push_back(row);
    }
    operator delete(alpha);
    operator delete(rgb);
    operator delete(unused);
    return true;
}

// 004245A0 (Create calls it, so it is not inline)
CBitmapRes::CBitmapRes()
{
}

// 00421C80 (Create calls it, so it is not inline)
CSprRes::CSprRes()
{
    m_count = 0;
}
