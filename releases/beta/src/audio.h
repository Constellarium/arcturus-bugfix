// audio.h - sound start-up (Korean Beta). The trial played sound through
// DirectSound (CSoundBuffer); the Beta imports no DSOUND and uses FMOD
// instead (fmod.dll, 18 imports, see fmod.h). The sound resources are CWave
// (wave.cpp) and CMp3 (CMp3.cpp).

#ifndef BETA_AUDIO_H
#define BETA_AUDIO_H

#include "Common.h"
#include "fmod.h"

extern HWND g_hWnd;                             // 004A9510

// Placeholder names (no symbols): 00576A80 is tested before every FMOD call
// (sound switched on); 00576A84 receives FSOUND_GetDriverCaps(1, ...) when
// asked for, and makes CWave::Play3d load hardware-3D samples.
extern int g_soundOn;                           // 00576A80
extern unsigned int g_soundCaps;                // 00576A84

int  InitSound(int output, int driver, int queryCaps);  // 004338B0
void CloseSound();                              // 00433970

#endif // BETA_AUDIO_H
