// c3dview.cpp - C3dView (004140F0 (trial 00413090)-00414950).
//
// The Beta's camera is the later game's C3dView (src/ArcExe c3dview.cpp):
// a current and a goal pose, eased a tenth of the way each frame, a view
// matrix built from the current pose, and the scene quadtree walked with
// the six planes of the view volume. The Beta's own parts: Reset sets no
// shake pose or offset matrix, BuildMatrix looks straight into m_view,
// Draw (slot 8) also places the FMOD listener, and DrawVisible has one pass.
//
// Function order in the Beta: registrar 004140F0, Create 00414190,
// IsKindOf 004141F0, scalar deleting dtor 00414210, ctor 00414250, dtor
// 004142C0, Reset 00414320, Update 00414370, Draw 00414390, Ease 00414420,
// BuildMatrix 00414570, CollectVisible 00414610, CollectNode 004147B0,
// DrawVisible 004148C0.

#include "Common.h"
#include "Actor2d.h"
#include "Frame3d.h"
#include "Actor3d.h"
#include "Ground.h"
#include "audio.h"
#include "fmod.h"
#include <math.h>

IMPLEMENT_FACTORY(C3dView)          // static registrar at 004A1FD8

// from src/ArcExe c3dview.cpp; Beta bytes identical (evidence: 00414250
// ??0C3dView@@QAE@XZ game:jewel-sp5-o2:c3dview.obj exact).
C3dView::C3dView()
{
}

// from src/ArcExe c3dview.cpp; Beta bytes identical (evidence: 004142C0
// ??1C3dView@@UAE@XZ game:jewel-sp5-o2:c3dview.obj exact).
C3dView::~C3dView()
{
}

// Slot 3: the default camera, 300 units away, looking down at 45 degrees.
// adapted from src/ArcExe c3dview.cpp (evidence: 00414320, written from the
// Beta bytes: no shake pose, no offset matrix).
void C3dView::Reset()
{
    m_cur.distance  = 300.0f;
    m_goal.distance = 300.0f;
    m_cur.pitch     = -45.0f;
    m_goal.pitch    = -45.0f;
    m_cur.yaw       = 0.0f;
    m_goal.yaw      = 0.0f;
    m_cur.target.Set(0.0f, 0.0f, 0.0f);
    m_goal.target.Set(0.0f, 0.0f, 0.0f);
    m_up = CVector(0.0f, 1.0f, 0.0f);
}

// from src/ArcExe c3dview.cpp; Beta bytes identical (evidence: 00414370
// ?Update@C3dView@@UAEXXZ game:jewel-sp5-o2:c3dview.obj exact).
void C3dView::Update()
{
    Ease();
    BuildMatrix();
}

#define DEG_TO_RAD 0.017453289f         // 004882E0, a literal

// Slot 8: the render context gets the pitch and the distance (for the
// sprites), and FMOD's listener stands on the look-at point, facing along
// the camera's yaw.
// adapted from src/ArcExe c3dview.cpp (evidence: 00414390, written from the
// Beta bytes: the listener update is Beta only).
void C3dView::Draw(CRC* rc)
{
    rc->m_viewPitch    = m_cur.pitch;
    rc->m_viewDistance = m_cur.distance;
    if (g_soundOn)
    {
        float angle = m_cur.yaw * DEG_TO_RAD;
        float pos[3];
        float vel[3];
        pos[0] = m_cur.target.x;
        pos[1] = m_cur.target.y;
        pos[2] = m_cur.target.z;
        vel[0] = 0.0f;
        vel[1] = 0.0f;
        vel[2] = 0.0f;
        FSOUND_3D_Listener_SetAttributes(pos, vel, (float)sin(angle), 0.0f, (float)-cos(angle),
                                         0.0f, -1.0f, 0.0f);
        FSOUND_3D_Update();
    }
}

// Move the current pose a tenth of the remaining way to the goal. The yaw
// takes the short way round: the difference is brought into -180...180
// first.
// from src/ArcExe c3dview.cpp; Beta bytes identical (evidence: 00414420
// ?Ease@C3dView@@QAEXXZ game:jewel-sp5-o2:c3dview.obj exact).
void C3dView::Ease()
{
    float d;

    while (m_goal.yaw < 0.0f)
        m_goal.yaw += 360.0f;
    while (m_goal.yaw >= 360.0f)
        m_goal.yaw -= 360.0f;

    d = m_goal.yaw - m_cur.yaw;
    while (d >= 180.0f)
        d -= 360.0f;
    while (d < -180.0f)
        d += 360.0f;
    d /= 10.0f;
    m_cur.yaw += d;

    while (m_cur.yaw < 0.0f)
        m_cur.yaw += 360.0f;
    while (m_cur.yaw >= 360.0f)
        m_cur.yaw -= 360.0f;

    d = m_goal.pitch - m_cur.pitch;
    d /= 10.0f;
    m_cur.pitch += d;
    d = m_goal.distance - m_cur.distance;
    d /= 10.0f;
    m_cur.distance += d;
    d = m_goal.target.x - m_cur.target.x;
    d /= 10.0f;
    m_cur.target.x += d;
    d = m_goal.target.y - m_cur.target.y;
    d /= 10.0f;
    m_cur.target.y += d;
    d = m_goal.target.z - m_cur.target.z;
    d /= 10.0f;
    m_cur.target.z += d;
}

