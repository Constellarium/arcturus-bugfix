// Res.h - CRes, the base class of every loadable resource, and the
// registrar macro for resource classes (1999 trial).
//
// Compared with the later game's Res.h (src/ArcExe/Res.h):
//   - CRes has no data members: no lock count, no last-use time, no
//     keep mark. Every constructor in the trial that builds a resource
//     starts its own fields at +4.
//   - A resource class registers by extension only. There is no folder
//     argument: the registrar takes the extension string alone.
//   - The extension -> class table is a std::map<string,string> of
//     extension to RTTI name (accessor 00406AD0 (trial 004069B0)), the same kind of map
//     as the script-name map CNameMap. The prototype itself is kept in
//     the common prototype map under its RTTI name, exactly as for
//     actors.
//
// Vtable of a resource class (all four checked on CPalRes, C3dAttr, CSprRes,
// CWave): slot 0 deleting destructor, 1 Create (new object, inline
// constructor), 2 Load(name), 3 IsKindOf (a type_info compare against the
// class, 22 bytes, e.g. CPalRes trial 00421760, CWave trial 00429F10). CRes' own
// vtable (00483570) has only three entries, [dtor, _purecall, trial 0041C4F0],
// and trial 0041C4F0 is a bare `ret 0xC`, which does not look like the
// Load(name) that the derived classes put in slot 2 (open question,
// notes/releases/trial1999.md). The registrar macro below therefore goes
// at the END of a class body, after Load, so that IsKindOf gets slot 3.

#ifndef TRIAL_RES_H
#define TRIAL_RES_H

#include "Common.h"
#include "Object.h"

class CRes : public CObject
{
public:
    CRes() {}                               // 0041C4B0-ish, sets the vtable only
    virtual ~CRes() {}                      // slot 0, shared deleting dtor trial 0040EFC0

    virtual CObject* Create() = 0;          // slot 1
    virtual bool Load(const char* name) = 0;// slot 2
};

// Extension -> RTTI name of the class that loads it. Accessor 00406AD0 (trial 004069B0),
// Register 00415210 (trial 00413BD0) (the same code as CNameMap::Register at 0040D240 (trial 0040D030)).
class CResTypeMap : public std::map<std::string, std::string>
{
public:
    void Register(std::string ext, const type_info& type)
    {
        (*this)[ext] = type.raw_name();
    }
};
CResTypeMap* GetResTypeMap();               // 00406AD0 (trial 004069B0)

// DECLARE_RESOURCE(cls) goes at the end of the class body. It makes the
// registrar constructor (one static instance per class builds and
// registers the prototype), Create (slot 1) and IsKindOf (slot 3).
#define DECLARE_RESOURCE(cls)                                   \
public:                                                         \
    cls(CRegistrar, std::string ext)                            \
    {                                                           \
        GetPrototypeMap()->Register(new cls);                   \
        GetResTypeMap()->Register(ext, typeid(cls));            \
    }                                                           \
    virtual CObject* Create() { return new cls; }               \
    virtual bool IsKindOf(const type_info& type)                \
    {                                                           \
        if (type == typeid(cls))                                \
            return true;                                        \
        return false;                                           \
    }

#define IMPLEMENT_RESOURCE(cls, ext) \
    static cls s_registrar##cls(CRegistrar(), std::string(ext));

// A class registered for a second extension (CBitmapRes takes "ico" and "bmp").
#define IMPLEMENT_RESOURCE_EXT(cls, tag, ext) \
    static cls s_registrar##cls##tag(CRegistrar(), std::string(ext));

#endif // TRIAL_RES_H
