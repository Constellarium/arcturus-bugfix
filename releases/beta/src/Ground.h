// Ground.h - C3dGround, the terrain of a map (".gnd" files; 0x14 bytes,
// vtable 00483534, code 00415B20 (trial 004144E0)-0041BCFF), and the list of the triangles
// it drew for picking (CGroundPick, C3dGroundPickInfo).
//
// A map is a grid of cells. Every cell has four corner heights, a top
// surface and (where it is higher than the cell next to it) two wall
// surfaces; the Draw functions project the cells that can be seen and queue
// their triangles in the render context. There are also the water, which is
// one animated texture drawn wherever a corner of a cell lies below the
// water level, and a baked light colour per cell corner (BuildLighting).
//
// The later game's version of this class (src/ArcExe/Ground.h) is the same
// code grown by a few options (water set, wave amplitude, margin, cell
// flags); the trial has none of them.

#ifndef TRIAL_GROUND_H
#define TRIAL_GROUND_H

#include "Res.h"
#include "Math3d.h"
#include "RC.h"

// One surface of a cell: the four texture coordinates (in the order of
// the cell's corners) and the texture, NULL when the surface is not drawn.
// A texture coordinate pair (a struct, as in src/ArcExe/Ground.h: the Beta's
// C3dGround::Load copies the pairs as structs).
struct CGndUV
{
    float u, v;
};

struct C3dGroundSurface                     // 0x24
{
    CGndUV    uv[4];                        // +0x00
    CTexture* texture;                      // +0x20
};

// One cell of the map, 0xA0 bytes. The file holds the first 0x84 bytes (in a
// different order, see Load); the rest is made by BuildLighting.
struct C3dGroundCell
{
    C3dGroundCell();                        // 004196D0 (trial 0041BCE0), empty (C3dAttr's cell constructor is the same code); out of line: retail calls it (C3dGround::Alloc 00414727)

    float height[4];                        // +0x00 corner heights: (0,0) (1,0) (0,1) (1,1) in (x, z)
    DWORD colour;                           // +0x10 ARGB base colour that BuildLighting lights
    int   m_value;                          // +0x14 read from the file, nothing reads it
    C3dGroundSurface top;                   // +0x18
    C3dGroundSurface side;                  // +0x3C the wall at the higher x
    C3dGroundSurface front;                 // +0x60 the wall at the higher z
    CVector normal1;                        // +0x84 normal of the triangle (0,0) (1,0) (0,1)
    CVector normal2;                        // +0x90 normal of the triangle (1,0) (0,1) (1,1)
    DWORD lit;                              // +0x9C colour lit by BuildLighting
    // Beta: the cell is 0x2D0 bytes (C3dGround::Alloc 00415D50 and Load step by 0x2D0;
    // trial 0xA0). What the 0x230 new bytes hold is not decoded; placed at the end
    // (inferred: Load writes only the trial's first 0x84 bytes at the trial's offsets).
    BYTE  m_betaA0[0x2D0 - 0xA0];
};

// A corner of a cell after projection. Draw keeps them in an array of 7
// floats a piece (the space of a CTlVertex): x and y on the screen and 1/z.
struct CGroundVertex                        // 0x1C
{
    float sx, sy;                           // +0x00 screen position
    float rhw;                              // +0x08 1 / z
    float unused[4];
};

// One projected triangle of the drawn ground, 0x68 bytes, vtable 00483584.
class C3dGroundPickInfo
{
public:
    C3dGroundPickInfo();                    // 0041AF40 (trial 0041D2F0): only the vtable; out of line: retail calls it (DrawPick)
    virtual int Get0C() { return m_x0C; }   // 0041AF50 (trial 0041D300), the only virtual function; nobody calls it
    // 0041AF60 (trial 0041D310): true when the screen point is inside the triangle, i.e.
    // on the same side of all three edges.
    int  Contains(float x, float y) const;

    int  m_cellX;                           // +0x04 the cell of the triangle
    int  m_cellZ;                           // +0x08
    int  m_x0C;                             // +0x0C never set
    int  m_x10;                             // +0x10 never set
    CGroundVertex m_v[3];                   // +0x14 the corners on the screen (sx, sy, rhw)
};

