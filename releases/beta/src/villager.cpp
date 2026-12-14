// villager.cpp - the people and animals of the field: CVillager
// ("villager"), CCow ("cow") and CDove ("dove"). Code 00472D70 (trial 0046C8D0)-trial 0046F9A0 of
// the 1999 trial; the drawing is in actor_draw.cpp.
//
// A villager's behaviour is mostly the map script's: its ::Talk label runs
// when spoken to, its ::Walk label runs whenever it is standing, and the
// script's walk, wait and turn commands arrive as messages (4, 0xC, 0x11,
// 0x12 ...) that set a state and, when it is over, run the script on from
// the line the command gave.

#include "Common.h"
#include "ArcturusActors.h"
#include "ArcturusContext.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "ResPal.h"
#include "Frame3d.h"
#include "ActRes.h"
#include "window.h"
#include <math.h>
#include <stdlib.h>

IMPLEMENT_FACTORY_NAMED(CVillager, "villager")      // static registrar at 00472D70 (trial 0046C8D0)
IMPLEMENT_FACTORY_NAMED(CCow, "cow")                // 00473BA0 (trial 0046E0C0)
IMPLEMENT_FACTORY_NAMED(CDove, "dove")              // trial 0046ECF0

#define DEG_TO_RAD 0.017453289f       // 00483490; a literal (see BUILD.md)

// The world the villagers live in (the scene's context).
// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DB0 (trial 00433DA0)).

// ---------------------------------------------------------------------
// CVillager

CVillager::CVillager()                      // trial 0046CB30
{
    m_talking = 0;
    m_scriptWalk = 0;
    m_animTicks = 9;
}

CVillager::~CVillager()                     // 00473060 (trial 0046CB60)
{
}

// 004736D0 (trial 0046D160): stand, facing the camera's way, on the ground (the ones that
// stay on it; the others are put there by the script).
void CVillager::Reset()
{
    m_action = 0;
    m_frame = 0;
    m_inAir = 1;
    m_state = 0;
    m_tick = 0;
    m_rot.Set(0.0f, 0.0f, 0.0f);
    m_vel.Set(0.0f, 0.0f, 0.0f);
    m_x64 = 2.0f;                           // the walking speed
    if (m_walkLine != -1)
    {
        m_nextLine = m_walkLine;
        m_walkResume = m_walkLine;
    }
    if (m_mode >= 0 && m_mode <= 1)     // retail cmp mode,0 / jl, cmp mode,1 / jg
    {
        float ground = g_scene->Get3dContext()->GetGroundHeight(&m_pos);
        m_pos.y = ground;
        m_groundY = ground;
    }
    if (m_mode == 4)
    {
        m_tick = 0;
        m_state = 10;                   // Beta 004736D0: 0xA (the trial's 9)
        return;
    }
    m_state = 0;
    m_tick = 0;
}

