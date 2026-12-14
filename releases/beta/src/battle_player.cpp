// battle_player.cpp - the party members in the battle: CBattlePlayer (the
// base: walks up to a foe, hits it, walks back; falls and gets up when hit
// hard; counters), and the three characters, CBattleSiz (a wand and three
// kinds of magic), CBattleMaria (a wooden sword and a dirt-throwing move)
// and CBattleElluard (a whip that hits every foe in reach). Code
// 004531E0 (trial 00450880)-00456EC0 (trial 004541D0) of the 1999 trial.
//
// States (message codes of the battle, as in battle_enemy.cpp), besides the
// enemies': 0x2721 runs to a place, 0x2723 is thrown up by a hard hit, 0x2725
// falls, 0x2724 bounces, 0x2726 lies, 0x2727 gets up, 0x2728 stands up, 0x272E
// waits to counter, 0x272F counters. Siz: 0x2730/0x2731 gather magic, 0x2732/
// 0x2733 cast it. Maria: 0x2729-0x272C the dirt move, 0x272D picks it.

#include "Common.h"
#include "BattleActors.h"
#include "ArcturusContext.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "GameData.h"
#include "ActRes.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "RC.h"
#include "Frame3d.h"
#include "window.h"
#include <math.h>
#include <stdlib.h>

IMPLEMENT_FACTORY_NAMED(CBattlePlayer, "battleplayer")      // 005710D0
IMPLEMENT_FACTORY_NAMED(CBattleSiz, "battlesizz")           // 00570FD8
IMPLEMENT_FACTORY_NAMED(CBattleMaria, "battlemaria")        // 00570EE0
IMPLEMENT_FACTORY_NAMED(CBattleElluard, "battleelluard")    // 00570DE8

#define DEG_TO_RAD 0.017453289f               // 00483490; a literal (see BUILD.md)

// The world is CArcturusActor::GetWorld (00433DB0 (trial 00433DA0)) where retail calls it,
// g_scene->m_context read in place elsewhere (no static helper in retail).

// The pick rectangle is the same in the enemies' Draw and the party's.
void CBattlePlayer::Draw(CRC* rc, const CMatrix* view)      // trial 004513F0
{
    if (m_visible != 0)
    {
        CBattleActor::Draw(rc, view);
        AddBattlePick(this, rc, view);
    }
}

// ---------------------------------------------------------------------
// CBattlePlayer

CBattlePlayer::CBattlePlayer()              // 00453440 (trial 00450AE0)
{
    m_xE0 = 0;
    m_flashHp = 0;
    m_flashBp = 0;
    m_xE4 = 0;
    m_auto = 0;
    m_reach = 20;
}

