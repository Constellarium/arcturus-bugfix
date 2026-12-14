// audio_dialog.cpp - background music and the game-disc checks.

#include "Common.h"
#include <stdio.h>
#include "App.h"
#include "Music.h"
#if defined(ARC_RELEASE_LIMITED)
// stdafx.h defines WIN32_LEAN_AND_MEAN, which leaves out the MCI declarations.
#include <mmsystem.h>
#endif

// Must come first: its static initialiser precedes every function in the
// file. With the precompiled header, .bss is laid out in reverse
// declaration order.
char g_adBufA[256];     // unreferenced; 0x100 gap after g_adpcm
#if defined(ARC_RELEASE_LIMITED)
UINT              g_mciDevice;      // 0x648F40, wDeviceID of the open CD
MCI_GENERIC_PARMS g_mciGeneric;     // 0x648F3C, MCI_STOP / MCI_CLOSE
MCI_OPEN_PARMS    g_mciOpen;        // 0x648F28
MCI_SET_PARMS     g_mciSet;         // 0x648F18, MCI_FORMAT_TMSF
MCI_PLAY_PARMS    g_mciPlay;        // 0x648F08, one CD track
MCI_STATUS_PARMS  g_mciStatus;      // 0x648EF8, MCI_STATUS_MODE
#else
CAdpcm g_adpcm;
#endif

int  g_musicTrack = -1;
int  g_musicGroup = -1;

// Music files by (group, track). Each pair is the file number, then
// group * 100 + track; the file is music/NNN.adp. Track 99 of every group
// is the same file, 083.
static short s_musicFiles[143 * 2] =
{
      2, 102,   3, 103,   4, 104,   5, 105,   6, 106,   7, 107,
      8, 108,   9, 109,  10, 110,  11, 111,  12, 112,  13, 113,
     14, 114,  15, 115,  16, 116,  17, 117,  18, 118,  19, 119,
     20, 120,  21, 121,  22, 122,  83, 199,

      2, 202,   3, 203,   4, 204,   5, 205,   6, 206,   7, 207,
      8, 208,   9, 209,  10, 210,  11, 211,  23, 212,  24, 213,
     25, 214,  26, 215,  17, 216,  18, 217,  27, 218,  28, 219,
     29, 220,  22, 221,  30, 222,  31, 223,  50, 224,  32, 225,
     33, 226,  34, 227,  19, 228,  35, 229,  36, 230,  37, 231,
     83, 299,

      2, 302,   3, 303,   4, 304,   5, 305,   6, 306,   7, 307,
      8, 308,  38, 309,  10, 310,  39, 311,  40, 312,  41, 313,
     42, 314,  43, 315,  25, 316,  14, 317,  44, 318,  45, 319,
     46, 320,  47, 321,  48, 322,  49, 323,  50, 324,  51, 325,
     52, 326,  53, 327,  54, 328,  55, 329,  56, 330,  57, 331,
     83, 399,

      2, 402,   3, 403,   4, 404,   5, 405,   6, 406,   7, 407,
      8, 408,  58, 409,  10, 410,  59, 411,  25, 412,  43, 413,
     24, 414,  60, 415,  33, 416,  84, 417,  44, 418,  45, 419,
     61, 420,  62, 421,  63, 422,  64, 423,  50, 424,  51, 425,
     52, 426,  53, 427,  57, 428,  34, 429,  65, 430,  83, 499,

      2, 502,   3, 503,   4, 504,   5, 505,   6, 506,   7, 507,
     66, 508,  67, 509,  21, 510,  68, 511,  69, 512,  70, 513,
     35, 514,  71, 515,  72, 516,  73, 517,  64, 518,  57, 519,
     74, 520,  75, 521,  76, 522,  77, 523,  78, 524,  79, 525,
     80, 526,  81, 527,  82, 528,   9, 529,  83, 599,
};

#if defined(ARC_RELEASE_ROTP)
#elif defined(ARC_RELEASE_LIMITED)
#else
char g_discBuf[84];     // unreferenced; rest of the 0x56 gap
char b;                 // unreferenced; packs the 0x56 gap
char a;                 // unreferenced; packs the 0x56 gap
#endif
char g_discDrive;
bool g_stopMusic;
bool g_discFound = 0;
int  g_musicPlaying = 0;
static int s_watchdogCount = 0;

