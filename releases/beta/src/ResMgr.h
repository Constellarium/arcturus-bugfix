// ResMgr.h - the resource manager that each CFrame owns (0x30 bytes at
// CFrame+0x0C), and the global one that all frames share.
// Code 00406D00 (trial 00406BE0)-0040B830 (the word splitter and the STL helpers in that
// range are in tokenize.cpp and the library).
//
// Three maps. A frame's setup script (CFrame::m_script, ".ini") fills them:
//   "load <type> <file>"  create a resource for the extension <type>, keep it
//                         under <file> in m_named and, by type, in m_byType,
//                         and load the file into it;
//   "set <key> <value>"   store a string in m_vars.
// Get(name) finds a resource by file name: in this manager, then in the
// global one, and otherwise loads it from the file (the extension picks the
// class).
//
// The DVD's CResMgr (src/ArcExe/ResMgr.h) grew out of this: it keeps the
// same maps but adds folders, lock counts and unloading.

#ifndef TRIAL_RESMGR_H
#define TRIAL_RESMGR_H

#include "Common.h"
#include "Res.h"

class CResMgr
{
public:
    CResMgr();                              // 00406D00 (trial 00406BE0) (a second copy, 00407A00 (trial 00407940), builds the global one)
    ~CResMgr();                             // 00406EE0 (trial 00406DC0)
    void Clear();                           // 00407010 (trial 00406EF0) delete every resource, empty the maps
    // 00407090 (trial 00406F70): run a setup script. ".ini" is appended to the name when it
    // has no such text in it.
    void RunScript(std::string script);
    // trial 00408170: the resource for a file name; 0 (and two message boxes) when
    // there is no such file.
    CRes* Get(std::string name);
    // 004087C0 (trial 00408610): the resource kept under `name`, or 0. No loading.
    CRes* Find(const std::string& name);
    // 004354E0 (trial 00434CF0): the last resource that "load <type> <file>" made for a type;
    // when this manager has none, the global manager's entry (0 if it has
    // none either; the lookup there creates an empty entry).
    CRes* GetByType(std::string type);
    // trial 0043C4F0: a "set" value; the global manager's when there is none here
    // (an empty string, entered into the global map, if it has none either).
    std::string GetVar(std::string key);
    // trial 0043C940: is there a "set" value in this manager?
    bool HasVar(std::string key);

    std::map<std::string, CRes*>        m_named;   // +0x00 file name -> resource (owned)
    std::map<std::string, CRes*>        m_byType;  // +0x10 type -> the last resource of it
    std::map<std::string, std::string>  m_vars;    // +0x20 "set" values
};

// 004076E0 (trial 004075C0): a new resource for a file extension, made by the prototype that
// the extension is registered for (see Res.h); 0 when the prototype is
// not a CRes.
CRes* CreateResource(std::string ext);

// 004079B0 (trial 004078F0): the manager that all frames share (object 004951D8, built at
// first use by the 00407A00 (trial 00407940) copy of the constructor).
CResMgr* GetGlobalResMgr();

// 0040B050 (trial 0040AE30): true when the name can be opened through the VFS or, failing
// that, as a plain file.
int FileExists(const char* name);

#endif // TRIAL_RESMGR_H
