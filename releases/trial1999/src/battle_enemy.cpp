// battle_enemy.cpp - the battle's enemies: CBattleEnemy (the base: it
// walks up to a party member, hits it and walks back), CBattle3dActor,
// CBattleFlyingEnemy and the three monsters of the demo: the wild boar, the
// hedgehog and the dragonfly. Code 00447BF0-0044A4F0 of the 1999 trial.
//
// The three monsters are registered under their Korean names (the names in
// the monster table that CArcturusFrame::LoadMonsters reads).
//
// States (message codes of the battle): 10000 stands, 0x2712 walks up, 0x2713
// attacks, 0x2717 walks back, 0x2718 hurt, 0x271B dying, 0x271D picks its
// next move, 0x271E/0x2735 (boar) dig in and charge, 0x271F (boar, hedgehog)
// the charge, 0x2720 (hedgehog) winds up, 0x2734 gone, 0x2736 stunned.

#include "Common.h"
#include "BattleActors.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "ActRes.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "PickList.h"
#include "RC.h"
#include "Frame3d.h"
#include "window.h"
#include <math.h>
#include <stdlib.h>

IMPLEMENT_FACTORY_NAMED(CBattleEnemy, "battleenemy")                // 00570C58
IMPLEMENT_FACTORY_NAMED(CBattle3dActor, "battle3dactor")            // 00570AE0
IMPLEMENT_FACTORY_NAMED(CBattleFlyingEnemy, "battleflyingenemy")
IMPLEMENT_FACTORY_NAMED(CBattleWildBoar, "\xb8\xe4\xb5\xc5\xc1\xf6")        // 멧돼지, 00570908
IMPLEMENT_FACTORY_NAMED(CBattleHedgehog, "\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1") // 고슴도치, 00570820
IMPLEMENT_FACTORY_NAMED(CBattleDragonFly, "\xc0\xe1\xc0\xda\xb8\xae")       // 잠자리, 00570730

// The world the battle runs in (the scene's context).
// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DA0).

// ---------------------------------------------------------------------
// CBattleEnemy

CBattleEnemy::CBattleEnemy()                // 00447E70
{
    m_reach = 15;
}

// 00447EA0: the animation of each state.
void CBattleEnemy::ChangeState(int state)
{
    switch (state)
    {
    case 10000:
        SetAnim(0, 3, 1);
        break;
    case 0x2712:
        SetAnim(8, 4, 1);
        m_home.Set(m_pos.x, 0.0f, m_pos.z);
        m_state = state;
        m_tick = 0;
        return;
    case 0x2736:
        SetAnim(8, 2, 1);
        break;
    case 0x2713:
        SetAnim(8, 4, 0);
        break;
    case 0x2718:
        if (m_state == 0x2713)
            m_state = 10000;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(4, 4, 0);
        break;
    case 0x2717:
        SetAnim(8, 4, 1);
        break;
    }
    m_state = state;
    m_tick = 0;
}