// The disc search is switched off in the original source, not patched out
// afterwards: the CD and DVD builds have the same bytes.
//
// The script command playcd calls this before PlayMusic(disc, track), so the
// group is already set when PlayMusic compares the pair, and a new group
// with the track that is already playing keeps the old music.
bool __fastcall CheckMusicDisc(int disc)
{
    int   size;
    char* drives[30];
    char  discLabel[80];
    int   driveCount;
    int   i;
    char  buffer[256];

#if defined(ARC_RELEASE_CHINA) || defined(ARC_RELEASE_LIMITED)
    // China's title screen calls CheckMusicDisc(4), as it has no CheckDvd.
    wsprintf(discLabel, "ARC_DISC%d", disc);
    driveCount = 0;
    size = GetLogicalDriveStrings(0xFF, buffer);
    drives[driveCount++] = buffer;
#else
    g_musicGroup = disc;
    return true;

    // Reconstructed: the compiler dropped these unreachable lines; only the
    // stack frame and the leftover "ARC_DISC%d" string show they existed.
    driveCount = 0;
    size = GetLogicalDriveStrings(0xFF, buffer);
    drives[driveCount++] = buffer;
    wsprintf(discLabel, "ARC_DISC%d", disc);
#endif
    for (i = 1; i < size - 1; i++)
    {
        if (buffer[i] == 0)
        {
            drives[driveCount] = &buffer[i + 1];
            driveCount++;
        }
    }
    for (i = 0; i < driveCount; i++)
    {
        DWORD flags;
        DWORD maxLen;
        char  volName[80];

        if (GetDriveType(drives[i]) != DRIVE_CDROM)
            continue;
        GetVolumeInformation(drives[i], volName, 80, NULL, &maxLen, &flags,
                             NULL, 0);
        if (strcmpi(volName, "ARC_DVD") == 0)
        {
            g_discDrive = *drives[i];
            g_musicGroup = disc;
            g_discFound = true;
            return true;
        }
        if (disc == 0)
        {
            int  j;
            char name[80];

            for (j = 1; j <= 5; j++)
            {
                wsprintf(name, "ARC_DISC%d", j);
                if (strcmpi(name, volName) == 0)
                {
                    g_discDrive = *drives[i];
                    g_musicGroup = j;
                    return true;
                }
            }
        }
        else
        {
#if defined(ARC_RELEASE_CHINA)
            g_musicGroup = disc;
#endif
            if (strcmpi(discLabel, volName) == 0)
            {
                g_discDrive = *drives[i];
                g_musicGroup = disc;
                return true;
            }
        }
    }
    return false;
}

#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
bool __fastcall CheckDvd(int disc)
{
    int   size;
    char* drives[30];
    int   driveCount;
    int   i;
    char  buffer[256];
    char  fullPath[256];

    driveCount = 0;
    size = GetLogicalDriveStrings(0xFF, buffer);
    drives[driveCount++] = buffer;
    for (i = 1; i < size - 1; i++)
    {
        if (buffer[i] == 0)
        {
            drives[driveCount] = &buffer[i + 1];
            driveCount++;
        }
    }
    for (i = 0; i < driveCount; i++)
    {
        DWORD flags;
        DWORD maxLen;
        char  volName[80];

        if (GetDriveType(drives[i]) != DRIVE_CDROM)
            continue;
        GetVolumeInformation(drives[i], volName, 80, NULL, &maxLen, &flags,
                             NULL, 0);
#if defined(ARC_RELEASE_JPCD)
        if (strcmpi(volName, "ARC_GAME") == 0)
#else
        if (strcmpi(volName, "ARC_DVD") == 0)
#endif
        {
            g_discDrive = *drives[i];
            g_musicGroup = disc;
            g_discFound = true;
            return true;
        }
        strcpy(fullPath, drives[i]);
#if defined(ARC_RELEASE_JPCD)
        strcat(fullPath, "Disk1\\ARC_GAME.INF");
#else
        strcat(fullPath, "Disk1\\ARC_DVD.INF");
#endif
        if (FileExists(fullPath))
            return true;
    }
    return false;
}

#endif

int __fastcall FindMusicFile(int group, int track)
{
    int count = 143;
    int key = group * 100 + track;
    for (int idx = 0; idx < count; idx++)
    {
        if ((group <= 0 && s_musicFiles[idx * 2 + 1] % 100 == track)
            || s_musicFiles[idx * 2 + 1] == key)
            return s_musicFiles[idx * 2];
    }
    return -1;
}