// trial 00450B30: the gauge fills (0.35 a tick). When it is full and the member
// stands, the frame is asked for a command (or, when the computer plays the
// member, a foe is picked at random).
bool CBattlePlayer::Update()
{
    if (0 < m_x90)
    {
        m_x90--;
        return true;
    }
    if (0 < m_marker)
        m_marker--;
    if (0 < m_flashHp)
        m_flashHp--;
    if (0 < m_flashBp)
        m_flashBp--;
    if (100 < m_char->m_special)
        m_char->m_special = 100;
    m_gauge = m_gauge + 0.35f;
    if (m_gauge > 100.0f)      // retail fcomp [100.0] / test ah,0x41
        m_gauge = 100.0f;
    // the gauge is full: as in CBattleEnemy::Update, the ready branch comes
    // first and the frame is read inside it (retail mov edi,[g_scene] there)
    if (m_gauge == 100.0f && m_state == 10000)
    {
        // one return for both arms: retail saves ebx/edi before the m_auto
        // test and repeats the epilogue in each arm
        if (m_auto == 0)
            g_scene->Message(this, 2, m_index, 0, 0);
        else
        {
            CArcturusFrame* frame = (CArcturusFrame*)g_scene;
            frame->BuildTargets(0);
            if (frame->m_targetCount != 0)
            {
                int pick = Rand(frame->m_targetCount);
                frame->m_targetCursor = pick;
                Message(NULL, 10000, (int)frame->m_targets[pick], 0, 0);
                g_scene->Message(this, 5, 0, 0, 0);
            }
        }
        return true;
    }
    Fall(1.0f);                         // Beta: the gravity argument (value a guess, as CBattleEnemy::Update)
    Animate();
    Move();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// trial 00450C90: the animation of each state (action, ticks a frame, end rule).
void CBattlePlayer::ChangeState(int state)
{
    switch (state)
    {
    case 0x2713:
        SetAnim(8, 4, 0);
        break;
    case 10000:
        SetAnim(0, 6, 1);
        break;
    case 0x2712:
        SetAnim(4, 3, 1);
        m_home.Set(m_pos.x, 0.0f, m_pos.z);
        PlayWave("\xb4\xde\xb8\xae\xb1\xe2.wav" /* 달리기.wav */);
        m_state = state;
        m_tick = 0;
        return;
    case 0x2721:
        SetAnim(4, 3, 1);
        break;
    case 0x272E:
        SetAnim(0, 6, 0);
        break;
    case 0x272F:
        ShowWord(7, 0.0f, 0.0f, 0.0f);
        SetAnim(0xC, 6, 0);
        break;
    case 0x2717:
        SetAnim(4, 3, 1);
        PlayWave("\xb4\xde\xb8\xae\xb1\xe2.wav" /* 달리기.wav */);
        m_state = state;
        m_tick = 0;
        return;
    case 0x2718:
        if (m_state == 0x2713)
            m_state = 10000;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(0x10, 4, 0);
        break;
    case 0x2723:
        PlayWave("\xbd\xba\xc5\xcf.wav" /* 스턴.wav */);
        SetAnim(0x14, 3, 0);
        m_flip = m_flip * 0.6f;
        m_state = state;
        m_vel.y = -2.0f;
        m_inAir = 1;
        m_tick = 0;
        return;
    case 0x2724:
        SetAnim(0x1C, 3, 0);
        m_flip = m_flip * 0.5f;
        m_state = state;
        m_vel.y = -1.0f;
        m_inAir = 1;
        m_tick = 0;
        return;
    case 0x2725:
        SetAnim(0x18, 3, 0);
        break;
    case 0x2727:
        SetAnim(0x24, 5, 0);
        break;
    case 0x2728:
        SetAnim(0x28, 8, 1);
        break;
    case 0x271B:
    case 0x2726:
        SetAnim(0x20, 3, 0);
        break;
    }
    m_state = state;
    m_tick = 0;
}

// trial 00450EB0
int CBattlePlayer::StateStep(int state)
{
    switch (state)
    {
    case 10000:                             // stands: hit whatever steps up to it
        if (m_tick % 5 == 0)
        {
            std::list<CActor*>& foes = GetWorld()->m_foes;   // call 00433DB0 (trial 00433DA0)
            for (std::list<CActor*>::iterator it = foes.begin(); it != foes.end(); ++it)
            {
                CArcturusActor* foe = (CArcturusActor*)*it;
                if (Distance3d(foe->m_pos.x, foe->m_pos.y, foe->m_pos.z) < (float)(m_reach - 3)
                    && (foe->m_state == 0x2718 || foe->m_state == 10000 || foe->m_state == 0x2736))
                {
                    m_baseAction = (int)foe;
                    m_xE4 = 1;
                    m_xE8 = 2;
                    m_gauge = 0.0f;
                    ChangeState(0x2713);
                }
            }
        }
        if (Target() != 0)
        {
            FaceTo(Target()->m_pos.x, Target()->m_pos.z);
            return 1;
        }
        break;
    case 0x2712:                            // walk up to the foe
    {
        if (Target()->m_state == 0x2734)
        {
            ChangeState(10000);
            return 1;
        }
        if (m_wallHits > 0x37)
        {
            m_gauge = 30.0f;
            ChangeState(10000);
            return 1;
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(0.7f);
        CArcturusActor* foe = Target();
        if (Distance3d(foe->m_pos.x, foe->m_pos.y, foe->m_pos.z) < (float)(m_reach - 5))
            ChangeState(0x2713);
        if (m_tick > 0xE6)
        {
            foe = Target();
            if ((float)m_reach <= Distance3d(foe->m_pos.x, foe->m_pos.y, foe->m_pos.z))
            {
                ChangeState(10000);
                return 1;
            }
            ChangeState(0x2713);
        }
        break;
    }
    case 0x2721:                            // run to the place it was told (message 0x2720)
        FaceTo((float)m_destX, (float)m_destZ);
        Walk(0.7f);
        if (Distance2d((float)m_destX, (float)m_destZ) < 2.0f)
        {
            ChangeState(10000);
            return 1;
        }
        if (m_wallHits > 0x37)
        {
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x272E:                            // wait to counter: face the nearest foe
    case 0x272F:                            // counter
    {
        float nearest = 100.0f;
        std::list<CActor*>& foes = GetWorld()->m_foes;       // call 00433DB0 (trial 00433DA0)
        for (std::list<CActor*>::iterator it = foes.begin(); it != foes.end(); ++it)
        {
            CArcturusActor* foe = (CArcturusActor*)*it;
            float d = Distance3d(foe->m_pos.x, foe->m_pos.y, foe->m_pos.z);
            if (d < nearest)
            {
                nearest = d;
                m_baseAction = (int)foe;
            }
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_gauge == 100.0f)
            ChangeState(10000);
        if (m_state != 0x272F)
            return 1;
        Walk(-0.2f);
        if (m_tick > 0xF)
        {
            ChangeState(10000);
            return 1;
        }
        break;
    }
    case 0x2718:                            // hurt: slide back, and maybe be thrown up
        m_flip = m_flip * 0.95238101f;
        Walk(m_flip);
        if (m_tick == 1
            && (m_savedState == 0x2718 || m_savedState == 0x2723 || rand() % 5 == 0))
        {
            m_gauge = 0.0f;
            ChangeState(0x2723);
            m_inAir = 1;
        }
        if (m_tick > 0x14)
        {
            ChangeState(m_savedState);
            m_tick = m_savedTick;
            return 1;
        }
        break;
    case 0x2717:                            // walk back
        if (Distance2d(m_home.x, m_home.z) >= 1.0f)
        {
            FaceTo(m_home.x, m_home.z);
            Walk(0.8f);
            if (m_tick < 0x24)
                return 1;
        }
        ChangeState(10000);
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        m_gauge = 0.0f;
        return 1;
    case 0x2723:                            // thrown up, then down
        if (m_vel.y >= 0.0f)
            ChangeState(0x2725);
        Walk(m_flip);
        return 1;
    case 0x2725:
        if (m_inAir == 0)
            ChangeState(0x2724);
        Walk(m_flip);
        return 1;
    case 0x2724:
        if (m_inAir == 0)
            ChangeState(0x2726);
        Walk(m_flip);
        return 1;
    case 0x2726:                            // lies for 51 ticks
        if (m_tick > 0x32)
        {
            ChangeState(0x2727);
            return 1;
        }
        break;
    case 0x2727:
        if (m_tick > 0xF)
        {
            ChangeState(0x2728);
            return 1;
        }
        break;
    case 0x2728:
        if (m_tick > 0x5F)
        {
            ChangeState(10000);
            return 1;
        }
        break;
    case 0x271B:
        if (m_tick == 10)
        {
            ChangeState(0x2734);
            return 0;
        }
        break;
    }
    return 1;
}

// 00454300 (trial 00451570)
void CBattlePlayer::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (m_state == 0x271B || m_state == 0x2734)
        return;
    switch (msg)
    {
    case 10000:                             // go and hit the foe `a`
        m_baseAction = a;
        m_gauge = 0.0f;
        m_tick = 0;
        m_xE4 = 0;
        m_xE8 = 0;
        if (m_char->m_special == 100)
            ChangeState(0x2712);
        else
            ChangeState(0x2712);
        return;
    case 0x2715:                            // hit for `a`
        if (m_xD0 == 0)
        {
            if (m_state == 0x272E)          // waiting to counter: the blow is answered
            {
                m_baseAction = (int)sender;
                FaceTo(((CArcturusActor*)sender)->m_pos.x, ((CArcturusActor*)sender)->m_pos.z);
                int r = rand();
                m_inAir = 1;
                m_x90 = 10;
                m_flip = -0.5f;
                m_vel.y = -0.5f;
                m_gauge = 0.0f;
                m_rot.y = (float)(r % 80 - 40) + m_rot.y;
                m_char->m_special = m_char->m_special + 20;
                ChangeState(0x272F);
                sender->Message(this, 0x2717, 0, 0, 0);
                return;
            }
            m_marker = 5;
            m_x90 = 15;
            ShowNumber(a, 1, 0.0f, 0.0f, 0.0f);
            FaceTo(((CArcturusActor*)sender)->m_pos.x, ((CArcturusActor*)sender)->m_pos.z);
            int r = rand();
            m_flip = -2.5f;
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_rot.y = (float)(r % 80 - 40) + m_rot.y;
            ChangeState(0x2718);
            sender->Message(this, 0x2716, 0, 0, 0);
            // The skill points take the blow first; hit points only when none are left.
            if (m_char->m_bp == 0)
            {
                m_char->m_hp = m_char->m_hp - a;
                if (m_char->m_hp < 1)
                {
                    m_char->m_hp = 0;
                    ChangeState(0x271B);
                }
            }
            m_char->m_bp = m_char->m_bp - a;
            if (m_char->m_bp < 1)
                m_char->m_bp = 0;
            m_flashBp = 0;
            m_flashHp = 0;
            m_char->m_special = m_char->m_special + 30;
            return;
        }
        break;
    case 0x2716:                            // its blow landed: show the word for it
    {
        m_x90 = 15;
        int word = 0;
        if (m_xE8 == 1)
            word = 5;
        else if (m_xE8 == 2)
            word = 8;
        if (word != 0)
            ShowWord(word, 0.0f, 0.0f, 0.0f);
        g_scene->Message(NULL, 7, 1, 7, 0);
        return;
    }
    case 0x271F:
        SpawnPreset(a);
        return;
    case 0x2720:                            // run to (a, b)
        m_destX = a;
        m_gauge = 0.0f;
        m_tick = 0;
        m_destZ = b;
        ChangeState(0x2721);
        return;
    case 0x2722:                            // remember (a, b) as the place to appear at
        m_destX = a;
        m_destZ = b;
        return;
    case 0x2723:                            // appear at it (the end of a teleport)
        PlayWave("\xc5\xda\xb7\xb9\xc6\xf7\xc6\xae\xc8\xc4.wav" /* 텔레포트후.wav */);
        m_pos.x = (float)m_destX;
        m_pos.z = (float)m_destZ;
        m_groundY = ((CArcturusContext*)g_scene->Get3dContext())->GetGroundHeight(&m_pos);
        m_pos.y = m_groundY;
        return;
    case 0x2725:                            // skill points full again
        m_char->m_bp = m_char->m_maxBp;
        m_flashBp = 100;
        return;
    case 0x2726:
        m_gauge = 30.0f;
        m_tick = 0;
        ChangeState(0x272E);
        return;
    case 0x2729:                            // hit points full again
        m_char->m_hp = m_char->m_maxHp;
        m_flashHp = 100;
        return;
    case 0x272B:                            // `a` skill points more
        m_char->m_bp = m_char->m_bp + a;
        if (m_char->m_maxBp < m_char->m_bp)
        {
            m_char->m_bp = m_char->m_maxBp;
            m_flashBp = 100;
            return;
        }
        break;
    default:
        CBattleActor::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// What the three characters share

// ---------------------------------------------------------------------
// CBattleSiz

// trial 004522E0
bool CBattleSiz::Update()
{
    if (rand() % 210 == 0)
    {
        // a magic point of each of the three kinds comes back now and then;
        // written out in each Update (retail re-reads m_char per statement,
        // no helper)
        m_char->m_mp[0][0]++;
        if (m_char->m_mp[0][0] > m_char->m_mp[0][1])
            m_char->m_mp[0][0] = m_char->m_mp[0][1];
        m_char->m_mp[1][0]++;
        if (m_char->m_mp[1][0] > m_char->m_mp[1][1])
            m_char->m_mp[1][0] = m_char->m_mp[1][1];
        m_char->m_mp[2][0]++;
        if (m_char->m_mp[2][0] > m_char->m_mp[2][1])
            m_char->m_mp[2][0] = m_char->m_mp[2][1];
    }
    return CBattlePlayer::Update();
}

// trial 00451BE0: the sheet for each state (the plain wand, the one that gathers
// magic and the one that casts).
void CBattleSiz::ChangeState(int state)
{
    switch (state)
    {
    case 10000:
        m_act = g_sprMgr.GetAct(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc.act")); /* sizz지팡이.act */
        m_spr = g_sprMgr.GetSprite(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc.spr")); /* sizz지팡이.spr */
        SetAnim(0, 6, 1);
        m_tick = 0;
        m_state = state;
        return;
    case 0x2713:
        m_act = g_sprMgr.GetAct(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc.act")); /* sizz지팡이.act */
        m_spr = g_sprMgr.GetSprite(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc.spr")); /* sizz지팡이.spr */
        SetAnim(8, 4, 0);
        PlayWave("\xbf\xcf\xb5\xe5\xc8\xd6\xb5\xce\xb8\xa3\xb1\xe2.wav" /* 완드휘두르기.wav */);
        m_tick = 0;
        m_state = state;
        return;
    case 0x2730:
    case 0x2731:
        m_act = g_sprMgr.GetAct(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc-\xb8\xb6\xb9\xfd\xc1\xd8\xba\xf1.act")); /* sizz지팡이-마법준비.act */
        m_spr = g_sprMgr.GetSprite(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc-\xb8\xb6\xb9\xfd\xc1\xd8\xba\xf1.spr")); /* sizz지팡이-마법준비.spr */
        SetAnim(0, 0xF, 0);
        m_tick = 0;
        m_state = state;
        return;
    case 0x2732:
    case 0x2733:
        m_act = g_sprMgr.GetAct(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc-\xb8\xb6\xb9\xfd\xbb\xe7\xbf\xeb.act")); /* sizz지팡이-마법사용.act */
        m_spr = g_sprMgr.GetSprite(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc-\xb8\xb6\xb9\xfd\xbb\xe7\xbf\xeb.spr")); /* sizz지팡이-마법사용.spr */
        PlayWave("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac.wav" /* 마법시연.wav */);
        SetAnim(0, 0xF, 0);
        m_tick = 0;
        m_state = state;
        return;
    default:
        m_act = g_sprMgr.GetAct(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc.act")); /* sizz지팡이.act */
        m_spr = g_sprMgr.GetSprite(std::string("sizz\xc1\xf6\xc6\xce\xc0\xcc.spr")); /* sizz지팡이.spr */
        CBattlePlayer::ChangeState(state);
        return;
    }
}

// trial 00452360
int CBattleSiz::StateStep(int state)
{
    switch (state)
    {
    case 0x2713:
        {
            CArcturusActor* target = Target();
            if (target->m_state == 0x2734)
            {
                ChangeState(10000);
                return 1;
            }
            FaceTo(target->m_pos.x, target->m_pos.z);
            if (m_tick == 0x11)
            {
                target = Target();
                if ((float)m_reach <= Distance3d(target->m_pos.x, target->m_pos.y, target->m_pos.z))
                {
                    m_xE4 = 1;
                    ShowWord(4, 0.0f, 0.0f, 0.0f);          // a miss
                }
                else
                {
                    // the damage: a special move at 100 doubles it and is used up (retail has
                    // the Message call in each arm; VC6 merges the common end)
                    if (m_char->m_special == 100)
                    {
                        m_char->m_special = 0;
                        m_xE8 = 1;
                        int damage = rand() % 5 + 10;
                        Target()->Message(this, 0x2715, damage, 0, 0);
                    }
                    else
                    {
                        int damage = rand() % 3 + 5;
                        Target()->Message(this, 0x2715, damage, 0, 0);
                    }
                    Target()->Message(this, 0x271F, 4, 0, 0);
                    PlayWave("\xbf\xcf\xb5\xe5\xb0\xf8\xb0\xdd.wav" /* 완드공격.wav */);
                }
                {
                    CArcturusView* view = (CArcturusView*)g_scene->m_view;
                    int angle = (int)(m_rot.y - view->m_cur.yaw);
                    if (angle >= 360)                   // unsigned divisions below (retail mul)
                        angle = angle - (angle / 360U) * 360;
                    if (angle < 0)
                        angle = angle + ((359 - angle) / 360U) * 360;
                    int offX;
                    int offY;
                    if (angle < 90)
                    {
                        offX = 25;
                        offY = 0;
                    }
                    else if (angle < 180)
                    {
                        offX = 30;
                        offY = -70;
                    }
                    else if (angle < 270)
                    {
                        offX = -30;
                        offY = -70;
                    }
                    else
                    {
                        offX = -25;
                        offY = 0;
                    }
                    CActor* swing = SpawnEffect(angle < 180 ? 4 : 3, 2, (float)offX, 0.0f, (float)offY, offX, offY, 0);
                    swing->Message(NULL, 0x2719, 3, 0xF, 0);
                    swing->Message(NULL, 0x271A, 0, 0, 0);
                }
            }
            if (m_animDone == 0)
                return 1;
            if (m_xE4 == 0)
            {
                ChangeState(0x2717);
                return 1;
            }
            ChangeState(10000);
            return 1;
        }
    case 0x2730:                            // gathering a spell
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_animDone != 0)
            ChangeState(0x2732);
        {
            for (int i = 2; i != 0; i--)
            {
                CBattleEffect* spark = (CBattleEffect*)SpawnEffect(0x17, 0x38, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                float azimuth = (float)(rand() % 360);
                float elevation = (float)(rand() % 181 - 90);
                float radius = (float)(rand() % 50) * 0.01f + 10.0f;
                float lift = elevation * DEG_TO_RAD;
                float flat = radius * (float)cos(lift);
                float turn = azimuth * DEG_TO_RAD;
                spark->m_pos.x = (float)(sin(turn) * flat + spark->m_anchor.x);
                spark->m_pos.y = (float)(spark->m_anchor.y + radius * sin(lift));
                spark->m_pos.z = (float)(cos(turn) * flat + spark->m_anchor.z);
                int size = rand() % 9 + 8;
                spark->m_halfH = size;
                spark->m_halfW = size;
            }
        }
        return 1;
    case 0x2732:                            // casting at a foe: the first magic points
    {
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_tick == 3)
        {
            if (m_char->m_mp[0][0] == 0)
            {
                ChangeState(10000);
                m_gauge = 0.0f;
                return 1;
            }
            int preset;
            switch (m_xE0)
            {
            case 0:
                preset = 0x1D;
                break;
            case 1:
                preset = 0x1B;
                break;
            case 2:
                preset = 0x19;
                break;
            case 3:
            {
                // A magic circle on the ground at the place that was chosen.
                CVector at((float)m_destX, 0.0f, (float)m_destZ);
                // the m_context member, not Get3dContext(): 682 -> 667 diffs here
                float ground = ((CArcturusContext*)g_scene->m_context)->GetGroundHeight(&at);
                CBattleEffect* circle = (CBattleEffect*)SpawnEffect(0x1D, 0x36, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                circle->m_pos.x = (float)m_destX;
                circle->m_pos.y = ground;
                circle->m_halfW = 0x100;
                circle->m_halfH = 0x100;
                circle->m_pos.z = (float)m_destZ;
                m_gauge = 0.0f;
                m_char->m_mp[0][0] = m_char->m_mp[0][0] - 15;
                if (m_char->m_mp[0][0] < 0)
                    m_char->m_mp[0][0] = 0;
                preset = 0;
                break;
            }
            default:
                preset = 0;
                break;
            }
            if (preset != 0)
            {
                SpawnPreset(preset);
                m_gauge = 0.0f;
                m_char->m_mp[0][0] = m_char->m_mp[0][0] - 10;
                if (m_char->m_mp[0][0] < 0)
                    m_char->m_mp[0][0] = 0;
            }
        }
        break;
    }
    case 0x2731:                            // gathering a spell for an ally
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_animDone != 0)
            ChangeState(0x2733);
        {
            for (int i = 2; i != 0; i--)
            {
                CBattleEffect* spark = (CBattleEffect*)SpawnEffect(0x19, 0x38, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                float azimuth = (float)(rand() % 360);
                float elevation = (float)(rand() % 181 - 90);
                float radius = (float)(rand() % 50) * 0.01f + 10.0f;
                float lift = elevation * DEG_TO_RAD;
                float flat = radius * (float)cos(lift);
                float turn = azimuth * DEG_TO_RAD;
                spark->m_pos.x = (float)(sin(turn) * flat + spark->m_anchor.x);
                spark->m_pos.y = (float)(spark->m_anchor.y + radius * sin(lift));
                spark->m_pos.z = (float)(cos(turn) * flat + spark->m_anchor.z);
                int size = rand() % 9 + 8;
                spark->m_halfH = size;
                spark->m_halfW = size;
            }
        }
        return 1;
    case 0x2733:                            // casting for an ally (m_xE0: 0 heal, 1 teleport, 2 water ball)
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_xE0 == 0)
        {
            if (m_animDone == 0)
                return 1;
            if (m_char->m_mp[1][0] == 0)
            {
                ChangeState(10000);
                m_gauge = 0.0f;
            }
            else
            {
                m_char->m_mp[1][0] = m_char->m_mp[1][0] - 10;
                if (m_char->m_mp[1][0] < 0)
                    m_char->m_mp[1][0] = 0;
                if (m_baseAction != 0)
                {
                    SpawnPreset(0x1E);
                    FaceTo(Target()->m_pos.x, Target()->m_pos.z);
                }
                m_gauge = 0.0f;
                ChangeState(10000);
            }
        }
        else if (m_xE0 == 1)
        {
            if (m_tick == 1)
            {
                if (m_char->m_mp[1][0] == 0)
                {
                    ChangeState(10000);
                    m_gauge = 0.0f;
                }
                else
                {
                    m_char->m_mp[1][0] = m_char->m_mp[1][0] - 10;
                    if (m_char->m_mp[1][0] < 0)
                        m_char->m_mp[1][0] = 0;
                    if (m_baseAction != 0)
                    {
                        Target()->Message(NULL, 0x2722, m_destX, m_destZ, 0);
                        PlayWave("\xc5\xda\xb7\xb9\xc6\xf7\xc6\xae\xc0\xfc.wav" /* 텔레포트전.wav */);
                        SpawnPreset(0x1F);
                        SpawnPreset(0x22);
                    }
                    m_gauge = 0.0f;
                }
            }
        }
        else if (m_xE0 == 2 && m_tick == 3)
        {
            if (m_char->m_mp[1][0] == 0)
            {
                ChangeState(10000);
                m_gauge = 0.0f;
            }
            else
            {
                m_char->m_mp[1][0] = m_char->m_mp[1][0] - 15;
                if (m_char->m_mp[1][0] < 0)
                    m_char->m_mp[1][0] = 0;
                SpawnPreset(0x21);
                PlayWave("\xb9\xb0\xbc\xd2\xb8\xae" "1.wav" /* 물소리1.wav */);
            }
        }
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    if (m_animDone != 0)
        ChangeState(10000);
    return 1;
}

// trial 00452B10
void CBattleSiz::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (msg == 0x2711)                      // cast magic number `b` at the foe `a`
    {
        m_baseAction = a;
        m_gauge = 0.0f;
        m_tick = 0;
        ChangeState(0x2730);
        m_xE0 = b;
        switch (b)
        {
        case 0:
            ShowNotice("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "1" /* 마법시연1 */);
            break;
        case 1:
            ShowNotice("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "2" /* 마법시연2 */);
            break;
        case 2:
            ShowNotice("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "3" /* 마법시연3 */);
            break;
        case 3:
            ShowNotice("\xb8\xb6\xb9\xfd\xc1\xf8" /* 마법진 */);
            break;
        }
    }
    else
    {
        if (msg != 0x2721)
        {
            if (msg == 0x272A)              // the place the spell is cast at (the ground choice)
            {
                m_destX = a;
                m_destZ = b;
                return;
            }
            CBattlePlayer::Message(sender, msg, a, b, c);
            return;
        }
        m_baseAction = a;                   // cast a spell number `b` for the ally `a`
        m_gauge = 0.0f;
        m_tick = 0;
        ChangeState(0x2731);
        m_xE0 = b;
        if (b == 0)
            ShowNotice("\xc8\xb8\xba\xb9" /* 회복 */);
        else if (b == 1)
            ShowNotice("\xc5\xda\xb7\xb9\xc6\xf7\xc6\xae" /* 텔레포트 */);
        else if (b == 2)
            ShowNotice("\xbf\xf6\xc5\xcd\xba\xbc" /* 워터볼 */);
    }
}

// ---------------------------------------------------------------------
// CBattleMaria

// 00456240 (trial 004534D0)
bool CBattleMaria::Update()
{
    if (rand() % 120 == 0)
    {
        // a magic point of each of the three kinds comes back now and then;
        // written out in each Update (retail re-reads m_char per statement,
        // no helper)
        m_char->m_mp[0][0]++;
        if (m_char->m_mp[0][0] > m_char->m_mp[0][1])
            m_char->m_mp[0][0] = m_char->m_mp[0][1];
        m_char->m_mp[1][0]++;
        if (m_char->m_mp[1][0] > m_char->m_mp[1][1])
            m_char->m_mp[1][0] = m_char->m_mp[1][1];
        m_char->m_mp[2][0]++;
        if (m_char->m_mp[2][0] > m_char->m_mp[2][1])
            m_char->m_mp[2][0] = m_char->m_mp[2][1];
    }
    return CBattlePlayer::Update();
}

// 00455C20 (trial 00452ED0): the wooden sword's sheet, or the one that throws dirt.
void CBattleMaria::ChangeState(int state)
{
    switch (state)
    {
    case 0x2713:
        m_act = g_sprMgr.GetAct(std::string("maria\xb8\xf1\xb0\xcb.act")); /* maria목검.act */
        m_spr = g_sprMgr.GetSprite(std::string("maria\xb8\xf1\xb0\xcb.spr")); /* maria목검.spr */
        SetAnim(8, 4, 0);
        PlayWave("\xb0\xcb\xc8\xd6\xb5\xce\xb8\xa3\xb1\xe2.wav" /* 검휘두르기.wav */);
        m_tick = 0;
        m_state = state;
        return;
    case 0x2729:
        m_act = g_sprMgr.GetAct(std::string("maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.act")); /* maria목검-흙뿌리기.act */
        m_spr = g_sprMgr.GetSprite(std::string("maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.spr")); /* maria목검-흙뿌리기.spr */
        SetAnim(0, 4, 1);
        m_tick = 0;
        m_state = state;
        return;
    case 0x272A:
        m_act = g_sprMgr.GetAct(std::string("maria\xb8\xf1\xb0\xcb.act")); /* maria목검.act */
        m_spr = g_sprMgr.GetSprite(std::string("maria\xb8\xf1\xb0\xcb.spr")); /* maria목검.spr */
        SetAnim(4, 3, 1);
        m_home.Set(m_pos.x, 0.0f, m_pos.z);
        break;
    case 0x272B:
        m_act = g_sprMgr.GetAct(std::string("maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.act")); /* maria목검-흙뿌리기.act */
        m_spr = g_sprMgr.GetSprite(std::string("maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.spr")); /* maria목검-흙뿌리기.spr */
        SetAnim(4, 0x14, 0);
        m_tick = 0;
        m_state = state;
        return;
    case 0x272C:
        m_act = g_sprMgr.GetAct(std::string("maria\xb8\xf1\xb0\xcb.act")); /* maria목검.act */
        m_spr = g_sprMgr.GetSprite(std::string("maria\xb8\xf1\xb0\xcb.spr")); /* maria목검.spr */
        SetAnim(4, 3, 1);
        break;
    default:
        m_act = g_sprMgr.GetAct(std::string("maria\xb8\xf1\xb0\xcb.act")); /* maria목검.act */
        m_spr = g_sprMgr.GetSprite(std::string("maria\xb8\xf1\xb0\xcb.spr")); /* maria목검.spr */
        CBattlePlayer::ChangeState(state);
        return;
    }
    PlayWave("\xb4\xde\xb8\xae\xb1\xe2.wav" /* 달리기.wav */);
    m_tick = 0;
    m_state = state;
}

// 004562C0 (trial 00453550)
int CBattleMaria::StateStep(int state)
{
    switch (state)
    {
    case 0x2713:
        {
            CArcturusActor* target = Target();
            if (target->m_state == 0x2734)
            {
                ChangeState(10000);
                return 1;
            }
            FaceTo(target->m_pos.x, target->m_pos.z);
            if (m_tick == 0x11)
            {
                target = Target();
                if ((float)m_reach <= Distance3d(target->m_pos.x, target->m_pos.y, target->m_pos.z))
                {
                    m_xE4 = 1;
                    ShowWord(4, 0.0f, 0.0f, 0.0f);          // a miss
                }
                else
                {
                    // the damage: a special move at 100 doubles it and is used up (retail has
                    // the Message call in each arm; VC6 merges the common end)
                    if (m_char->m_special == 100)
                    {
                        m_char->m_special = 0;
                        m_xE8 = 1;
                        int damage = rand() % 5 + 10;
                        Target()->Message(this, 0x2715, damage, 0, 0);
                    }
                    else
                    {
                        int damage = rand() % 3 + 5;
                        Target()->Message(this, 0x2715, damage, 0, 0);
                    }
                    Target()->Message(this, 0x271F, 4, 0, 0);
                    PlayWave("\xb0\xcb\xb0\xf8\xb0\xdd.wav" /* 검공격.wav */);
                }
                {
                    CArcturusView* view = (CArcturusView*)g_scene->m_view;
                    int angle = (int)(m_rot.y - view->m_cur.yaw);
                    if (angle >= 360)                   // unsigned divisions below (retail mul)
                        angle = angle - (angle / 360U) * 360;
                    if (angle < 0)
                        angle = angle + ((359 - angle) / 360U) * 360;
                    int offX;
                    int offY;
                    if (angle < 90)
                    {
                        offX = 25;
                        offY = 0;
                    }
                    else if (angle < 180)
                    {
                        offX = 30;
                        offY = -70;
                    }
                    else if (angle < 270)
                    {
                        offX = -30;
                        offY = -70;
                    }
                    else
                    {
                        offX = -25;
                        offY = 0;
                    }
                    CActor* swing = SpawnEffect(angle < 180 ? 4 : 3, 2, (float)offX, 0.0f, (float)offY, offX, offY, 0);
                    swing->Message(NULL, 0x2719, 3, 0xF, 0);
                    swing->Message(NULL, 0x271A, 0, 0, 0);
                }
            }
            if (m_animDone == 0)
                return 1;
            if (m_xE4 == 0)
            {
                ChangeState(0x2717);
                return 1;
            }
            ChangeState(10000);
            return 1;
        }
    case 0x272D:                            // the dirt move costs 35 of the third kind of magic point
        if (m_xE0 == 0)
        {
            int points = m_char->m_mp[2][0];
            if (-1 < points)
            {
                m_char->m_mp[2][0] = points - 0x23;
                if (m_char->m_mp[2][0] < 1)
                    m_char->m_mp[2][0] = 0;
                ChangeState(0x2729);
                return 1;
            }
        }
        break;
    case 0x2729:                            // throw dirt for 51 ticks, then run up
        if (Target()->m_state == 0x2734)
        {
            ChangeState(10000);
            return 1;
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_tick < 0x33)
            return 1;
        ChangeState(0x272A);
        return 1;
    case 0x272A:
        if (Target()->m_state == 0x2734)
        {
            ChangeState(10000);
            return 1;
        }
        if (m_wallHits > 0x37)
        {
            m_gauge = 30.0f;
            ChangeState(10000);
            return 1;
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        Walk(0.7f);
        if (Distance2d(Target()->m_pos.x, Target()->m_pos.z) >= 33.0f)
            return 1;
        ChangeState(0x272B);
        return 1;
    case 0x272B:                            // fling the dirt at the foe on tick 20
        if (Target()->m_state == 0x2734)
        {
            ChangeState(10000);
            return 1;
        }
        FaceTo(Target()->m_pos.x, Target()->m_pos.z);
        if (m_tick == 0x14)
            Target()->SpawnPreset(0x20);
        if (m_animDone == 0)
            return 1;
        ChangeState(0x272C);
        return 1;
    case 0x272C:                            // walk back
        if (Target()->m_state != 0x2734)
        {
            FaceTo(m_home.x, m_home.z);
            Walk(0.8f);
            if (m_tick < 0x24)
                return 1;
            ChangeState(10000);
            FaceTo(Target()->m_pos.x, Target()->m_pos.z);
            m_gauge = 0.0f;
            return 1;
        }
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    ChangeState(10000);
    return 1;
}

// trial 00453A10
void CBattleMaria::Message(CActor* sender, int msg, int a, int b, int c)
{
    if (msg != 0x2724)                      // (retail: je to the dirt move, the base call falls through)
    {
        CBattlePlayer::Message(sender, msg, a, b, c);
        return;
    }
    // the dirt move (`b` picks it) against the foe `a`
    m_baseAction = a;
    m_gauge = 0.0f;
    m_tick = 0;
    ChangeState(0x272D);
    m_xE0 = b;
}

// ---------------------------------------------------------------------
// CBattleElluard

// 00456B60 (trial 00453E80)
bool CBattleElluard::Update()
{
    if (rand() % 1000 == 0)
    {
        // a magic point of each of the three kinds comes back now and then;
        // written out in each Update (retail re-reads m_char per statement,
        // no helper)
        m_char->m_mp[0][0]++;
        if (m_char->m_mp[0][0] > m_char->m_mp[0][1])
            m_char->m_mp[0][0] = m_char->m_mp[0][1];
        m_char->m_mp[1][0]++;
        if (m_char->m_mp[1][0] > m_char->m_mp[1][1])
            m_char->m_mp[1][0] = m_char->m_mp[1][1];
        m_char->m_mp[2][0]++;
        if (m_char->m_mp[2][0] > m_char->m_mp[2][1])
            m_char->m_mp[2][0] = m_char->m_mp[2][1];
    }
    return CBattlePlayer::Update();
}

// trial 00453CE0
void CBattleElluard::ChangeState(int state)
{
    // the sheets are loaded in each arm (written out: retail has no helper,
    // a one-case switch with the default first)
    switch (state)
    {
    case 0x2713:
        m_act = g_sprMgr.GetAct(std::string("elluard\xb0\xa1\xc1\xd7\xc3\xa4\xc2\xef.act")); /* elluard가죽채찍.act */
        m_spr = g_sprMgr.GetSprite(std::string("elluard\xb0\xa1\xc1\xd7\xc3\xa4\xc2\xef.spr")); /* elluard가죽채찍.spr */
        SetAnim(8, 4, 0);
        PlayWave("\xb0\xcb\xc8\xd6\xb5\xce\xb8\xa3\xb1\xe2.wav" /* 검휘두르기.wav */);
        m_state = 0x2713;
        m_tick = 0;
        break;
    default:
        m_act = g_sprMgr.GetAct(std::string("elluard\xb0\xa1\xc1\xd7\xc3\xa4\xc2\xef.act")); /* elluard가죽채찍.act */
        m_spr = g_sprMgr.GetSprite(std::string("elluard\xb0\xa1\xc1\xd7\xc3\xa4\xc2\xef.spr")); /* elluard가죽채찍.spr */
        CBattlePlayer::ChangeState(state);
        break;
    }
}

// trial 00453F00: the whip hits every foe within reach on tick 17.
int CBattleElluard::StateStep(int state)
{
    if (state != 0x2713)
        return CBattlePlayer::StateStep(state);
    CArcturusActor* target = Target();
    if (target->m_state == 0x2734)
    {
        ChangeState(10000);
        return 1;
    }
    FaceTo(target->m_pos.x, target->m_pos.z);
    int hits = 0;
    if (m_tick == 0x11)
    {
        std::list<CActor*>& foes = GetWorld()->m_foes;       // call 00433DB0 (trial 00433DA0)
        for (std::list<CActor*>::iterator it = foes.begin(); it != foes.end(); ++it)
        {
            CArcturusActor* foe = (CArcturusActor*)*it;
            if (Distance3d(foe->m_pos.x, foe->m_pos.y, foe->m_pos.z) < (float)m_reach)
            {
                // the damage: a special move at 100 doubles it and is used up (retail has
                // the Message call in each arm; VC6 merges the common end)
                if (m_char->m_special == 100)
                {
                    m_char->m_special = 0;
                    m_xE8 = 1;
                    int damage = rand() % 5 + 10;
                    foe->Message(this, 0x2715, damage, 0, 0);
                }
                else
                {
                    int damage = rand() % 3 + 5;
                    foe->Message(this, 0x2715, damage, 0, 0);
                }
                foe->Message(this, 0x271F, 4, 0, 0);
                PlayWave("\xb0\xcb\xb0\xf8\xb0\xdd.wav" /* 검공격.wav */);
                hits++;
            }
        }
        {
            CArcturusView* view = (CArcturusView*)g_scene->m_view;
            int angle = (int)(m_rot.y - view->m_cur.yaw);
            if (angle >= 360)                   // unsigned divisions below (retail mul)
                angle = angle - (angle / 360U) * 360;
            if (angle < 0)
                angle = angle + ((359 - angle) / 360U) * 360;
            int offX;
            int offY;
            if (angle < 90)
            {
                offX = 25;
                offY = 0;
            }
            else if (angle < 180)
            {
                offX = 30;
                offY = -70;
            }
            else if (angle < 270)
            {
                offX = -30;
                offY = -70;
            }
            else
            {
                offX = -25;
                offY = 0;
            }
            CActor* swing = SpawnEffect(angle < 180 ? 4 : 3, 2, (float)offX, 0.0f, (float)offY, offX, offY, 0);
            swing->Message(NULL, 0x2719, 3, 0xF, 0);
            swing->Message(NULL, 0x271A, 0, 0, 0);
        }
        if (hits == 0)
        {
            m_xE4 = 1;
            ShowWord(4, 0.0f, 0.0f, 0.0f);
        }
    }
    if (m_animDone != 0)
    {
        if (m_xE4 == 0)
        {
            ChangeState(0x2717);
            return 1;
        }
        ChangeState(10000);
    }
    return 1;
}

// trial 004541A0
void CBattleElluard::Message(CActor* sender, int msg, int a, int b, int c)
{
    CBattlePlayer::Message(sender, msg, a, b, c);
}

// 00454C00 (trial 00451BB0), 00455BF0 (trial 00452EA0), 00456990 (trial 00453CB0): called by the factory functions
CBattleSiz::CBattleSiz()                    // 00454C00: the Beta sets the reach per member
{
    m_reach = 0x16;
}

CBattleMaria::CBattleMaria()                // 00455BF0
{
    m_reach = 0x17;
}

CBattleElluard::CBattleElluard()            // 00456990
{
    m_reach = 0x1E;
}
