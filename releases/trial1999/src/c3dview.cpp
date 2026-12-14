// c3dview.cpp - C3dView (00413090-0041336F).

#include "Common.h"
#include "Actor2d.h"
#include "Frame3d.h"
#include "Actor3d.h"
#include "Ground.h"

IMPLEMENT_FACTORY(C3dView)          // static registrar at 004A1FD8

C3dView::C3dView()
{
}

C3dView::~C3dView()
{
}

// Slot 3: the default camera, 300 units away, looking down at 45 degrees.
void C3dView::Reset()
{
    m_distance = 300.0f;                // 0041320B: +0x14 first, then +0x20
    m_goalDistance = 300.0f;
    m_pitch = -45.0f;
    m_goalPitch = -45.0f;
    m_yaw = 0.0f;
    m_goalYaw = 0.0f;
    m_target = CVector(0.0f, 0.0f, 0.0f);
    m_goalTarget = CVector(0.0f, 0.0f, 0.0f);
    m_up = CVector(0.0f, 1.0f, 0.0f);
}

#define DEG_TO_RAD 0.017453289f         // 00483490; a literal (fld member, then fmul, at 004132B8)

// Slot 8: draw everything of the running scene. Each 3D model gets a world
// matrix (yaw, position, scale) times the view matrix and draws itself
// (slot 6); the 2D actors only get the view matrix; then the ground.
void C3dView::Draw(CRC* rc)
{
    C3dContext* ctx = g_scene->Get3dContext();
    CMatrix world;
    CMatrix combined;

    std::list<C3dActor*>::iterator m;
    for (m = ctx->m_models.begin(); m != ctx->m_models.end(); m++)
    {
        C3dActor* model = *m;
        // 00412820: rotation about Y by the model's yaw (+0x14, degrees)
        world.SetRotationY(model->m_rot.y * DEG_TO_RAD);
        world.Translate(model->m_position);         // +0x04
        // 00412790: scale the three rows by the model's scale (+0x1C..+0x24)
        world.Scale(model->m_scale.x, model->m_scale.y, model->m_scale.z);
        combined.Multiply(world, m_matrix);
        model->Draw(rc, &combined);                 // slot 6
    }

    std::list<CActor*>::iterator a;
    for (a = ctx->m_actors.begin(); a != ctx->m_actors.end(); a++)
        ((C2dActor*)*a)->Draw(rc, &m_matrix);       // slot 6

    ctx->m_ground->Draw(rc, &m_matrix, m_target.y, ctx->m_waterLevel);   // 00414F70

    // The render context keeps the pitch and the distance for the sprites.
    rc->m_viewPitch = m_pitch;
    rc->m_viewDistance = m_distance;
}
