// carcturusview.cpp - CArcturusView (00440E00-00441900).
//
// The trial's camera is the same idea as the later game's
// (src/ArcExe/carcturusview.cpp) but simpler: the field update eases the
// yaw and pitch by a tenth of the way, the cutscene and battle updates take
// fixed steps. The camera's eye is the target plus the turned offset
// (0, 0, -distance); the matrix is a look-at from the eye to the target.

#include "Common.h"
#include "ArcturusView.h"
#include "ArcturusContext.h"
#include "ArcturusFrame.h"
#include "BattleActors.h"
#include "Actor2d.h"
#include "Actor3d.h"
#include "Ground.h"
#include "Input.h"
#include "RC.h"

IMPLEMENT_FACTORY(CArcturusView)    // static registrar 00440D80, run by the static init 00440D50

// The constants of the code: 00483900, 004838FC, 004833AC, 004838F8,
// 004838F4, 004838F0, 004834C8, 00483490, 00483394.
#define CLAMP_MARGIN 50.0f    // the target stays this far inside the map; a literal (see BUILD.md)
#define TURN_KEY_STEP 45.0f   // degrees a turn key moves the goal yaw; a literal (see BUILD.md)
#define ZOOM_KEY_STEP 5.0f    // units a zoom key moves the distance; a literal (see BUILD.md)
#define EASE 0.1f             // fraction of the way a field step moves; a literal (see BUILD.md)
#define DEG_TO_RAD 0.017453289f // a literal (see BUILD.md)
#define NEAR_TARGET 1.0f      // the cutscene target is reached within this; a literal (see BUILD.md)

CArcturusView::CArcturusView()          // 00440EC0 (C3dView::CArcturusView 004131D0 first)
{
    m_speed = 2.0f;
    m_yawStep = 5.0f;
    m_pitchStep = 2.0f;
    m_distanceStep = 1.0f;
    m_keyLock = 0;
}

CArcturusView::~CArcturusView()         // 00440F10
{
}

// Slot 6: the field camera.
void CArcturusView::Update()            // 00440F20
{
    // the helpers of the camera are written out in each function (retail
    // has none); the clamped point is given to the two vectors with Set
    CVector target = m_follow->m_pos;
    target.x = max(target.x, g_scene->m_minX + CLAMP_MARGIN);
    target.x = min(target.x, g_scene->m_maxX - CLAMP_MARGIN);
    target.z = max(target.z, g_scene->m_minZ + CLAMP_MARGIN);
    target.z = min(target.z, g_scene->m_maxZ - CLAMP_MARGIN);
    m_target.Set(target.x, target.y, target.z);
    m_goalTarget.Set(target.x, target.y, target.z);

    if (m_keyLock == 0)
    {
        // each key is read when it is tested (retail reloads g_keyPad)
        if (g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_DOUBLE)
            m_goalYaw += TURN_KEY_STEP;
        if (g_keyPad->m_button[BUTTON_TURN_CW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CW] == KEY_DOUBLE)
            m_goalYaw -= TURN_KEY_STEP;
    }
    while (m_goalYaw < 0.0f)
        m_goalYaw += 360.0f;
    while (m_goalYaw >= 360.0f)
        m_goalYaw -= 360.0f;

    // The shortest way round, a tenth of it each frame.
    float step = m_goalYaw - m_yaw;
    float zoom = m_goalDistance - m_distance;    // worked out with the step (retail)
    if (step > 180.0f)
        step -= 360.0f;
    if (step < -180.0f)
        step += 360.0f;
    m_yaw = step * EASE + m_yaw;
    m_distance = zoom * EASE + m_distance;
    while (m_yaw < 0.0f)
        m_yaw += 360.0f;
    while (m_yaw >= 360.0f)
        m_yaw -= 360.0f;

    if (m_keyLock == 0)
    {
        if (g_keyPad->m_button[BUTTON_ZOOM_OUT] != 0)
            m_distance = m_distance + ZOOM_KEY_STEP;
        if (g_keyPad->m_button[BUTTON_ZOOM_IN] != 0)
            m_distance = m_distance - ZOOM_KEY_STEP;
    }
    {
        CMatrix mat;
        mat.SetRotationX(m_pitch * DEG_TO_RAD);          // 004127F0
        mat.RotateY(m_yaw * DEG_TO_RAD);
        // a constructed temporary copied into the offset (retail builds it on
        // the stack and copies it; no Set call)
        CVector offset = CVector(0.0f, 0.0f, -m_distance);
        m_eye.Transform(offset, mat);
        m_eye.x = m_target.x + m_eye.x;
        m_eye.z = m_target.z + m_eye.z;
        m_matrix.LookAt(m_eye, m_target, m_up); // 00412BE0
    }
}

