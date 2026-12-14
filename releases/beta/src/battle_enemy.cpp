// battle_enemy.cpp - the battle's enemies: CBattleEnemy (the base: it
// walks up to a party member, hits it and walks back), CBattle3dActor,
// CBattleFlyingEnemy and the three monsters of the demo: the wild boar, the
// hedgehog and the dragonfly. Code 00448260 (trial 00447BF0)-0044FF90 (trial 0044A4F0) of the 1999 trial.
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
IMPLEMENT_FACTORY_NAMED(CBattleSpider, "\xb5\xb6\xb0\xc5\xb9\xcc")             // 독거미 (Beta only)
IMPLEMENT_FACTORY_NAMED(CBattleSlime, "\xbd\xbd\xb6\xf3\xc0\xd3")              // 슬라임 (Beta only)
IMPLEMENT_FACTORY_NAMED(CBattleDragonFly, "\xc0\xe1\xc0\xda\xb8\xae")       // 잠자리, 00570730

// The world the battle runs in (the scene's context).
// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DB0 (trial 00433DA0)).

// The enemies' gauge icons: the Beta keeps them in the monster folder.
#define kMonsterSpr "\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.spr"      // 몬스터\battleChar.spr
#define kMonsterAct "\xb8\xf3\xbd\xba\xc5\xcd\\battleChar.act"      // 몬스터\battleChar.act

// ---------------------------------------------------------------------
// CBattleEnemy

CBattleEnemy::CBattleEnemy()                // 0044CC60 (trial 00447E70)
{
    m_reach = 15;
}

// 0044CC90 (trial 00447EA0): the animation of each state.
void CBattleEnemy::ChangeState(int state)
{
    switch (state)
    {
    case 0x273A:                            // Beta: blacked out (the colour's alpha only), then stands
        m_color = 0xFF000000;
        m_xCC = 0;
    case 10000:
        SetAnim(0, 3, 1);
        break;
    case 0x2712:
        SetAnim(8, 4, 1);
        m_home.Set(m_pos.x, 0.0f, m_pos.z);
        break;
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

// 0044CDB0 (trial 00447FA0), written from the Beta bytes: walk speeds from the enemy
// table entry, no target checks but the attack's, the hit as message 0x2714 with the
// entry's attack, a fade back from black (0x273A), and a burst whose sound comes first.
int CBattleEnemy::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:                            // the gauge is full: go for the target
        ChangeState(0x2712);
        return 1;
    case 0x273A:                            // Beta: blacked out, coming back
        m_gauge = 1.0f;
        if (m_color < 0xFFCCCCCC)
            m_color += 0x40404;
        if (m_tick > 64.0f)
        {
            m_color = 0xFFFFFFFF;
            m_xCC = 0x80000000;
            ChangeState(10000);
        }
        return 1;
    case 0x2712:                            // walk up to the target
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(m_slot->m_stats.m_speed * 0.007f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 4))
            ChangeState(0x2713);
        if (m_wallHits > 0x37)
        {
            m_gauge = 30.0f;
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x2736:                            // stunned: shuffle about
        if (m_tick % 3 == 0)
        {
            m_wanderX = (float)(rand() % 100 - 50);
            m_wanderZ = (float)(rand() % 100 - 50);
            m_wanderX = m_wanderX >= 0.0f ? m_wanderX + 50.0f : m_wanderX - 50.0f;
            m_wanderZ = m_wanderZ >= 0.0f ? m_wanderZ + 50.0f : m_wanderZ - 50.0f;
        }
        FaceTo(m_wanderX + m_pos.x, m_wanderZ + m_pos.z);
        Walk(m_slot->m_stats.m_speed * 0.005f);
        if (m_tick > 0x96)
        {
            m_gauge = 0.0f;
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x2717:                            // walk back to where it set out
        FaceTo(m_home.x, m_home.z);
        Walk(m_slot->m_stats.m_speed * 0.008f);
        if (m_tick > 0x32)
        {
            ChangeState(10000);
            FaceTo(Target()->m_pos.x, Target()->m_pos.z);
            m_gauge = 0.0f;
            return 1;
        }
        break;
    case 0x2713:                            // hit it on the 16th tick
        if (Target() == 0)
        {
            ChangeState(10000);
            return 1;
        }
        if (m_tick == 0x10)
        {
            if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < 8.0f)
                Target()->Message(this, 0x2714, m_slot->m_stats.m_attack, 0, 0);
            else
                ShowWord(3, 0.0f, 0.0f, 0.0f);          // out of reach: a miss
        }
        if (m_animDone != 0)
        {
            ChangeState(0x2717);
            return 1;
        }
        break;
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
            }
            else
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
        if (m_tick < 0x5A)
        {
            m_color = m_color - 0x1FF0000;
            m_scaleX = m_scaleX * 0.99f;
            m_scaleY = m_scaleY * 1.0023f;
            if (m_tick % 15 == 0)
            {
                if (rand() % 2)
                    PlayWave("\xc6\xf8\xb9\xdf" "1.wav");      // 폭발1.wav
                else
                    PlayWave("\xc6\xf8\xb9\xdf" "2.wav");      // 폭발2.wav
                for (int i = 5; i != 0; i--)
                {
                    int r0 = rand() % 10;
                    int r1 = rand() % 10;
                    int r2 = rand() % 10;
                    SpawnEffect(2, 0, (float)(r2 - 5), (float)(r1 - 5), (float)(r0 - 5), 0, 0, 0);
                }
                return 1;
            }
            break;
        }
        m_visible = 0;
        m_slot->m_actor = 0;                // Beta: gone from the enemy table
        m_slot = 0;
        ChangeState(0x2734);
        return 0;
    }
    }
    return 1;
}

