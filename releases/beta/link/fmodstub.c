/* NOT fmod. Export list only: each retail fmod import, as a dllexport stub, so that
   RTM LIB.EXE /DEF can make an import library whose import names are the decorated
   stdcall names retail imports (_FSOUND_Init@12, ...). Argument types are not known
   and do not matter: only the decorated names (byte counts from retail) are used. */
#define X(n, b) __declspec(dllexport) void __stdcall n
X(FSOUND_Init,12)(int a, int b, int c) {}
X(FSOUND_Close,0)(void) {}
X(FSOUND_SetOutput,4)(int a) {}
X(FSOUND_SetDriver,4)(int a) {}
X(FSOUND_SetHWND,4)(void *a) {}
X(FSOUND_GetDriverCaps,8)(int a, void *b) {}
X(FSOUND_Sample_LoadWavMemory,16)(int a, void *b, int c, int d) {}
X(FSOUND_Sample_LoadMpegMemory,16)(int a, void *b, int c, int d) {}
X(FSOUND_Sample_Free,4)(void *a) {}
X(FSOUND_Sample_SetLoopMode,8)(void *a, int b) {}
X(FSOUND_Sample_SetMinMaxDistance,12)(void *a, float b, float c) {}
X(FSOUND_PlaySound,8)(int a, void *b) {}
X(FSOUND_StopSound,4)(int a) {}
X(FSOUND_3D_PlaySound,16)(int a, void *b, void *c, void *d) {}
X(FSOUND_3D_SetAttributes,12)(int a, void *b, void *c) {}
X(FSOUND_3D_Update,0)(void) {}
X(FSOUND_3D_Listener_SetAttributes,32)(void *a, void *b, float c, float d, float e, float f, float g, float h) {}
X(FSOUND_3D_Listener_SetDistanceFactor,4)(float a) {}
