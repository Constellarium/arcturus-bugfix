// script.cpp - CScript and CMacroScript (004265F0-00427707).

#include "Common.h"
#include <strstrea.h>
#include <stdlib.h>
#include "Script.h"
#include "Tokenize.h"
#include "FileStream.h"

IMPLEMENT_RESOURCE(CScript, "script")       // static registrar at 004A6AF8
IMPLEMENT_RESOURCE(CMacroScript, "macro")   // static registrar at 004A6AD8

// ---- CScript ---------------------------------------------------------

void CScript::Unload()
{
    std::vector<CScriptLine*>::iterator iter = m_lines.begin();
    while (iter != m_lines.end())
    {
        delete *iter;
        iter++;
    }
    m_lines.erase(m_lines.begin(), m_lines.end());
}

// Each line of up to 127 characters is split into words; the first word
// is the name, the others are read as numbers. A line with more than nine
// words writes past m_arg: the code has no check. Kept as it is.
bool CScript::Load(const char* name)
{
    char line[128];
    std::string unused;                 // never used: retail constructs an empty string first and destroys it last
    CFileStream file;                   // constructed before the word list (retail EH states)
    std::vector<std::string> words;
    file.Open(name, 0);                 // the whole file, read in place (retail has no helper)
    DWORD size = file.GetSize();
    char* data = new char[size + 1];
    file.Read(data, size);
    file.Close();
    data[size] = 0;
    istrstream in(data);

    while (in)
    {
        in.getline(line, 128, '\n');
        Tokenize(words, std::string(line));
        if (words.size() != 0)
        {
            CScriptLine* entry = new CScriptLine;
            entry->m_name = words[0];
            for (int i = 0; i < (int)words.size() - 1; i++)
                entry->m_arg[i] = atoi(words[i + 1].c_str());
            m_lines.push_back(entry);
        }
    }
    delete[] data;
    return true;
}

// ---- CMacroScript ----------------------------------------------------

bool CMacroScript::Load(const char* name)
{
    char line[1000];
    CFileStream file;                   // constructed before the word list (retail EH states)
    std::vector<std::string> words;
    file.Open(name, 0);                 // the whole file, read in place (retail has no helper)
    DWORD size = file.GetSize();
    char* data = new char[size + 1];
    file.Read(data, size);
    file.Close();
    data[size] = 0;
    istrstream in(data);

    while (in)
    {
        in.getline(line, 1000, '\n');
        Tokenize(words, std::string(line));
        if (words.size() == 0)
            continue;
        if (words[0] == "#macro")
        {
            m_current = atoi(words[1].c_str());
        }
        else if (words[0] != "#end")
        {
            // Any other line is kept whole under its first word, a number.
            int key = atoi(words[0].c_str());
            // insert keeps the first line when a key repeats.
            m_groups[m_current].insert(std::make_pair(key, std::string(line)));
        }
    }
    delete[] data;
    return true;
}