// 00447FA0
int CBattleEnemy::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:                            // the gauge is full: go for the target
        ChangeState(0x2712);
        return 1;
    case 0x2712:                            // walk up to the target
    {
        CArcturusActor* target = Target();
        if (target == 0)
        {
            ChangeState(10000);
            return 1;
        }
        FaceTo(target->m_pos.x, target->m_pos.z);
        Walk(0.7f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 4))
            ChangeState(0x2713);
        if (m_wallHits > 0x37)
        {
            m_gauge = 30.0f;
            ChangeState(10000);
            return 1;
        }
        break;
    }
    case 0x2736:                            // stunned: shuffle about
    {
        if (m_tick % 3 == 0)
        {
            m_wanderX = (float)(rand() % 100 - 50);
            m_wanderZ = (float)(rand() % 100 - 50);
            if (m_wanderX < 0.0f)
                m_wanderX = m_wanderX - 50.0f;
            else
                m_wanderX = m_wanderX + 50.0f;
            if (m_wanderZ < 0.0f)
                m_wanderZ = m_wanderZ - 50.0f;
            else
                m_wanderZ = m_wanderZ + 50.0f;
        }
        FaceTo(m_wanderX + m_pos.x, m_wanderZ + m_pos.z);
        Walk(0.5f);
        if (m_tick > 0x96)
        {
            m_gauge = 0.0f;
            ChangeState(10000);
            return 1;
        }
        break;
    }
    case 0x2717:                            // walk back to where it set out
    {
        if (Target() == 0)
        {
            ChangeState(10000);
            return 1;
        }
        FaceTo(m_home.x, m_home.z);
        Walk(0.8f);
        if (m_tick > 0x23)
        {
            ChangeState(10000);
            FaceTo(Target()->m_pos.x, Target()->m_pos.z);
            m_gauge = 0.0f;
            return 1;
        }
        break;
    }
    case 0x2713:                            // hit it on the 16th tick
    {
        CArcturusActor* target = Target();
        if (target == 0)
        {
            ChangeState(10000);
            return 1;
        }
        if (m_tick == 0x10)
        {
            if (Distance2d(target->m_pos.x, target->m_pos.z) >= 8.0f)
                ShowWord(3, 0.0f, 0.0f, 0.0f);          // out of reach: a miss
            else
                target->Message(this, 0x2715, 1, 0, 0);
        }
        if (m_animDone != 0)
        {
            ChangeState(0x2717);
            return 1;
        }
        break;
    }
    case 0x2718:                            // hurt: slide back, slowing down
    {
        m_flip = m_flip * 0.95238101f;
        Walk(m_flip);
        if (m_tick > 0x23)
        {
            int back = m_savedState;
            if (back == 0x2718 || back == 0x2712)
            {
                m_gauge = 30.0f;
                ChangeState(10000);
                m_tick = m_savedTick;
                return 1;
            }
            ChangeState(back);
            m_tick = m_savedTick;
            return 1;
        }
        break;
    }
    case 0x271B:                            // dying: red, swells, fades, bursts
    {
        if (m_tick < 2)
        {
            m_marker = -1;
            m_color = 0xFFFF0000;
            return 1;
        }
        if (m_tick < 0x28)
        {
            m_scaleX = m_scaleX * 1.012f;
            m_scaleY = m_scaleY * 1.012f;
            return 1;
        }
        if (m_tick > 0x59)
        {
            m_visible = 0;
            ChangeState(0x2734);
            return 0;
        }
        m_color = m_color - 0x1FF0000;
        m_scaleX = m_scaleX * 0.99f;
        m_scaleY = m_scaleY * 1.0023f;
        if (m_tick % 15 == 0)
        {
            for (int i = 5; i != 0; i--)
            {
                int r0 = rand();
                int r1 = rand();
                int r2 = rand();
                SpawnEffect(2, 0, (float)(r2 % 10 - 5), (float)(r1 % 10 - 5), (float)(r0 % 10 - 5), 0, 0, 0);
            }
            if (rand() % 2 == 0)
            {
                PlaySound("\xc6\xf8\xb9\xdf" "2.wav");      // 폭발2.wav
                return 1;
            }
            PlaySound("\xc6\xf8\xb9\xdf" "1.wav");          // 폭발1.wav
        }
        break;
    }
    }
    return 1;
}