// 0044D300 (trial 004484B0)
bool CBattleEnemy::Update()
{
    if (0 < m_x90)
    {
        m_x90--;
        return true;
    }
    if (0 < m_marker)
        m_marker--;
    m_gauge = m_gauge + 0.3f;
    if (m_gauge > 100.0f)      // retail fcomp [100.0] / test ah,0x41
        m_gauge = 100.0f;
    if (m_gauge == 100.0f && m_state == 10000)
    {
        // Beta: no target (the party is down) stands it again
        m_baseAction = (int)((CArcturusContext*)g_scene->Get3dContext())->RandomPartyMember();
        if (m_baseAction)
            ChangeState(0x271D);
        else
            ChangeState(10000);
        m_gauge = 0.0f;
    }
    Fall(1.0f);                         // Beta: 0044D3A1 pushes 1.0f
    Animate();
    Move();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// 0044D3D0 (trial 00448580), written from the Beta bytes: the battle's message codes are
// one lower than the trial's, and a landed blow sets off preset 5 on the target itself.
void CBattleEnemy::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (m_state == 0x271B || m_state == 0x2734)
        return;
    switch (msg)
    {
    case 0x2729:                            // stunned
        ChangeState(0x2736);
        m_x90 = 15;
        return;
    case 0x2714:                            // hit for `a`
        if (m_xD0 == 0)
        {
            m_marker = 5;
            m_x90 = 15;
            g_scene->Message(NULL, 8, 100, 0, 0);
            ShowNumber(a, 0, 0.0f, 0.0f, 0.0f);
            FaceTo(((CArcturusActor*)sender)->m_pos.x, ((CArcturusActor*)sender)->m_pos.z);
            int turn = rand() % 80;
            m_flip = -2.5f;
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_rot.y = (float)(turn - 40) + m_rot.y;
            ChangeState(0x2718);
            sender->Message(this, 0x2715, 0, 0, 0);
            m_slot->m_hp = m_slot->m_hp - a;
            if (m_slot->m_hp <= 0)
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
    case 0x2716:                            // its blow was countered
        m_x90 = 0x19;
        m_flip = -1.5f;
        Target()->SpawnPreset(5);
        PlayWave("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // 물리데미지1.wav
        ChangeState(0x2718);
        return;
    case 0x2715:                            // its blow landed
        m_x90 = 15;
        Target()->SpawnPreset(5);
        PlayWave("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // 물리데미지1.wav
        g_scene->Message(NULL, 7, 1, 7, 1);
        return;
    case 0x271E:
        SpawnPreset(a);
        return;
    case 0x2726:                            // full hit points again
        m_slot->m_hp = m_slot->m_maxHp;
        return;
    default:
        CBattleActor::Message(sender, msg, a, b, c);
        break;
    }
}

// The pick rectangle of a battle actor: the first layer of the picture it
// shows, on the screen (kind 5). The code is the same in trial 004487F0 (the
// enemies' Draw) and trial 004513F0 (the party's); both call this.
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

// trial 004487F0
void CBattleEnemy::Draw(CRC* rc, const CMatrix* view)
{
    if (m_visible == 0)
        return;
    CBattleActor::Draw(rc, view);
    AddBattlePick(this, rc, view);
}

// ---------------------------------------------------------------------
// CBattleFlyingEnemy (a flier hovers, and tumbles to the ground when hit)

CBattleFlyingEnemy::CBattleFlyingEnemy()    // 0044DB10 (trial 00448E90)
{
    m_inAir = 1;
    m_hitTimer = 0;
    m_hover = 15.5f;                        // Beta (0044DB10 stores 0x41780000); trial 15.0
}

// 0044DB50 (trial 00448ED0): the enemy's Update, with a tumble timer and a slower gauge.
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
        // Beta: no target (the party is down) hovers on
        m_baseAction = (int)((CArcturusContext*)g_scene->Get3dContext())->RandomPartyMember();
        if (m_baseAction)
            ChangeState(0x271D);
        else
            ChangeState(10000);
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

// 0044DD70 (trial 004490F0), written from the Beta bytes: the codes one lower, as in
// CBattleEnemy::Message.
void CBattleFlyingEnemy::Message(CActor* sender, int msg, int a, int b, int c)
{
    switch (msg)
    {
    case 0x2714:                            // hit for `a`: tumble
        if (m_state != 0x2734 && m_state != 0x271B)
        {
            m_hitTimer = 0x32;
            m_marker = 5;
            g_scene->Message(NULL, 8, 100, 0, 0);
            ShowNumber(a, 0, 0.0f, 0.0f, 0.0f);
            FaceTo(((CArcturusActor*)sender)->m_pos.x, ((CArcturusActor*)sender)->m_pos.z);
            int turn = rand() % 80;
            m_flip = -1.5f;
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_rot.y = (float)(turn - 40) + m_rot.y;
            ChangeState(0x2718);
            sender->Message(this, 0x2715, 0, 0, 0);
            m_x90 = 7;
            m_slot->m_hp = m_slot->m_hp - a;
            if (m_slot->m_hp <= 0)
            {
                m_slot->m_hp = 0;
                ChangeState(0x271B);
            }
        }
        return;
    case 0x2729:                            // stunned
        if (m_state != 0x2734 && m_state != 0x271B)
        {
            ChangeState(0x2736);
            m_x90 = 15;
            m_hitTimer = 1;
        }
        return;
    }
    CBattleEnemy::Message(sender, msg, a, b, c);
}

// 0044DC30 (trial 00448FA0), written from the Beta bytes: float `m_hover` above the
// ground; after a hit fall like a stone and bounce. The ground height is read once.
void CBattleFlyingEnemy::Fall()
{
    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
    float ground = m_groundY = world->GetGroundHeight(&m_pos);
    if (m_hitTimer != 0)
    {
        // tumbling after a hit: fall, and bounce off the ground
        m_vel.y = m_vel.y + 0.1f;
        if (world->TestPoint(m_pos))
        {
            while (world->TestPoint(m_pos))
                m_pos.y = m_pos.y - 1.0f;
            m_vel.y = -m_vel.y;
            if (m_vel.y > -0.6)
                m_vel.y = 0.0f;
        }
    }
    else
    {
        // hover `m_hover` above the ground
        float height = ground - m_hover;
        if (height + 0.2f < m_pos.y)
            m_vel.y = -0.35f;
        else if (m_pos.y < height - 0.2f)
            m_vel.y = 0.35f;
        else
            m_vel.y = 0.0f;
    }
    if (m_vel.y >= 2.0f)
        m_vel.y = 2.0f;
    if (m_vel.y <= -1.0f)
        m_vel.y = -1.0f;
    m_pos.y = m_vel.y + m_pos.y;
}

// ---------------------------------------------------------------------
// The monsters

// --- the wild boar (it digs in, then charges) ---

CBattleWildBoar::CBattleWildBoar()          // 0044E120 (trial 004494A0)
{
    m_reach = 15;
}

// 0044E150 (trial 004494D0), written from the Beta bytes: each state ends on its own,
// with a sound for the hurt, the death, digging in and the charge; no notice banner.
void CBattleWildBoar::ChangeState(int state)
{
    switch (state)
    {
    case 0x271B:
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xc1\xd7\xc0\xbd.wav");          // 멧돼지죽음.wav
        CBattleEnemy::ChangeState(state);
        break;
    case 0x2718:
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xa5\xb9\xcc\xc1\xf6.wav");  // 멧돼지데미지.wav
        CBattleEnemy::ChangeState(state);
        break;
    case 0x2713:
        SetAnim(0x14, 8, 0);
        m_state = state;
        m_inAir = 1;
        m_vel.y = -1.7f;
        m_tick = 0;
        return;
    case 0x271E:
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb6\xa5\xc6\xc4\xb1\xe2.wav");  // 멧돼지땅파기.wav
        SetAnim(0xC, 2, 1);
        break;
    case 0x271F:
        PlayWave("\xb8\xe4\xb5\xc5\xc1\xf6\xb5\xb9\xb0\xdd.wav");          // 멧돼지돌격.wav
        SetAnim(0x10, 4, 1);
        break;
    case 0x2735:
        SetAnim(8, 4, 1);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    m_state = state;
    m_tick = 0;
}

// 0044E280 (trial 00449610), written from the Beta bytes: no target checks; speeds and
// the hit from the enemy table entry, as in the hedgehog.
int CBattleWildBoar::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:                            // half of the time: dig in and charge
        if (rand() % 2)
        {
            ChangeState(0x2712);
            return 1;
        }
        ChangeState(0x271E);
        return 1;
    case 0x2735:                            // run up to charge
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(m_slot->m_stats.m_speed * 0.012f);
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
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_tick > 0x5F)
        {
            ChangeState(0x2735);
            return 1;
        }
        break;
    case 0x271F:                            // charge
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(m_slot->m_stats.m_speed * 0.015f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 5))
            ChangeState(0x2713);
        if (m_wallHits > 0x37)
            ChangeState(10000);
        break;
    case 0x2713:                            // the charge hits on the 6th tick
        Walk(m_slot->m_stats.m_speed * 0.015f);
        if (m_tick == 5)
        {
            if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)m_reach)
                Target()->Message(this, 0x2714, m_slot->m_stats.m_attack, 0, 0);
            else
                ShowWord(3, 0.0f, 0.0f, 0.0f);
        }
        if (m_animDone != 0)
            ChangeState(0x2717);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

