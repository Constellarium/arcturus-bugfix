// res_pal.cpp - CPalRes (.pal) and C3dAttr (.gat).
// Code (trial addresses): CPalRes 00421670-00421A1F, C3dAttr 0041BD00-0041C2CF.
// CWave, which the trial tree kept here, is its own unit in the Beta (wave.cpp):
// its static initialiser sits at the start of its own code (0042A330).
//
// These are three of the trial's resource loaders. They show the
// engine's early style well: each opens the file with CFileStream, reads
// it in one go, and on failure shows a message box and returns false.

#include "Common.h"
#include "FileStream.h"
#include "ResPal.h"
#include "window.h"

IMPLEMENT_RESOURCE(CPalRes, "pal")      // init 00421BC0 (trial 004215C0)
IMPLEMENT_RESOURCE(C3dAttr, "gat")      // init 004196F0 (trial 0041BD00)

DWORD g_palette[256];                   // 004A6614

// ---- CPalRes ---------------------------------------------------------

bool CPalRes::Load(const char* name)
{
    CFileStream file;
    if (!file.Open(name, 0))            // Beta: the error path first
    {
        std::string path = name;
        ErrorBox((std::string("Pal :: Cannot find File : ") + path).c_str());
        return false;
    }
    file.Read(m_colors, 0x400);
    file.Close();
    Apply();
    return true;
}

void CPalRes::Apply()
{
    for (int i = 0; i < 256; i++)
        g_palette[i] = m_colors[i];
}

// ---- C3dAttr ---------------------------------------------------------

void C3dAttr::Free()
{
    // trial 00414760 (shared with the ground code): delete[] the cells.
    if (m_cells != NULL)
    {
        delete[] m_cells;
        m_cells = NULL;
    }
}
// 004196D0 (trial 0041BCE0), defined before its first use: the array news call it
// directly and with no unwind frame (exp/na2.cpp)
// 004196D0 (trial 0041BCE0) (folded with the other empty constructors)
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

    char sig[] = "GRAT";                // Beta: a local copy of the signature
    char magic[5];                      // 5: the slot order follows the size (B2)
    file.Read(magic, 4);
    magic[4] = 0;
    if (strcmp(magic, sig) != 0)
    {
        // "Block Attr is an old GAT version that is not supported.
        //  Fix it with the new version of RPGSTUDIO." (Korean, CP949)
        ErrorBox("Block Attr \xc0\xcc \xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 "
                 "\xbf\xbe\xb9\xf6\xc1\xaf\xc0\xc7 GAT \xc6\xc4\xc0\xcf\xc0\xd4\xb4\xcf\xb4\xd9. "
                 "\xbb\xf5 \xb9\xf6\xc1\xaf\xc0\xc7 RPGSTUDIO \xbf\xa1\xbc\xad "
                 "\xb1\xb3\xc1\xa4\xc7\xcf\xbc\xbc\xbf\xe4");
        return false;
    }

    int width, height;                  // Beta: function scope (their own stack slots)
    {
        // Beta: the version bytes are block scoped (major reuses the dead `name` slot).
        BYTE major, minor;
        file.Read(&major, 1);
        file.Read(&minor, 1);
        if (major == 1 && minor <= 2)
        {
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
    }
    return true;
}

DWORD C3dAttr::GetType(float x, float z)
{
    // Beta: the map is centred on the origin (half the grid is added first).
    float unit = (float)m_unit;
    int cx = (int)((m_width * unit * 0.5f + x) / unit);
    int cz = (int)((m_height * unit * 0.5f + z) / unit);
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
    // Beta: centred as GetType; the cell is interpolated along z first, then x.
    float unit = (float)m_unit;
    float px = m_width * unit * 0.5f + x;
    int cx = (int)(px / unit);
    float pz = m_height * unit * 0.5f + z;
    int cz = (int)(pz / unit);
    const CAttrCell* c = &m_cells[cz * m_width + cx];
    float dz = pz - cz * unit;
    float a = (c->height[2] - c->height[0]) * dz / unit + c->height[0];
    float dx = px - cx * unit;
    float b = (c->height[3] - c->height[1]) * dz / unit + c->height[1];
    return (b - a) * dx / unit + a;
}

// 00419910 (trial 0041BF20) (Create calls it, so it is not inline)
C3dAttr::C3dAttr()
{
    m_cells = NULL;
    m_width = 0;
    m_height = 0;
    m_unit = 5;                             // 5 world units per cell
}
