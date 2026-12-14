// c3dcontext.cpp - C3dContext (Beta 00411F90-004130D0): the ground, the
// collision map and the actors. Seeded from the trial, whose C3dContext had no
// quadtree; the Beta has the later game's (C3dQuadNode at +0x38), and its
// quadtree functions at the end of this file are copied from the later
// game's src/ArcExe/c3dcontext.cpp (several are byte-identical to the Jewel
// build: see the inventory evidence), with this tree's member names.

#include "Common.h"
#include "window.h"
#include <math.h>
#include "Frame3d.h"
#include "Actor3d.h"
#include "ResPal.h"
#include "Ground.h"                 // Beta: BuildQuadTree reads the ground size

IMPLEMENT_FACTORY(C3dContext)       // static registrar at 004A1F38

// 004834C8: the border added to a model's box in the pre-test (5.0).
#define BOX_MARGIN 5.0f                 // a literal: 00411CBB adds it after the member (fld m_maxX; fadd 5.0)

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

// Slot 4: delete every actor and model, then the base class.
void C3dContext::Clear()
{
    std::list<CActor*>::iterator iter = m_actors.begin();
    while (iter != m_actors.end())
    {
        delete *iter;
        iter++;
    }
    m_actors.erase(m_actors.begin(), m_actors.end());

    std::list<C3dActor*>::iterator it = m_models.begin();
    while (it != m_models.end())
    {
        delete *it;
        it++;
    }
    m_models.erase(m_models.begin(), m_models.end());

    CContext::DeleteAll();
}

// adapted from src/ArcExe c3dcontext.cpp (evidence: 00412390) C3dContext::TestPoint:
// the models of the point's quadtree bucket, as in the later game.
int C3dContext::TestPoint(CVector p)
{
    if (m_attr->GetType(p.x, p.z) == 1)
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
        if (actor->m_boxes.size() && actor->m_50 == 0 && actor->Contains(p))
            return 2;
        iter++;
    }
    return 0;
}

// adapted from src/ArcExe c3dcontext.cpp (evidence: 00412450) C3dContext::PushOutOfModel:
// the Beta looks in the quadtree bucket of the point and prints a debug line
// (the empty stub 0042EED0) before the push.
void C3dContext::PushOutOfModel(CVector* p)
{
    std::list<C3dActor*>* bucket = m_quadRoot.Find(p->x, p->z, 0);
    if (bucket == NULL)
        return;
    std::list<C3dActor*>::iterator iter = bucket->begin();
    while (iter != bucket->end())
    {
        C3dActor* actor = *iter;
        if (actor->m_boxes.size() && actor->m_50 == 0 && actor->Contains(*p))
        {
            EmptyVirtual("AdjustPos::trying adjust\n");
            actor->PushOut(p);
            return;
        }
        iter++;
    }
}