// 004484B0
bool CBattleEnemy::Update()
{
    if (0 < m_x90)
    {
        m_x90--;
        return true;
    }
    if (0 < m_marker)
        m_marker--;
    // Forget a target that has gone down.
    if (m_baseAction != 0 && Target()->m_state == 0x271B)
        m_baseAction = 0;
    m_gauge = m_gauge + 0.3f;
    if (m_gauge > 100.0f)      // retail fcomp [100.0] / test ah,0x41
        m_gauge = 100.0f;
    if (m_gauge == 100.0f && m_state == 10000)
    {
        m_baseAction = (int)((CArcturusContext*)g_scene->Get3dContext())->RandomPartyMember();
        ChangeState(0x271D);
        m_gauge = 0.0f;
    }
    Fall();
    Animate();
    Move();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// 00448580
void CBattleEnemy::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (m_state == 0x271B || m_state == 0x2734)
        return;
    switch (msg)
    {
    case 0x2715:                            // hit for `a`
        if (m_xD0 == 0)
        {
            m_marker = 5;
            m_x90 = 15;
            g_scene->Message(NULL, 8, 100, 0, 0);
            ShowNumber(a, 0, 0.0f, 0.0f, 0.0f);
            FaceTo(((CArcturusActor*)sender)->m_pos.x, ((CArcturusActor*)sender)->m_pos.z);
            m_flip = -2.5f;
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_rot.y = (float)(rand() % 80 - 40) + m_rot.y;
            ChangeState(0x2718);
            sender->Message(this, 0x2716, 0, 0, 0);
            m_slot->m_hp = m_slot->m_hp - a;
            if (m_slot->m_hp < 1)
            {
                m_slot->m_hp = 0;
                ChangeState(0x271B);
            }
            m_gauge = m_gauge - 20.0f;
            if (m_gauge < 0.0f)
            {
                m_gauge = 0.0f;
                return;
            }
        }
        break;
    case 0x2716:                            // its blow landed
        m_x90 = 15;
        Target()->Message(this, 0x271F, 8, 0, 0);
        PlaySound("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // 물리데미지1.wav
        g_scene->Message(NULL, 7, 1, 7, 1);
        return;
    case 0x2717:
        m_x90 = 0x19;
        m_flip = -1.5f;
        Target()->Message(this, 0x271F, 8, 0, 0);
        PlaySound("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // 물리데미지1.wav
        ChangeState(0x2718);
        return;
    case 0x271F:
        SpawnPreset(a);
        return;
    case 0x2729:                            // full hit points again
        m_slot->m_hp = m_slot->m_maxHp;
        return;
    case 0x272C:                            // stunned
        ChangeState(0x2736);
        m_x90 = 15;
        return;
    default:
        CBattleActor::Message(sender, msg, a, b, c);
        break;
    }
}

// The pick rectangle of a battle actor: the first layer of the picture it
// shows, on the screen (kind 5). The code is the same in 004487F0 (the
// enemies' Draw) and 004513F0 (the party's); both call this.
void AddBattlePick(CBattleActor* actor, CRC* rc, const CMatrix* view)
{
    CVector foot;
    foot.Transform(actor->m_pos, *view);
    CVector top;                            // (computed as in the actor's Draw, not used here)
    top.Transform(actor->m_pos - CVector(0.0f, 10.0f, 0.0f), *view);
    if (foot.z < 1.0f)
        foot.z = 1.0f;
    if (top.z < 1.0f)
        top.z = 1.0f;
    float rhw = 1.0f / (foot.z - 2.0f);
    float sx = foot.x * rc->m_scaleX * rhw + (float)rc->m_projX;
    float sy = foot.y * rc->m_scaleY * rhw + (float)rc->m_projY;
    float scale = rhw * rc->m_scaleX * (1.0f / 7.0f);

    CActLayer* layer = actor->m_act->m_actions[actor->m_action]->m_frames[actor->m_frame]->m_layers[0];
    CSprRgbaFrame* picture = actor->m_spr->m_frames[layer->values[2]];
    float left0 = (float)layer->values[0] * scale;
    float right0 = (float)(layer->values[0] + picture->m_width) * scale;
    float yTop = (float)layer->values[1] * scale;
    float yBot = (float)(picture->m_height + layer->values[1]) * scale;
    int flipped = layer->values[3] & 1;
    float a = flipped ? left0 : right0;
    float b = flipped ? right0 : left0;
    g_pickList.Add((int)(sx - b), (int)(sx - a), (int)(yTop + sy), (int)(yBot + sy), 5, actor);
    actor->m_x68 = (int)sx;
    actor->m_x6C = (int)sy;
}

// 004487F0
void CBattleEnemy::Draw(CRC* rc, const CMatrix* view)
{
    if (m_visible == 0)
        return;
    CBattleActor::Draw(rc, view);
    AddBattlePick(this, rc, view);
}

// ---------------------------------------------------------------------
// CBattleFlyingEnemy (a flier hovers, and tumbles to the ground when hit)

CBattleFlyingEnemy::CBattleFlyingEnemy()    // 00448E90
{
    m_inAir = 1;
    m_hitTimer = 0;
    m_hover = 15.0f;
}

// 00448ED0: the enemy's Update, with a tumble timer and a slower gauge.
bool CBattleFlyingEnemy::Update()
{
    if (0 < m_x90)
    {
        m_x90--;
        return true;
    }
    if (0 < m_marker)
        m_marker--;
    if (0 < m_hitTimer)
        m_hitTimer--;
    m_gauge = m_gauge + 0.2f;
    if (m_gauge > 100.0f)      // retail fcomp [100.0] / test ah,0x41
        m_gauge = 100.0f;
    if (m_gauge == 100.0f && m_state == 10000)
    {
        m_baseAction = (int)((CArcturusContext*)g_scene->Get3dContext())->RandomPartyMember();
        ChangeState(0x271D);
        m_gauge = 0.0f;
    }
    Fall();
    Animate();
    Move();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// 004490F0
void CBattleFlyingEnemy::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (msg == 0x2715)
    {
        if (m_state != 0x2734 && m_state != 0x271B)
        {
            m_hitTimer = 0x32;
            m_marker = 5;
            g_scene->Message(NULL, 8, 100, 0, 0);
            ShowNumber(a, 0, 0.0f, 0.0f, 0.0f);
            FaceTo(((CArcturusActor*)sender)->m_pos.x, ((CArcturusActor*)sender)->m_pos.z);
            m_flip = -1.5f;
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_rot.y = (float)(rand() % 80 - 40) + m_rot.y;
            ChangeState(0x2718);
            sender->Message(this, 0x2716, 0, 0, 0);
            m_x90 = 7;
            m_slot->m_hp = m_slot->m_hp - a;
            if (m_slot->m_hp < 1)
            {
                m_slot->m_hp = 0;
                ChangeState(0x271B);
            }
        }
    }
    else
    {
        if (msg != 0x272C)
        {
            CBattleEnemy::Message(sender, msg, a, b, c);
            return;
        }
        if (m_state != 0x2734 && m_state != 0x271B)
        {
            ChangeState(0x2736);
            m_x90 = 15;
            m_hitTimer = 1;
            return;
        }
    }
}

// 00448FA0: float `m_hover` above the ground; after a hit fall like a
// stone and bounce.
void CBattleFlyingEnemy::Fall()
{
    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
    m_groundY = world->GetGroundHeight(&m_pos);
    float ground = world->GetGroundHeight(&m_pos);
    bool settled = false;
    if (m_hitTimer == 0)
    {
        float height = ground - m_hover;
        if (height + 0.2f < m_pos.y)
        {
            m_vel.y = -0.35f;
            settled = true;
        }
        else if (m_pos.y < height - 0.2f)
        {
            m_vel.y = 0.35f;
            settled = true;
        }
    }
    else
    {
        m_vel.y = m_vel.y + 0.1f;
        if (world->TestPoint(m_pos) == 0)
        {
            settled = true;
        }
        else
        {
            while (world->TestPoint(m_pos) != 0)
                m_pos.y = m_pos.y - 1.0f;
            float old = m_vel.y;
            m_vel.y = -old;
            if (-old <= -0.6f)
                settled = true;
        }
    }
    if (!settled)
        m_vel.y = 0.0f;
    if (m_vel.y >= 2.0f)
        m_vel.y = 2.0f;
    if (m_vel.y <= -1.0f)
        m_vel.y = -1.0f;
    m_pos.y = m_vel.y + m_pos.y;
}

// ---------------------------------------------------------------------
// The monsters

// --- the wild boar (it digs in, then charges) ---

CBattleWildBoar::CBattleWildBoar()          // 004494A0
{
    m_reach = 15;
}

// 004494D0
void CBattleWildBoar::ChangeState(int state)
{
    switch (state)
    {
    case 0x2713:
        SetAnim(0x14, 8, 0);
        m_state = state;
        m_inAir = 1;
        m_vel.y = -1.7f;
        m_tick = 0;
        return;
    case 0x271E:
        ShowNotice("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xb9\xb0\xdd");             // 멧돼지돌격
        PlaySound("\xb8\xe4\xb5\xc5\xc1\xf6\xb6\xa5\xc6\xc4\xb1\xe2.wav");  // 멧돼지땅파기.wav
        SetAnim(0xC, 2, 1);
        m_state = state;
        m_tick = 0;
        return;
    case 0x271F:
        PlaySound("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xb9\xb0\xdd.wav");          // 멧돼지돌격.wav
        SetAnim(0x10, 4, 1);
        m_state = state;
        m_tick = 0;
        return;
    case 0x2735:
        SetAnim(8, 4, 1);
        m_state = state;
        m_tick = 0;
        return;
    case 0x2718:
        PlaySound("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xa5\xb9\xcc\xc1\xf6.wav");  // 멧돼지데미지.wav
        break;
    case 0x271B:
        PlaySound("\xb8\xe4\xb5\xc5\xc1\xf6\xc1\xd7\xc0\xbd.wav");          // 멧돼지죽음.wav
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    CBattleEnemy::ChangeState(state);
    m_state = state;
    m_tick = 0;
}

// 00449610
int CBattleWildBoar::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:                            // half of the time: dig in and charge
        if (rand() % 2 == 0)
        {
            ChangeState(0x271E);
            return 1;
        }
        ChangeState(0x2712);
        return 1;
    case 0x2735:                            // run up to charge
        if (Target() == 0)
        {
            ChangeState(10000);
            return 1;
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(1.2f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach + 0x17))
            ChangeState(0x271F);
        if (m_wallHits > 0x37)
        {
            m_gauge = 30.0f;
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x271E:                            // dig in, facing the target
        if (Target() == 0)
        {
            ChangeState(10000);
            return 1;
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_tick > 0x5F)
        {
            ChangeState(0x2735);
            return 1;
        }
        break;
    case 0x271F:                            // charge
        if (Target() == 0)
        {
            ChangeState(10000);
            return 1;
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(1.5f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 5))
            ChangeState(0x2713);
        if (m_wallHits > 0x37)
        {
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x2713:                            // the charge hits on the 6th tick
        if (Target() == 0)
        {
            ChangeState(10000);
            return 1;
        }
        Walk(1.5f);
        if (m_tick == 5)
        {
            if ((float)m_reach <= Distance2d(Target()->m_pos.x, Target()->m_pos.z))
                ShowWord(3, 0.0f, 0.0f, 0.0f);
            else
                Target()->Message(this, 0x2715, 2, 0, 0);
        }
        if (m_animDone != 0)
            ChangeState(0x2717);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

// 004498D0
void CBattleWildBoar::DrawIcon(CRC* rc, int x, int y, int flag)
{
    // written out (retail has no helper): each draw gets the sheets itself
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string("battleChar.act")),
                         g_sprMgr.GetSprite(std::string("battleChar.spr")), 0, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string("battleChar.act")),
                         g_sprMgr.GetSprite(std::string("battleChar.spr")), 0, 0, 1.0f, 0, 0xFFFFFFFF);
}

// --- the hedgehog (it winds up, then rolls) ---

CBattleHedgehog::CBattleHedgehog()          // 00449C00
{
    m_reach = 15;
}

// 00449C30
void CBattleHedgehog::ChangeState(int state)
{
    switch (state)
    {
    case 0x2713:
        SetAnim(0x10, 3, 0);
        m_state = state;
        m_inAir = 1;
        m_vel.y = -1.7f;
        m_tick = 0;
        return;
    case 0x2720:
        SetAnim(0xC, 8, 0);
        m_state = state;
        m_tick = 0;
        return;
    case 0x271F:
        ShowNotice("\xc8\xb8\xc0\xfc\xb5\xb9\xb0\xdd");                             // 회전돌격
        SetAnim(0x10, 4, 1);
        m_state = state;
        m_inAir = 1;
        m_vel.y = -1.0f;
        m_tick = 0;
        return;
    case 0x2718:
        PlaySound("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xb5\xa5\xb9\xcc\xc1\xf6.wav");  // 고슴도치데미지.wav
        break;
    case 0x271B:
        PlaySound("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xc1\xd7\xc0\xbd.wav");          // 고슴도치죽음.wav
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    CBattleEnemy::ChangeState(state);
    m_state = state;
    m_tick = 0;
}

// 00449D40
int CBattleHedgehog::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:
        if (rand() % 2 == 0)
        {
            ChangeState(0x2720);
            return 1;
        }
        ChangeState(0x2712);
        return 1;
    case 0x2720:                            // wind up, facing the target
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_tick > 0x4B)
        {
            ChangeState(0x271F);
            return 1;
        }
        break;
    case 0x271F:                            // roll at the target, hopping
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(1.5f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 4))
            ChangeState(0x2713);
        if (m_wallHits > 0x37)
            ChangeState(10000);
        if (m_inAir == 0)
        {
            m_inAir = 1;
            m_vel.y = -1.0f;
            return 1;
        }
        break;
    case 0x2713:
        Walk(1.5f);
        if (m_tick == 5)
        {
            if ((float)m_reach <= Distance2d(Target()->m_pos.x, Target()->m_pos.z))
                ShowWord(3, 0.0f, 0.0f, 0.0f);
            else
                Target()->Message(this, 0x2715, 2, 0, 0);
        }
        if (m_animDone != 0)
            ChangeState(0x2717);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

// 00449F10
void CBattleHedgehog::DrawIcon(CRC* rc, int x, int y, int flag)
{
    // written out (retail has no helper): each draw gets the sheets itself
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string("battleChar.act")),
                         g_sprMgr.GetSprite(std::string("battleChar.spr")), 1, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string("battleChar.act")),
                         g_sprMgr.GetSprite(std::string("battleChar.spr")), 1, 0, 1.0f, 0, 0xFFFFFFFF);
}

