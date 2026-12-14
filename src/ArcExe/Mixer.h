// Mixer.h - CMixer, the wrapper around one volume control of the
// Windows mixer.
//
// A stack object that finds the volume control of one mixer line, by
// component type (0x1005 CD audio, 0x1008 wave output), and reads or
// sets it. Used by the sound options and the new-game set-up.

#ifndef ARC_MIXER_H
#define ARC_MIXER_H

#include "Common.h"
#include <mmsystem.h>

class CMixer                            // 0xA4 bytes
{
public:
    CMixer(DWORD componentType);        // 00463F20
    ~CMixer();                          // 00463FFB
    DWORD GetValue(int unused);         // 00464013
    void  SetValue(DWORD value, DWORD scale); // 00464066
    // The control's upper bound, read from the MIXERCONTROL's Bounds.dwMaximum.
    DWORD GetMaximum() { return m_control.Bounds.dwMaximum; }

    DWORD        m_max;                 // +0x00 Bounds.dwMaximum
    DWORD        m_min;                 // +0x04 Bounds.dwMinimum
    DWORD        m_type;                // +0x08 component type
    HMIXER       m_hMixer;              // +0x0C
    MIXERCONTROL m_control;             // +0x10
};

#endif // ARC_MIXER_H
