// MovieFrame.h - CMovieFrame, the screen that plays the intro movie.
//
// The movie is played with DirectShow's multimedia streaming
// (amstream.h): the file is opened in an IAMMultiMediaStream, its video
// stream draws into a DirectDraw sample surface, and each frame that
// surface is copied to the back buffer.

#ifndef ARC_MOVIEFRAME_H
#define ARC_MOVIEFRAME_H

#include <ddraw.h>
#include <mmstream.h>
#include <amstream.h>
#include <ddstream.h>
#include "Frame3d.h"

class CMovieFrame : public C3dFrame
{
    DECLARE_FACTORY(CMovieFrame)    // registrar 005AC720

public:
    CMovieFrame();                  // 005AC2ED
    virtual ~CMovieFrame();         // 005AC30C, slot 0 via 005AC860

    virtual void Begin();           // slot 3, 005AC328
    virtual void Run();             // slot 4, 005AC590

    void Play(const char* file);    // 005AC340: open and start the movie
    void Close();                   // 005AC509: stop it and release all

public:
    IMediaStream*            m_videoStream;  // +0x34
    IDirectDrawMediaStream*  m_ddStream;     // +0x38
    IDirectDrawStreamSample* m_sample;       // +0x3C
    int                      m_40;           // +0x40 not used here
    IDirectDrawSurface*      m_surface;      // +0x44 the sample's surface
    IDirectDrawSurface4*     m_surface4;     // +0x48 the same, as version 4
};

// The movie's stream. It is global because the window procedure pauses
// and resumes it when the window loses or gets the focus.
extern IAMMultiMediaStream* g_mmStream;      // 00E2D53C

#endif // ARC_MOVIEFRAME_H
