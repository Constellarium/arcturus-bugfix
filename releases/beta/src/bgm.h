// bgm.h - the Korean Beta's music (0042ED70-0042EE33), written from the Beta bytes.
// Placeholder names; the trial plays no music files (its "playcd" only stores the track).

#ifndef BETA_BGM_H
#define BETA_BGM_H

#include "CMp3.h"

extern CMp3 g_bgm;                  // 004B4278 (static constructor 0042ED70, destructor 0042ED90)
extern int  g_bgmTrack;             // 00494D78 the track playing, -1 none

void PlayBgm(int track);            // 0042EDA0: mp3\NN.mp3, looped, unless it is playing already
void StopBgm();                     // 0042EE10

#endif // BETA_BGM_H
