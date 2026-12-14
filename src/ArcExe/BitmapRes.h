// BitmapRes.h - CBitmapRes, the .bmp picture resource.

#ifndef ARC_BITMAPRES_H
#define ARC_BITMAPRES_H

#include "Common.h"
#include <vector>
#include "Res.h"
#include "ResMgr.h"

// The class keeps no pixels in .bmp form: Load turns each row into an RLE
// byte string, with the opaque pixels already packed in the screen's
// pixel format.
class CBitmapRes : public CRes
{
    DECLARE_RESOURCE(CBitmapRes)

public:
    CBitmapRes();                           // 00433D0C
    virtual ~CBitmapRes();                  // 00433D69

    virtual bool Load(const char* name);
    virtual void Unload();

    int                m_width;     // +0x10 width rounded up to a multiple of 4
    int                m_height;    // +0x14
    std::vector<BYTE*> m_rows;      // +0x18 one RLE string per row, top row first
};

#endif // ARC_BITMAPRES_H
