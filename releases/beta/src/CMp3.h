// CMp3.h - CMp3, the .mp3 resource (Korean Beta; RTTI name). The trial has
// no MP3 support. Code in CMp3.cpp (0042A810-0042AC1F).

#ifndef BETA_CMP3_H
#define BETA_CMP3_H

#include "Common.h"
#include "Res.h"
#include "fmod.h"

// vtable 004884B0 (4 slots), 0x14 bytes, registered for "mp3": the file in
// memory, an FMOD sample made from it on first play (FSOUND_Sample_LoadMpegMemory).
class CMp3 : public CRes
{
public:
    CMp3();                                     // 0042AA30, out of line: Create calls it
    virtual ~CMp3() { Unload(); }               // 0042AA50
    virtual bool Load(const char* name);        // 0042AAA0
    void Unload();                              // 0042AB40
    void Play(int loop);                        // 0042AB80
    void Stop();                                // 0042ABF0

    FSOUND_SAMPLE* m_sample;                    // +0x04
    int            m_channel;                   // +0x08 -1 when not playing
    DWORD          m_size;                      // +0x0C
    void*          m_data;                      // +0x10

    DECLARE_RESOURCE(CMp3)
};

#endif // BETA_CMP3_H
