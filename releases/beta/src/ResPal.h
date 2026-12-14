// ResPal.h - CPalRes (.pal palette files), C3dAttr (.gat block maps) and
// CWave (.wav sounds): three of the trial's small resource classes.

#ifndef TRIAL_RESPAL_H
#define TRIAL_RESPAL_H

#include "Res.h"
#include "audio.h"

// The 256-colour palette in use (004A6614..004A6A14, 0x400 bytes).
extern DWORD g_palette[256];

// vtable 004835A0 (4 slots), 0x404 bytes. Registered for "pal"
// (registrar constructor 00421C70 (trial 00421670)).
class CPalRes : public CRes
{
public:
    CPalRes() {}
    virtual ~CPalRes() {}
    virtual bool Load(const char* name);        // 00421DA0 (trial 004217A0)
    // 00421FD0 (trial 004219D0): make this the palette in use.
    void Apply();

    DWORD m_colors[256];                        // +0x04

    DECLARE_RESOURCE(CPalRes)
};

// One cell of the block map (0x14 bytes, read straight from the file).
// A .gat file stores four corner heights and a block type per cell.
struct CAttrCell
{
    // empty, 004196D0 (trial 0041BCE0) (the shared empty constructor): C3dAttr's allocation
    // calls it for every cell (0041BFC7)
    CAttrCell();
    float height[4];                            // +0x00 corner heights
    DWORD type;                                 // +0x10 block type
};

// vtable 00483548 (4 slots), 0x14 bytes, registered for "gat". "GRAT" files
// (the format Gravity's Ragnarok Online client reads): magic, a version
// byte pair, then width, height and the cells.
class C3dAttr : public CRes
{
public:
    C3dAttr();                     // 00419910 (trial 0041BF20), out of line: the factory's Create calls it
    virtual ~C3dAttr() { Free(); }              // 00419930 (trial 0041BF40)
    virtual bool Load(const char* name);        // 00419A10 (trial 0041BFF0)

    void Free();                                // trial 00414760
    void Alloc(int width, int height);          // 00419980 (trial 0041BF90)
    // 00419BA0 (trial 0041C180): the block type under a world position, 0 and an error
    // box when the position is outside the map.
    DWORD GetType(float x, float z);
    // 00419C40 (trial 0041C220): bilinear height at a world position (corners 0 and 1 are
    // at the lower x, 2 and 3 at the higher x; the blend runs along x
    // first, then along z).
    float GetHeight(float x, float z);

    int        m_width;                         // +0x04 cells
    int        m_height;                        // +0x08 cells
    int        m_unit;                          // +0x0C world size of a cell (an integer)
    CAttrCell* m_cells;                         // +0x10

    DECLARE_RESOURCE(C3dAttr)
};

// vtable 0048849C (4 slots), 0x2C bytes, registered for "wav" (Korean Beta):
// a .wav file held in memory and turned into an FMOD sample when first played.
// Code in wave.cpp (0042A330-0042A80F). The trial's version (0x1C bytes) held
// a DirectSound buffer instead.
class CWave : public CRes
{
public:
    CWave();                       // 0042A580, out of line: the factory's Create calls it
    virtual ~CWave() { Unload(); }              // 0042A5B0
    virtual bool Load(const char* name);        // 0042A600
    // 0042AB40 in retail: the linker kept one copy of this body and
    // CMp3::Unload (identical code).
    void Unload();
    void Play(int loop);                        // 0042A6A0 (2D)
    void Play3d(float minDistance, int loop);   // 0042A710
    void Stop();                                // 0042A7A0
    void SetPosition(float x, float y, float z);// 0042A7C0

    FSOUND_SAMPLE* m_sample;                    // +0x04 loaded on first play
    int            m_channel;                   // +0x08 -1 when not playing
    DWORD          m_size;                      // +0x0C bytes of the file
    void*          m_data;                      // +0x10 the whole file
    float          m_pos[3];                    // +0x14
    float          m_vel[3];                    // +0x20

    DECLARE_RESOURCE(CWave)
};

#endif // TRIAL_RESPAL_H
