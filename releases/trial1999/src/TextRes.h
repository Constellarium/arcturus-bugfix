// TextRes.h - CTextRes ("scr" files): a text file kept as a vector of
// lines (the dialogue and message scripts). 0x14 bytes, vtable 00483618.
// Code 00427550-00427B8F and FindLabel 00427B90.

#ifndef TRIAL_TEXTRES_H
#define TRIAL_TEXTRES_H

#include "Res.h"

class CTextRes : public CRes
{
public:
    CTextRes() {}                               // 00427710-ish (inline)
    virtual ~CTextRes() { Unload(); }           // 00427790
    virtual bool Load(const char* name);        // slot 2, 004278C0
    void Unload();                              // 00427840

    // 00427B90: the index of the first line that contains `label`, or -1.
    int FindLabel(std::string label);
    // 00427D00: a copy of line `line`. Boxes "Error in GetLine :: illegal
    // range", the line and the line count when it is out of range (and then
    // reads it anyway).
    std::string GetLine(int line);

    std::vector<std::string> m_lines;           // +0x04

    DECLARE_RESOURCE(CTextRes)
};

#endif
