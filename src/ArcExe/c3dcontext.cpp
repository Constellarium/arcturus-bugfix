// c3dcontext.cpp - the world of a 3D map.
//
// C3dContext is the world of a 3D map: the ground (.gnd), the walk grid
// and height map (.gat), a list of 2D actors and a list of placed 3D
// models. The models are also sorted into a quadtree (C3dQuadNode) of
// fixed depth 5, so that the point queries below only look at the few
// models near the point. CArcturusContext derives from it.
//
#include "Common.h"
#include <math.h>
#include "3dContext.h"
#include "Actor.h"
#include "Actor3d.h"
#include "Attr.h"
#include "Ground.h"
#include "PlaneConsts.h"

// The static registrar instance (no script name).
IMPLEMENT_FACTORY(C3dContext)

C3dContext::C3dContext()
{
}

C3dContext::~C3dContext()
{
}

void C3dContext::Load()
{
    CContext::Load();
}

// Delete the actors and the models and empty both lists. The quadtree
// still points at the deleted models; CArcturusContext frees it first
// (FreeQuadTree) before it calls this.
void C3dContext::Clear()
{
    std::list<CUnkActorPlaceholder*>::iterator iter = m_actors.begin();
    while (iter != m_actors.end())
    {
        delete (CActor*)*iter;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *iter = NULL;
#endif
        iter++;
    }
    m_actors.erase(m_actors.begin(), m_actors.end());

    std::list<C3dActor*>::iterator it = m_models.begin();
    while (it != m_models.end())
    {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = NULL;
#endif
        it++;
    }
    m_models.erase(m_models.begin(), m_models.end());

    CContext::Clear();
}

// Can an actor stand at p? The walk grid comes first, then the height
// map (y grows downwards, so a y below the terrain is "under ground"),
// then the boxes of the models in p's leaf. A model with +0x50 set or
// without box nodes is not solid.
int C3dContext::TestPoint(CVector p)
{
    if (m_attr->GetCellType(p.x, p.z) == 1)
        return 3;
    if (m_attr->GetHeight(p.x, p.z) < p.y)
        return 1;

    std::list<C3dActor*>* bucket = m_quadRoot.Find(p.x, p.z, 0);
    if (bucket == NULL)
        return 0;
    std::list<C3dActor*>::iterator iter = bucket->begin();
    while (iter != bucket->end())
    {
        C3dActor* actor = *iter;
        if (actor->m_boxes.size() && actor->m_blockType == 0 && actor->Contains(p))
            return 2;
        iter++;
    }
    return 0;
}

// TestPoint without the walk grid.
int C3dContext::IsSolid(CVector p)
{
    if (m_attr->GetHeight(p.x, p.z) < p.y)
        return 1;

    std::list<C3dActor*>* bucket = m_quadRoot.Find(p.x, p.z, 0);
    if (bucket == NULL)
        return 0;
    std::list<C3dActor*>::iterator iter = bucket->begin();
    while (iter != bucket->end())
    {
        C3dActor* actor = *iter;
        if (actor->m_boxes.size() && actor->m_blockType == 0 && actor->Contains(p))
            return 2;
        iter++;
    }
    return 0;
}

// BUG-BATTLE-045: iterate push-out across overlapping boxes and neighbouring models.
void C3dContext::PushOutOfModel(CVector* p)
{
    for (int pass = 0; pass < 4; pass++)
    {
        std::list<C3dActor*>* bucket = m_quadRoot.Find(p->x, p->z, 0);
        if (bucket == NULL)
            return;
        bool pushed = false;
        std::list<C3dActor*>::iterator iter = bucket->begin();
        while (iter != bucket->end())
        {
            C3dActor* actor = *iter;
            if (actor->m_boxes.size() && actor->m_blockType == 0 && actor->Contains(*p))
            {
                actor->PushOut(p);
                pushed = true;
                break;
            }
            iter++;
        }
        if (!pushed)
            return;
    }
}

