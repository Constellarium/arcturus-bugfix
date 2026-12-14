// audio.h - DirectSound (1999 trial). The trial plays sound straight
// through DirectSound; the Korean Beta that follows replaced all of it
// with FMOD (see notes/releases/binaries.md).

#ifndef TRIAL_AUDIO_H
#define TRIAL_AUDIO_H

#include "Common.h"
#include <dsound.h>

extern LPDIRECTSOUND g_directSound;             // 0056F8B4
extern HWND g_hWnd;                             // 004A2208

bool InitDirectSound();                         // 00433870
void ReleaseDirectSound();                      // 004338C0 (same bytes as src/ArcExe/audio.cpp)

// One DirectSound buffer (4 bytes: just the interface pointer).
class CSoundBuffer
{
public:
    CSoundBuffer() { m_buffer = NULL; }         // 004338E0
    // 004338F0: make a static 3D buffer holding `bytes` bytes of `data`.
    // Shows "Direct Sound Buffer Creation Failed (%08lx)" and returns
    // false when DirectSound refuses.
    bool Create(DWORD bytes, const void* data, const WAVEFORMATEX* format);
    void Release();                             // 00433A30
    void Play();                                // 00433A50 (from the start)
    void Stop();                                // 00433A70 (and rewind)

    LPDIRECTSOUNDBUFFER m_buffer;
};

#endif // TRIAL_AUDIO_H
