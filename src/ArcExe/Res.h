// Res.h - CRes, the base class of every loadable resource, and the
// resource registrar macros.
//
// A resource class (CWave for .wav, CActRes for .act, ...) registers one
// prototype with the resource manager, keyed by file extension, together
// with the folder its files live in. When the manager is asked for a file
// it has not loaded yet, it takes the prototype for the extension, calls
// its virtual Create (slot 1) for an empty object and then Load (slot 2).
//
// The registration uses the same "tag constructor" trick as the object
// factory in Object.h: one static instance of the class is built with a
// constructor that takes a CRegistrar tag, and that constructor makes and
// registers the real prototype.

#ifndef ARC_RES_H
#define ARC_RES_H

#include "Common.h"
#include "Object.h"
#include "ResMgr.h"

class CRes
{
public:
    CRes() { m_lock = 0; m_keep = false; }  // inline COMDAT 00405350
    virtual ~CRes() {}                  // inline COMDAT 00405380

    // Slot 1: make a new, empty object of the same class.
    virtual CRes* Create() = 0;
    // Slot 2: read the named file. Returns false when it fails.
    virtual bool Load(const char* name) = 0;
    // Slot 3: free what Load allocated. The base version does nothing.
    virtual void Unload() {}            // 005980B0

    int   m_lock;       // +0x04 lock count (set to 0 by the constructor)
    DWORD m_lastUse;    // +0x08 timeGetTime() of the last lookup
    bool  m_keep;       // +0x0C "keep loaded" mark (MarkAll; false by the constructor)
};

// DECLARE_RESOURCE(cls) goes inside the class body. It declares:
//   - the registrar constructor, taking the tag, the extension and the
//     folder, both strings by value. It creates the prototype with new
//     and hands it to CResMgr::Register. As with DECLARE_FACTORY, new cls
//     goes straight into the call; a named local gives one more stack
//     copy and a constructor 16 bytes longer;
//   - Create, slot 1: new cls.
// The base CRes constructor runs as usual; the class's own constructor
// body is skipped for the static instance.
#define DECLARE_RESOURCE(cls)                                  \
public:                                                        \
    cls(CRegistrar, std::string ext, std::string folder)       \
    {                                                          \
        GetResMgr()->Register(ext, folder, new cls);           \
    }                                                          \
    virtual CRes* Create() { return new cls; }

// IMPLEMENT_RESOURCE defines the static registrar instance, for example
// IMPLEMENT_RESOURCE(CWave, "wav", "wav\\").
#define IMPLEMENT_RESOURCE(cls, ext, folder) \
    static cls s_resource##cls(CRegistrar(), std::string(ext), std::string(folder));

#endif // ARC_RES_H