// 00473760 (trial 0046D200)
bool CVillager::Update()
{
    // Beta (00473760): the shared ProcessFall, then Step for states 1, 0xC and 5
    if (m_state != 0)
    {
        ProcessFall();
        if (m_state == 1 || m_state == 0xC || m_state == 5)
            Step();
    }
    Animate();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// trial 0046D370: fall (a jump of 0.3 and a pull of 0.3 a tick) or follow the
// height map; y grows downwards.
void CVillager::FollowGround()
{
    C3dAttr* attr = ((CArcturusContext*)g_scene->Get3dContext())->m_attr;
    if (m_inAir == 0)
    {
        float ground = attr->GetHeight(m_pos.x, m_pos.z);
        if (ground < m_pos.y + 3.0f)
        {
            m_pos.y = ground;
            return;
        }
        m_inAir = 1;
        m_vel.y = 0.3f;
    }
    else
    {
        m_pos.y = m_vel.y + m_pos.y;
        m_vel.y = m_vel.y + 0.3f;
        if (m_vel.y >= 0.0f)
        {
            if (attr->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
                m_inAir = 0;
        }
    }
}

// 004737B0 (trial 0046D250): move by the velocity that Walk made. A wandering villager that
// reaches the edge of its leash box is put back on it, turned to face its
// home, and told it was blocked.
// As src/ArcExe villager.cpp CVillager::MoveInLeash (the edges compared
// directly, the velocity kept in state 5), with the Beta operand orders (004737B0).
void CVillager::Step()
{
    m_pos.x = m_pos.x + m_vel.x;
    m_pos.z = m_vel.z + m_pos.z;
    if (m_state == 1)
    {
        if (m_pos.x < m_homeX - m_leashX)
        {
            m_pos.x = m_homeX - m_leashX;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
        if (m_leashX + m_homeX < m_pos.x)
        {
            m_pos.x = m_leashX + m_homeX;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
        if (m_pos.z < m_homeZ - m_leashZ)
        {
            m_pos.z = m_homeZ - m_leashZ;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
        if (m_leashZ + m_homeZ < m_pos.z)
        {
            m_pos.z = m_leashZ + m_homeZ;
            m_blocked = 1;
            FaceTo(m_homeX, m_homeZ);
        }
    }
    if (m_state != 5)
    {
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
    }
}

// trial 0046CB70
int CVillager::StateStep(int state)
{
    // the cases in retail's order (a jump-table switch keeps the source order)
    switch (state)
    {
    case 4:
        if (m_tick > m_waitTicks)
            ((CArcturusFrame*)GetScene())->RunScript(m_nextLine, m_name);
        break;
    case 0:
        if (m_walkLine != -1)
        {
            EmptyVirtual("processing : %d\n", m_walkResume);  // debug output, stubbed (retail trial 00402CC0)
            ((CArcturusFrame*)GetScene())->RunScript(m_walkResume, m_name);
        }
        else if (m_mode == 2)
        {
            // No script of its own: a wanderer now and then sets off in a
            // random direction.
            if (m_tick == rand() % 200)
            {
                m_blocked = 0;
                m_state = 1;
                m_tick = 0;
                m_rot.y = (float)(rand() % 360);
            }
            if (m_tick > 200)
                m_tick = 0;
        }
        break;
    case 1:
        Walk(m_x64 * 0.15f);
        if (m_tick > 150 || m_blocked != 0)
        {
            m_state = 0;
            m_tick = 0;
        }
        break;
    case 0xB:
        {
            float dx = m_goalX - m_pos.x;
            float dz = m_goalZ - m_pos.z;
            FaceTo(m_goalX, m_goalZ);
            Walk(m_x64 * 0.15f);
            // Still walking until both are less than a unit away.
            if (abs((int)dx) + abs((int)dz) < 1)
            {
                m_state = 0;
                m_tick = 0;
                ((CArcturusFrame*)GetScene())->RunScript(m_nextLine, m_name);
            }
        }
        break;
    }
    return 1;
}


// trial 0046CDD0
void CVillager::Message(CActor* sender, int msg, int a, int b, int c)
{
    CArcturusFrame* frame = (CArcturusFrame*)g_scene;

    switch (msg)
    {
    case 0x10:
        m_animTicks = a;
        break;
    case 0xF:
        m_x64 = (float)a;
        break;
    case 0xD:
        ((CArcturusFrame*)GetScene())->RunScript(m_pauseLine, m_name);
        break;
    case 0x12:
        m_state = 0xB;
        m_tick = 0;
        m_talking = 0;
        m_scriptWalk = 1;
        break;
    case 0xC:
        m_state = 3;
        m_pauseLine = a;
        m_tick = 0;
        break;
    case 0x11:
        m_waitTicks = a;
        m_nextLine = b;
        m_state = 4;
        m_tick = 0;
        break;
    case 0xE:
        if (m_scriptWalk != 0)
        {
            m_scriptWalk = 0;
            break;
        }
        if (m_talking == 0)
        {
            m_state = 0;
            m_nextLine = m_walkLine;
            m_walkResume = m_walkLine;
            m_tick = 0;
            break;
        }
        m_talking = 0;
        m_state = 0;
        m_tick = 0;
        break;
    case 4:
        // Walk to (a, b), then run the script from line c.
        m_goalX = (float)a;
        m_nextLine = c;
        m_goalZ = (float)b;
        if (m_talking == 0)
            m_walkResume = c - 1;
        m_state = 0xB;
        m_tick = 0;
        break;
    case 0:
        // Spoken to: face the speaker and run ::Talk (unless a message box or
        // a menu is open).
        if (m_visible != 0 && m_talkLine != -1)
        {
            m_talking = 1;
            CArcturusActor* from = (CArcturusActor*)sender;
            FaceTo(from->m_pos.x, from->m_pos.z);
            Animate();
            if (frame->m_msgState == 0 && frame->m_choiceCount == 0)
                ((CArcturusFrame*)GetScene())->RunScript(m_talkLine, m_name);
        }
        break;
    case 0xB:
        if (m_initLine != -1)
            ((CArcturusFrame*)GetScene())->RunScript(m_initLine, m_name);
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

// trial 0046D410
void CVillager::Animate()
{
    // the frame counts are read in place (retail: [esi+0x38]->m_actions[m_action],
    // no helper)
    float yaw = ((CArcturusFrame*)g_scene)->Get3dView()->m_cur.yaw;

    switch (m_mode)
    {
    case 0:
    case 2:
        {
            // The way it faces against the camera, in four ways of 90 degrees.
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
            switch (m_state)
            {
            case 0:
            case 3:
            case 4:
                m_action = look;
                m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
                break;
            case 1:
            case 0xB:
                m_action = 7 - n;
                m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
                break;
            }
            m_tick++;
        }
        return;
    case 1:
    case 3:
        {
            // Eight ways of 45 degrees (the walk is actions 8-15, the stand 0-7).
            float d = yaw - m_rot.y;
            if (d < 22.5f)
                d += 360.0f;
            if (d > 382.5f)
                d -= 360.0f;
            int n = (int)((d - 22.5f) * (1.0f / 45.0f));
            if (n > 7)
                n -= 8;
            if (n < 0)
                n += 8;
            int base = (m_state == 1) ? 0xF : 7;
            m_action = base - n;
            m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
            m_tick++;
        }
        return;
    case 4:
        m_action = 0;
        m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
        break;
    }
    m_tick++;
}

// ---------------------------------------------------------------------
// CCow

CCow::CCow()                                // 00473DD0 (trial 0046E2F0)
{
}

CCow::~CCow()                               // 00473DF0 (trial 0046E310)
{
}

// trial 0046E320: the cow does not turn to face who speaks to it.
void CCow::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (msg != 0)
    {
        CVillager::Message(sender, msg, a, b, c);
        return;
    }
    if (m_talkLine == -1)
        return;
    m_talking = 1;
    Animate();
    if (((CArcturusFrame*)g_scene)->m_msgState != 0)
        return;
    if (((CArcturusFrame*)g_scene)->m_choiceCount != 0)
        return;
    ((CArcturusFrame*)GetScene())->RunScript(m_talkLine, m_name);
}

// ---------------------------------------------------------------------
// CDove

CDove::CDove()                              // trial 0046EF20
{
}

CDove::~CDove()                             // trial 0046EF40
{
}

// 00473E00 (trial 0046EF50)
bool CDove::Update()
{
    Animate();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// trial 0046EF70: the dove cannot be talked to.
void CDove::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (msg != 0)
        CVillager::Message(sender, msg, a, b, c);
}

// 00473E50 (trial 0046EFA0): stand (state 0, actions 0-3) or fly (state 1, actions 4-7),
// four ways by the camera (PickDirection).
void CDove::Animate()
{
    int n = PickDirection(m_rot.y);
    switch (m_state)
    {
    case 0:
        m_action = n;
        m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
        break;
    case 1:
        m_action = n + 4;
        m_frame = (m_tick / m_animTicks) % m_act->m_actions[m_action]->m_frameCount;
        break;
    }
    m_tick++;
}

// 00473EA0 (trial 0046F070): sit until the party leader is within 20, then flap off in a
// circle (the wing sound "푸드덕.wav"), climbing at a random speed (kept in m_x64), and go
// after 500 ticks.
// The velocity as in src/ArcExe villager.cpp CDove::StateStep (sin / -cos of
// DegToRad(m_rot.y), the inline call spills the angle; 00473EA0).
int CDove::StateStep(int state)
{
    switch (m_state)
    {
    case 0:
        if (((CArcturusContext*)g_scene->Get3dContext())->FlatDistanceToFocus(this) < 20.0f)
        {
            PlayWave("\xc7\xaa\xb5\xe5\xb4\xf6.wav");         // 푸드덕.wav
            m_state = 1;
            m_tick = 0;
            m_rot.y = (float)(rand() % 360);
            m_x64 = (float)(rand() % 10 + 5) * -0.1f;
            m_vel.Set(sin(DegToRad(m_rot.y)), m_x64, -cos(DegToRad(m_rot.y)));
        }
        break;
    case 1:
        {
            m_rot.y = m_rot.y + 1.0f;
            m_vel.Set(sin(DegToRad(m_rot.y)), m_x64, -cos(DegToRad(m_rot.y)));
            m_pos += m_vel;
            if (m_tick > 500)
                return 0;
        }
        break;
    }
    return 1;
}
