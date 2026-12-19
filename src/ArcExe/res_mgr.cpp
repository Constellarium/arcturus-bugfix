// res_mgr.cpp - the resource manager CResMgr.
//
// A note on the local names: VC6 places the locals of a function by a
// hash of their names, so some names below were chosen to give the same
// stack layout as the original.

#include "Common.h"
#include <strstream>
#include "App.h"
#include "DataFile.h"
#include "Tokenizer.h"
#include "Music.h"
#include "ResMgr.h"
#include "Res.h"

// From <direct.h>, which is not in this include set.
extern "C" char* __cdecl _getcwd(char* buffer, int maxlen);

// How long (ms) an unlocked resource may stay unused before
// EvictIdle deletes it. Same value the texture cache uses. It is the
// first .data symbol of this file, so it sits on the boundary with
// display (after display's opacity/wb/rb strings, before this file's
// .ini literals).
DWORD g_staleTime = 8000;

CResMgr* __cdecl GetResMgr()
{
    static CResMgr mgr;
    return &mgr;
}

CResMgr::CResMgr()
{
}

// The start-up script. Lines:
//   load <type> <file>    load <file> now (the type word is not read)
//   set <key> <value>     m_global[key] = value
//   set <key>             m_global[key] = ""
void CResMgr::RunGlobalScript(std::string name)
{
    std::string temp;           // unused
    CDataFile file;
    CTokenizer tokens;

    SetCurrentDir(g_basePath);
    if (name.find(".ini", 0) == -1)
        name += ".ini";
    // The result of Open is not checked: a missing file reads as empty.
    file.Open(name.c_str(), 0);
    int len = file.Size();
    char* contents = new char[len + 1];
    file.Read(contents, len);
    file.Close();
    contents[len] = 0;

    std::istrstream src(contents);
    while (src)
    {
        tokens.ReadLine(src);
        if (tokens.size())
        {
            if (tokens[0] == "load")
            {
                GetResMgr()->Get(tokens[2]);
            }
            else if (tokens[0] == "set")
            {
                if (tokens.size() == 3)
                    m_global[tokens[1]] = tokens[2];
                else
                    m_global[tokens[1]] = "";
            }
        }
    }
    delete[] contents;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the delete.
    contents = 0;
#endif
}

// The world setup script (for example "load rsw noah_room_01.rsw").
//   load <type> <file>    load <file>; m_world["world"] = <file> without
//                         its last four characters (the extension)
//   set <key> <value>     m_world[key] = value
void CResMgr::RunWorldScript(std::string name)
{
    std::string temp;           // unused
    CDataFile file;
    CTokenizer tokens;

    SetCurrentDir(g_basePath);
    if (name.find(".ini", 0) == -1)
        name += ".ini";
    int result = file.Open(name.c_str(), 0);
    char dir[80];               // the current directory, for the message
    if (!result)
    {
        // Only a message: the empty file is then parsed as usual.
        ShowError("File Open Error");
        _getcwd(dir, 80);
        ShowError(name.c_str());
        ShowError(g_basePath);
        ShowError(dir);
    }
    int len = file.Size();
    char* contents = new char[len + 1];
    file.Read(contents, len);
    file.Close();
    contents[len] = 0;

    std::istrstream src(contents);
    while (src)
    {
        tokens.ReadLine(src);
        if (tokens.size())
        {
            if (tokens[0] == "load")
            {
                GetResMgr()->Get(tokens[2]);
                tokens[2].resize(tokens[2].size() - 4);
                m_world["world"] = tokens[2];
            }
            else if (tokens[0] == "set")
            {
                m_world[tokens[1]] = tokens[2];
            }
        }
    }
    delete[] contents;
    contents = 0;
}

// Called by the registrar constructors of the resource classes (Res.h)
// while the static objects are built.
void CResMgr::Register(std::string ext, std::string folder, CRes* prototype)
{
    if (m_types.find(ext) == m_types.end())
    {
        m_types[ext] = prototype;
        m_folders[ext] = folder;
    }
    else
    {
        ShowError("fucking Error");
        // The DVD has a leftover debug string here that no code refers to.
        "\n\nTotal unfreed: %d\n";
        delete prototype;
        prototype = 0;
    }
}

void CResMgr::FreeAll()
{
    FreeLoaded();
    CResMap::iterator iter = m_types.begin();
    while (iter != m_types.end())
    {
        std::string name = iter->first;   // unused
        CRes* obj = iter->second;
        delete obj;
        obj = 0;
        iter++;
    }
    m_types.erase(m_types.begin(), m_types.end());
    m_folders.erase(m_folders.begin(), m_folders.end());
    m_global.erase(m_global.begin(), m_global.end());
    m_world.erase(m_world.begin(), m_world.end());
}

void CResMgr::FreeLoaded()
{
    CResMap::iterator iter = m_loaded.begin();
    while (iter != m_loaded.end())
    {
        std::string name = iter->first;   // unused
        iter->second->Unload();
        delete iter->second;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        iter->second = 0;
#endif
        iter++;
    }
    m_loaded.erase(m_loaded.begin(), m_loaded.end());
}

