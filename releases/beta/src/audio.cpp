// audio.cpp - FMOD start-up and shut-down (Korean Beta, 004338B0-0043397F).
// The trial's DirectSound code (InitDirectSound, CSoundBuffer) is gone: the
// Beta imports nothing from DSOUND.dll.

#include "Common.h"
#include "audio.h"
#include "window.h"

int g_soundOn;                                  // 00576A80
unsigned int g_soundCaps;                       // 00576A84

// 004338B0. Callers pass the output type and driver from the registry
// ("Software\Gravity Soft\Arcturus\Sound Setup").
int InitSound(int output, int driver, int queryCaps)
{
    if (!g_soundOn)
        return 0;
    if (!FSOUND_SetOutput(output))
    {
        ErrorBox("Error : SetOutput Failed");
        return 0;
    }
    if (!FSOUND_SetDriver(driver))
    {
        ErrorBox("Error : SetDriver Failed");
        return 0;
    }
    if (!FSOUND_Init(44100, 32, 0))
    {
        ErrorBox("Error : Init Failed");
        return 0;
    }
    FSOUND_SetHWND(g_hWnd);
    FSOUND_3D_Listener_SetDistanceFactor(10.0f);
    if (queryCaps)
    {
        unsigned int caps;
        FSOUND_GetDriverCaps(1, &caps);
        g_soundCaps = caps;
    }
    else
        g_soundCaps = 0;
    return 1;
}

// 00433970
void CloseSound()
{
    if (g_soundOn)
        FSOUND_Close();
}
