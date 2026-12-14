// Attr.h - C3dAttr, the walk grid and height map of a map (.gat).

#ifndef ARC_ATTR_H
#define ARC_ATTR_H

#include "Res.h"

// One .gat cell. The constructor is out of line and empty.
struct C3dAttrCell
{
    C3dAttrCell();                  // 00418705

    float height[4];                // +0x00 corner heights
    int   type;                     // +0x10 1: blocked
};

// Registered for "gat".
class C3dAttr : public CRes
{
    DECLARE_RESOURCE(C3dAttr)

public:
    C3dAttr();                      // 004187D1
    virtual ~C3dAttr();             // 00418818

    virtual bool Load(const char* name);
    virtual void Unload() { Free(); }

    void Alloc(int w, int h);       // 00418869
    void Free();                    // 00418913

    // The type of the cell under (x, z); 1 is blocked, 0 is returned
    // outside the map.
    int   GetCellType(float x, float z);
    // The height-map height at (x, z), interpolated inside the cell;
    // 0 outside the map.
    float GetHeight(float x, float z);
    C3dAttrCell* GetCell(int x, int z) { return m_cells + z * m_width + x; }

    int   m_width;                  // +0x10 in cells
    int   m_height;                 // +0x14 in cells
    int   m_cellSize;               // +0x18 map units per cell (5)
    C3dAttrCell* m_cells;           // +0x1C
};

#endif // ARC_ATTR_H
