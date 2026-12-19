// ResMgr.h - the resource manager CResMgr.
//
// There is one manager, a function-local static returned by GetResMgr.
// It keeps five maps keyed by std::string:
//   +0x00  the loaded resources, by lowercase file name
//   +0x10  the prototypes, by file extension (filled by the registrars)
//   +0x20  the folder of each extension
//   +0x30  the "set" values of the start-up script global.ini
//   +0x40  the "set" values of the current world script, and "world"

#ifndef ARC_RESMGR_H
#define ARC_RESMGR_H

#include "Common.h"
#include <map>

class CRes;

typedef std::map<std::string, CRes*>      CResMap;
typedef std::map<std::string, std::string> CStringMap;

class CResMgr
{
public:
    CResMgr();                          // 0046062D
    // Inline: free everything, then the maps destroy
    // themselves.
    ~CResMgr() { FreeAll(); }

    // Run the start-up script global.ini.
    void RunGlobalScript(std::string name);
    // Run a world setup script ("load <type> <file>" lines).
    void RunWorldScript(std::string name);
    // Register the prototype of a resource class for a file
    // extension and the folder its files are kept in.
    void Register(std::string ext, std::string folder, CRes* prototype);
    // Free every loaded resource and every prototype, and empty
    // all maps (shutdown).
    void FreeAll();
    // Unload and delete every loaded resource.
    void FreeLoaded();
    // Delete the unlocked resources that have not been used
    // for g_staleTime ms, then forget the world script values.
    void EvictIdle();
    // Look up a resource by file name and load it on first
    // use. Returns 0 (after an error message) when the file does not
    // exist or its extension is not registered. Callers cast the result
    // to the class they expect.
    CRes* Get(const char* name);
    // Inline: the same for a std::string.
    CRes* Get(std::string name) { return Get(name.c_str()); }
    // Inline, defined in res_mgr.cpp: a new empty object of
    // the class registered for `ext`.
    CRes* CreateEmpty(const std::string& ext);
    // The file name a loaded resource is kept under.
    std::string FindName(CRes* res);
    // Delete one loaded resource and drop its entry.
    void Free(CRes* res);
    // The lock count that protects a resource
    // from EvictIdle.
    void Lock(CRes* res);
    void Unlock(CRes* res);
    // Keep everything loaded now; later delete
    // everything loaded since (battles and cutscenes).
    void MarkAll();
    void SweepUnmarked();
    // Nonzero if `res` is a loaded resource. No callers.
    int  IsLoaded(CRes* res);
    // Inline: the number of loaded resources, shown by the debug overlay.
    int  GetLoadedCount() { return m_loaded.size(); }
    // The value of a script key, the world script's first, then the
    // global one's, else "". Bug: the global lookup is compared against
    // the world map's end, so it never matches and the global value is
    // BUG-RES-033: m_global.find(key) was compared against m_world.end() instead of m_global.end().
    std::string GetValue(std::string key)
    {
        if (m_world.find(key) == m_world.end()) {
            if (m_global.find(key) == m_global.end())
                return "";
            return m_global[key];
        }
        return m_world[key];
    }
    // Whether the world script sets `key`.
    bool HasWorldKey(std::string key)
    {
        if (m_world.find(key) == m_world.end())
            return false;
        return true;
    }

    CResMap    m_loaded;    // +0x00
    CResMap    m_types;     // +0x10
    CStringMap m_folders;   // +0x20
    CStringMap m_global;    // +0x30
    CStringMap m_world;     // +0x40
};

CResMgr* __cdecl GetResMgr();   // 004605E0 (explicit: the project is /Gr)

#endif // ARC_RESMGR_H
