// TriggerZone.h - CTriggerZone, an invisible box on a field map that runs
// a script label when the party leader walks into or out of it.
//
// The map loader fills the box, the name and the label lines.

#ifndef ARC_TRIGGERZONE_H
#define ARC_TRIGGERZONE_H

#include "ArcturusFrame.h"

class CActor;
class C2dActor;

class CTriggerZone
{
public:
    CTriggerZone();                         // 00580270
    ~CTriggerZone();                        // 005802DC

    // Called once per field frame with the party leader.
    void Test(C2dActor* leader);
    // Run `line` after `frames` frames.
    void SetDelayed(int frames, int line);
    // The line to resume at after a `msg` box.
    void SetResume(int line);
    // Resume the script after the `msg` box is dismissed.
    void Resume();

    CIfStack m_lines;     // +0x00 the zone's if stack; suggested rename: m_ifStack, but changed optimized builds
    float        m_x;           // +0x30 centre
    float        m_y;           // +0x34
    float        m_z;           // +0x38
    float        m_halfX;       // +0x3C half size in x
    float        m_halfZ;       // +0x40 half size in z
    int          m_inside;      // +0x44 the leader was inside last frame
    int          m_resumeLine;  // +0x48
    int          m_delayLine;   // +0x4C
    int          m_delay;       // +0x50 frames left, 0 = nothing pending
    std::string  m_name;        // +0x54 label prefix in the .scr
    int          m_enterLine;   // +0x64 ::Enter, or -1
    int          m_leaveLine;   // +0x68 ::Leave, or -1
    int          m_initLine;    // +0x6C ::Init, or -1
};

#endif // ARC_TRIGGERZONE_H
