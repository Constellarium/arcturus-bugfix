// resmgr.cpp - CResMgr (00406D00 (trial 00406BE0)-004087C0 (trial 00408610)) and its helpers.
//
// Most of the bytes in this range are std::map<std::string, ...>
// instantiations (tree insert, erase, find, the node allocator); those are
// library code and are not written out. What the game wrote is the six
// functions below.

#include "Common.h"
#include "ResMgr.h"
#include "FileStream.h"
#include "Tokenize.h"
#include "window.h"
#include <strstream>      // Beta: the standard library's istrstream
#include <direct.h>

// 00406AD0 (trial 004069B0): the extension map, built the first time a registrar asks for it
// (build fix: was only declared; written like GetPrototypeMap, guess).
CResTypeMap* GetResTypeMap()
{
    static CResTypeMap s_resTypes;
    return &s_resTypes;
}

// Each frame has its own manager, and the global one is the same class.
// The binary builds the global one with a second copy of the constructor
// (00407A00 (trial 00407940)) and destroys it with a second destructor (00407B80 (trial 00407AC0)): the
// object is a function-local static.
CResMgr* GetGlobalResMgr()
{
    static CResMgr s_global;
    return &s_global;
}

CResMgr::CResMgr()
{
    // The three maps build themselves (00406D00 (trial 00406BE0)).
}

CResMgr::~CResMgr()
{
    Clear();
}

void CResMgr::Clear()
{
    std::map<std::string, CRes*>::iterator it = m_named.begin();
    while (it != m_named.end())
    {
        // retail keeps the old node (edi), steps, then reads +0x1C: the
        // value is read from the post-increment copy
        delete (it++)->second;
    }
    m_named.erase(m_named.begin(), m_named.end());
    m_byType.erase(m_byType.begin(), m_byType.end());
    m_vars.erase(m_vars.begin(), m_vars.end());
}

CRes* CreateResource(std::string ext)
{
    std::string typeName = (*GetResTypeMap())[ext];
    CObject* prototype = (*GetPrototypeMap())[typeName];
    return dynamic_cast<CRes*>(prototype->Create());
}

CRes* CResMgr::Find(const std::string& name)
{
    std::map<std::string, CRes*>::iterator it = m_named.find(name);
    if (it != m_named.end())
        return it->second;
    return 0;
}

int FileExists(const char* name)        // int: retail mov eax,1 / neg-sbb-inc / xor
{
    if (name == 0 || *name == 0)
        return 0;
    CFileStream file;
    if (file.Open(name, 0))
    {
        file.Close();
        return 1;
    }
    // one exit for the disk test (retail: esi = 0 or the fclose result,
    // then the stream's destructor once)
    int found;
    FILE* f = fopen(name, "rb");
    if (f != 0)
        found = fclose(f) == 0;
    else
        found = 0;
    return found;
}

CRes* CResMgr::Get(std::string name)
{
    if (m_named.find(name) == m_named.end())
    {
        // Another frame (or the title) may have it already.
        CRes* shared = GetGlobalResMgr()->Find(name);
        if (shared != 0)
            return shared;

        SetBasePath(g_currentDir);
        if (!FileExists(name.c_str()))
        {
            ErrorBox("Resource Not Found");
            ErrorBox(name.c_str());
            return 0;
        }

        // The extension is the text after the first '.', in lower case.
        std::string::size_type dot = name.find('.');
        std::string ext = name.substr(dot + 1);
        for (int i = 0; i < (int)ext.size(); i++)
            ext[i] = (char)tolower(ext[i]);

        m_named[name] = CreateResource(ext);
        m_byType[ext] = m_named[name];

        char cwd[0x50];
        _getdcwd(0, cwd, 0x50);
        if (strcmp(g_currentDir, cwd) != 0)
            SetBasePath(g_currentDir);
        m_named[name]->Load(name.c_str());
    }
    return m_named[name];
}

void CResMgr::RunScript(std::string script)
{
    char line[128];
    std::string unused;                 // never used (as in CScript::Load)
    CFileStream file;
    CTokenizer words;

    SetBasePath(g_currentDir);
    if (script.find(".ini") == std::string::npos)
        script.append(".ini");

    if (!file.Open(script.c_str(), 0))
    {
        char cwd[0x50];
        ErrorBox("File Open Error");
        _getdcwd(0, cwd, 0x50);
        ErrorBox(script.c_str());
        ErrorBox(g_currentDir);
        ErrorBox(cwd);
    }
    DWORD size = file.GetSize();
    char* data = new char[size + 1];
    file.Read(data, size);
    file.Close();
    data[size] = 0;

    std::istrstream in(data);
    while (in)
    {
        in.getline(line, 128);
        words.Tokenize(std::string(line));
        if (words.size() == 0)
            continue;
        if (words[0] == "load")
        {
            CRes* res = CreateResource(words[1]);
            m_named[words[2]] = res;
            m_byType[words[1]] = m_named[words[2]];

            char cwd[0x50];
            _getdcwd(0, cwd, 0x50);
            if (strcmp(g_currentDir, cwd) != 0)
                SetBasePath(g_currentDir);
            m_named[words[2]]->Load(words[2].c_str());
        }
        else if (words[0] == "set")
        {
            m_vars[words[1]] = words[2];
        }
    }
    delete[] data;
}

CRes* CResMgr::GetByType(std::string type)
{
    std::map<std::string, CRes*>::iterator it = m_byType.find(type);
    if (it != m_byType.end())
        return it->second;
    return GetGlobalResMgr()->m_byType[type];
}

std::string CResMgr::GetVar(std::string key)
{
    std::map<std::string, std::string>::iterator it = m_vars.find(key);
    if (it != m_vars.end())
        return it->second;
    return GetGlobalResMgr()->m_vars[key];
}

bool CResMgr::HasVar(std::string key)
{
    return m_vars.find(key) != m_vars.end();
}

// 00408E10 (Beta; inferred): the word list's constructor, out of line in this unit.
CTokenizer::CTokenizer(const std::allocator<std::string>& alloc)
    : std::vector<std::string>(alloc)
{
}
