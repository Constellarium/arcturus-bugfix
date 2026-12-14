// textres.cpp - CTextRes (00427550-00427B8F, FindLabel 00427B90).

#include "Common.h"
#include <strstrea.h>
#include "TextRes.h"
#include "FileStream.h"
#include "window.h"

IMPLEMENT_RESOURCE(CTextRes, "scr")         // static registrar at 004A6AC0

void CTextRes::Unload()
{
    m_lines.erase(m_lines.begin(), m_lines.end());
}

// Read the whole file and keep every line (up to 999 characters; a longer
// line is split by getline). Unlike the later game's loader this one does
// not clear the old lines first.
bool CTextRes::Load(const char* name)
{
    char line[1000];
    CFileStream file;

    file.Open(name, 0);
    DWORD size = file.GetSize();
    char* data = new char[size + 1];
    file.Read(data, size);
    file.Close();
    data[size] = 0;

    istrstream in(data);
    while (in)
    {
        in.getline(line, 1000, '\n');
        m_lines.push_back(std::string(line));
    }
    delete[] data;
    return true;
}

int CTextRes::FindLabel(std::string label)
{
    for (int i = 0; i < (int)m_lines.size(); i++)
    {
        if (m_lines[i].find(label) != std::string::npos)
            return i;
    }
    return -1;
}

std::string CTextRes::GetLine(int line)
{
    if (line >= m_lines.size())         // 00427D20: one unsigned compare (size() is 0 when empty)
    {
        ErrorBox("Error in GetLine :: illegal range");
        ErrorBoxCaption(line);
        ErrorBoxCaption(m_lines.size());
    }
    return m_lines[line];
}
