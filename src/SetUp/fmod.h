// fmod.h - the four FMOD (FSOUND) functions the Korean Beta SetUp.exe imports.
//
// INFERRED header, not the original (no period fmod.h is on this box). The
// names and argument byte counts are the retail import names (fmod.dll,
// stdcall, decorated: _FSOUND_SetOutput@4 ...); retail calls them through the
// import table (dllimport). Return types follow the call sites. The output
// type values are the ones retail passes (the combo box order is DirectSound,
// waveout, A3D, no sound); see releases/beta/src/fmod.h for the game's set.

#ifndef SETUP_FMOD_H
#define SETUP_FMOD_H

#define F_API __stdcall
#define F_EXPORT __declspec(dllimport)

enum FSOUND_OUTPUTTYPES
{
    FSOUND_OUTPUT_NOSOUND,
    FSOUND_OUTPUT_WINMM,
    FSOUND_OUTPUT_DSOUND,
    FSOUND_OUTPUT_A3D
};

#ifdef __cplusplus
extern "C" {
#endif
F_EXPORT signed char F_API FSOUND_SetOutput(int outputtype);
F_EXPORT signed char F_API FSOUND_SetDriver(int driver);
F_EXPORT int         F_API FSOUND_GetNumDrivers();
F_EXPORT char*       F_API FSOUND_GetDriverName(int id);
#ifdef __cplusplus
}
#endif

#endif // SETUP_FMOD_H
