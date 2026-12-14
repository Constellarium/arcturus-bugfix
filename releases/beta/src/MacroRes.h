// MacroRes.h - CMacroRes (".rsa" files, magic "GRSC"): a cut-scene track of
// timed commands, one channel per actor. 0x10 bytes, vtable 004835DC.
// Code 004257E0 (trial 00425240)-00425E0F (static init 004257E0 (trial 00425240), registrar 00425890 (trial 004252F0), Create 00425970 (trial 004253D0), IsKindOf
// trial 00425430, Load 00425C30 (trial 00425690)).
//
// The trial's version of src/ArcExe/MacroRes.h: the same channel and record
// design, but the resource keeps no file name and the length comes first.

#ifndef TRIAL_MACRORES_H
#define TRIAL_MACRORES_H

#include "Res.h"

// One timed command of a channel: the command text and its sub-step.
struct CMacroRecord
{
    std::string m_text;         // +0x00 the command line
    int         m_step;         // +0x10 order within the frame
};

// 0x38 bytes. One channel is one actor's commands.
class CMacroChannel
{
public:
    CMacroChannel() {}                                  // 00426100 (trial 00425B60; the Beta leaves +0x10/+0x14 unset)
    ~CMacroChannel() { Clear(); }                       // 00425AE0 (trial 00425540)
    void Clear();                                       // 00425690 (trial 004250F0)
    // 004256F0 (trial 00425150): insert a command at `frame`.
    void Add(int frame, int step, std::string text);

    std::string m_name;         // +0x00 editor name
    int         m_writeBack;    // +0x10
    int         m_moveType;     // +0x14
    std::string m_id;           // +0x18 the map actor's name, empty for none
    std::multimap<int, CMacroRecord*> m_records;    // +0x28 frame -> record
};

class CMacroRes : public CRes
{
public:
    CMacroRes();                    // 00425A30, out of line: Create and the registrar call it
    virtual ~CMacroRes() { Unload(); }                  // 00425A50 (trial 004254B0)
    virtual bool Load(const char* name);                // slot 2, 00425C30 (trial 00425690)
    void Unload();                                      // 00425AA0 (trial 00425500)

    int            m_length;        // +0x04
    int            m_channelCount;  // +0x08
    CMacroChannel* m_channels;      // +0x0C new[] of m_channelCount channels

    DECLARE_RESOURCE(CMacroRes)
};

#endif
