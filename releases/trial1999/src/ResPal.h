// ResPal.h - CPalRes (.pal palette files), C3dAttr (.gat block maps) and
// CWave (.wav sounds): three of the trial's small resource classes.

#ifndef TRIAL_RESPAL_H
#define TRIAL_RESPAL_H

#include "Res.h"
#include "audio.h"

// The 256-colour palette in use (004A6614..004A6A14, 0x400 bytes).
extern DWORD g_palette[256];

// vtable 004835A0 (4 slots), 0x404 bytes. Registered for "pal"
// (registrar constructor 00421670).
class CPalRes : public CRes
{
public:
    CPalRes() {}
    virtual ~CPalRes() {}
    virtual bool Load(const char* name);        // 004217A0
    // 004219D0: make this the palette in use.
    void Apply();

    DWORD m_colors[256];                        // +0x04

    DECLARE_RESOURCE(CPalRes)
};

// One cell of the block map (0x14 bytes, read straight from the file).
// A .gat file stores four corner heights and a block type per cell.
struct CAttrCell
{
    // empty, 0041BCE0 (the shared empty constructor): C3dAttr's allocation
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
    C3dAttr();                     // 0041BF20, out of line: the factory's Create calls it
    virtual ~C3dAttr() { Free(); }              // 0041BF40
    virtual bool Load(const char* name);        // 0041BFF0

    void Free();                                // 00414760
    void Alloc(int width, int height);          // 0041BF90
    // 0041C180: the block type under a world position, 0 and an error
    // box when the position is outside the map.
    DWORD GetType(float x, float z);
    // 0041C220: bilinear height at a world position (corners 0 and 1 are
    // at the lower x, 2 and 3 at the higher x; the blend runs along x
    // first, then along z).
    float GetHeight(float x, float z);

    int        m_width;                         // +0x04 cells
    int        m_height;                        // +0x08 cells
    int        m_unit;                          // +0x0C world size of a cell (an integer)
    CAttrCell* m_cells;                         // +0x10

    DECLARE_RESOURCE(C3dAttr)
};

// vtable 00483640 (4 slots), 0x1C bytes, registered for "wav": a .wav file held in memory and
// one DirectSound static buffer made from it.
class CWave : public CRes
{
public:
    CWave();                       // 00429F70, out of line: the factory's Create calls it
    virtual ~CWave() { Unload(); }              // 00429FD0
    virtual bool Load(const char* name);        // 0042A070
    void Unload();                              // 0042A030

    DWORD          m_dataSize;                  // +0x04 bytes in the data chunk
    WAVEFORMATEX*  m_format;                    // +0x08 the "fmt " chunk
    BYTE*          m_data;                      // +0x0C the "data" chunk
    BYTE*          m_file;                      // +0x10 the whole file
    CSoundBuffer   m_buffer;                    // +0x14
    int            m_ready;                     // +0x18 the buffer was created

    DECLARE_RESOURCE(CWave)
};

#endif // TRIAL_RESPAL_H
