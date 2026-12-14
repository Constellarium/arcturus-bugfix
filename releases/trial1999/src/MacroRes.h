// MacroRes.h - CMacroRes (".rsa" files, magic "GRSC"): a cut-scene track of
// timed commands, one channel per actor. 0x10 bytes, vtable 004835DC.
// Code 00425240-00425E0F (static init 00425240, registrar 004252F0, Create 004253D0, IsKindOf
// 00425430, Load 00425690).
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
    CMacroChannel() : m_writeBack(0), m_moveType(0) {}  // 00425B60
    ~CMacroChannel() { Clear(); }                       // 00425540
    void Clear();                                       // 004250F0
    // 00425150: insert a command at `frame`.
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
    CMacroRes() : m_length(0), m_channelCount(0), m_channels(0) {}   // 00425450-ish
    virtual ~CMacroRes() { Unload(); }                  // 004254B0
    virtual bool Load(const char* name);                // slot 2, 00425690
    void Unload();                                      // 00425500

    int            m_length;        // +0x04
    int            m_channelCount;  // +0x08
    CMacroChannel* m_channels;      // +0x0C new[] of m_channelCount channels

    DECLARE_RESOURCE(CMacroRes)
};

#endif