// *p is in a blocked cell. dx and dz become the distances to the nearer
// cell edge in x and z (signed so that adding them reaches the edge).
// The move is made along one axis only, half a unit past the edge. If
// the new cell is blocked too, the point goes back and the other axis
// is tried once; the result of that second try is not checked.
// The +10000 keeps fmod's argument positive on maps centred at 0.
void C3dContext::SlideOutOfCell(CVector* p)
{
    float cellSize = (float)m_attr->m_cellSize;
    float dx = (float)fmod(p->x + 10000.0f, cellSize);
    float dz = (float)fmod(p->z + 10000.0f, cellSize);
    if (dx < cellSize / 2.0f)
        dx = -dx;
    else
        dx = cellSize - dx;
    if (dz < cellSize / 2.0f)
        dz = -dz;
    else
        dz = cellSize - dz;
    CVector orig = *p;

    // First try: move along the axis with the shorter way out.
    if (fabs(dx) > fabs(dz))
    {
        dx = 0;
        if (dz < 0.0f)
            dz -= 0.5f;
        else
            dz += 0.5f;
    }
    else
    {
        dz = 0;
        if (dx < 0.0f)
            dx -= 0.5f;
        else
            dx += 0.5f;
    }
    p->x += dx;
    p->z += dz;

    if (m_attr->GetCellType(p->x, p->z) == 1)
    {
        // Second try: back to the orig point, the other axis.
        *p = orig;
        dx = (float)fmod(p->x + 10000.0f, cellSize);
        dz = (float)fmod(p->z + 10000.0f, cellSize);
        if (dx < cellSize / 2.0f)
            dx = -dx;
        else
            dx = cellSize - dx;
        if (dz < cellSize / 2.0f)
            dz = -dz;
        else
            dz = cellSize - dz;
        if (fabs(dx) < fabs(dz))
        {
            dx = 0;
            if (dz < 0.0f)
                dz -= 0.5f;
            else
                dz += 0.5f;
        }
        else
        {
            dz = 0;
            if (dx < 0.0f)
                dx -= 0.5f;
            else
                dx += 0.5f;
        }
        p->x += dx;
        p->z += dz;
    }
}

// Slot 5: one tick for every actor. As in CContext::UpdateAll, an actor
// whose Update returns false is deleted and unlinked.
void C3dContext::Update()
{
    std::list<CUnkActorPlaceholder*>::iterator iter = m_actors.begin();
    while (iter != m_actors.end())
    {
        int alive = ((CActor*)*iter)->Update();
        if (alive == 0)
        {
            delete (CActor*)*iter;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *iter = NULL;
#endif
            iter = m_actors.erase(iter);
        }
        else
        {
            iter++;
        }
    }
}

// The height map first. If pos is exactly on the terrain the models are
// not asked (a bug); otherwise each model may raise the height
// to its top (RaiseHeight only accepts tops up to 1 unit above pos).
float C3dContext::GetGroundHeight(const CVector* pos)
{
    float height = m_attr->GetHeight(pos->x, pos->z);
    if (pos->y == height)
        return height;

    std::list<C3dActor*>* bucket = m_quadRoot.Find(pos->x, pos->z, 0);
    if (bucket == NULL)
        return height;
    std::list<C3dActor*>::iterator iter = bucket->begin();
    while (iter != bucket->end())
    {
        C3dActor* actor = *iter;
        if (actor->m_boxes.size() && actor->m_blockType == 0)
            actor->RaiseHeight(pos, &height);
        iter++;
    }
    return height;
}

// BUG-FIELD-004: placements ask from a jump height above the terrain, so a
// placed actor lands on a deck, bridge or step over its x/z instead of
// inside it. Walking still uses GetGroundHeight and its 1-unit rule.
float C3dContext::GetPlacementHeight(const CVector* pos)
{
    float height = m_attr->GetHeight(pos->x, pos->z);
    CVector probe = *pos;
    probe.y = height - 19.5f;   // peak of a jump (-3 speed, 0.25 gravity)

    std::list<C3dActor*>* bucket = m_quadRoot.Find(pos->x, pos->z, 0);
    if (bucket == NULL)
        return height;
    std::list<C3dActor*>::iterator iter = bucket->begin();
    while (iter != bucket->end())
    {
        C3dActor* actor = *iter;
        if (actor->m_boxes.size() && actor->m_blockType == 0)
            actor->RaiseHeight(&probe, &height);
        iter++;
    }
    return height;
}

// BUG-BATTLE-046: probe from just above refY so surfaces near the battle's elevation
// (such as a bridge deck) are found without snapping up onto taller isolated props.
float C3dContext::GetGroundHeightNear(float x, float z, float refY)
{
    float height = m_attr->GetHeight(x, z);
    CVector probe(x, refY - 3.0f, z);

    std::list<C3dActor*>* bucket = m_quadRoot.Find(x, z, 0);
    if (bucket == NULL)
        return height;
    std::list<C3dActor*>::iterator iter = bucket->begin();
    while (iter != bucket->end())
    {
        C3dActor* actor = *iter;
        if (actor->m_boxes.size() && actor->m_blockType == 0)
            actor->RaiseHeight(&probe, &height);
        iter++;
    }
    return height;
}

