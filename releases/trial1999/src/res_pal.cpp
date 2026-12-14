// res_pal.cpp - CPalRes (.pal), C3dAttr (.gat) and CWave (.wav).
// Code: CPalRes 00421670-00421A1F, C3dAttr 0041BD00-0041C2CF,
// CWave 00429D10-0042A340.
//
// These are three of the trial's resource loaders. They show the
// engine's early style well: each opens the file with CFileStream, reads
// it in one go, and on failure shows a message box and returns false.

#include "Common.h"
#include "FileStream.h"
#include "ResPal.h"
#include "window.h"

IMPLEMENT_RESOURCE(CPalRes, "pal")      // init 004215C0
IMPLEMENT_RESOURCE(C3dAttr, "gat")      // init 0041BD00
IMPLEMENT_RESOURCE(CWave,   "wav")      // init 00429D10

DWORD g_palette[256];                   // 004A6614

// ---- CPalRes ---------------------------------------------------------

bool CPalRes::Load(const char* name)
{
    CFileStream file;
    if (file.Open(name, 0))
    {
        file.Read(m_colors, 0x400);
        file.Close();
        Apply();
        return true;
    }
    std::string path = name;
    ErrorBox((std::string("Pal :: Cannot find File : ") + path).c_str());
    return false;
}

void CPalRes::Apply()
{
    for (int i = 0; i < 256; i++)
        g_palette[i] = m_colors[i];
}

// ---- C3dAttr ---------------------------------------------------------

void C3dAttr::Free()
{
    // 00414760 (shared with the ground code): delete[] the cells.
    if (m_cells != NULL)
    {
        delete[] m_cells;
        m_cells = NULL;
    }
}
// 0041BCE0, defined before its first use: the array news call it
// directly and with no unwind frame (exp/na2.cpp)
// 0041BCE0 (folded with the other empty constructors)
CAttrCell::CAttrCell()
{
}


void C3dAttr::Alloc(int width, int height)
{
    Free();
    m_cells = new CAttrCell[width * height];
    m_width = width;
    m_height = height;
}

bool C3dAttr::Load(const char* name)
{
    CFileStream file;
    file.Open(name, 0);

    char magic[8];
    file.Read(magic, 4);
    magic[4] = 0;
    if (strcmp(magic, "GRAT") != 0)
    {
        // "Block Attr is an old GAT version that is not supported.
        //  Fix it with the new version of RPGSTUDIO." (Korean, CP949)
        ErrorBox("Block Attr \xc0\xcc \xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 "
                 "\xbf\xbe\xb9\xf6\xc1\xaf\xc0\xc7 GAT \xc6\xc4\xc0\xcf\xc0\xd4\xb4\xcf\xb4\xd9. "
                 "\xbb\xf5 \xb9\xf6\xc1\xaf\xc0\xc7 RPGSTUDIO \xbf\xa1\xbc\xad "
                 "\xb1\xb3\xc1\xa4\xc7\xcf\xbc\xbc\xbf\xe4");
        return false;
    }

    BYTE major, minor;
    file.Read(&major, 1);
    file.Read(&minor, 1);
    if (major == 1 && minor < 3)
    {
        int width, height;
        file.Read(&width, 4);
        file.Read(&height, 4);
        Alloc(width, height);
        file.Read(m_cells, width * height * sizeof(CAttrCell));
        file.Close();
    }
    else
    {
        ErrorBox("C3dAttr::Unsupported Version");
    }
    return true;
}

DWORD C3dAttr::GetType(float x, float z)
{
    int cx = (int)(x / m_unit);
    int cz = (int)(z / m_unit);
    if (cx < 0 || cz < 0 || cx >= m_width || cz >= m_height)
    {
        ErrorBoxCaption((int)x);        // "%d\n" message boxes with the position
        ErrorBoxCaption((int)z);
        return 0;
    }
    return m_cells[cz * m_width + cx].type;
}

float C3dAttr::GetHeight(float x, float z)
{
    int cx = (int)(x / m_unit);
    int cz = (int)(z / m_unit);
    const CAttrCell* c = &m_cells[cz * m_width + cx];
    float fx = x - cx * m_unit;
    float fz = z - cz * m_unit;
    float a = (c->height[2] - c->height[0]) * fx / m_unit + c->height[0];
    float b = (c->height[3] - c->height[1]) * fx / m_unit + c->height[1];
    return (b - a) * fz / m_unit + a;
}

// ---- CWave -----------------------------------------------------------

void CWave::Unload()
{
    if (m_ready)
    {
        m_buffer.Stop();
        m_ready = 0;
    }
    if (m_file != NULL)
    {
        delete m_file;
        m_file = NULL;
        m_dataSize = 0;
        m_format = NULL;
        m_data = NULL;
        m_ready = 0;
    }
    m_buffer.Release();
}

bool CWave::Load(const char* name)
{
    CFileStream stream;
    if (!stream.Open(name, 0))
    {
        std::string path = name;
        ErrorBox((std::string("Wave :: Cannot find File : ") + path).c_str());
        return false;
    }

    Unload();
    m_file = (BYTE*)operator new(stream.GetSize());
    stream.Read(m_file, stream.GetSize());
    stream.Close();

    // Walk the RIFF chunks for "fmt " and "data".
    DWORD* chunk = (DWORD*)m_file;
    if (chunk[0] != 0x46464952)         // 'RIFF'
    {
        ErrorBox("Not Even RIFF");
        return false;
    }
    if (chunk[2] != 0x45564157)         // 'WAVE'
    {
        ErrorBox("Not a WAV");
        return false;
    }
    DWORD* p = chunk + 3;
    DWORD* end = (DWORD*)((BYTE*)p + chunk[1] - 4);
    while (p < end)
    {
        DWORD size = p[1];
        DWORD* body = p + 2;
        if (p[0] == 0x20746d66)         // 'fmt '
        {
            if (m_format == NULL)
            {
                if (size < 14)
                {
                    ErrorBox("Not a WAV");
                    return false;
                }
                m_format = (WAVEFORMATEX*)body;
                if (m_data != NULL && m_dataSize != 0)
                    break;
            }
        }
        else if (p[0] == 0x61746164)    // 'data'
        {
            if (m_data == NULL || m_dataSize == 0)
            {
                m_data = (BYTE*)body;
                m_dataSize = size;
                if (m_format != NULL)
                    break;
            }
        }
        p = (DWORD*)((BYTE*)body + ((size + 1) & ~1));
    }
    m_buffer.Create(m_dataSize, m_data, m_format);
    return true;
}

// 0041BF20 (Create calls it, so it is not inline)
C3dAttr::C3dAttr()
{
    m_cells = NULL;
    m_width = 0;
    m_height = 0;
    m_unit = 5;                             // 5 world units per cell
}

// 00429F70 (Create calls it, so it is not inline)
CWave::CWave()
{
    m_dataSize = 0;
    m_format = NULL;
    m_data = NULL;
    m_file = NULL;
    m_ready = 0;
}
