// carcturusview.cpp - CArcturusView (00444D80-00445660).
//
// The Beta's camera is the later game's (src/ArcExe/carcturusview.cpp) at
// an early stage: C3dView eases the pose and builds the matrix, this class
// adds the follow target, the fixed-step cutscene camera and the battle
// camera, and three draws that walk the scene quadtree (C3dView::
// CollectVisible / DrawVisible) and differ in their actor lists. Written from
// the Beta bytes; adapted from src/ArcExe carcturusview.cpp (evidence: 00444F20,
// the later UpdateBattle).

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

IMPLEMENT_FACTORY(CArcturusView)    // static registrar 00444D80 (trial 00440D80)

// The constants of the code: 004888A4, 004888A0, 00488840, 004881E4.
#define CLAMP_MARGIN 50.0f    // the target stays this far inside the map; a literal (see BUILD.md)
#define TURN_KEY_STEP 45.0f   // degrees a turn key moves the goal yaw; a literal (see BUILD.md)
#define ZOOM_KEY_STEP 5.0f    // units a zoom key moves the distance; a literal (see BUILD.md)
#define NEAR_TARGET 1.0f      // the cutscene target is reached within this; a literal (see BUILD.md)

CArcturusView::CArcturusView()          // 00444EC0 (trial 00440EC0) (C3dView() 00414250 first)
{
    m_speed = 2.0f;
    m_yawStep = 5.0f;
    m_pitchStep = 2.0f;
    m_distanceStep = 1.0f;
    m_keyLock = 0;
}

CArcturusView::~CArcturusView()         // 00444F10 (trial 00440F10)
{
}

// Slot 9: the look-at point jumps to the follow target (kept 50 units inside
// the map); the turn keys move the goal yaw by 45 degrees, the zoom keys the
// current distance by 5 while they are down.
void CArcturusView::UpdateBattle()
{
    CVector pos = m_follow->m_pos;
    C3dFrame* frame = g_scene;

    pos.x = max(pos.x, frame->m_minX + CLAMP_MARGIN);
    pos.x = min(pos.x, frame->m_maxX - CLAMP_MARGIN);
    pos.z = max(pos.z, frame->m_minZ + CLAMP_MARGIN);
    pos.z = min(pos.z, frame->m_maxZ - CLAMP_MARGIN);
    m_cur.target.Set(pos.x, pos.y, pos.z);
    m_goal.target.Set(pos.x, pos.y, pos.z);

    if (!m_keyLock)
    {
        if (g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_DOUBLE)
            m_goal.yaw += TURN_KEY_STEP;
        if (g_keyPad->m_button[BUTTON_TURN_CW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CW] == KEY_DOUBLE)
            m_goal.yaw -= TURN_KEY_STEP;
        if (g_keyPad->m_button[BUTTON_ZOOM_OUT])
            m_cur.distance += ZOOM_KEY_STEP;
        if (g_keyPad->m_button[BUTTON_ZOOM_IN])
            m_cur.distance -= ZOOM_KEY_STEP;
    }

    Ease();
    BuildMatrix();
}

// The cutscene camera, called by the frame's script commands every frame:
// each value moves towards its goal by at most one step a frame.
void CArcturusView::UpdateCutscene()
{
    C3dFrame* frame = g_scene;

    if (m_follow != NULL)
    {
        CVector target = m_follow->m_pos;
        m_goal.target.Set(target.x, target.y, target.z);
    }

    CVector diff;
    diff = m_goal.target - m_cur.target;
    if (diff.Length() > NEAR_TARGET)
    {
        diff.Normalize();
        diff *= m_speed;
        m_cur.target += diff;
    }
    else
        m_cur.target = m_goal.target;
    m_cur.target.x = max(m_cur.target.x, frame->m_minX + CLAMP_MARGIN);
    m_cur.target.x = min(m_cur.target.x, frame->m_maxX - CLAMP_MARGIN);
    m_cur.target.z = max(m_cur.target.z, frame->m_minZ + CLAMP_MARGIN);
    m_cur.target.z = min(m_cur.target.z, frame->m_maxZ - CLAMP_MARGIN);

    // The yaw turns by the step the short way round.
    float step = m_goal.yaw - m_cur.yaw;
    if (step < 0.0f)
        step += 360.0f;
    if (step > 360.0f)
        step -= 360.0f;
    if (step > m_yawStep && step < 360.0f - m_yawStep)
    {
        if (step > 0.0f && step < 180.0f)
            step = m_yawStep;
        else
            step = -m_yawStep;
        m_cur.yaw += step;
    }

    // The distance and the pitch move by their steps once they are more
    // than a step away (the difference is cut to a whole number first).
    if (abs((int)(m_goal.distance - m_cur.distance)) > m_distanceStep)
    {
        float move;
        if (m_goal.distance > m_cur.distance)
            move = m_distanceStep;
        else
            move = -m_distanceStep;
        m_cur.distance += move;
    }
    if (abs((int)(m_goal.pitch - m_cur.pitch)) > m_pitchStep)
    {
        if (m_goal.pitch > m_cur.pitch)
            step = m_pitchStep;
        else
            step = -m_pitchStep;
        m_cur.pitch += step;
    }
    BuildMatrix();
}

