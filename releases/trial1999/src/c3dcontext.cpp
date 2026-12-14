// c3dcontext.cpp - C3dContext (004118A0-0041215F): the ground, the
// collision map and the actors. Same design as the later game's c3dcontext.cpp
// (Clear and RemoveActor are exact matches), but without the quadtree: the
// models are searched in a plain list, each with a box test on x and z first.

#include "Common.h"
#include <math.h>
#include "Frame3d.h"
#include "Actor3d.h"
#include "ResPal.h"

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

int C3dContext::TestPoint(CVector p)
{
    if (m_attr->GetType(p.x, p.z) == 1)
        return 3;
    if (m_attr->GetHeight(p.x, p.z) < p.y)
        return 1;

    std::list<C3dActor*>::iterator iter = m_models.begin();
    while (iter != m_models.end())
    {
        C3dActor* actor = *iter;
        if (!actor->m_boxes.empty()
            && actor->m_minX - BOX_MARGIN <= p.x && p.x <= actor->m_maxX + BOX_MARGIN
            && actor->m_minZ - BOX_MARGIN <= p.z && p.z <= actor->m_maxZ + BOX_MARGIN)
        {
            if (actor->Contains(p))
                return 2;
        }
        iter++;
    }
    return 0;
}

void C3dContext::PushOutOfModel(CVector* p)
{
    std::list<C3dActor*>::iterator iter = m_models.begin();
    while (iter != m_models.end())
    {
        C3dActor* actor = *iter;
        if (actor->Contains(*p))
        {
            actor->PushOut(p);
            return;
        }
        iter++;
    }
}

// Move *p half a unit to the nearest edge of the blocked cell it is in, along
// the shorter way; if that cell is blocked too, try the other axis.
void C3dContext::SlideOutOfCell(CVector* p)
{
    float cell = m_attr->m_unit;
    float dx = (float)fmod(p->x + 10000.0f, cell);
    float dz = (float)fmod(p->z + 10000.0f, cell);
    CVector orig = *p;

    if (dx < cell / 2.0f)
        dx = -dx;
    else
        dx = cell - dx;
    if (dz < cell / 2.0f)
        dz = -dz;
    else
        dz = cell - dz;

    if (fabs(dx) <= fabs(dz))
    {
        dz = 0;
        dx = (dx >= 0.0f) ? dx + 0.5f : dx - 0.5f;
    }
    else
    {
        dx = 0;
        dz = (dz >= 0.0f) ? dz + 0.5f : dz - 0.5f;
    }
    p->x += dx;
    p->z += dz;

    if (m_attr->GetType(p->x, p->z) == 1)
    {
        *p = orig;
        dx = (float)fmod(p->x + 10000.0f, cell);
        dz = (float)fmod(p->z + 10000.0f, cell);
        if (dx < cell / 2.0f)
            dx = -dx;
        else
            dx = cell - dx;
        if (dz < cell / 2.0f)
            dz = -dz;
        else
            dz = cell - dz;
        if (fabs(dz) <= fabs(dx))
        {
            dz = 0;
            dx = (dx >= 0.0f) ? dx + 0.5f : dx - 0.5f;
        }
        else
        {
            dx = 0;
            dz = (dz >= 0.0f) ? dz + 0.5f : dz - 0.5f;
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