// trial 004498D0
void CBattleWildBoar::DrawIcon(CRC* rc, int x, int y, int flag)
{
    // written out (retail has no helper): each draw gets the sheets itself
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 0, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 0, 0, 1.0f, 0, 0xFFFFFFFF);
}

// --- the hedgehog (it winds up, then rolls) ---

CBattleHedgehog::CBattleHedgehog()          // 0044E850 (trial 00449C00)
{
    m_reach = 15;
}

// 0044E880 (trial 00449C30), written from the Beta bytes: the cases share the
// m_state / m_tick tail, and there is no notice banner.
void CBattleHedgehog::ChangeState(int state)
{
    switch (state)
    {
    case 0x2718:
        PlayWave("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xb5\xa5\xb9\xcc\xc1\xf6.wav");  // 고슴도치데미지.wav
        CBattleEnemy::ChangeState(state);
        break;
    case 0x271B:
        PlayWave("\xb0\xed\xbd\xbf\xb5\xb5\xc4\xa1\xc1\xd7\xc0\xbd.wav");          // 고슴도치죽음.wav
        CBattleEnemy::ChangeState(state);
        break;
    case 0x2713:
        SetAnim(0x10, 3, 0);
        m_state = state;
        m_inAir = 1;
        m_vel.y = -1.7f;
        m_tick = 0;
        return;
    case 0x2720:                            // wind up
        SetAnim(0xC, 8, 0);
        break;
    case 0x271F:                            // roll, hopping
        SetAnim(0x10, 4, 1);
        m_state = state;
        m_inAir = 1;
        m_vel.y = -1.0f;
        m_tick = 0;
        return;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    m_state = state;
    m_tick = 0;
}

// 0044E9A0 (trial 00449D40), written from the Beta bytes: the walk speed and the hit
// come from the enemy table's entry, and the hit is message 0x2714.
int CBattleHedgehog::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:
        if (rand() % 2)
        {
            ChangeState(0x2712);
            return 1;
        }
        ChangeState(0x2720);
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
        Walk(m_slot->m_stats.m_speed * 0.015f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 4))
            ChangeState(0x2713);
        if (m_wallHits > 0x37)
            ChangeState(10000);
        if (m_inAir == 0)
        {
            m_inAir = 1;
            m_vel.y = -1.0f;
        }
        break;
    case 0x2713:
        Walk(m_slot->m_stats.m_speed * 0.015f);
        if (m_tick == 5)
        {
            if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)m_reach)
                Target()->Message(this, 0x2714, m_slot->m_stats.m_attack, 0, 0);
            else
                ShowWord(3, 0.0f, 0.0f, 0.0f);
        }
        if (m_animDone != 0)
            ChangeState(0x2717);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

