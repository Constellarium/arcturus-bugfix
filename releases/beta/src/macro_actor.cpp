// macro_actor.cpp - CMacroActor ("macroactor"), the cut scene actor. Code
// 0045D920 (trial 00455120)-00456800 of the 1999 trial; its drawing is the field-actor sprite routine in
// actor_draw.cpp.
//
// While a macro runs, the actors it moves are not the map's own: the context
// makes a CMacroActor for each channel (CArcturusContext::StartMacro), gives
// it the map actor's sprite and mode, and the macro frame sends it messages
// (walk here, turn, play this action, show a bubble). When the macro ends the
// end pose goes back to the map actor.

#include "Common.h"
#include "ArcturusActors.h"
#include "BattleActors.h"
#include "ArcturusContext.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "ActRes.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "Frame3d.h"
#include <math.h>

IMPLEMENT_FACTORY_NAMED(CMacroActor, "macroactor")      // static registrar at 0045D920 (trial 00455120)

static const float RAD_TO_DEG = 57.29578f;              // 004836D0

// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DB0 (trial 00433DA0)).

// (frame counts are read in place: retail has no helper)

CMacroActor::CMacroActor()                  // 0045DB80 (trial 00455380)
{
    m_state = 0;
    m_tick = 0;
    m_x64 = 1.0f;                           // the walking speed (Beta: a float, 0045DBBE)
    m_visible = 1;
    m_flag74 = 1;
    m_animTicks = 5;
}

CMacroActor::~CMacroActor()                 // 0045DBE0 (trial 004553D0)
{
}

// 0045E060 (trial 004557E0)
bool CMacroActor::Update()                  // 0045E060 (Beta)
{
    if (m_state != 0)
    {
        if (m_state == 0xC || m_state == 5)
            ProcessAccel();
        ProcessFall();
    }
    Animate();
    StateStep(m_state);
    return true;
}

// 0045DF50 (trial 004556D0): the Beta's states are 0xC (walk to m_destX / m_destZ), 0xD
// (an action once, then 3) and 0xF (an action over and over).
int CMacroActor::StateStep(int state)
{
    switch (state)
    {
    case 0xC:
        {
            float goalX = (float)m_destX;
            float dx = goalX - m_pos.x;
            float goalZ = (float)m_destZ;
            float dz = goalZ - m_pos.z;
            FaceTo(goalX, goalZ);
            Walk(m_x64 * 0.15f);
            if (abs((int)dz) + abs((int)dx) < 1)
            {
                m_state = 0;
                m_tick = 0;
            }
            m_turnFacing = m_turnTarget = m_rot.y;
        }
        break;
    case 0xD:
        if (m_frame >= m_act->m_actions[m_action]->m_frameCount)
        {
            m_state = 3;
            m_tick = 0;
            return 1;
        }
        break;
    case 0xF:
        if (m_frame >= m_act->m_actions[m_action]->m_frameCount)
        {
            m_tick = 0;
            return 1;
        }
        break;
    }
    return 1;
}


