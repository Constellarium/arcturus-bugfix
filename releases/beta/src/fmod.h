// fmod.h - the part of the early FMOD API (FSOUND_*) the Korean Beta imports.
//
// INFERRED header, not the original: no period fmod.h/fmod.lib is on this box.
// The 18 functions and their argument byte counts are the retail import names
// (fmod.dll, stdcall, decorated: _FSOUND_Init@12, ...). Return types follow the
// call sites: the setup calls are tested with `test al,al` (signed char), the
// sample loaders' results are stored as pointers, PlaySound's as a channel.
// The constants are the values retail passes.

#ifndef BETA_FMOD_H
#define BETA_FMOD_H

#define F_API __stdcall
// dllimport: retail calls every FSOUND function as `call dword ptr [__imp_...]`.
#define F_EXPORT __declspec(dllimport)

typedef struct FSOUND_SAMPLE FSOUND_SAMPLE;

#define FSOUND_FREE         -1      // any free channel / sample slot
#define FSOUND_LOOP_OFF     1
#define FSOUND_LOOP_NORMAL  2
#define FSOUND_HW3D         0x1000  // load into a hardware 3D buffer
#define FSOUND_2D           0x2000  // load as a plain 2D sample

#ifdef __cplusplus
extern "C" {
#endif
F_EXPORT signed char    F_API FSOUND_Init(int mixrate, int maxchannels, unsigned int flags);
F_EXPORT void           F_API FSOUND_Close();
F_EXPORT signed char    F_API FSOUND_SetOutput(int outputtype);
F_EXPORT signed char    F_API FSOUND_SetDriver(int driver);
F_EXPORT signed char    F_API FSOUND_SetHWND(void* hwnd);
F_EXPORT signed char    F_API FSOUND_GetDriverCaps(int id, unsigned int* caps);
F_EXPORT FSOUND_SAMPLE* F_API FSOUND_Sample_LoadWavMemory(int index, void* data, int mode, int length);
F_EXPORT FSOUND_SAMPLE* F_API FSOUND_Sample_LoadMpegMemory(int index, void* data, int mode, int length);
F_EXPORT void           F_API FSOUND_Sample_Free(FSOUND_SAMPLE* sptr);
F_EXPORT signed char    F_API FSOUND_Sample_SetLoopMode(FSOUND_SAMPLE* sptr, int loopmode);
F_EXPORT signed char    F_API FSOUND_Sample_SetMinMaxDistance(FSOUND_SAMPLE* sptr, float min, float max);
F_EXPORT int            F_API FSOUND_PlaySound(int channel, FSOUND_SAMPLE* sptr);
F_EXPORT signed char    F_API FSOUND_StopSound(int channel);
F_EXPORT int            F_API FSOUND_3D_PlaySound(int channel, FSOUND_SAMPLE* sptr, float* pos, float* vel);
F_EXPORT signed char    F_API FSOUND_3D_SetAttributes(int channel, float* pos, float* vel);
F_EXPORT void           F_API FSOUND_3D_Update();
F_EXPORT void           F_API FSOUND_3D_Listener_SetAttributes(float* pos, float* vel, float fx, float fy, float fz,
                                                      float tx, float ty, float tz);
F_EXPORT void           F_API FSOUND_3D_Listener_SetDistanceFactor(float scale);
#ifdef __cplusplus
}
#endif

#endif // BETA_FMOD_H