// trial 00449F10
void CBattleHedgehog::DrawIcon(CRC* rc, int x, int y, int flag)
{
    // written out (retail has no helper): each draw gets the sheets itself
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 1, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 1, 0, 1.0f, 0, 0xFFFFFFFF);
}

// --- the dragonfly (a flier with a longer reach; its sounds are the
// "뮤탈리스크" ones) ---

// ---------------------------------------------------------------------
// CBattleSpider (Beta only; written from the Beta bytes)

CBattleSpider::CBattleSpider()              // 0044EEE0
{
    m_reach = 0x12;
}

// 0044EF10: 0x2738 jumps, 0x2737 winds up.
void CBattleSpider::ChangeState(int state)
{
    switch (state)
    {
    case 0x2738:                            // the jump
        SetAnim(0x10, 3, 0);
        m_inAir = 1;
        m_vel.y = -1.2f;
        break;
    case 0x2737:                            // wind up
        SetAnim(0xC, 1, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    m_state = state;
    m_tick = 0;
}

// 0044EF80
int CBattleSpider::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:
        ChangeState(0x2712);
        return 1;
    case 0x2712:                            // walk up to the target
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(m_slot->m_stats.m_speed * 0.007f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 4))
            ChangeState(0x2737);
        if (m_wallHits > 0x37)
        {
            m_gauge = 30.0f;
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x2738:                            // the jump hits on the 6th tick
        Walk(m_slot->m_stats.m_speed * 0.015f);
        if (m_tick == 5)
        {
            if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)m_reach)
                Target()->Message(this, 0x2714, m_slot->m_stats.m_attack, 0, 0);
            else
                ShowWord(3, 0.0f, 0.0f, 0.0f);
        }
        if (m_tick > 0x16 || m_inAir == 0)
        {
            ChangeState(0x2717);
            return 1;
        }
        break;
    case 0x2737:
        if (m_animDone != 0)
            ChangeState(0x2738);
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

