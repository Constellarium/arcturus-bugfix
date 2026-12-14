// MacroRes.h - CMacroRes, the cutscene ("macro") script resource (.rsa),
// and its channel and record types.
#ifndef ARC_MACRORES_H
#define ARC_MACRORES_H
#include <map>
#include "Res.h"

// One timed command line.
struct CMacroRecord
{
    std::string m_text;     // +0x00 the command line
    int         m_step;     // +0x10 the sub-step (order within the frame)
};

// One channel: the commands for one actor, or for the camera and the
// system when the id is empty.
class CMacroChannel
{
public:
    ~CMacroChannel() { Clear(); }

    void Clear();
    void Add(int frame, int step, std::string text);

    std::string m_name;         // +0x00 the editor's display name
    int         m_writeBack;    // +0x10 copy the end position back to the map actor
    int         m_moveType;     // +0x14 0: the map actor's move type, 1: forced to 1
    std::string m_id;           // +0x18 the map actor's name; empty for no actor
    std::multimap<int, CMacroRecord*> m_records;    // +0x28 frame -> record
};

class CMacroRes : public CRes
{
    DECLARE_RESOURCE(CMacroRes)
public:
    CMacroRes();                            // 0043E08D
    virtual ~CMacroRes();                   // 0043E0FE
    virtual bool Load(const char* name);    // 0043E1BA
    virtual void Unload();                  // 0043E15E
    int GetChannelCount();

    int            m_length;        // +0x10 the cutscene length (ends at tick length / 10 * 12)
    int            m_channelCount;  // +0x14
    CMacroChannel* m_channels;      // +0x18 new[] of m_channelCount channels
    std::string    m_name;          // +0x1C the file name given to Load
};

#endif // ARC_MACRORES_H