// The battle camera: look at (x, y, z) from `distance`. The look-at point
// moves a tenth of the way to x and z each frame and takes y at once; the
// turn keys always work here.
void CArcturusView::UpdateBattleAt(float x, float y, float z, float distance)   // 00441320
{
    m_target.Set(m_target.x, y, m_target.z);
    m_target.x = (x - m_target.x) * EASE + m_target.x;
    m_target.z = (z - m_target.z) * EASE + m_target.z;

    // each key is read when it is tested (retail reloads g_keyPad)
    if (g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_DOUBLE)
        m_goalYaw += TURN_KEY_STEP;
    if (g_keyPad->m_button[BUTTON_TURN_CW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CW] == KEY_DOUBLE)
        m_goalYaw -= TURN_KEY_STEP;
    while (m_goalYaw < 0.0f)
        m_goalYaw += 360.0f;
    while (m_goalYaw >= 360.0f)
        m_goalYaw -= 360.0f;
    float step = m_goalYaw - m_yaw;
    float zoom = distance - m_distance;    // worked out with the step (retail)
    if (step > 180.0f)
        step -= 360.0f;
    if (step < -180.0f)
        step += 360.0f;
    m_yaw = step * EASE + m_yaw;
    m_distance = zoom * EASE + m_distance;
    while (m_yaw < 0.0f)
        m_yaw += 360.0f;
    while (m_yaw >= 360.0f)
        m_yaw -= 360.0f;
    {
        CMatrix mat;
        mat.SetRotationX(m_pitch * DEG_TO_RAD);          // 004127F0
        mat.RotateY(m_yaw * DEG_TO_RAD);
        // a constructed temporary copied into the offset (retail builds it on
        // the stack and copies it; no Set call)
        CVector offset = CVector(0.0f, 0.0f, -m_distance);
        m_eye.Transform(offset, mat);
        m_eye.x = m_target.x + m_eye.x;
        m_eye.z = m_target.z + m_eye.z;
        m_matrix.LookAt(m_eye, m_target, m_up); // 00412BE0
    }
}

// The cutscene camera, called by the frame's script commands every frame.
void CArcturusView::UpdateCutscene()    // 00441530
{
    if (m_follow != NULL)
        m_goalTarget.Set(m_follow->m_pos.x, m_follow->m_pos.y, m_follow->m_pos.z);

    // Walk the look-at point towards the goal at m_speed a frame.
    // retail assigns the difference (operator= 004124E0) and tests the far
    // case first
    CVector diff;
    diff = m_goalTarget - m_target;
    if (diff.Length() > NEAR_TARGET)
    {
        diff.Normalize();
        diff *= m_speed;
        m_target += diff;
    }
    else
        m_target = m_goalTarget;
    m_target.x = max(m_target.x, g_scene->m_minX + CLAMP_MARGIN);
    m_target.x = min(m_target.x, g_scene->m_maxX - CLAMP_MARGIN);
    m_target.z = max(m_target.z, g_scene->m_minZ + CLAMP_MARGIN);
    m_target.z = min(m_target.z, g_scene->m_maxZ - CLAMP_MARGIN);

    // The yaw turns by the step the short way round.
    float step = m_goalYaw - m_yaw;
    if (step < 0.0f)
        step += 360.0f;
    if (step > 360.0f)
        step -= 360.0f;
    if (step > m_yawStep && step < 360.0f - m_yawStep)
    {
        if (step <= 0.0f || step >= 180.0f)
            m_yaw = -m_yawStep + m_yaw;
        else
            m_yaw = m_yawStep + m_yaw;
    }

    // The distance and the pitch move by their steps once they are more
    // than a step away (the difference is cut to a whole number first).
    if (abs((int)(m_goalDistance - m_distance)) > m_distanceStep)
    {
        float move = m_distanceStep;
        if (m_goalDistance <= m_distance)
            move = -move;
        m_distance = move + m_distance;
    }
    if (abs((int)(m_goalPitch - m_pitch)) > m_pitchStep)
    {
        float move = m_pitchStep;
        if (m_goalPitch <= m_pitch)
            move = -move;
        m_pitch = move + m_pitch;
    }
    {
        CMatrix mat;
        mat.SetRotationX(m_pitch * DEG_TO_RAD);          // 004127F0
        mat.RotateY(m_yaw * DEG_TO_RAD);
        // a constructed temporary copied into the offset (retail builds it on
        // the stack and copies it; no Set call)
        CVector offset = CVector(0.0f, 0.0f, -m_distance);
        m_eye.Transform(offset, mat);
        m_eye.x = m_target.x + m_eye.x;
        m_eye.z = m_target.z + m_eye.z;
        m_matrix.LookAt(m_eye, m_target, m_up); // 00412BE0
    }
}