// Loading stalls the game, so the frame timer is reset afterwards.
void __fastcall PlayMusic(int group, int track)
{
    if (g_musicTrack == track && g_musicGroup == group)
        return;
#if defined(ARC_RELEASE_LIMITED)
    int   cdTrack;
    DWORD tick;
    char  drive[4];
    char  alias[32];

    if (g_discFound)
        cdTrack = FindMusicFile(group, track);
    else
        cdTrack = track;
    StopMusic();
    tick = GetTickCount();
    memset(&g_mciOpen, 0, sizeof(g_mciOpen));
    g_mciOpen.lpstrDeviceType = (LPCSTR)MCI_DEVTYPE_CD_AUDIO;
    wsprintf(drive, "%c:", g_discDrive);
    wsprintf(alias, "CD%lu:", tick);
    g_mciOpen.lpstrElementName = drive;
    g_mciOpen.lpstrAlias = alias;
    mciSendCommand(0, MCI_OPEN,
                   MCI_WAIT | MCI_OPEN_SHAREABLE | MCI_OPEN_ELEMENT
                   | MCI_OPEN_ALIAS | MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID,
                   (DWORD)&g_mciOpen);
    g_mciDevice = g_mciOpen.wDeviceID;
    g_mciSet.dwTimeFormat = MCI_FORMAT_TMSF;
    if (mciSendCommand(g_mciDevice, MCI_SET, MCI_SET_TIME_FORMAT,
                       (DWORD)&g_mciSet) != 0)
    {
        mciSendCommand(g_mciDevice, MCI_CLOSE, 0, 0);
        return;
    }
    g_mciPlay.dwCallback = 0;
    g_mciPlay.dwFrom = MCI_MAKE_TMSF(cdTrack, 0, 0, 0);
    g_mciPlay.dwTo = MCI_MAKE_TMSF(cdTrack + 1, 0, 0, 0);
    mciSendCommand(g_mciDevice, MCI_PLAY, MCI_FROM | MCI_TO, (DWORD)&g_mciPlay);
    g_musicGroup = group;
    g_musicTrack = cdTrack;
#else
#if defined(ARC_RELEASE_E3)
    char name[260];
    sprintf(name, "%d_%02d.adp", 0, track);
#else
    int fileNo = FindMusicFile(group, track);
    char name[260];
    sprintf(name, "%03d.adp", fileNo);
#endif
    g_adpcm.Close();
#if defined(ARC_FAMILY_2001)
    if (track == -1)
        return;
#else
    if (fileNo == -1)
        return;
#endif
    g_adpcm.Load(name, 0);
    g_adpcm.Play(1);
    g_musicGroup = group;
    g_musicTrack = track;
#endif
    g_musicPlaying = 1;
    g_stopMusic = false;
    ResetFrameTimer();
}

// Called once per frame. Clearing g_musicGroup makes PlayMusic restart the
// pair instead of skipping it as already playing.
bool MusicWatchdog()
{
    int n;
    if (g_stopMusic)
        return true;
    s_watchdogCount++;
    if (s_watchdogCount < 100)
        return true;
    s_watchdogCount = 0;
    if (g_discFound)
        n = FindMusicFile(g_musicGroup, g_musicTrack);
    else
        n = g_musicTrack;
#if defined(ARC_RELEASE_LIMITED)
    g_mciStatus.dwItem = MCI_STATUS_MODE;
    if (mciSendCommand(g_mciDevice, MCI_STATUS, MCI_STATUS_ITEM,
                       (DWORD)&g_mciStatus) != 0)
        return false;
    if (g_mciStatus.dwReturn == MCI_MODE_PLAY)
        return true;
    g_mciPlay.dwFrom = MCI_MAKE_TMSF(n, 0, 0, 0);
    g_mciPlay.dwTo = MCI_MAKE_TMSF(n + 1, 0, 0, 0);
    if (mciSendCommand(g_mciDevice, MCI_PLAY, MCI_FROM | MCI_TO,
                       (DWORD)&g_mciPlay) == 0)
        return true;
    if (!CheckMusicDisc(g_musicGroup))
        return false;
#else
    if (g_adpcm.IsPlaying())
        return true;
#endif
    n = g_musicGroup;
    g_musicGroup = -1;
    PlayMusic(n, g_musicTrack);
    return true;
}

void StopMusic()
{
    g_musicTrack = -1;
    if (g_musicPlaying == 0)
        return;
    g_musicPlaying = 0;
#if defined(ARC_RELEASE_LIMITED)
    mciSendCommand(g_mciDevice, MCI_STOP, MCI_WAIT, (DWORD)&g_mciGeneric);
    mciSendCommand(g_mciDevice, MCI_CLOSE, MCI_WAIT, (DWORD)&g_mciGeneric);
#else
    g_adpcm.Stop();
#endif
    ResetFrameTimer();
}
