// c3dview.cpp - C3dView, the camera of the 3D scenes.
//
// It keeps a current pose and a
// goal pose (see 3dView.h), eases the one towards the other every frame,
// builds a view matrix, and decides which parts of the scene quadtree are
// inside the view before the models are drawn.
//

#include "Common.h"
#include "3dView.h"
#include "RC.h"
#include "QuadTree.h"
#include "Actor3d.h"

IMPLEMENT_FACTORY(C3dView)

// The members are built by their own constructors; the poses and
// matrices are filled in by Reset.
C3dView::C3dView()
{
}

C3dView::~C3dView()
{
}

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
    m_pose48.target.Set(0.0f, 0.0f, 0.0f);
    m_up = CVector(0.0f, 1.0f, 0.0f);
    m_offset.SetTranslation(0.0f, 0.0f, 0.0f);
}

void C3dView::Clear()
{
}

void C3dView::Update()
{
    Ease();
    BuildMatrix();
}

void C3dView::Draw(CRC* rc)
{
    rc->m_viewPitch    = m_cur.pitch;
    rc->m_viewDistance = m_cur.distance;
}

// Move the current pose a tenth of the remaining way to the goal. The yaw
// takes the short way round: the difference is brought into -180...180
// first.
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
void C3dView::BuildMatrix()
{
    CVector pos;
    CMatrix view;
    CMatrix mat;

    mat.SetRotationX(DegToRad(m_cur.pitch));
    mat.RotateY(DegToRad(m_cur.yaw));
    pos.Set(0.0f, 0.0f, -m_cur.distance);
    m_eye.Transform(pos, mat);
    // Only x and z of the target are added, so the eye height does not
    // follow the target height (the look-at below still aims at the
    // target's full position). Kept as in the original.
    m_eye.x += m_cur.target.x;
    m_eye.z += m_cur.target.z;

    view.LookAt(m_eye, m_cur.target, m_up);
    m_offset.SetTranslation(m_pose48.target);
    m_view.Multiply(view, m_offset);
}

// Build the six planes of the view volume in camera space, move them to
// world space with the view matrix, and walk the quadtree with them.
void C3dView::CollectVisible(CRC* rc, C3dQuadNode* root)
{
    int i;
    CPlane camera[6];
    CPlane world[6];

    camera[0].Set(-rc->m_projX, 0.0f, 1.0f, 0.0f);     // right side
    camera[1].Set( rc->m_projX, 0.0f, 1.0f, 0.0f);     // left side
    camera[2].Set(0.0f, -rc->m_projY, 1.0f, 0.0f);     // top
    camera[3].Set(0.0f,  rc->m_projY, 1.0f, 0.0f);     // bottom
    camera[4].Set(0.0f, 0.0f,  1.0f, -1.0f);           // near, z = 1
    camera[5].Set(0.0f, 0.0f, -1.0f, 1000.0f);         // far, z = 1000

    for (i = 0; i < 6; i++)
        world[i].Transform(m_view, camera[i]);

    CollectNode(world, root, 0);
}

// A child is visited when, for every plane, at least one corner of its
// box is in front of that plane. That keeps every box that touches the
// view, plus a few near the edges that do not (a box can straddle two
// planes without entering the volume), which is the usual cheap test.
// The nodes at depth 5 are the leaves; they are collected.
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
void C3dView::DrawVisible(CRC* rc, int pass)
{
    std::list<C3dQuadNode*>::iterator it = m_visible.begin();
    while (it != m_visible.end())
    {
        std::list<C3dActor*>& actors = (*it)->m_models;
        std::list<C3dActor*>::iterator ait = actors.begin();
        while (ait != actors.end())
        {
            C3dActor* actor = *ait;
            if (actor->m_drawnFrame != rc->m_frame)
            {
                if ((actor->m_root->GetAlpha() != 0xFF && pass)
                    || (actor->m_root->GetAlpha() == 0xFF && !pass))
                {
                    actor->Draw(rc, &m_view);
                    actor->m_drawnFrame = rc->m_frame;
                }
            }
            ait++;
        }
        it++;
    }

    if (pass)
    {
        rc->FlushQueued(0);
    }
    else
    {
        rc->FlushPass0();
        rc->FlushPass1();
    }
}