void CResMgr::EvictIdle()
{
    int kept = 0;                           // counted, never read
    DWORD curTime = timeGetTime();
    CResMap::iterator iter = m_loaded.begin();
    while (iter != m_loaded.end())
    {
        std::string name = iter->first;   // unused
        CRes* obj = iter->second;
        if (obj->m_lock == 0 && curTime - obj->m_lastUse > g_staleTime)
        {
            obj->Unload();
            if (obj)
            {
                delete obj;
                obj = 0;
            }
            iter = m_loaded.erase(iter);
        }
        else
        {
            iter++;
            kept++;
        }
    }
    m_world.erase(m_world.begin(), m_world.end());
}

// Defined here rather than in the class: it needs the complete CRes.
inline CRes* CResMgr::CreateEmpty(const std::string& ext)
{
    if (m_types.find(ext) == m_types.end())
    {
        ShowError("Object not found in registry");
        return 0;
    }
    return m_types[ext]->Create();
}

CRes* CResMgr::Get(const char* name)
{
    // lowerName: the cache key; suffix: the extension with its dot;
    // dirName: the folder of the extension.
    char lowerName[256];
    strcpy(lowerName, name);
    strlwr(lowerName);
    std::string extension;
    CResMap::iterator iter;
    iter = m_loaded.find(lowerName);
    if (iter != m_loaded.end())
    {
        iter->second->m_lastUse = timeGetTime();
        return iter->second;
    }

    char suffix[256];
    strcpy(suffix, strrchr(lowerName, '.') ? strrchr(lowerName, '.') : "");
    extension = "";
    for (unsigned int i = 1; i < strlen(suffix); i++)
        extension += (char)tolower(suffix[i]);

    // BUG-RES-021: look up the folder with find() and return 0 if CreateEmpty fails for an unknown extension.
    std::map<std::string, std::string>::iterator folderIt = m_folders.find(extension);
    char dirName[256];
    strcpy(dirName, g_basePath);
    if (folderIt != m_folders.end())
        strcat(dirName, folderIt->second.c_str());
    SetCurrentDir(dirName);
    if (!FileExists(lowerName))
    {
        char msg[256];
        // "Resource lookup error: file %s does not exist"
        sprintf(msg, "\xC0\xDA\xBF\xF8 \xC3\xA3\xB1\xE2 \xBF\xA1\xB7\xAF : "
                     "\xC6\xC4\xC0\xCF %s \xC0\xBA \xC1\xB8\xC0\xE7"
                     "\xC7\xCF\xC1\xF6 \xBE\xCA\xBD\xC0\xB4\xCF\xB4\xD9",
                lowerName);
        ShowError(msg);
        return 0;
    }

    CRes* object = CreateEmpty(extension);
    if (!object)
        return 0;
    // The result of Load is not checked.
    object->Load(lowerName);
    m_loaded.insert(std::pair<std::string, CRes*>(lowerName, object));
    object->m_lastUse = timeGetTime();
    // Loading took time; do not let the frame timer count it.
    ResetFrameTimer();
    return object;
}

std::string CResMgr::FindName(CRes* res)
{
    CResMap::iterator iter = m_loaded.begin();
    while (iter != m_loaded.end())
    {
        if (iter->second == res)
            return iter->first;
        iter++;
    }
    // BUG-RES-020: return an empty string instead of constructing std::string from NULL.
    return "";
}

// Unlike FreeLoaded and EvictIdle, Free does not call Unload first.
void CResMgr::Free(CRes* res)
{
    CResMap::iterator iter = m_loaded.begin();
    while (iter != m_loaded.end())
    {
        if (iter->second == res)
        {
            if (iter->second)
            {
                delete iter->second;
#if !defined(ARC_FAMILY_2001)
                // The 2001 family does not store NULL after the delete.
                iter->second = 0;
#endif
            }
            m_loaded.erase(iter);
            return;
        }
        iter++;
    }
}

void CResMgr::Lock(CRes* res)
{
    res->m_lock++;
    res->m_lastUse = timeGetTime();
}

void CResMgr::Unlock(CRes* res)
{
    res->m_lock--;
    if (res->m_lock < 0)
    {
        char message[256];
        std::string name = FindName(res);
        sprintf(message, "error unlocking resources %s: lock-unlock not match",
                name.c_str());
        ShowError(message);
    }
}

void CResMgr::MarkAll()
{
    CResMap::iterator iter = m_loaded.begin();
    while (iter != m_loaded.end())
    {
        CRes* obj = iter->second;
        obj->m_keep = true;
        iter++;
    }
}

// Like Free, this deletes without calling Unload.
void CResMgr::SweepUnmarked()
{
    int kept = 0;                           // counted, never read
    CResMap::iterator iter = m_loaded.begin();
    while (iter != m_loaded.end())
    {
        CRes* obj = iter->second;
        if (!obj->m_keep)
        {
            delete iter->second;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            iter->second = 0;
#endif
            iter = m_loaded.erase(iter);
        }
        else
        {
            iter++;
            kept++;
        }
    }
}

int CResMgr::IsLoaded(CRes* res)
{
    CResMap::iterator iter = m_loaded.begin();
    while (iter != m_loaded.end())
    {
        if (res == iter->second)
            return 1;
        iter++;
    }
    return 0;
}
