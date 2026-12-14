// ActRes.h - CActRes, a loaded .act sprite animation (1999 trial).
//
// Same idea as the later game's ActRes.h (src/ArcExe/ActRes.h), but the
// trial's records are plain: a layer is 0x10 bytes read as they come, there
// is no event table and no centre-to-corner step. The frame and action
// constructors are byte-identical to the later game's (act_res.obj
// COMDATs 004139C0 etc.), the rest is rewritten here.

#ifndef TRIAL_ACTRES_H
#define TRIAL_ACTRES_H

#include "Res.h"

// One piece of a frame: 0x10 bytes straight from the file. Its fields
// are not named yet (the later game's CActLayer begins x, y, sprite index,
// flags in the same order).
struct CActLayer
{
    int values[4];
};

// 0x28 bytes. The two rectangles are read and never used.
struct CActFrame
{
    explicit CActFrame(int layerCount)          // 00413960
    {
        m_layerCount = layerCount;
        m_layers = new CActLayer*[layerCount];
    }
    ~CActFrame();                               // 00413980

    int          m_rect1[4];                    // +0x00
    int          m_rect2[4];                    // +0x10
    CActLayer**  m_layers;                      // +0x20
    int          m_layerCount;                  // +0x24
};

// 8 bytes: an array of frames.
struct CActAction
{
    explicit CActAction(int frameCount)         // 004139C0
    {
        m_frameCount = frameCount;
        m_frames = new CActFrame*[frameCount];
    }
    ~CActAction();                              // 004139E0

    CActFrame** m_frames;                       // +0x00
    int         m_frameCount;                   // +0x04
};

// vtable 0048351C, 0xC bytes, registered for "act".
class CActRes : public CRes
{
public:
    CActRes();                     // 00413E00, out of line: the factory's Create calls it
    virtual ~CActRes() { Unload(); }            // 00413E10
    virtual bool Load(const char* name);        // 00413EE0
    void AllocActions(int actionCount);               // 00413E60 drop everything, make room
    void Unload();                              // 00413E90 delete every action

    // The file: 16 bytes of header (the word 0x4341 "AC", a version word -
    // later than 0x101 only draws a warning - and the number of actions in
    // the word at +4), then for each action its frame count (a dword) and
    // each frame: two rectangles (0x10 bytes each), a layer count (dword)
    // and the 0x10 byte layers.
    CActAction** m_actions;                     // +0x04
    int          m_actionCount;                 // +0x08

    DECLARE_RESOURCE(CActRes)
};

#endif // TRIAL_ACTRES_H