// 0044F160
void CBattleSpider::DrawIcon(CRC* rc, int x, int y, int flag)
{
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 3, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 3, 0, 1.0f, 0, 0xFFFFFFFF);
}

// ---------------------------------------------------------------------
// CBattleSlime (Beta only; written from the Beta bytes)

CBattleSlime::CBattleSlime()                // 0044F490
{
    m_reach = 0x10;
}

// 0044F4C0: 0x273B splits, 0x2713 hops at the target.
void CBattleSlime::ChangeState(int state)
{
    switch (state)
    {
    case 0x273B:                            // splitting
        SetAnim(0xC, 6, 0);
        break;
    case 0x2713:
        SetAnim(0x10, 3, 0);
        m_inAir = 1;
        m_vel.y = -1.7f;
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    m_state = state;
    m_tick = 0;
}

// 0044F530
int CBattleSlime::StateStep(int state)
{
    switch (state)
    {
    case 0x271D:
        ChangeState(0x2712);
        return 1;
    case 0x2712:                            // walk up to the target
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(m_slot->m_stats.m_speed * 0.007f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)(m_reach - 4))
            ChangeState(0x2713);
        if (m_wallHits > 0x37)
        {
            m_gauge = 30.0f;
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x2713:                            // the hop hits on the 6th tick
        Walk(m_slot->m_stats.m_speed * 0.015f);
        if (m_tick == 5)
        {
            if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)m_reach)
                Target()->Message(this, 0x2714, m_slot->m_stats.m_attack, 0, 0);
            else
                ShowWord(3, 0.0f, 0.0f, 0.0f);
        }
        if (m_tick > 0x19)
        {
            ChangeState(0x2717);
            return 1;
        }
        break;
    case 0x273B:                            // split: slide back, then a copy appears beside it
        if (GetWorld()->m_foes.size() >= 6)
        {
            ChangeState(0x2718);
            return 1;
        }
        m_flip = m_flip * 0.76923078f;
        Walk(m_flip);
        if (m_animDone != 0 && GetWorld()->m_foes.size() < 6)
        {
            ChangeState(10000);
            CBattleEnemy* clone = GetWorld()->MakeCloneEnemy(this);
            if (clone)
            {
                clone->m_pos.x = sin(m_rot.y * 0.017453288f) * 7.0 + clone->m_pos.x;
                clone->m_pos.z = clone->m_pos.z - cos(m_rot.y * 0.017453288f) * 7.0;
            }
        }
        break;
    default:
        return CBattleEnemy::StateStep(state);
    }
    return 1;
}