// The triangles of the last frame drawn with DrawPick (g_groundPicks), used
// to find the cell under the mouse. Owns the records.
class CGroundPick : public std::list<C3dGroundPickInfo*>
{
public:
    CGroundPick() {}                        // 0041AFE0 (trial 0041D390)
    ~CGroundPick() { Clear(); }             // 0041B010 (trial 0041D3C0)
    void Clear();                           // 0041B170 (trial 0041D510): delete every record (the same code as CPickList::Clear)
    // 0041B0F0 (trial 0041D4A0): of the triangles that contain (x, y), the one whose
    // three 1/z add up to the most (the nearest to the camera); NULL when
    // there is none.
    C3dGroundPickInfo* Pick(float x, float y);
};
extern CGroundPick g_groundPicks;           // Beta 0057FA40 (trial 00570DC0); battle_menu.cpp

class C3dGround : public CRes
{
public:
    C3dGround();                   // 00415CC0 (trial 00414680), out of line: the factory's Create calls it
    virtual ~C3dGround() { Free(); }        // 00415D00 (trial 004146A0)
    virtual bool Load(const char* name);    // 00415E40 (trial 00414810)

    // trial 004146F0: replace the map with an empty one.
    void Alloc(int width, int height);
    // trial 00414760: delete the cells.
    void Free();

    // trial 00414B40: light the terrain. For every cell corner it adds the
    // normals of the (up to) six triangles that meet there, takes the dot
    // product with `lightDir` (clamped to 0..1), scales that by `diffuse`,
    // adds `ambient` (r, g, b in x, y, z, each limited to 1) and multiplies
    // the cell's colour by the result into C3dGroundCell::lit.
    void BuildLighting(const CVector* lightDir, const CVector* diffuse, const CVector* ambient);

    // trial 00414ED0: the colour (C3dGroundCell::colour) of the cell under a
    // world position, -1 and two error boxes when it is outside the map.
    int GetCellColour(float x, float z);

    // trial 00414F70: draw the terrain and the water seen through `view`.
    // `eyeHeight` is the camera target's y (the lowest point that the
    // visible area is measured at), `waterLevel` the context's water height.
    void DrawPlain(CRC* rc, const CMatrix* view, float eyeHeight, float waterLevel);

    // Beta 00416A30 (not written; one of the large bodies): the one ground draw
    // of the Beta. The three CArcturusView draws pass `picks` = &g_groundPicks
    // and the mouse cell while the battle picks, else NULL, 0, 0. Build fix until
    // it is written: it hands over to the trial's two bodies (DrawPlain, DrawPick).
    void Draw(CRC* rc, const CMatrix* view, float eyeHeight, float waterLevel,
              CGroundPick* picks, int cursorX, int cursorZ);

    // trial 004185B0: the same, and it first empties `picks`, then adds every
    // triangle it draws to it; the triangles of the cell (cursorX, cursorZ)
    // are also queued as white additive triangles (the ground cursor).
    void DrawPick(CRC* rc, const CMatrix* view, float eyeHeight, float waterLevel,
                  CGroundPick* picks, int cursorX, int cursorZ);

    int            m_width;                 // +0x04 cells
    int            m_height;                // +0x08 cells
    int            m_unit;                  // +0x0C world size of a cell (10)
    C3dGroundCell* m_cells;                 // +0x10 m_width * m_height, row by row
    // +0x14..+0x23: the water settings, new in the Beta (0x24 bytes; trial 0x14).
    // The later game has the same four (src/ArcExe/Ground.h, placeholder names).
    int            m_waterType;             // +0x14 (3)
    int            m_waterSpeed;            // +0x18 (0x32)
    int            m_waterFrames;           // +0x1C (2)
    float          m_waterHeight;           // +0x20 (1.0f)

    DECLARE_RESOURCE(C3dGround)

private:
    float WorldX(int x) const { return (float)(x - m_width / 2) * (float)m_unit; }
    float WorldZ(int z) const { return (float)(z - m_height / 2) * (float)m_unit; }
    C3dGroundCell* CellAt(int x, int z) const { return &m_cells[z * m_width + x]; }
};

#endif