// trial 00455430
void CMacroActor::Animate()
{
    int state = m_state;
    float yaw = ((CArcturusFrame*)g_scene)->Get3dView()->m_cur.yaw;

    switch (state)
    {
    case 0:
    case 1:
        switch (m_mode)
        {
        case 0:
        case 2:
            {
                // four ways of 90 degrees
                float d = yaw - m_rot.y;
                if (d < 0.0f)
                    d += 360.0f;
                if (!(d < 360.0f))
                    d -= 360.0f;
                int n = (int)d / 90;
                if (n > 3)
                    n -= 4;
                if (n < 0)
                    n += 4;
                int look = 3 - n;
                m_action = 0;
                m_frame = look;
                switch (state)      // retail sub ecx,0 / je, dec / jne
                {
                case 0:
                    m_action = look;
                    m_frame = (m_tick / m_animTicks) % m_act->m_actions[look]->m_frameCount;
                    break;
                case 1:
                    m_action = 7 - n;
                    m_frame = (m_tick / m_animTicks) % m_act->m_actions[7 - n]->m_frameCount;
                    break;
                }
            }
            break;
        case 1:
        case 3:
            {
                // eight ways of 45 degrees
                float d = yaw - m_rot.y;
                while (d < 22.5f)
                    d += 360.0f;
                while (d > 382.5f)
                    d -= 360.0f;
                int n = (int)((d - 22.5f) * (1.0f / 45.0f));
                if (7 < n)
                    n -= 8;
                if (n < 0)
                    n += 8;
                if (state == 0)
                {
                    // standing, the frame is how far it is still turning
                    m_action = 7 - n;
                    int turn = (int)(m_turnTarget - m_turnFacing);
                    if (180 <= turn)
                        turn -= 180;
                    if (turn < -180)
                        turn += 360;
                    if (45 < turn)
                        m_frame = 2;
                    else if (22 < turn)
                        m_frame = 1;
                    else if (-22 < turn)
                        m_frame = 0;
                    else if (-45 < turn)
                        m_frame = 3;
                    else
                        m_frame = 4;
                }
                else if (state == 1)
                {
                    m_action = 0xF - n;
                    m_frame = (m_tick / m_animTicks) % m_act->m_actions[0xF - n]->m_frameCount;
                }
            }
            break;
        case 4:
            m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
            break;
        }
        break;
    case 2:
        m_frame = m_tick / m_animTicks;
        if (m_frame >= m_act->m_actions[m_action]->m_frameCount - 1)
        {
            m_frame = m_act->m_actions[m_action]->m_frameCount - 1;
            m_state = 4;
            m_tick = 0;
        }
        break;
    case 3:
        m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
        break;
    case 4:
        m_frame = m_act->m_actions[m_action]->m_frameCount - 1;
        break;
    }

    m_tick++;
    if (m_state == 3)
    {
        m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
        if (m_frame >= m_act->m_actions[m_action]->m_frameCount)
            m_tick = 0;
    }
}

// trial 00455820
void CMacroActor::Message(CActor* sender, int msg, int a, int b, int c)
{
    // 0045E0A0 (Beta): only 6 (turn to the sender) and 0xB (nothing) are the macro
    // actor's own; everything else is CArcturusActor's (the trial's own cases moved there).
    switch (msg)
    {
    case 6:
        {
            CArcturusActor* other = (CArcturusActor*)sender;
            if (m_mode == 1)
            {
            // Eight-way actors turn in one step: straight to the sender when
            // it is behind them, otherwise a quarter turn's worth off it.
            float facing = m_rot.y;
            m_turnFacing = facing;
            float target = (float)(atan2((double)(other->m_pos.x - m_pos.x),
                                         -(double)(other->m_pos.z - m_pos.z)) * RAD_TO_DEG);
            float diff = facing - target;
            m_turnTarget = target;
            if (diff >= 180.0f)
                diff -= 360.0f;
            if (diff < -180.0f)
                diff += 360.0f;
            if (diff > 112.5f)
                m_turnFacing = target + 90.0f;
            else if (diff < -112.5f)
                m_turnFacing = target - 90.0f;
            if (m_turnFacing < 0.0f)
                m_turnFacing += 360.0f;
            if (m_turnFacing >= 360.0f)
                m_turnFacing -= 360.0f;
            m_rot.y = m_turnFacing;
            m_state = 0;
            m_tick = 0;
            }
            else
            {
                FaceTo(other->m_pos.x, other->m_pos.z);
                m_state = 0;
                m_tick = 0;
            }
        }
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    case 0xB:
        break;
    }
}

// trial 00455C90: the same as CBattleActor::SpawnEffect, but the effect goes on
#if 0   // trial only (00455C90): the Beta's CMacroActor has no SpawnEffect of its own (slot 10 is the base's)
// the context's effect list.
CActor* CMacroActor::SpawnEffect(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    CBattleEffect* effect = new CBattleEffect;
    effect->m_pos = m_pos;
    effect->m_pos.x = dx + effect->m_pos.x;
    effect->m_pos.y = (dy - 10.0f) + effect->m_pos.y;
    effect->m_pos.z = dz + effect->m_pos.z;
    effect->m_anchor = effect->m_pos;
    effect->m_offX = offX;
    effect->m_offY = offY;
    ((CArcturusContext*)g_scene->Get3dContext())->m_effects.push_back(effect);
    effect->m_owner = this;
    effect->m_baseAction = m_baseAction;    // read before flag (retail)
    effect->m_x94 = flag;
    effect->Init(def, kind, 0, 0, 0, 0);
    return effect;
}
#endif
