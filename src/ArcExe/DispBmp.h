// DispBmp.h - CDispBmp, a full-screen picture.

#ifndef ARC_DISPBMP_H
#define ARC_DISPBMP_H

#include "Common.h"

class CBitmapRes;
struct IDirectDrawSurface4;

// One offscreen DirectDraw surface holding a whole-screen picture. The
// title, the quit picture, the disk pictures and the game-over picture
// all go through the one global instance.
class CDispBmp
{
public:
    CDispBmp();                     // 0040FE7E
    virtual ~CDispBmp();            // 0040FE9F, slot 0 via 004107A0

    void Load(CBitmapRes* bmp);
    void Draw();
    void Release();

protected:
    IDirectDrawSurface4* m_surface;  // +0x04
};

extern CDispBmp g_dispBmp;    // 006AF508

#endif // ARC_DISPBMP_H
