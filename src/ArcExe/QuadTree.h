// QuadTree.h - C3dQuadNode, one node of the scene quadtree.
// The tree belongs to C3dContext.

#ifndef ARC_QUADTREE_H
#define ARC_QUADTREE_H

#include <list>
#include "Math3d.h"

class C3dActor;

class C3dQuadNode
{
public:
    C3dQuadNode();                  // 0040D816
    ~C3dQuadNode();                 // 0040D899

    void Corners();
    // Put a model into every quarter its box touches, down to depth 5,
    // where it joins the leaf list.
    void Insert(C3dActor* model, int depth);
    static int __stdcall Overlap(float aMinX, float aMaxX,
                                 float aMinZ, float aMaxZ,
                                 float bMinX, float bMaxX,
                                 float bMinZ, float bMaxZ);
    // The leaf list of the depth-5 node that holds (x, z), or NULL if
    // that quarter was never created (no model there).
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
