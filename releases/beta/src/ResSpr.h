// ResSpr.h - CSprRes (.spr sprite sheets) and CBitmapRes (.ico and .bmp
// bitmaps) (code 004221C0 (trial 00421BC0)-00424700).
//
// CSprRes keeps one CDecal per frame, ready to draw. CBitmapRes keeps
// a run-length coded copy of a .bmp (with an optional alpha companion
// file) for drawing straight to the screen (CRC::DrawBitmap).

#ifndef TRIAL_RESSPR_H
#define TRIAL_RESSPR_H

#include "Res.h"
#include "Decal.h"

// One frame of a .spr (0x90 bytes, made by CSprRes::Load, freed by Clear).
struct CSprRgbaFrame
{
    // no constructor of its own: new CSprRgbaFrame constructs m_decal by
    // calling CDecal's (CSprRes::Load 00422008: lea ecx,[esi+8] / call 004196D0 (trial 0041BCE0))
    // 00422380 (trial 00421D80), out of line in res_spr.cpp: CSprRes::Clear calls it (it is
    // not inlined there) and it sits right after Clear.
    ~CSprRgbaFrame();
    int    m_width;                         // +0x00 pixels in the file
    int    m_height;                        // +0x04
    CDecal m_decal;                         // +0x08
};

// vtable 004835B4, 0x18 bytes, registered for "spr" (registrar 00422260 (trial 00421C60) on
// the object at 004A6A38).
class CSprRes : public CRes
{
public:
    CSprRes();                     // 00422280 (trial 00421C80), out of line: the factory's Create calls it
    virtual ~CSprRes() { Clear(); }             // 004222A0 (trial 00421CA0)
    virtual bool Load(const char* name);        // trial 00421D90
    void Clear();                               // 00422310 (trial 00421D10) delete every frame

    // The file: "SP", a version word (0x100 or 0x101), a frame count, then
    // per frame a width word, a height word and width x height palette
    // indices. A version 0x101 file has its own 256 x RGBA palette in the
    // last 0x400 bytes; a version 0x100 file uses the palette in use
    // (g_palette). Index 0 is transparent; the others become ARGB1555 with
    // the top bit set (a colour that would come out as 0 becomes 0x8001).
    std::vector<CSprRgbaFrame*> m_frames;       // +0x04 (first +0x08, last +0x0C)
    int                         m_count;        // +0x14 frames in the file

    DECLARE_RESOURCE(CSprRes)
};

// vtable 004835C8, 0x1C bytes, registered for "ico" and "bmp".
class CBitmapRes : public CRes
{
public:
    CBitmapRes();                  // 00424B70 (trial 004245A0), out of line: the factory's Create calls it
    virtual ~CBitmapRes() { Clear(); }          // 00424B90 (trial 004245C0)
    virtual bool Load(const char* name);        // 00424C70 (trial 004246A0)
    void Clear();                               // 00424C00 (trial 00424630) forget the size, free the rows

    // Reads a 24 bit .bmp. When a file "a_" + name exists (an 8 bit .bmp
    // of the same size) it is the alpha channel; otherwise the colour
    // 255,0,255 (magenta) is transparent. Each row is stored as runs:
    //   0 n16                 skip n pixels
    //   1 n16 {a b g r} * n   n blended pixels
    //   2 n16 {pixel16} * n   n opaque pixels (16 bit, red in the top bits)
    int  m_width;                               // +0x04
    int  m_height;                              // +0x08
    std::vector<BYTE*> m_rows;                  // +0x0C (first +0x10), one per row

    DECLARE_RESOURCE(CBitmapRes)
};

#endif // TRIAL_RESSPR_H