// --- the dragonfly (a flier with a longer reach; its sounds are the
// "뮤탈리스크" ones) ---

CBattleDragonFly::CBattleDragonFly()        // 0044A240
{
    m_reach = 20;
}

// 0044A270
void CBattleDragonFly::ChangeState(int state)
{
    switch (state)
    {
    case 0x2713:
        PlaySound("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xb0\xf8\xb0\xdd.wav");              // 뮤탈리스크공격.wav
        SetAnim(0xC, 4, 0);
        m_state = state;
        m_tick = 0;
        return;
    case 0x2712:
        PlaySound("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xc0\xcc\xb5\xbf.wav");              // 뮤탈리스크이동.wav
        break;
    case 0x2718:
        PlaySound("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xb5\xa5\xb9\xcc\xc1\xf6.wav");      // 뮤탈리스크데미지.wav
        break;
    case 0x271B:
        PlaySound("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xc1\xd7\xc0\xbd.wav");              // 뮤탈리스크죽음.wav
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    CBattleEnemy::ChangeState(state);
    m_state = state;
    m_tick = 0;
}

// 0044A320
int CBattleDragonFly::StateStep(int state)
{
    if (state != 0x2713)
        return CBattleEnemy::StateStep(state);
    if (Target() == 0)
    {
        ChangeState(10000);
        return 1;
    }
    if (m_tick == 0xC)
    {
        if ((float)m_reach <= Distance2d(Target()->m_pos.x, Target()->m_pos.z))
            ShowWord(3, 0.0f, 0.0f, 0.0f);
        else
            Target()->Message(this, 0x2715, 3, 0, 0);
    }
    if (m_animDone != 0)
        ChangeState(0x2717);
    return 1;
}

// 0044A3C0
void CBattleDragonFly::DrawIcon(CRC* rc, int x, int y, int flag)
{
    // written out (retail has no helper): each draw gets the sheets itself
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string("battleChar.act")),
                         g_sprMgr.GetSprite(std::string("battleChar.spr")), 2, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string("battleChar.act")),
                         g_sprMgr.GetSprite(std::string("battleChar.spr")), 2, 0, 1.0f, 0, 0xFFFFFFFF);
}

// 00448C00 (Create calls it, so it is not inline)
CBattle3dActor::CBattle3dActor()
{
}