// The battle camera: the look-at point takes the height y at once; the turn
// keys always work here. x, z and the distance are not read in the Beta.
void CArcturusView::UpdateBattleAt(float x, float y, float z, float distance)
{
    m_cur.target.Set(m_cur.target.x, y, m_cur.target.z);
    if (g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CCW] == KEY_DOUBLE)
        m_goal.yaw += TURN_KEY_STEP;
    if (g_keyPad->m_button[BUTTON_TURN_CW] == KEY_PRESSED || g_keyPad->m_button[BUTTON_TURN_CW] == KEY_DOUBLE)
        m_goal.yaw -= TURN_KEY_STEP;
    Ease();
    BuildMatrix();
}

// Slot 8: the visible models, the ground, the map's actors, the effects;
// each list is flushed before the next.
void CArcturusView::Draw(CRC* rc)
{
    CArcturusContext* ctx = (CArcturusContext*)g_scene->Get3dContext();

    CollectVisible(rc, &ctx->m_quadRoot);
    DrawVisible(rc);
    ctx->m_ground->Draw(rc, &m_view, m_cur.target.y, ctx->m_waterLevel, NULL, 0, 0);
    rc->Flush();
    std::list<CActor*>::iterator a;
    for (a = ctx->m_actors.begin(); a != ctx->m_actors.end(); a++)
        ((C2dActor*)*a)->Draw(rc, &m_view);
    rc->Flush();
    std::list<CArcturusActor*>::iterator e;
    for (e = ctx->m_effects.begin(); e != ctx->m_effects.end(); e++)
        (*e)->Draw(rc, &m_view);
    rc->Flush();
    C3dView::Draw(rc);
    m_visible.erase(m_visible.begin(), m_visible.end());
}

// The cutscene draw: the cutscene actors instead of the map's.
void CArcturusView::DrawCutscene(CRC* rc)
{
    CArcturusContext* ctx = (CArcturusContext*)g_scene->Get3dContext();

    CollectVisible(rc, &ctx->m_quadRoot);
    DrawVisible(rc);
    ctx->m_ground->Draw(rc, &m_view, m_cur.target.y, ctx->m_waterLevel, NULL, 0, 0);
    rc->Flush();
    std::list<CMacroActor*>::iterator a;
    for (a = ctx->m_macroActors.begin(); a != ctx->m_macroActors.end(); a++)
        ((C2dActor*)*a)->Draw(rc, &m_view);
    rc->Flush();
    std::list<CArcturusActor*>::iterator e;
    for (e = ctx->m_effects.begin(); e != ctx->m_effects.end(); e++)
        (*e)->Draw(rc, &m_view);
    rc->Flush();
    C3dView::Draw(rc);
    m_visible.erase(m_visible.begin(), m_visible.end());
}

// The battle draw: while the frame is picking (m_pickDepth) the ground fills
// g_groundPicks and marks the cell under the mouse.
void CArcturusView::DrawBattle(CRC* rc)
{
    CArcturusContext* ctx = (CArcturusContext*)g_scene->Get3dContext();

    CollectVisible(rc, &ctx->m_quadRoot);
    DrawVisible(rc);
    if (((CArcturusFrame*)g_scene)->m_pickDepth != 0)
        ctx->m_ground->Draw(rc, &m_view, m_cur.target.y, ctx->m_waterLevel,
                            &g_groundPicks, ((CArcturusFrame*)g_scene)->m_pickX, ((CArcturusFrame*)g_scene)->m_pickY);
    else
        ctx->m_ground->Draw(rc, &m_view, m_cur.target.y, ctx->m_waterLevel, NULL, 0, 0);
    rc->Flush();
    std::list<CActor*>::iterator b;
    for (b = ctx->m_battle.begin(); b != ctx->m_battle.end(); b++)
        ((C2dActor*)*b)->Draw(rc, &m_view);
    rc->Flush();
    std::list<CArcturusActor*>::iterator e;
    for (e = ctx->m_effects.begin(); e != ctx->m_effects.end(); e++)
        (*e)->Draw(rc, &m_view);
    rc->Flush();
    C3dView::Draw(rc);
    m_visible.erase(m_visible.begin(), m_visible.end());
}
