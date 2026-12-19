// res_texture.cpp - CSprRes, the .spr sprite resource.
//
// A .spr file holds the frames of a
// 2D sprite: palette frames (8-bit indices into a 256-colour palette at
// the end of the file) and, from version 2.0, RGBA frames. Load turns
// each palette frame into 16-bit texels (1555, index 0 transparent) and
// each RGBA frame into an alpha texture.
//
// The original local names are lost. Under /Od VC6 places the locals of
// one scope by a hash of their names, so the names here (sprFrame, pix,
// rawData, dest, ft, rt, ...) were picked to give the same stack layout
// as the original; the code does not depend on them.

#include "Common.h"
#include "App.h"
#include "DataFile.h"
#include "MemFile.h"
#include "Sprite.h"

// The one static CSprRes that registers the prototype.
IMPLEMENT_RESOURCE(CSprRes, "spr", "sprite\\")

CDecal g_sharedDecal;

// The palette of the last .spr file read. Zero-initialised: the
// original has it after the registrar and g_sharedDecal (which are in
// reverse definition order), i.e. in the second .bss group.
static PALETTEENTRY s_palette[256] = { 0 };

CSprRes::CSprRes()
{
    m_count = 0;
}

CSprRes::~CSprRes()
{
    Unload();
}

// Slot 3: delete every frame and empty both lists.
void CSprRes::Unload()
{
    std::vector<CSprFrame*>::iterator ft = m_frames.begin();
    while (ft != m_frames.end())
    {
        delete *ft;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *ft = 0;
#endif
        ++ft;
    }
    m_frames.erase(m_frames.begin(), m_frames.end());

    std::vector<CSprRgbaFrame*>::iterator rt = m_rgbaFrames.begin();
    while (rt != m_rgbaFrames.end())
    {
        delete *rt;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *rt = 0;
#endif
        ++rt;
    }
    m_rgbaFrames.erase(m_rgbaFrames.begin(), m_rgbaFrames.end());
}

// The first six bytes of a .spr file.
struct SprHeader
{
    WORD magic;         // "SP"
    WORD version;       // 0x100, 0x101, 0x200, ...
    WORD count;         // palette frames
};

// The size that comes before each frame.
struct SprSize
{
    WORD w;
    WORD h;
};

// Slot 2: read the .spr file `name`.
bool CSprRes::Load(const char* name)
{
    CDataFile inFile;
    CMemFile memory;

    if (!inFile.Open(name, 0))
    {
        ShowError((std::string("Spr :: Cannot find File : ")
                   + std::string(name)).c_str());
        return false;
    }
    memory.Load(&inFile);
    inFile.Close();

    SprHeader header;
    memory.Read(&header, 6);
    if (header.magic != 0x5053)
    {
        ShowError("Illegal File Format");
        ShowError(name);
        return false;
    }
    // Only a warning: the inFile is read anyway.
    if (header.version > 0x2000)
        ShowError("Unsupported Version. Content may be corrupted");

    m_count = header.count;

    // From version 1.1 the palette is the last 1024 bytes of the inFile.
    if (header.version >= 0x101)
    {
        memory.Seek(-0x400, 2);
        memory.Read(s_palette, 0x400);
        memory.Seek(6, 0);
    }

    WORD nRgbaFrames;
    if (header.version >= 0x200)
        memory.Read(&nRgbaFrames, 2);

    SprSize sprSize;
    for (int i = 0; i < m_count; i++)
    {
        memory.Read(&sprSize, 4);
        // BUG-GFX-005: reject frames larger than 256x256 (64 KB) before reading into rawData.
        if (sprSize.w > 256 || sprSize.h > 256 || (DWORD)sprSize.w * sprSize.h > 0x10000)
        {
            ShowError("Illegal File Format");
            ShowError(name);
            memory.Free();
            return false;
        }
        CSprFrame* sprFrame = new CSprFrame;
        sprFrame->m_width = sprSize.w;
        sprFrame->m_height = sprSize.h;

        WORD* pix = new WORD[sprFrame->m_width * sprFrame->m_height];

        BYTE rawData[0x10000];
        memory.Read(rawData, sprFrame->m_width * sprFrame->m_height);

        for (int y = 0; y < sprFrame->m_height; y++)
        {
            BYTE* src = &rawData[sprFrame->m_width * y];
            WORD* dest = pix + sprFrame->m_width * y;
            for (int x = 0; x < sprFrame->m_width; x++)
            {
                int index = *src++;
                if (index)
                {
                    int color = (s_palette[index].peRed >> 3) << 10
                              | (s_palette[index].peGreen >> 3) << 5
                              | s_palette[index].peBlue >> 3;
                    // Black would be texel 0x8000; it is stored as
                    // 0x8001 instead.
                    if (color)
                        *dest = color | 0x8000;
                    else
                        *dest = 0x8001;
                }
                else
                {
                    *dest = 0;
                }
                dest++;
            }
        }

        if (g_o)
        {
            // Keep the texels; each draw uploads them into the shared
            // decal. Only the sprSize is stored in the sprFrame's own decal.
            sprFrame->m_pixels = pix;
            sprFrame->m_decal.m_width = sprFrame->m_width;
            sprFrame->m_decal.m_height = sprFrame->m_height;
        }
        else
        {
            // Upload now and free the texels. System sprites (cursors
            // and the like) are never halved.
            if (strstr(name, "system"))
            {
                sprFrame->m_noHalf = 1;
                sprFrame->m_decal.Create(sprFrame->m_width, sprFrame->m_height, 0);
                sprFrame->m_decal.Upload(sprFrame->m_width, sprFrame->m_height, pix, 0);
            }
            else
            {
                sprFrame->m_decal.Create(sprFrame->m_width, sprFrame->m_height, -1);
                sprFrame->m_decal.Upload(sprFrame->m_width, sprFrame->m_height, pix, -1);
            }
            delete[] pix;
            pix = 0;
        }
        m_frames.push_back(sprFrame);
    }

    if (header.version >= 0x200)
    {
        for (int j = 0; j < nRgbaFrames; j++)
        {
            memory.Read(&sprSize, 4);
            CSprRgbaFrame* frame = new CSprRgbaFrame;
            frame->m_width = sprSize.w;
            frame->m_height = sprSize.h;

            DWORD* pixels = new DWORD[frame->m_width * frame->m_height];
            memory.Read(pixels, frame->m_width * frame->m_height * 4);
            frame->m_texture.FromRGBA(pixels, frame->m_width, frame->m_height);
            delete[] pixels;
            pixels = 0;
            m_rgbaFrames.push_back(frame);
        }
    }

    memory.Free();
    return true;
}
