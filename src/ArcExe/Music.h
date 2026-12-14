// Music.h - streamed music (CAdpcm) and the disc checks.

#ifndef ARC_MUSIC_H
#define ARC_MUSIC_H

#include "DataFile.h"
#include <dsound.h>

// The decoder state of one IMA ADPCM channel.
struct AdpcmChannel
{
    int index;                              // step table index, 0..88
    int pred;                               // predicted sample
};

// CAdpcm streams one IMA ADPCM music file (music/NNN.adp) into a
// looping DirectSound buffer. There is one global object, g_adpcm.
class CAdpcm
{
public:
    CAdpcm();                               // 00464588
    ~CAdpcm();                              // 004645B4

    void Close();                           // 00464608: Stop if a buffer exists
    int  IsPlaying();                       // 00464624
    // The only virtual function. The destructor is not virtual, so there
    // is no deleting destructor.
    virtual void Play(int loop);            // 00464693
    int  Load(const char* name, int flags); // 0046478C
    void Stop();                            // 004649CF
    void Refill();                          // 00464A78: top up the buffer
    void SetVolume(int volume);             // 00464760: no callers

    void WriteSilence(int bytes);           // 00464C30
    void Decode(int bytes);                 // 00464CBA
    int  CreateBuffer(int bits, int channels, int rate, int size,
                      int unused);          // 00464D8C
    void ResetDecoder();                    // 00464E66
    int  DecodeIma(short* out, int bytes, AdpcmChannel* channels,
                   int channelMask, CDataFile* file);   // 00464E99

    IDirectSoundBuffer* m_buffer;           // +0x04
    int          m_created;                 // +0x08 CreateBuffer result
    CDataFile    m_file;                    // +0x0C the open .adp file
    int          m_loopStart;               // +0x24 stream position of the last loop
    int          m_end;                     // +0x28 stream position where the track ends
    int          m_lastPlay;                // +0x2C last play position
    int          m_wrapBase;                // +0x30 play position of the buffer start
    int          m_write;                   // +0x34 stream position written so far
    int          m_loop;                    // +0x38 loop flag
    int          m_length;                  // +0x3C decoded track length in bytes
    int          m_channels;                // +0x40
    int          m_bytesPerSec;             // +0x44
    int          m_bufferSize;              // +0x48 five seconds
    AdpcmChannel m_state[2];                // +0x4C
};

extern CAdpcm g_adpcm;                      // 006BA440

// The current music is a (group, track) pair. The group is also the disc
// number of the CD build (1 to 5).
extern int  g_musicTrack;                   // 00664CFC, -1 = none
extern int  g_musicGroup;                   // 00664D00, -1 = none
extern bool g_stopMusic;         // 006BA3E8 ("disablecdreplay")
extern char g_discDrive;                    // 006BA3E9, drive letter
extern bool g_discFound;                    // 006BA59C
extern int  g_musicPlaying;                 // 006BA5A0

bool __fastcall CheckMusicDisc(int disc);   // 0043581F (switched off, see .cpp)
#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
bool __fastcall CheckDvd(int disc);         // 00435A1B
#endif
int  __fastcall FindMusicFile(int group, int track);   // 00435BA0
void __fastcall PlayMusic(int group, int track);       // 00435C23
bool MusicWatchdog();                       // 00435CE6
void StopMusic();                           // 00435D85

// Nonzero if the file exists (also used by the image loader).
int __fastcall FileExists(const char* path);

#endif // ARC_MUSIC_H
