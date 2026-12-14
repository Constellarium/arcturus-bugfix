// Setup.h - the settings that WinMain reads from the registry at start-up,
// and the engine switches they are copied into.
//
// The setup program writes the values under
// HKEY_LOCAL_MACHINE\Software\ProjectArcturus\Arcturus\Video Setup and
// \Sound Setup.

#ifndef ARC_SETUP_H
#define ARC_SETUP_H

// The raw registry values, in read order. The two unused members are
// the 8-byte hole after BitPerPixel that nothing references.
struct CSetupValues
{
    GUID  guidDevice;             // 00E2D340 "GuidDevice"
    GUID  guidDriver;             // 00E2D350 "GuidDriver"
    char  deviceName[0x28];       // 00E2D360 "DeviceName" (not read again)
    DWORD fullScreen;             // 00E2D388 "isFullScreenMode"
    DWORD lowResTexture;          // 00E2D38C "isLowResTexture"
    DWORD lowResSprite;           // 00E2D390 "isLowResSprite"
    DWORD compressedTexture;      // 00E2D394 "useCompressedTexture"
    DWORD width;                  // 00E2D398 "Width"
    DWORD height;                 // 00E2D39C "Height"
    DWORD bitsPerPixel;           // 00E2D3A0 "BitPerPixel"
    DWORD unused3A4;              // 00E2D3A4 never referenced
    DWORD unused3A8;              // 00E2D3A8 never referenced
    DWORD frameSkip;              // 00E2D3AC "FrameSkip" (not read again)
    DWORD filtering;              // 00E2D3B0 "Filtering"
    DWORD sprFiltering;           // 00E2D3B4 "SprFiltering"
    DWORD zBufferSort;            // 00E2D3B8 "zBufferSort"
    DWORD fogRender;              // 00E2D3BC "wFogRender"
    DWORD texelShift;             // 00E2D3C0 "TexelShift"
    DWORD singleDecal;            // 00E2D3C4 "SingleDecal"
    DWORD use3dSound;             // 00E2D3C8 "Use3dSound" (not read again)
    DWORD soundOutput;            // 00E2D3CC "SoundOutPut" (not read again)
    DWORD soundDriver;            // 00E2D3D0 "SoundDriver" (not read again)
    DWORD useSound;               // 00E2D3D4 "UseSound"
};
extern CSetupValues g_setupData;
extern DWORD g_setupWizard;             // 00E2D458 "SetWizard" (the Limited Edition switch)

// The engine switches ReadSetup copies the values into (defined in the
// files that use them).
extern int   g_zBufferSort;             // 00663CE0
extern int   g_fogRender;               // 00663CE4
extern int   g_i;       // 006AF718 never written, so .tga
                                        // textures are never halved
extern int   g_j; // 006AF71C
extern int   g_k; // 006AF720
extern int   g_l; // 006AF724
extern int   g_m;   // 006AF728 1 - Filtering
extern int   g_n; // 006AF72C 1 - SprFiltering
extern float g_texelOffset;             // 0066526C 0.5 with TexelShift

#endif // ARC_SETUP_H
