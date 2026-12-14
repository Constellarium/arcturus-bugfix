// TextRes.h - CTextRes ("scr" files): a text file kept as a vector of
// lines (the dialogue and message scripts). 0x14 bytes, vtable 00483618.
// Code 00427B30 (trial 00427550)-00427B8F and FindLabel 00428170 (trial 00427B90).

#ifndef TRIAL_TEXTRES_H
#define TRIAL_TEXTRES_H

#include "Res.h"

class CTextRes : public CRes
{
public:
    CTextRes();                                 // 00427D50 (Beta: out of line; the registrar and Create call it)
    virtual ~CTextRes() { Unload(); }           // 00427D70 (trial 00427790)
    virtual bool Load(const char* name);        // slot 2, 00427EA0 (trial 004278C0)
    void Unload();                              // 00427E20 (trial 00427840)

    // 00428170 (trial 00427B90): the index of the first line that contains `label`, or -1.
    int FindLabel(std::string label);
    // 004282E0 (trial 00427D00): a copy of line `line`. Boxes "Error in GetLine :: illegal
    // range", the line and the line count when it is out of range (and then
    // reads it anyway).
    std::string GetLine(int line);

    std::vector<std::string> m_lines;           // +0x04

    DECLARE_RESOURCE(CTextRes)
};

#endif
