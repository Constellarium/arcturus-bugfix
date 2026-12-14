// Script.h - CScript ("script" files) and CMacroScript ("macro" files):
// two small line-oriented text resources.
//   CScript       0x14 bytes, vtable 004835F0, registrar 00426C40 (trial 004266A0)
//   CMacroScript  0x1C bytes, vtable 00483604, registrar 004272D0 (trial 00426D30)
// Code 00426B90 (trial 004265F0)-00427707.

#ifndef TRIAL_SCRIPT_H
#define TRIAL_SCRIPT_H

#include "Res.h"

// One line of a CScript file: the first word, then up to eight numbers. 0x30 bytes.
struct CScriptLine
{
    std::string m_name;         // +0x00 the first word
    int         m_arg[8];       // +0x10 the other words, as numbers
};

class CScript : public CRes
{
public:
    CScript();                                  // 00426DE0 (trial 00426840), out of line in script.cpp
    virtual ~CScript() { Unload(); }            // 00426E00 (trial 00426860)
    virtual bool Load(const char* name);        // slot 2, 00426EE0 (trial 00426940)
    void Unload();                              // 00426E70 (trial 004268D0)

    std::vector<CScriptLine*> m_lines;          // +0x04

    DECLARE_RESOURCE(CScript)
};

// "#macro <id>" starts a group, the lines after it up to "#end" are stored
// under <id> keyed by their first word (a number).
class CMacroScript : public CRes
{
public:
    CMacroScript();                             // 00427530 (trial 00426F90), out of line in script.cpp
    virtual ~CMacroScript() {}                  // 004275F0 (trial 00427050)
    virtual bool Load(const char* name);        // slot 2, 00427680 (trial 004270E0)

    std::map<int, std::map<int, std::string> > m_groups;    // +0x04
    int m_unused14;                             // +0x14 never touched
    int m_current;                              // +0x18 id of the open group

    DECLARE_RESOURCE(CMacroScript)
};

#endif