// 00441200: models, the battle objects, then the ground. While the frame
// is picking (its counter at +0x2DC is set) the ground is drawn by the
// variant that fills g_groundPicks and tests the mouse position.
void CArcturusView::DrawBattle(CRC* rc)
{
    CArcturusContext* ctx = (CArcturusContext*)g_scene->Get3dContext();

    // the models first, written out in each draw (retail has no helper)
    CMatrix world;
    CMatrix combined;
    std::list<C3dActor*>::iterator m;
    for (m = ctx->m_models.begin(); m != ctx->m_models.end(); m++)
    {
        C3dActor* model = *m;
        world.SetRotationY(model->m_rot.y * DEG_TO_RAD);    // 00412820
        world.Translate(model->m_position);
        world.Scale(model->m_scale.x, model->m_scale.y, model->m_scale.z);  // 00412790
        combined.Multiply(world, m_matrix);
        model->Draw(rc, &combined);
    }
    std::list<CActor*>::iterator b;
    for (b = ctx->m_battle.begin(); b != ctx->m_battle.end(); b++)
        ((C2dActor*)*b)->Draw(rc, &m_matrix);

    if (((CArcturusFrame*)g_scene)->m_pickDepth != 0)      // retail: the pick arm first
        ctx->m_ground->DrawPick(rc, &m_matrix, m_target.y, ctx->m_waterLevel,
                                &g_groundPicks, ((CArcturusFrame*)g_scene)->m_pickX, ((CArcturusFrame*)g_scene)->m_pickY);
    else
        ctx->m_ground->Draw(rc, &m_matrix, m_target.y, ctx->m_waterLevel);
    // the view's pitch and distance go to the render context (written out:
    // retail has no helper)
    rc->m_viewPitch = m_pitch;
    rc->m_viewDistance = m_distance;
}

// 004417F0: models, the cutscene actors, the effects, the ground.
void CArcturusView::DrawCutscene(CRC* rc)
{
    CArcturusContext* ctx = (CArcturusContext*)g_scene->Get3dContext();

    // the models first, written out in each draw (retail has no helper)
    CMatrix world;
    CMatrix combined;
    std::list<C3dActor*>::iterator m;
    for (m = ctx->m_models.begin(); m != ctx->m_models.end(); m++)
    {
        C3dActor* model = *m;
        world.SetRotationY(model->m_rot.y * DEG_TO_RAD);    // 00412820
        world.Translate(model->m_position);
        world.Scale(model->m_scale.x, model->m_scale.y, model->m_scale.z);  // 00412790
        combined.Multiply(world, m_matrix);
        model->Draw(rc, &combined);
    }
    std::list<CMacroActor*>::iterator a;
    for (a = ctx->m_macroActors.begin(); a != ctx->m_macroActors.end(); a++)
        ((C2dActor*)*a)->Draw(rc, &m_matrix);
    std::list<CArcturusActor*>::iterator e;
    for (e = ctx->m_effects.begin(); e != ctx->m_effects.end(); e++)
        (*e)->Draw(rc, &m_matrix);
    ctx->m_ground->Draw(rc, &m_matrix, m_target.y, ctx->m_waterLevel);
    // the view's pitch and distance go to the render context (written out:
    // retail has no helper)
    rc->m_viewPitch = m_pitch;
    rc->m_viewDistance = m_distance;
}

// Slot 8, 00441900: the field.
void CArcturusView::Draw(CRC* rc)
{
    CArcturusContext* ctx = (CArcturusContext*)g_scene->Get3dContext();

    // the models first, written out in each draw (retail has no helper)
    CMatrix world;
    CMatrix combined;
    std::list<C3dActor*>::iterator m;
    for (m = ctx->m_models.begin(); m != ctx->m_models.end(); m++)
    {
        C3dActor* model = *m;
        world.SetRotationY(model->m_rot.y * DEG_TO_RAD);    // 00412820
        world.Translate(model->m_position);
        world.Scale(model->m_scale.x, model->m_scale.y, model->m_scale.z);  // 00412790
        combined.Multiply(world, m_matrix);
        model->Draw(rc, &combined);
    }
    std::list<CActor*>::iterator a;
    for (a = ctx->m_actors.begin(); a != ctx->m_actors.end(); a++)
        ((C2dActor*)*a)->Draw(rc, &m_matrix);
    std::list<CArcturusActor*>::iterator e;
    for (e = ctx->m_effects.begin(); e != ctx->m_effects.end(); e++)
        (*e)->Draw(rc, &m_matrix);
    ctx->m_ground->Draw(rc, &m_matrix, m_target.y, ctx->m_waterLevel);
    // the view's pitch and distance go to the render context (written out:
    // retail has no helper)
    rc->m_viewPitch = m_pitch;
    rc->m_viewDistance = m_distance;
}
