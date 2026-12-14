// Ground.h - C3dGround, the map ground (.gnd), and the ground pick list.
//

#ifndef ARC_GROUND_H
#define ARC_GROUND_H

class CRC;
class CTexture;
class C3dGroundPickInfo;
struct CTriRecord;

#include <list>
#include "Res.h"
#include "Math3d.h"
#include "ScreenVertex.h"

// A screen point, as passed to the pick.
class CScreenPoint
{
public:
    CScreenPoint(float x, float y) { m_x = x; m_y = y; }   // 00548F90
    float m_x, m_y;
};

// A .gat cell index.
struct CCellIndex
{
    int x, z;
};

// One projected ground triangle in the pick list (0x74 bytes). Draw makes one for every visible ground
// triangle when it is given a pick object.
class C3dGroundPickInfo
{
public:
    C3dGroundPickInfo();                    // 00419FE7: only the vptr
    // The only virtual function (inline): the value at +0x0C.
    // No caller is known.
    virtual int Get0C() { return m_0C; }
    CCellIndex GetCell() { return m_cell; }    // 00548FC0
    // The corner of the triangle nearest to p (0 to 3 on the
    // cell, 4 for a wall triangle). No caller is known (dead code).
    int  GetNearestCorner(CPoint2 p);
    // The nearer of two corners (dead code).
    int  GetNearestEdge(CPoint2 p);
    // 1 when the screen point (x, y) lies inside the triangle.
    int  Contains(float x, float y);

    CCellIndex    m_cell;                   // +0x04 the cell of the triangle
    int           m_0C;                     // +0x0C
    int           m_half;                   // +0x10 0 / 1: which top triangle; other: a wall
    CScreenVertex m_v[3];                   // +0x14 the projected corners
};

// The projected ground triangles of the last drawn frame, used to find
// the tile under a screen point.
class CGroundPick
{
public:
    CGroundPick();                  // 0041A2A1
    ~CGroundPick();                 // 0041A2BD: Clear, then the list
    void Clear();                   // 0041A3C7: delete every entry
    // Add a triangle to the list.
    void Add(C3dGroundPickInfo* info);
    // The triangle under a screen point (the one with the
    // largest depth sum), or NULL.
    C3dGroundPickInfo* Pick(CScreenPoint p);

    std::list<C3dGroundPickInfo*> m_list;
};
extern CGroundPick g_groundPick;    // 00E2A918

// A texture coordinate pair.
struct CGndUV
{
    float u, v;
};

// One textured surface of a ground cell: the texture coordinates of its
// four corners and the texture (0x24 bytes).
struct C3dGroundSurface
{
    CGndUV    uv[4];                // +0x00
    CTexture* tex;                  // +0x20 NULL: no surface
};

// One ground triangle ready to draw (0x64 bytes).
struct C3dGroundTri
{
    CScreenVertex v[3];             // +0x00 colour and texture coordinates set
                                    // by BuildLighting; positions by Draw
    CTriRecord*   next;             // +0x60 link in the texture's face queue
                                    // (CTexture::m_queue, set by Draw)
};

// The per-cell texture list flags (0x0C bytes, array at C3dGround +0x20):
// 1 when the surface's texture is in texture list 1 (its name is a key of
// the world script), which also lets the ground opacity apply to it.
struct C3dGroundCellFlags
{
    int top;                        // +0x00
    int front;                      // +0x04
    int side;                       // +0x08
};

// One ground cell (0x318 bytes). The constructor is out of
// line. Surface "side" is the wall on the +x edge of the cell, "front"
// the wall on the +z edge (see BuildLighting).
struct C3dGroundCell
{
    C3dGroundCell();                // 00411840

    float            height[4];     // +0x00 corner heights (y grows downwards)
    DWORD            m_colour;      // +0x10 the tile colour (0x00RRGGBB)
    DWORD            m_14;          // +0x14 read from the file, not used
    C3dGroundSurface m_top;         // +0x18 (texture +0x38)
    C3dGroundSurface m_side;        // +0x3C (texture +0x5C)
    C3dGroundSurface m_front;       // +0x60 (texture +0x80)
    CVector          m_normal1;     // +0x84 the normals of the two top triangles
    CVector          m_normal2;     // +0x90
    CVector          m_sideNormal;  // +0x9C (-1 or +1, 0, 0)
    CVector          m_frontNormal; // +0xA8 (0, 0, -1 or +1)
    DWORD            m_topColour;   // +0xB4 the lit colours
    DWORD            m_sideColour;  // +0xB8
    DWORD            m_frontColour; // +0xBC
    C3dGroundTri     m_tris[6];     // +0xC0 top, top, front, front, side, side
};

// Registered for "gnd" in ".\\".
class C3dGround : public CRes
{
    DECLARE_RESOURCE(C3dGround)

public:
    C3dGround();                    // 00411944
    virtual ~C3dGround();           // 004119C4

    // Read a .gnd file.
    virtual bool Load(const char* name);
    // Inline: free the grid.
    virtual void Unload() { Free(); }

    // Free the old grid, then allocate w x h cells.
    void Alloc(int w, int h);
    // Unlock the cell textures and free the grid.
    void Free();

    // Light the whole grid and build its vertices. Called once per map
    // load.
    void BuildLighting(const CVector& dir, const CVector& color,
                       const CVector& ambient);
    // The same for the one cell (x, z). No caller (dead code).
    void RelightCell(const CVector& dir, const CVector& color,
                     const CVector& ambient, int x, int z);

    // The ground height at (x, z).
    float GetHeight(float x, float z);
    // The cell colour word under (x, z), or -1 outside the map
    // (dead code).
    int   GetCellColour(float x, float z);

    // Queue the visible ground tiles and the water surface for this
    // frame: the tops and walls go to their textures' face queues, the
    // water to CRC::m_blendTris, the tile at (cursorX, cursorZ) gets a
    // highlight (bug) and, with a pick list, every top triangle
    // is added to it. waterSet picks the wate\waterNN files, waveAmp is
    // the wave height in percent (0: flat), margin widens the start area
    // by that many cells.
    void Draw(CRC* rc, CMatrix* view, float height, float waterLevel,
              int waterSet, int waveAmp, int margin,
              CGroundPick* pick, int cursorX, int cursorZ);   // 00414131

    // Inline: the cell (x, z), counted in cells.
    C3dGroundCell* GetCell(int x, int z) { return m_cells + z * m_width + x; }

    int   m_width;                  // +0x10 in cells
    int   m_height;                 // +0x14 in cells
    int   m_tileSize;               // +0x18 map units per cell (10)
    C3dGroundCell*      m_cells;    // +0x1C
    C3dGroundCellFlags* m_flags;    // +0x20
    // +0x24 to +0x38: the animated water settings ("wate\\water%d0%d.bmp"
    // in Draw).
    int   m_waterAnimTicks;         // +0x24 (3)
    int   m_wavePitch;              // +0x28 (0x32)
    int   m_waveSpeed;              // +0x2C (2)
    int   m_30;                     // +0x30 not set by the constructor
    int   m_34;                     // +0x34
    float m_waterHeight;            // +0x38 (1.0f)
    BYTE  m_alpha;                  // +0x3C the "gndopacity" world value (0xFF)
};

#endif // ARC_GROUND_H
