// player.cpp - the party leader (CPlayer, "player") and the other party
// members (CPartyPlayer, "partyplayer"). Code 00465BB0 (trial 0045E350)-004672E0 (trial 00460F40) of the 1999
// trial; the drawing is in actor_draw.cpp.
//
// The leader is steered from the keys or the mouse and, while it moves or is
// in the air, leaves a CTrail on every tick. The first follower plays the
// leader's trail back (the oldest record first, once it is 13 ticks behind
// or at once while the leader is in the air), and leaves a trail of its own
// for the one behind it. Facing is in degrees: 0 is "up" on the ground
// (-z), and m_facing eases towards m_targetFacing in steps.

#include "PickList.h"
#include "Common.h"
#include "ArcturusActors.h"
#include "ArcturusContext.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "GameData.h"
#include "Input.h"
#include "Frame3d.h"
#include <math.h>
#include "window.h"

IMPLEMENT_FACTORY_NAMED(CPlayer, "player")              // static registrar at 00465BB0 (trial 0045E350)
IMPLEMENT_FACTORY_NAMED(CPartyPlayer, "partyplayer")    // 00466DE0 (trial 0045FDB0)

static const float RAD_TO_DEG = 57.29578f;              // 004836D0
#define DEG_TO_RAD 0.017453289f           // 00483490; a literal (see BUILD.md)

// The world the player walks in (the scene's context).
// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DB0 (trial 00433DA0)).

CPlayer::CPlayer()                          // 00465E30 (trial 0045E5D0)
{
    m_scripted = 0;
    m_follower = NULL;
    m_state = 0;
    m_tick = 0;
    m_inputAngle = 0.0f;
    m_facing = 0.0f;
    m_targetFacing = 0.0f;
}

CPlayer::~CPlayer()                         // 00465EC0 (trial 0045E660)
{
}

CPartyPlayer::CPartyPlayer()                // 00467010 (trial 0045FFE0)
{
}

CPartyPlayer::~CPartyPlayer()               // 00467030 (trial 00460000)
{
}