// 0044F7B0: a hit splits the slime while fewer than six enemies are up.
void CBattleSlime::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (m_state == 0x271B || m_state == 0x2734)
        return;
    if (msg != 0x2714)
    {
        CBattleEnemy::Message(sender, msg, a, b, c);
        return;
    }
    if (m_xD0 != 0)
        return;
    m_marker = 5;
    m_x90 = 15;
    g_scene->Message(NULL, 8, 100, 0, 0);
    ShowNumber(a, 0, 0.0f, 0.0f, 0.0f);
    FaceTo(((CArcturusActor*)sender)->m_pos.x, ((CArcturusActor*)sender)->m_pos.z);
    int turn = rand() % 80;
    m_flip = -2.5f;
    m_vel.y = -1.5f;
    m_inAir = 1;
    m_rot.y = (float)(turn - 40) + m_rot.y;
    if (GetWorld()->m_foes.size() < 6)
        ChangeState(0x273B);
    else
        ChangeState(0x2718);
    sender->Message(this, 0x2715, 0, 0, 0);
    m_slot->m_hp = m_slot->m_hp - a;
    if (m_slot->m_hp <= 0)
    {
        m_slot->m_hp = 0;
        ChangeState(0x271B);
    }
    m_gauge = m_gauge - 20.0f;
    if (m_gauge < 0.0f)
        m_gauge = 0.0f;
}

// 0044F930
void CBattleSlime::DrawIcon(CRC* rc, int x, int y, int flag)
{
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 4, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 4, 0, 1.0f, 0, 0xFFFFFFFF);
}

CBattleDragonFly::CBattleDragonFly()        // 0044FC60 (trial 0044A240)
{
    m_reach = 20;
}

// 0044FC90 (trial 0044A270), written from the Beta bytes: no sound for walking up.
void CBattleDragonFly::ChangeState(int state)
{
    switch (state)
    {
    case 0x271B:
        PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xc1\xd7\xc0\xbd.wav");          // 뮤탈리스크죽음.wav
        CBattleEnemy::ChangeState(0x271B);
        break;
    case 0x2718:
        PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xb5\xa5\xb9\xcc\xc1\xf6.wav");  // 뮤탈리스크데미지.wav
        CBattleEnemy::ChangeState(0x2718);
        break;
    case 0x2713:
        PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xb0\xf8\xb0\xdd.wav");  // 뮤탈리스크공격.wav
        SetAnim(0xC, 4, 0);
        break;
    default:
        CBattleEnemy::ChangeState(state);
        return;
    }
    m_state = state;
    m_tick = 0;
}

// 0044FD30 (trial 0044A320), written from the Beta bytes: the walk-up buzzes every
// tenth tick; the hit takes the enemy table's value, as message 0x2714.
int CBattleDragonFly::StateStep(int state)
{
    switch (state)
    {
    case 0x2713:
        if (m_tick == 0xC)
        {
            if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) < (float)m_reach)
                Target()->Message(this, 0x2714, m_slot->m_stats.m_attack, 0, 0);
            else
                ShowWord(3, 0.0f, 0.0f, 0.0f);
        }
        if (m_animDone != 0)
            ChangeState(0x2717);
        return 1;
    case 0x2712:
        if (m_tick % 10 == 0)
            PlayWave("\xb9\xc2\xc5\xbb\xb8\xae\xbd\xba\xc5\xa9\xc0\xcc\xb5\xbf.wav");  // 뮤탈리스크이동.wav
        return CBattleEnemy::StateStep(0x2712);
    }
    return CBattleEnemy::StateStep(state);
}

// trial 0044A3C0
void CBattleDragonFly::DrawIcon(CRC* rc, int x, int y, int flag)
{
    // written out (retail has no helper): each draw gets the sheets itself
    if (flag != 0)
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 2, 0, 1.5f, 0, 0xFFFF0000);
    else
        rc->DrawActFrame(x, y, g_sprMgr.GetAct(std::string(kMonsterAct)),
                         g_sprMgr.GetSprite(std::string(kMonsterSpr)), 2, 0, 1.0f, 0, 0xFFFFFFFF);
}

// 0044D8A0 (trial 00448C00) (Create calls it, so it is not inline)
CBattle3dActor::CBattle3dActor()
{
}
