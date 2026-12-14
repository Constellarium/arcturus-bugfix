// shared.cpp - the functions of shared-tus.txt that cannot be linked from
// their src/ArcExe file, because that file also defines the later game's
// versions of trial classes (C2dActor, CArcturusActor, UIObject, the window
// code). They are copied here so the tree links on its own (build fix). The bodies are the src/ArcExe ones; only names that differ in
// this tree are changed (marked). Matching them is left for later.
//
// The other shared files (ccontext, cview, vfs, scene_manager, namemap,
// rsm_camera, fieldplayer_util) are linked from src/ArcExe as they are; see
// BUILD.md.

#include "Common.h"
#include "Actor2d.h"
#include "Frame3d.h"
#include "RsmKeys.h"
#include "UI.h"
#include "RC.h"
#include "window.h"
#include <math.h>

extern HWND g_hWnd;                     // 004A2208

// ---- src/ArcExe/ui_framework.cpp (Jewel bodies) ----

// 0046FEE0 (trial 00467950)
UIObject::UIObject()
{
    m_parent = NULL;
}

// 0046FF40 (trial 004679A0)
UIObject::~UIObject()
{
    DeleteAll();
}

// 0046FFD0 (trial 00467A30)
void UIObject::AddChild(UIObject* child)
{
    m_children.push_back(child);
    child->m_parent = this;
}

// 00470020 (trial 00467AE0)
void UIObject::DeleteAll()
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->DeleteAll();
        delete *it;
        it++;
    }
    m_children.erase(m_children.begin(), m_children.end());
}

// ---- src/ArcExe/fieldactors.cpp ----

// 00433DC0 (trial 00433DB0)
float CArcturusActor::Distance2d(float x, float z)
{
    float dx = x - m_pos.x;
    float dz = z - m_pos.z;
    return (float)sqrt(dx * dx + dz * dz);
}

// 00433DF0 (trial 00433DE0)
float CArcturusActor::Distance3d(float x, float y, float z)
{
    float dx = x - m_pos.x;
    float dz = z - m_pos.z;
    float dy = y - m_pos.y;
    float d = (float)sqrt(dx * dx + dz * dz);
    return (float)sqrt(dy * dy + d * d);
}

// 00433E30 (trial 00433E20)
void CArcturusActor::Walk(float speed)
{
    m_vel.x = speed * sin(DegToRad(m_rot.y));
    m_vel.z = -speed * cos(DegToRad(m_rot.y));
}

// ---- src/ArcExe/c2dactor.cpp ----

// 0040D960 (trial 0040D880): gravity. In the air the actor falls 0.25 units per tick faster
// each tick; once it is falling and inside something solid it lands and is
// pushed up a unit at a time until it is free. On the ground it snaps to the
// ground height when that is less than 3 units below the feet, and otherwise
// starts to fall. Trial names: g_scene->Get3dContext() for
// g_gameFrame->GetContext(), TestPoint for IsSolid (00412390 (trial 00411C40)).
void C2dActor::Fall()
{
    C3dContext* c3d = g_scene->Get3dContext();

    if (m_inAir)
    {
        m_pos.y += m_vel.y;
        m_vel.y += 0.25f;
        if (m_vel.y < 0.0f)
        {
            // still rising: nothing to test
        }
        else if (c3d->TestPoint(m_pos))
        {
            m_inAir = 0;
            while (c3d->TestPoint(m_pos))
                m_pos.y -= 1.0f;
        }
    }
    else
    {
        float ground = c3d->GetGroundHeight(&m_pos);
        if (ground < m_pos.y + 3.0f)
            m_pos.y = ground;
        else
        {
            m_inAir = 1;
            m_vel.y = 0.25f;
        }
    }
}

// ---- src/ArcExe/rsm_load.cpp ----

// 004119D0 (trial 004112F0)
void CRotKey::Slerp(float t, const CRotKey* a, const CRotKey* b, int spin)
{
    float sinAngle;
    bool  flipped;
    float dot;
    float phi;
    float s0;
    float theta;

    dot = a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
    if (dot < 0.0)
    {
        dot = -dot;
        flipped = true;
    }
    else
    {
        flipped = false;
    }
    if (1.0 - dot < 0.0)
    {
        s0 = 1.0 - t;
    }
    else
    {
        theta = acos(dot);
        static const float kPi = 3.141592f;
        phi = theta + spin * kPi;
        sinAngle = sin(theta);
        s0 = sin(theta - t * phi) / sinAngle;
        t = sin(t * phi) / sinAngle;
    }
    if (flipped)
        t = -t;

    x = s0 * a->x + t * b->x;
    y = s0 * a->y + t * b->y;
    z = s0 * a->z + t * b->z;
    w = s0 * a->w + t * b->w;
}

// 00411AD0 (trial 004113F0)
void CPosKey::Lerp(float t, const CPosKey* a, const CPosKey* b)
{
    float s;

    s = 1.0 - t;
    x = s * a->x + t * b->x;
    y = s * a->y + t * b->y;
    z = s * a->z + t * b->z;
}

// ---- src/ArcExe/window_2.cpp and window.cpp ----

// 00414DE0 (trial 00413760)
void __fastcall ShutdownWindow()
{
    CoUninitialize();
    DestroyWindow(g_hWnd);
}

// 0042AC90 (trial 0042A3B0): unlock both buffers and show the GDI surface, so that a message
// box can be seen in full-screen mode. Trial names: g_framework's members
// for g_h's accessors.
void __fastcall PrepareMessageBox()
{
    if (g_h.m_pDD)
    {
        g_h.m_pddsBackBuffer->Unlock(NULL);
        g_h.m_pddsFrontBuffer->Unlock(NULL);
        g_h.m_pDD->FlipToGDISurface();
    }
}