// trial 0045E6D0
bool CPlayer::Update()
{
    // the world is read from g_scene at each use (retail: mov ecx,[g_scene]
    // / mov ecx,[ecx+8] before each call)

    int action = g_keyPad->m_button[BUTTON_ACTION1];
    if (action == KEY_PRESSED || action == KEY_DOUBLE)
    {
        CActor* talk = ((CArcturusContext*)g_scene->m_context)->FindTalkTarget(this);
        if (talk != NULL)
        {
            // written out (retail has no helper): ask it to talk or act, tell it
            // who did; a change of the party ends the tick
            Message(talk, 0x18, 0, 0, 0);
            talk->Message(this, 0, 0, 0, 0);
            if (g_partyChanged != 0)
            {
                g_partyChanged = 0;
                return false;
            }
        }
        CArcturus3dActor* model = ((CArcturusContext*)g_scene->m_context)->FindActionModel(this);
        if (model != NULL)
        {
            if (model->m_actionLine != 0)
            {
                Message(model, 0x18, 0, 0, 0);
                model->Message(this, 0, 0, 0, 0);
            }
            if (g_partyChanged != 0)
            {
                g_partyChanged = 0;
                return false;
            }
        }
    }
    // A click on what the cursor is over: an actor (the talk cursor) or a
    // model (the examine cursor).
    if (g_mouse.m_edge[0] == KEY_PRESSED && ((CArcturusFrame*)g_scene)->m_cursor == 1)
    {
        // written out (retail has no helper): ask it to talk or act, tell it
        // who did; a change of the party ends the tick
        CActor* pick = ((CArcturusFrame*)g_scene)->m_pickActor;    // read once (retail edi)
        Message(pick, 0x18, 0, 0, 0);
        pick->Message(this, 0, 0, 0, 0);
        if (g_partyChanged != 0)
        {
            g_partyChanged = 0;
            return false;
        }
    }
    if (g_mouse.m_edge[0] == KEY_PRESSED && ((CArcturusFrame*)g_scene)->m_cursor == 2)
    {
        // written out (retail has no helper): ask it to talk or act, tell it
        // who did; a change of the party ends the tick
        CActor* pick = ((CArcturusFrame*)g_scene)->m_pickModel;    // read once (retail edi)
        Message(pick, 0x18, 0, 0, 0);
        pick->Message(this, 0, 0, 0, 0);
        if (g_partyChanged != 0)
        {
            g_partyChanged = 0;
            return false;
        }
    }

    FollowGround();
    Animate();
    Move();
    if (m_scripted != 0)
        return true;
    if (m_inAir != 0 || m_state != 0)
        {
            // leave a record of this tick at the front of the trail (written
            // out: retail has new + three CVector::operator= here, no call)
            CTrail* rec = new CTrail;
            rec->pos = m_pos;
            rec->rot = m_rot;
            rec->vel = m_vel;
            rec->tick = m_tick;
            rec->state = m_state;
            rec->inAir = m_inAir;
            rec->groundY = m_groundY;
            rec->facing = m_facing;
            rec->targetFacing = m_targetFacing;
            m_trail.push_front(rec);
        }
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// 004661C0 (trial 0045E900)
void CPlayer::Message(CActor* sender, int msg, int a, int b, int c)
{
    switch (msg)
    {
    case 0x18:
        {
            CArcturusActor* from = (CArcturusActor*)sender;
            m_targetFacing = (float)(atan2((double)(from->m_pos.x - m_pos.x),
                                           -(double)(from->m_pos.z - m_pos.z)) * RAD_TO_DEG);
            // ease the facing towards the target (written out: retail has no helper)
            float d = m_facing - m_targetFacing;
            if (d >= 180.0f)
                d -= 360.0f;
            if (d < -180.0f)
                d += 360.0f;
            if (d > 112.5f)
                m_facing = m_targetFacing + 90.0f;
            else if (d < -112.5f)
                m_facing = m_targetFacing - 90.0f;
            if (m_facing < 0.0f)
                m_facing += 360.0f;
            if (m_facing >= 360.0f)
                m_facing -= 360.0f;
            if (m_follower != NULL)
                m_follower->Message(sender, 0x18, a, b, c);
        }
        break;
    case 0x1B:                          // Beta: a jump order (the leader has no jump)
        ErrorBox("Player cannot Jump!!!");
        break;
    case 5:
    case 6:
        {
            if (msg == 6)
            {
                CArcturusActor* from = (CArcturusActor*)sender;
                m_targetFacing = (float)(atan2((double)(from->m_pos.x - m_pos.x),
                                               -(double)(from->m_pos.z - m_pos.z)) * RAD_TO_DEG);
            }
            else if (msg == 5)          // retail cmp 5 / jne
            {
                m_targetFacing = (float)a;
            }
            // ease the facing towards the target (written out: retail has no helper)
            float d = m_facing - m_targetFacing;
            if (d >= 180.0f)
                d -= 360.0f;
            if (d < -180.0f)
                d += 360.0f;
            if (d > 112.5f)
                m_facing = m_targetFacing + 90.0f;
            else if (d < -112.5f)
                m_facing = m_targetFacing - 90.0f;
            if (m_facing < 0.0f)
                m_facing += 360.0f;
            if (m_facing >= 360.0f)
                m_facing -= 360.0f;
        }
        break;
    case 0xC:
        m_scripted = 1;
        m_state = 0;
        m_tick = 0;
        break;
    case 0xD:
        m_scripted = 0;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

// 00466450 (trial 0045EB80): stay on the ground (or fall and jump). y grows downwards.
void CPlayer::FollowGround()
{
    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();

    if (world->TestPoint(m_pos) == 3)
    {
        // In a blocked cell: step out to the side.
        m_pos.x = m_pos.x + 10.0f;
        return;
    }
    float ground = world->GetGroundHeight(&m_pos);
    m_groundY = ground;
    if (m_inAir == 0)
    {
        if (ground < m_pos.y + 3.0f)
        {
            m_pos.y = ground;
            return;
        }
        // The ground fell away more than 3 units: start to fall.
        m_inAir = 1;
        m_vel.y = 0.25f;
    }
    else
    {
        m_pos.y = m_vel.y + m_pos.y;
        float probe = m_pos.y - 1.5f;
        m_vel.y = m_vel.y + 0.25f;
        if (m_vel.y >= 0.0f)
        {
            // Going down: land when the feet are in the ground, and come out of it.
            if (world->TestPoint(m_pos) != 0)
            {
                m_inAir = 0;
                while (world->TestPoint(m_pos) != 0)
                    m_pos.y = m_pos.y - 1.0f;
            }
        }
        else if (world->TestPoint(CVector(m_pos.x, probe, m_pos.z)) != 0)
        {
            // Going up and the head hits something: bounce back.
            float v = m_vel.y;
            m_vel.y = 0.0f;
            m_pos.y = m_pos.y - (v + v);
        }
    }
}

// trial 0045ED10: steer. The direction comes from the mouse (held on the field,
// not over something to talk to: the farther from the leader's place on the
// screen the faster it goes, and the camera pulls back) or from the keys
// (m_direction 1..8 are the eight directions on the screen, 0 stands).
int CPlayer::StateStep(int state)
{
    CArcturusFrame* frame = (CArcturusFrame*)g_scene;
    C3dView* view = frame->Get3dView();
    float speed = 1.0f;
    bool keepTarget = false;

    if (g_mouse.m_edge[0] == KEY_HELD && frame->m_cursor != 2 && frame->m_cursor != 1)
    {
        int dx = g_playerScreenX - g_mouse.m_x;
        int dy = g_mouse.m_y - g_playerScreenY;
        m_inputAngle = (float)(atan2((double)dx, (double)dy) * RAD_TO_DEG);
        float dist = (float)sqrt((double)(float)(dy * dy + dx * dx));
        if (dist > 200.0f)
        {
            speed = 1.2f;
            view->m_goal.distance = 320.0f;
        }
        else if (dist < 50.0f)
        {
            speed = 0.0f;
            view->m_goal.distance = 250.0f;
            keepTarget = true;
        }
        else if (dist >= 100.0f)
        {
            view->m_goal.distance = 300.0f;
        }
        else
        {
            speed = 0.5f;
            view->m_goal.distance = 270.0f;
        }
    }
    else
    {
        switch (g_keyPad->m_direction)
        {
        case 0: speed = 0.0f; keepTarget = true; break;
        case 1: m_inputAngle = 180.0f; break;
        case 2: m_inputAngle = 225.0f; break;
        case 3: m_inputAngle = 270.0f; break;
        case 4: m_inputAngle = 315.0f; break;
        case 5: m_inputAngle = 0.0f; break;
        case 6: m_inputAngle = 45.0f; break;
        case 7: m_inputAngle = 90.0f; break;
        case 8: m_inputAngle = 135.0f; break;
        }
    }
    if (!keepTarget)
        m_targetFacing = (float)ceil((double)(view->m_cur.yaw - m_inputAngle));
    if (m_targetFacing >= 360.0f)
        m_targetFacing -= 360.0f;
    if (m_targetFacing < 0.0f)
        m_targetFacing += 360.0f;

    // Turn the body towards it, faster the further it has to go.
    m_facing = (float)ceil((double)m_rot.y);
    float d = m_facing - m_targetFacing;
    if (d < -180.0f)
        d += 360.0f;
    if (d > 180.0f)
        d -= 360.0f;
    float step;
    if (d <= 100.0f)
    {
        if (d <= 45.0f)
        {
            if (d <= 22.0f)
            {
                if (d <= 0.0f)
                {
                    if (d <= -22.0f)
                    {
                        if (d <= -45.0f)
                            step = 15.0f;
                        else
                            step = 3.0f;
                    }
                    else
                        step = 1.0f;
                }
                else
                    step = -1.0f;
            }
            else
                step = -3.0f;
        }
        else
            step = -7.0f;
    }
    else
        step = -15.0f;
    m_facing = m_facing + step;
    if (m_facing > 359.0f)
        m_facing -= 360.0f;
    if (m_facing < 0.0f)
        m_facing += 360.0f;

    if (state == 0)
    {
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
        if (speed > 0.0f)
        {
            m_state = 1;
            m_tick = 0;
            m_rot.Set(0.0f, m_facing, 0.0f);
            float a = m_targetFacing * DEG_TO_RAD;
            m_vel.x = (float)(sin((double)a) * speed);
            m_vel.z = -(float)(cos((double)a) * speed);
        }
    }
    else
    {
        if (state != 1)
            return 1;
        if (speed == 0.0f)
        {
            m_state = 0;
            m_tick = 0;
        }
        else
        {
            m_rot.Set(0.0f, m_facing, 0.0f);
        }
        float a = m_targetFacing * DEG_TO_RAD;
        m_vel.x = (float)(sin((double)a) * speed);
        m_vel.z = -(float)(cos((double)a) * speed);
    }

    // The jump: the second action key, or the right mouse button with the
    // left one down.
    int jump = g_keyPad->m_button[BUTTON_ACTION0];
    if (jump != KEY_PRESSED && jump != KEY_DOUBLE)
    {
        if (g_mouse.m_edge[0] == KEY_UP)
            return 1;
        if (g_mouse.m_edge[1] != KEY_PRESSED)
            return 1;
    }
    if (m_inAir == 0)
    {
        m_vel.y = -3.0f;
        m_inAir = 1;
    }
    return 1;
}

// trial 0045F1C0
void CPlayer::Animate()
{
    // the eighth the player faces in, the turn and the stand frame are
    // worked out in place (retail has no helpers for them)
    float d = ((C3dView*)((CArcturusFrame*)g_scene)->Get3dView())->m_cur.yaw - m_facing;
    while (d < 22.5f)
        d += 360.0f;
    while (d > 382.5f)
        d -= 360.0f;
    int n = (int)((d - 22.5f) * (1.0f / 45.0f));
    if (n > 7)
        n -= 8;
    if (n < 0)
        n += 8;
    if (m_inAir != 0)
    {
        // In the air: rising, at the top, falling.
        m_action = 0x27 - n;
        if (m_vel.y < -1.5f)
            m_frame = 0;
        else if (m_vel.y > 0.5f)
            m_frame = 2;
        else
            m_frame = 1;
    }
    else if (m_state == 0)
    {
        // Standing: the frame shows how far the player still has to turn.
        m_action = 7 - n;
        int a = (int)(m_targetFacing - m_facing);
        if (a >= 180)
            a -= 180;
        if (a < -180)
            a += 360;
        if (a > 45)
            m_frame = 2;
        else if (a > 22)
            m_frame = 1;
        else if (a > -22)
            m_frame = 0;
        else if (a > -45)
            m_frame = 3;
        else
            m_frame = 4;
    }
    else if (m_state == 1)
    {
        // Walking: the sprite turned right, left or straight.
        int a = (int)(m_targetFacing - m_facing);
        if (a >= 180)
            a -= 180;
        if (a < -180)
            a += 360;
        if (a > 22)
            m_action = 0x17 - n;
        else if (a < -22)
            m_action = 0x1F - n;
        else
            m_action = 0xF - n;
        m_frame = (m_tick / 3) % 8;
    }
    m_tick++;
}


// trial 00460010
bool CPartyPlayer::Update()
{
    // The facing, turn and stand frame are worked out in place, and the
    // "stand where it is" code is there twice (no trail yet, or a short trail
    // on the ground): retail has both copies, 00460422 and 0046004B.
    unsigned int behind = m_leader->m_trail.size();
    if (behind != 0)
    {
        CTrail* rec = m_leader->m_trail.back();
        if (behind <= 12 && rec->inAir == 0)     // retail cmp 12 / ja
        {
            float yaw = ((CArcturusFrame*)g_scene)->Get3dView()->m_cur.yaw;     // read before the ground call (retail)
            m_groundY = m_pos.y = g_scene->Get3dContext()->GetGroundHeight(&m_pos);
            float d = yaw - m_facing;
            while (d < 22.5f)
                d += 360.0f;
            while (d > 382.5f)
                d -= 360.0f;
            int n = (int)((d - 22.5f) * (1.0f / 45.0f));
            if (n > 7)
                n -= 8;
            if (n < 0)
                n += 8;
            m_action = 7 - n;
            int a = (int)(m_targetFacing - m_facing);
            if (a >= 180)
                a -= 180;
            if (a < -180)
                a += 360;
            if (a > 45)
                m_frame = 2;
            else if (a > 22)
                m_frame = 1;
            else if (a > -22)
                m_frame = 0;
            else if (a > -45)
                m_frame = 3;
            else
                m_frame = 4;
            m_vel.Set(0.0f, 0.0f, 0.0f);
            return true;
        }

        // Take the leader's oldest record.
        m_inAir = rec->inAir;
        m_pos = rec->pos;
        m_rot = rec->rot;
        m_vel = rec->vel;
        m_state = rec->state;
        m_tick = rec->tick;
        m_groundY = rec->groundY;
        m_facing = rec->facing;
        m_targetFacing = rec->targetFacing;

        float d = ((CArcturusFrame*)g_scene)->Get3dView()->m_cur.yaw - m_facing;
        while (d < 22.5f)
            d += 360.0f;
        while (d > 382.5f)
            d -= 360.0f;
        int n = (int)((d - 22.5f) * (1.0f / 45.0f));
        if (n > 7)
            n -= 8;
        if (n < 0)
            n += 8;
        if (m_inAir != 0)
        {
            m_action = 0x27 - n;
            if (m_vel.y < -1.5f)
                m_frame = 0;
            else if (m_vel.y > 0.5f)
                m_frame = 2;
            else
                m_frame = 1;
        }
        else if (m_state == 0)
        {
            m_action = 7 - n;
            int a = (int)(m_targetFacing - m_facing);
            if (a >= 180)
                a -= 180;
            if (a < -180)
                a += 360;
            if (a > 45)
                m_frame = 2;
            else if (a > 22)
                m_frame = 1;
            else if (a > -22)
                m_frame = 0;
            else if (a > -45)
                m_frame = 3;
            else
                m_frame = 4;
        }
        else if (m_state == 1)
        {
            m_action = 0xF - n;
            m_frame = (m_tick / 3) % 8;
        }
        m_vel.Set(0.0f, 0.0f, 0.0f);
        delete rec;
        m_leader->m_trail.pop_back();

        // Hand it on to the one behind.
        if (m_follower != NULL && (m_inAir != 0 || m_state != 0))
        {
            // leave a record of this tick at the front of the trail (written
            // out: retail has new + three CVector::operator= here, no call)
            CTrail* rec = new CTrail;
            rec->pos = m_pos;
            rec->rot = m_rot;
            rec->vel = m_vel;
            rec->tick = m_tick;
            rec->state = m_state;
            rec->inAir = m_inAir;
            rec->groundY = m_groundY;
            rec->facing = m_facing;
            rec->targetFacing = m_targetFacing;
            m_trail.push_front(rec);
        }
        return true;
    }
    float yaw = ((CArcturusFrame*)g_scene)->Get3dView()->m_cur.yaw;     // read before the ground call (retail)
    m_groundY = m_pos.y = g_scene->Get3dContext()->GetGroundHeight(&m_pos);
    float d = yaw - m_facing;
    while (d < 22.5f)
        d += 360.0f;
    while (d > 382.5f)
        d -= 360.0f;
    int n = (int)((d - 22.5f) * (1.0f / 45.0f));
    if (n > 7)
        n -= 8;
    if (n < 0)
        n += 8;
    m_action = 7 - n;
    int a = (int)(m_targetFacing - m_facing);
    if (a >= 180)
        a -= 180;
    if (a < -180)
        a += 360;
    if (a > 45)
        m_frame = 2;
    else if (a > 22)
        m_frame = 1;
    else if (a > -22)
        m_frame = 0;
    else if (a > -45)
        m_frame = 3;
    else
        m_frame = 4;
    m_vel.Set(0.0f, 0.0f, 0.0f);
    return true;
}

// Beta: the leader's point on the screen, set by CPlayer::AddPickRect
// (placeholder names, as the later game's g_leaderScreenX / Y).
int g_leaderScreenX;                    // 00499D10
int g_leaderScreenY;                    // 00499D14

// 00466D60: from src/ArcExe player.cpp; Beta bytes identical (evidence: 00466d60 ?AddPickRect@CPlayer@@UAEXMMMMH@Z game:jewel-sp5-o2:player.obj exact) (slot 9).
void CPlayer::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
    g_pickList.Add((int)x0, (int)x1, (int)y0, (int)y1, 1, this);
    if (flag == 0)
    {
        g_leaderScreenX = (int)((x0 + x1) / 2.0f);
        g_leaderScreenY = (int)y1;
    }
}
