// AviPlayer.h - CAviPlayer, the Video for Windows AVI player that draws a
// movie into two 256 x 256 textures.
//
// The one instance is embedded in the main frame at CArcturusFrame+0x5B8.
//
// How it works: the AVI file is opened with AVIFIL32, each frame is read
// raw and decompressed by the installed VfW codec (ICDecompress) into a
// 16-bit 565 buffer, and that buffer is copied into two textures: the
// left 160 columns into the first, the next 160 into the second. A
// multimedia timer advances the frame number at the movie's frame rate;
// the caller draws the current frame with DecodeFrame.

#ifndef ARC_AVIPLAYER_H
#define ARC_AVIPLAYER_H

#include <ddraw.h>
#include <d3d.h>
#include <windows.h>
#include "AviDecal.h"

// Do not #include <vfw.h> here: it declares an unused
// `static DWORD dwICValue` that lands in every including file's .bss.
// avi_player.cpp includes <vfw.h> before this header, so _INC_VFW is set
// and the real types are used.
#ifndef _INC_VFW
struct IAVIStream;
typedef struct IAVIStream *PAVISTREAM;
DECLARE_HANDLE(HIC);
typedef struct _AVISTREAMINFO {
    DWORD fccType;
    DWORD fccHandler;
    DWORD dwFlags;
    DWORD dwCaps;
    WORD  wPriority;
    WORD  wLanguage;
    DWORD dwScale;
    DWORD dwRate;
    DWORD dwStart;
    DWORD dwLength;
    DWORD dwInitialFrames;
    DWORD dwSuggestedBufferSize;
    DWORD dwQuality;
    DWORD dwSampleSize;
    RECT  rcFrame;
    DWORD dwEditCount;
    DWORD dwFormatChangeCount;
    char  szName[64];
} AVISTREAMINFO;
#endif

class CAviPlayer
{
public:
    CAviPlayer();                   // 004A8670
    ~CAviPlayer();                  // 004A8707

    bool    Open(const char* file); // 004A8788
    void    SetIndeoOptions();      // 004A8C24: settings for Indeo 5 (IV50)
    static void CALLBACK TimerProc(UINT id, UINT msg, DWORD user,
                                   DWORD dw1, DWORD dw2); // 004A8D0A
    void    Start();                // 004A8D19
    void    Tick();                 // 004A8D6A: timer callback, next frame
    HRESULT DecodeFrame();          // 004A8D98: decode the current frame
                                    // into both textures
    void    Stop();                 // 004A939F: stop and release everything
    // Inline: the last frame has been shown.
    bool    IsFinished()
    {
        if (m_frame >= m_length)
            return true;
        return false;
    }

public:
    CAviDecal          m_left;      // +0x000: columns 0-159
    CAviDecal          m_right;     // +0x090: columns 160-319
    int                m_fps;       // +0x120
    UINT               m_timer;     // +0x124: timeSetEvent id
    UINT               m_msPerFrame; // +0x128
    PAVISTREAM         m_stream;    // +0x12C
    AVISTREAMINFO      m_info;      // +0x130 (0x8C bytes)
    BYTE*              m_inBuf;     // +0x1BC: one compressed frame
    BYTE*              m_outBuf;    // +0x1C0: one decompressed frame
    DWORD              m_inSize;    // +0x1C4
    DWORD              m_stride;    // +0x1C8: bytes per output row
    HIC                m_hic;       // +0x1CC: the codec
    LPBITMAPINFOHEADER m_inFormat;  // +0x1D0: the stream's format
    LPBITMAPV4HEADER   m_outFormat; // +0x1D4: 16-bit 565 with bit masks
    int                m_playing;   // +0x1D8
    int                m_frame;     // +0x1DC: advanced by the timer
    int                m_length;    // +0x1E0: frames in the stream
};

#endif // ARC_AVIPLAYER_H