void C3dContext::RemoveActor(CActor* actor)
{
    std::list<CUnkActorPlaceholder*>::iterator iter = m_actors.begin();
    while (iter != m_actors.end())
    {
        if ((CActor*)*iter == actor)
        {
            delete (CActor*)*iter;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *iter = NULL;
#endif
            m_actors.erase(iter);
            return;
        }
        iter++;
    }
}

// The y range starts empty (min above max) and grows as models are
// inserted below the node. The x / z box and the split point are set by
// whoever creates the node.
C3dQuadNode::C3dQuadNode()
{
    int i;
    for (i = 0; i < 4; i++)
        m_child[i] = NULL;
    m_parent = NULL;
    m_minY = 99999.0f;
    m_maxY = -99999.0f;
}

C3dQuadNode::~C3dQuadNode()
{
    int i;
    for (i = 0; i < 4; i++)
    {
        if (m_child[i])
        {
            delete m_child[i];
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            m_child[i] = NULL;
#endif
        }
    }
}

void C3dQuadNode::Corners()
{
    int i;

    m_corner[0].Set(m_minX, m_minY, m_minZ);
    m_corner[1].Set(m_maxX, m_minY, m_minZ);
    m_corner[2].Set(m_minX, m_maxY, m_minZ);
    m_corner[3].Set(m_maxX, m_maxY, m_minZ);
    m_corner[4].Set(m_minX, m_minY, m_maxZ);
    m_corner[5].Set(m_maxX, m_minY, m_maxZ);
    m_corner[6].Set(m_minX, m_maxY, m_maxZ);
    m_corner[7].Set(m_maxX, m_maxY, m_maxZ);
    for (i = 0; i < 4; i++)
    {
        if (m_child[i])
            m_child[i]->Corners();
    }
}

// The quarters: 0 = low x, low z; 1 = high x, low z; 2 = low x, high z;
// 3 = high x, high z. A model whose box crosses a split is put into every
// quarter it touches, so a leaf list can share models with its
// neighbours.
void C3dQuadNode::Insert(C3dActor* model, int depth)
{
    float minX;
    float minZ;
    float maxX;
    C3dQuadNode* n;
    C3dQuadNode* cur;
    float maxZ;

    minX = model->m_boxMinX;
    maxX = model->m_boxMaxX;
    minZ = model->m_boxMinZ;
    maxZ = model->m_boxMaxZ;

    if (depth == 5)
    {
        // A leaf: keep the model and widen the y range of this cur and
        // of every cur above it.
        m_models.push_back(model);
        if (model->m_boxMinY < m_minY)
        {
            m_minY = model->m_boxMinY;
            for (cur = this; cur; cur = cur->m_parent)
            {
                if (m_minY < cur->m_minY)
                    cur->m_minY = m_minY;
            }
        }
        if (model->m_boxMaxY > m_maxY)
        {
            m_maxY = model->m_boxMaxY;
            for (n = this; n; n = n->m_parent)
            {
                if (m_maxY > n->m_maxY)
                    n->m_maxY = m_maxY;
            }
        }
        return;
    }

    if (Overlap(minX, maxX, minZ, maxZ, m_minX, m_splitX, m_minZ, m_splitZ))
    {
        if (m_child[0] == NULL)
        {
            m_child[0] = new C3dQuadNode;
            m_child[0]->m_minX = m_minX;
            m_child[0]->m_maxX = m_splitX;
            m_child[0]->m_minZ = m_minZ;
            m_child[0]->m_maxZ = m_splitZ;
            m_child[0]->m_splitX = (m_minX + m_splitX) / 2.0f;
            m_child[0]->m_splitZ = (m_minZ + m_splitZ) / 2.0f;
            m_child[0]->m_parent = this;
        }
        m_child[0]->Insert(model, depth + 1);
    }
    if (Overlap(minX, maxX, minZ, maxZ, m_splitX, m_maxX, m_minZ, m_splitZ))
    {
        if (m_child[1] == NULL)
        {
            m_child[1] = new C3dQuadNode;
            m_child[1]->m_minX = m_splitX;
            m_child[1]->m_maxX = m_maxX;
            m_child[1]->m_minZ = m_minZ;
            m_child[1]->m_maxZ = m_splitZ;
            m_child[1]->m_splitX = (m_maxX + m_splitX) / 2.0f;
            m_child[1]->m_splitZ = (m_minZ + m_splitZ) / 2.0f;
            m_child[1]->m_parent = this;
        }
        m_child[1]->Insert(model, depth + 1);
    }
    if (Overlap(minX, maxX, minZ, maxZ, m_minX, m_splitX, m_splitZ, m_maxZ))
    {
        if (m_child[2] == NULL)
        {
            m_child[2] = new C3dQuadNode;
            m_child[2]->m_minX = m_minX;
            m_child[2]->m_maxX = m_splitX;
            m_child[2]->m_minZ = m_splitZ;
            m_child[2]->m_maxZ = m_maxZ;
            m_child[2]->m_splitX = (m_minX + m_splitX) / 2.0f;
            m_child[2]->m_splitZ = (m_maxZ + m_splitZ) / 2.0f;
            m_child[2]->m_parent = this;
        }
        m_child[2]->Insert(model, depth + 1);
    }
    if (Overlap(minX, maxX, minZ, maxZ, m_splitX, m_maxX, m_splitZ, m_maxZ))
    {
        if (m_child[3] == NULL)
        {
            m_child[3] = new C3dQuadNode;
            m_child[3]->m_minX = m_splitX;
            m_child[3]->m_maxX = m_maxX;
            m_child[3]->m_minZ = m_splitZ;
            m_child[3]->m_maxZ = m_maxZ;
            m_child[3]->m_splitX = (m_maxX + m_splitX) / 2.0f;
            m_child[3]->m_splitZ = (m_maxZ + m_splitZ) / 2.0f;
            m_child[3]->m_parent = this;
        }
        m_child[3]->Insert(model, depth + 1);
    }
}

