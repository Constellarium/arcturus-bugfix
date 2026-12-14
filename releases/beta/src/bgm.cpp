// bgm.cpp - the Korean Beta's music (0042ED70-0042EE33), written from the Beta bytes.

#include "Common.h"
#include <stdio.h>
#include "bgm.h"
#include "FileStream.h"
#include "window.h"

CMp3 g_bgm;                         // 004B4278
int  g_bgmTrack = -1;               // 00494D78

// 0042EDA0
void PlayBgm(int track)
{
    if (g_bgmTrack != track)
    {
        char path[80];
        if (track < 10)
            sprintf(path, "mp3\\0%d.mp3", track);
        else
            sprintf(path, "mp3\\%d.mp3", track);
        SetBasePath(g_currentDir);
        g_bgm.Load(path);
        g_bgm.Play(1);
        g_bgmTrack = track;
        RestartFrameTimer();
    }
}

// 0042EE10
void StopBgm()
{
    g_bgm.Stop();
    g_bgm.Unload();
    g_bgmTrack = -1;
    RestartFrameTimer();
}
