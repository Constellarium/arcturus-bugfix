// QuadTree.h - C3dQuadNode, one node of the scene quadtree (Korean Beta copy of
// src/ArcExe/QuadTree.h). The one difference: Overlap is __cdecl in the Beta
// (00412F30 returns with a plain ret; the later game's is __stdcall).
//
// The tree belongs to C3dContext (root at +0x38); a child node is 0xA0
// bytes (constructor 0040D816). See notes/game/ArcExe/display-device.md,
// "C3dContext quadtree". The class name is a placeholder.

#ifndef ARC_QUADTREE_H
#define ARC_QUADTREE_H

#include <list>
#include "Math3d.h"

class C3dActor;

// The code is in TU 5 (c3dcontext.cpp) next to C3dContext.
class C3dQuadNode
{
public:
    C3dQuadNode();                  // 0040D816
    ~C3dQuadNode();                 // 0040D899

    // 0040D94E: fill m_corner from the box, then the same for each child.
    void Corners();
    // 0040DA93: put a model into every quarter its box touches, down to
    // depth 5, where it joins the leaf list.
    void Insert(C3dActor* model, int depth);
    // 0040E0D0: do the ranges a and b overlap in both x and z?
    static int Overlap(float aMinX, float aMaxX,
                                 float aMinZ, float aMaxZ,
                                 float bMinX, float bMaxX,
                                 float bMinZ, float bMaxZ);
    // 0040E120: the leaf list of the depth-5 node that holds (x, z), or
    // NULL if that quarter was never created (no model there).
    std::list<C3dActor*>* Find(float x, float z, int depth);

    float m_minX, m_maxX;           // +0x00
    float m_minY, m_maxY;           // +0x08 of the models below the node
    float m_minZ, m_maxZ;           // +0x10
    CVector m_corner[8];            // +0x18 the 8 corners of the box
    float m_splitX, m_splitZ;       // +0x78 centre, where the children meet
    std::list<C3dActor*> m_models;  // +0x80 used in depth-5 leaves only
    C3dQuadNode* m_child[4];        // +0x8C null when the quarter is empty
    C3dQuadNode* m_parent;          // +0x9C
};

#endif // ARC_QUADTREE_H