// Closed ranges: touching boxes count as overlapping.
int __stdcall C3dQuadNode::Overlap(float aMinX, float aMaxX,
                                   float aMinZ, float aMaxZ,
                                   float bMinX, float bMaxX,
                                   float bMinZ, float bMaxZ)
{
    if (aMinX > bMaxX)
        return 0;
    if (aMaxX < bMinX)
        return 0;
    if (aMinZ > bMaxZ)
        return 0;
    if (aMaxZ < bMinZ)
        return 0;
    return 1;
}

// A point exactly on a split goes to the high side.
std::list<C3dActor*>* C3dQuadNode::Find(float x, float z, int depth)
{
    if (depth == 5)
        return &m_models;
    if (x < m_splitX)
    {
        if (z < m_splitZ)
        {
            if (m_child[0])
                return m_child[0]->Find(x, z, depth + 1);
            return NULL;
        }
        if (m_child[2])
            return m_child[2]->Find(x, z, depth + 1);
        return NULL;
    }
    if (z < m_splitZ)
    {
        if (m_child[1])
            return m_child[1]->Find(x, z, depth + 1);
        return NULL;
    }
    if (m_child[3])
        return m_child[3]->Find(x, z, depth + 1);
    return NULL;
}

// The root covers the ground centred on the origin. The halves are
// integer divisions of width * tile size.
void C3dContext::BuildQuadTree()
{
    m_quadRoot.m_minX = (float)(-(m_ground->m_width * m_ground->m_tileSize) / 2);
    m_quadRoot.m_maxX = (float)(m_ground->m_width * m_ground->m_tileSize / 2);
    m_quadRoot.m_minZ = (float)(-(m_ground->m_height * m_ground->m_tileSize) / 2);
    m_quadRoot.m_maxZ = (float)(m_ground->m_height * m_ground->m_tileSize / 2);
    m_quadRoot.m_splitX = 0;
    m_quadRoot.m_splitZ = 0;

    std::list<C3dActor*>::iterator iter = m_models.begin();
    while (iter != m_models.end())
    {
        C3dActor* model = *iter;
        m_quadRoot.Insert(model, 0);
        iter++;
    }
    m_quadRoot.Corners();
}

void C3dContext::FreeQuadTree()
{
    int i;
    for (i = 0; i < 4; i++)
    {
        if (m_quadRoot.m_child[i])
        {
            delete m_quadRoot.m_child[i];
            m_quadRoot.m_child[i] = NULL;
        }
    }
}