// The eye sits `distance` behind the target, turned by pitch and yaw.
// adapted from src/ArcExe c3dview.cpp (evidence: 00414570, written from the
// Beta bytes: the look-at goes straight into m_view, no offset matrix).
void C3dView::BuildMatrix()
{
    CVector pos;
    CMatrix mat;

    mat.SetRotationX(m_cur.pitch * DEG_TO_RAD);
    mat.RotateY(m_cur.yaw * DEG_TO_RAD);
    pos.Set(0.0f, 0.0f, -m_cur.distance);
    m_eye.Transform(pos, mat);
    // Only x and z of the target are added (as in the later game).
    m_eye.x += m_cur.target.x;
    m_eye.z += m_cur.target.z;

    m_view.LookAt(m_eye, m_cur.target, m_up);
}

// Build the six planes of the view volume in camera space, move them to
// world space with the view matrix, and walk the quadtree with them.
// adapted from src/ArcExe c3dview.cpp (evidence: 00414610, written from the
// Beta bytes).
void C3dView::CollectVisible(CRC* rc, C3dQuadNode* root)
{
    int i;
    CPlane camera[6];
    CPlane world[6];

    camera[0].Set(-rc->m_planeX, 0.0f, 1.0f, 0.0f);    // right side
    camera[1].Set( rc->m_planeX, 0.0f, 1.0f, 0.0f);    // left side
    camera[2].Set(0.0f, -rc->m_planeY, 1.0f, 0.0f);    // top
    camera[3].Set(0.0f,  rc->m_planeY, 1.0f, 0.0f);    // bottom
    camera[4].Set(0.0f, 0.0f,  1.0f, -1.0f);           // near, z = 1
    camera[5].Set(0.0f, 0.0f, -1.0f, 1000.0f);         // far, z = 1000

    for (i = 0; i < 6; i++)
        world[i].Transform(m_view, camera[i]);

    CollectNode(world, root, 0);
}

// A child is visited when, for every plane, at least one corner of its
// box is in front of that plane. The nodes at depth 5 are the leaves.
// from src/ArcExe c3dview.cpp; Beta bytes identical (evidence: 004147B0
// ?CollectNode@C3dView@@QAEXPAVCPlane@@PAVC3dQuadNode@@H@Z game:jewel-sp5-o2:c3dview.obj exact).
void C3dView::CollectNode(CPlane* planes, C3dQuadNode* node, int depth)
{
    if (depth == 5)
    {
        m_visible.push_back(node);
        return;
    }

    for (int i = 0; i < 4; i++)
    {
        if (node->m_child[i] == NULL)
            continue;

        int count = 0;
        for (int k = 0; k < 6; k++)
        {
            for (int j = 0; j < 8; j++)
            {
                CVector* p = &node->m_child[i]->m_corner[j];
                if (planes[k].a * p->x + planes[k].b * p->y
                        + planes[k].c * p->z + planes[k].d > 0.0f)
                {
                    count++;
                    break;
                }
            }
        }

        if (count == 6)
            CollectNode(planes, node->m_child[i], depth + 1);
    }
}

// Each model is drawn at most once per frame, even when it is listed in
// several visible nodes: m_drawnFrame remembers the last frame.
// adapted from src/ArcExe c3dview.cpp (evidence: 004148C0, written from the
// Beta bytes: one pass, no alpha test, one flush).
void C3dView::DrawVisible(CRC* rc)
{
    std::list<C3dQuadNode*>::iterator it = m_visible.begin();
    while (it != m_visible.end())
    {
        std::list<C3dActor*>& actors = (*it)->m_models;
        std::list<C3dActor*>::iterator ait = actors.begin();
        while (ait != actors.end())
        {
            C3dActor* actor = *ait;
            if (actor->m_drawnFrame != rc->m_frameCount)
            {
                actor->Draw(rc, &m_view);
                actor->m_drawnFrame = rc->m_frameCount;
            }
            ait++;
        }
        it++;
    }
    rc->Flush();
}