// Move *p half a unit to the nearest edge of the blocked cell it is in, along
// the shorter way; if that cell is blocked too, try the other axis.
// adapted from src/ArcExe c3dcontext.cpp (evidence: 004124E0) C3dContext::SlideOutOfCell:
// m_cellSize is the later game's m_unit, GetCellType its GetType.
void C3dContext::SlideOutOfCell(CVector* p)
{
    float cellSize = (float)m_attr->m_unit;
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

    if (m_attr->GetType(p->x, p->z) == 1)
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

// Ask every actor to update; those that return 0 are deleted and unlinked.
void C3dContext::UpdateActors()
{
    std::list<CActor*>::iterator iter = m_actors.begin();
    while (iter != m_actors.end())
    {
        if ((*iter)->Update() == 0)
        {
            delete *iter;
            iter = m_actors.erase(iter);
        }
        else
        {
            iter++;
        }
    }
}

float C3dContext::GetGroundHeight(const CVector* pos)
{
    float height = m_attr->GetHeight(pos->x, pos->z);
    if (pos->y == height)
        return height;

    std::list<C3dActor*>::iterator iter = m_models.begin();
    while (iter != m_models.end())
    {
        C3dActor* actor = *iter;
        if (!actor->m_boxes.empty()
            && actor->m_minX - BOX_MARGIN <= pos->x && pos->x <= actor->m_maxX + BOX_MARGIN
            && actor->m_minZ - BOX_MARGIN <= pos->z && pos->z <= actor->m_maxZ + BOX_MARGIN)
            actor->RaiseHeight(pos, &height);
        iter++;
    }
    return height;
}

void C3dContext::RemoveActor(CActor* actor)
{
    std::list<CActor*>::iterator iter = m_actors.begin();
    while (iter != m_actors.end())
    {
        if (*iter == actor)
        {
            delete *iter;
            m_actors.erase(iter);
            return;
        }
        iter++;
    }
}

// ---- the scene quadtree (Beta; copied from src/ArcExe/c3dcontext.cpp) ----

// 00412870: from src/ArcExe c3dcontext.cpp; Beta bytes identical (evidence: 00412870 ??0C3dQuadNode@@QAE@XZ game:jewel-sp5-o2:c3dcontext.obj exact).
// The y range starts empty (min above max) and grows as models are inserted below the node.
C3dQuadNode::C3dQuadNode()
{
    int i;
    for (i = 0; i < 4; i++)
        m_child[i] = NULL;
    m_parent = NULL;
    m_minY = 99999.0f;
    m_maxY = -99999.0f;
}

// 004128D0: from src/ArcExe c3dcontext.cpp; Beta bytes identical (evidence: 004128d0 ??1C3dQuadNode@@QAE@XZ game:jewel-sp5-o2:c3dcontext.obj exact).
C3dQuadNode::~C3dQuadNode()
{
    int i;
    for (i = 0; i < 4; i++)
    {
        if (m_child[i])
            delete m_child[i];
    }
}

// 00412990: from src/ArcExe c3dcontext.cpp; Beta bytes identical (evidence: 00412990 ?Corners@C3dQuadNode@@QAEXXZ game:jewel-sp5-o2:c3dcontext.obj exact).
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

// 00412A40: adapted from src/ArcExe c3dcontext.cpp (inventory evidence: none; member names changed to this tree's; the compile is exact).
// The quarters: 0 = low x, low z; 1 = high x, low z; 2 = low x,
// high z; 3 = high x, high z.
void C3dQuadNode::Insert(C3dActor* model, int depth)
{
    float minX;
    float minZ;
    float maxX;
    C3dQuadNode* n;
    C3dQuadNode* cur;
    float maxZ;

    minX = model->m_minX;
    maxX = model->m_maxX;
    minZ = model->m_minZ;
    maxZ = model->m_maxZ;

    if (depth == 5)
    {
        m_models.push_back(model);
        if (model->m_minY < m_minY)
        {
            m_minY = model->m_minY;
            for (cur = this; cur; cur = cur->m_parent)
            {
                if (m_minY < cur->m_minY)
                    cur->m_minY = m_minY;
            }
        }
        if (model->m_maxY > m_maxY)
        {
            m_maxY = model->m_maxY;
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

// 00412F30: adapted from src/ArcExe c3dcontext.cpp (inventory evidence: none; __cdecl here, __stdcall in the later game).
// Closed ranges: touching boxes count as overlapping.
int C3dQuadNode::Overlap(float aMinX, float aMaxX,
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

// 00412F80: from src/ArcExe c3dcontext.cpp; Beta bytes identical (evidence: 00412f80 ?Find@C3dQuadNode crt-via-game-obj:jewel-sp5-o2:c3dcontext.obj exact).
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

// 00412FF0: adapted from src/ArcExe c3dcontext.cpp (inventory evidence: none; the Beta ground's member names; the compile is exact).
// The root covers the ground centred on the origin.
void C3dContext::BuildQuadTree()
{
    m_quadRoot.m_minX = (float)(-(m_ground->m_width * m_ground->m_unit) / 2);
    m_quadRoot.m_maxX = (float)(m_ground->m_width * m_ground->m_unit / 2);
    m_quadRoot.m_minZ = (float)(-(m_ground->m_height * m_ground->m_unit) / 2);
    m_quadRoot.m_maxZ = (float)(m_ground->m_height * m_ground->m_unit / 2);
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

// 004130A0: from src/ArcExe c3dcontext.cpp; Beta bytes identical (evidence: 004130a0 ?FreeQuadTree@C3dContext@@QAEXXZ game:jewel-sp5-o2:c3dcontext.obj exact).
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
