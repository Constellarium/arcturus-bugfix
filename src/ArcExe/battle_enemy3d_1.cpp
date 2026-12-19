// battle_enemy3d_1.cpp - seventeen 3D ground monsters, laid out like the
// twelve of battle_enemy3d_2.cpp: per class the registrar, constructor,
// destructor, slot 15 (ChangeState: the animation of each state) and
// slot 7 (StateStep: the monster's own AI states). Several of them run at
// their target before a skill (the ENEMY_RUSH states) and play the
// skill in up to four parts (ENEMY_CAST … ENEMY_CAST4).

#include "Common.h"
#include "BattleEnemy3d1.h"
#include "Session.h"
#include "Skill.h"
#include "Magic.h"
#include "Wave.h"
#include "PlaneConsts.h"

// ---------------------------------------------------------------------
// CBattleWolfMan3d (늑대인간)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWolfMan3d, "\xb4\xc1\xb4\xeb\xc0\xce\xb0\xa3")

CBattleWolfMan3d::CBattleWolfMan3d()
{
}

CBattleWolfMan3d::~CBattleWolfMan3d()
{
}

void CBattleWolfMan3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 2, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(3, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
        HitReaction(10.0f, 10.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(2, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(4, 4, 0);
        break;
    case ENEMY_RUSH1:
    case ENEMY_RUSH2:
    case ENEMY_RUSH3:
    case ENEMY_RUSH4:
        SetAnim(1, 1, 2);
        break;
    case ENEMY_CAST:
        SetAnim(7, 3, 0);
        break;
    case ENEMY_CAST2:
        SetAnim(5, 3, 0);
        break;
    case ENEMY_CAST3:
        SetAnim(6, 3, 0);
        break;
    case ENEMY_CAST4:
        SetAnim(8, 3, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleWolfMan3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        SkillStart(100);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xf1\xb4\xf5_\xc3\xad\xc1\xf6")    // "숄더_챠지"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "3\xbf\xac\xc5\xb8")    // "3연타"
            ChangeState(ENEMY_RUSH2);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc1\xa1\xc7\xc1\xc5\xb1")    // "점프킥"
            ChangeState(ENEMY_RUSH3);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc5\xc2\xc5\xac")    // "태클"
            ChangeState(ENEMY_RUSH4);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH1:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (m_modelFrame == 56)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xc0\xb8\xa5\xb9\xdf.wav");
#else
            PlayWave("sado_ohlnbl.wav");
#endif
        if (m_modelFrame == 68)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xde\xb9\xdf.wav");
#else
            PlayWave("sado_lebl.wav");
#endif
        if (reach / 2.0f > dist)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH2:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (m_modelFrame == 56)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xc0\xb8\xa5\xb9\xdf.wav");
#else
            PlayWave("sado_ohlnbl.wav");
#endif
        if (m_modelFrame == 68)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xde\xb9\xdf.wav");
#else
            PlayWave("sado_lebl.wav");
#endif
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST2);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH3:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (m_modelFrame == 56)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xc0\xb8\xa5\xb9\xdf.wav");
#else
            PlayWave("sado_ohlnbl.wav");
#endif
        if (m_modelFrame == 68)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xde\xb9\xdf.wav");
#else
            PlayWave("sado_lebl.wav");
#endif
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST3);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH4:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (m_modelFrame == 56)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xc0\xb8\xa5\xb9\xdf.wav");
#else
            PlayWave("sado_ohlnbl.wav");
#endif
        if (m_modelFrame == 68)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xde\xb9\xdf.wav");
#else
            PlayWave("sado_lebl.wav");
#endif
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST4);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        Walk(g_session.ScaleSpeed(0.25f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST2:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        m_hitKind = 1;
        if (m_modelFrame > 102)
            m_hitKind = 2;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST3:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST4:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleSphinx3d (스핑크스)
// ---------------------------------------------------------------------

// The registrar name is "스핑크스". The third syllable must be 핑 (bytes c7 ce), not 핀 (c7 c9).
IMPLEMENT_FACTORY_NAMED(CBattleSphinx3d, "\xbd\xba\xc7\xce\xc5\xa9\xbd\xba")

CBattleSphinx3d::CBattleSphinx3d()
{
    m_fadeStep = 2;
}

CBattleSphinx3d::~CBattleSphinx3d()
{
}

void CBattleSphinx3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(Rand(2) + 2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_CAST:
        SetAnim(Rand(2) + 2, 2, 0);
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 30.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(Rand(2) + 4, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(6, 3, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleSphinx3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(80);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb8\xc1\xc0\xda\xc0\xc7_\xb3\xeb\xb7\xa1")    // "망자의_노래"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbb\xe7\xbd\xc5\xc0\xc7_\xb9\xcc\xbc\xd2")    // "사신의_미소"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleHwangChung3d (황충)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHwangChung3d, "\xc8\xb2\xc3\xe6")

CBattleHwangChung3d::CBattleHwangChung3d()
{
}

CBattleHwangChung3d::~CBattleHwangChung3d()
{
}

void CBattleHwangChung3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(4, 4, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(5, 2, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(6, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(6, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(6, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(0, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 10.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(1, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(6, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(2, 2, 0);
        break;
    case ENEMY_RUSH1:
        SetAnim(6, 1, 2);
        break;
    case ENEMY_RUSH2:
        SetAnim(3, 1, 0);
        m_228 = 1;
        break;
    case ENEMY_CAST:
    case ENEMY_CAST4:
    case ENEMY_CAST5:
        SetAnim(0, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleHwangChung3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_272F:
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_SKILL:
        SkillStart(100);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "3\xbf\xac\xc5\xb8")    // "3연타"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xf1\xb4\xf5_\xc3\xad\xc1\xf6")    // "숄더_챠지"
            ChangeState(ENEMY_RUSH2);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH1:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH2:
    {
        float step = 0.0f;
        float dist = 0.0f;
        if (m_modelFrame >= 9)
            step = g_session.ScaleSpeed(4.5f, m_slot, m_isParty);
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        if (m_modelFrame == 15)
            m_animDone = 1;
        if (dist > 20.0f)
            Walk(step);
        if (dist < 20.0f && m_tick >= dist + 5.0f) {
            if (m_228) {
                m_228 = 0;
                m_animDone = 0;
                m_hitKind = 2;
                if (m_useSkill)
                    g_session.CastSkill(m_slot, m_isParty);
                else
                    g_session.CastMagic(m_slot, m_isParty);
            }
            if (m_animDone)
                ChangeState(ENEMY_IDLE);
        }
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST4);
        break;
    case ENEMY_CAST4:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_CAST5);
        break;
    case ENEMY_CAST5:
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            if (m_useSkill)
                g_session.CastSkill(m_slot, m_isParty);
            else
                g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleGagoile3d (가고일)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGagoile3d, "\xb0\xa1\xb0\xed\xc0\xcf")

CBattleGagoile3d::CBattleGagoile3d()
{
    m_fadeStep = 1;
}

CBattleGagoile3d::~CBattleGagoile3d()
{
}

void CBattleGagoile3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 2, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 1, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 1, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 1, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 1, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 30.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(5, 1, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 1, 2);
        break;
    // BUG-BATTLE-019: duplicate CBattleEnemy3d::ChangeState(state) call counts each Gargoyle knock-out twice.
    case ENEMY_DYING:
        SetAnim(4, 1, 0);
        break;
    case ENEMY_CAST:
        SetAnim(3, 1, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleGagoile3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(150);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb3\xaf\xb0\xb3\xb9\xd9\xb6\xf7")    // "날개바람"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleGorem3d (고렘)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGorem3d, "\xb0\xed\xb7\xbd")

CBattleGorem3d::CBattleGorem3d()
{
    m_fadeStep = 2;
}

CBattleGorem3d::~CBattleGorem3d()
{
}

void CBattleGorem3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(8, 2, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_ATTACK:
    {
        int kind = Rand(4);
        if (kind == 0)
            SetAnim(2, 3, 0);
        else if (kind == 1)
            SetAnim(3, 2, 0);
        else if (kind == 2)
            SetAnim(4, 2, 0);
        else
            SetAnim(5, 3, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    }
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 20.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(6, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(7, 1, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleGorem3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_272F:
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleLurker3d (러커)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLurker3d, "\xb7\xaf\xc4\xbf")

CBattleLurker3d::CBattleLurker3d()
{
    m_fadeStep = 2;
    m_speed = 2.0f;
}

CBattleLurker3d::~CBattleLurker3d()
{
}

void CBattleLurker3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_IDLE:
    case ENEMY_272F:
        SetAnim(0, 3, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 1, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 1, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 3, 0);
        m_94 = 0;
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 2.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(6, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 1, 2);
        break;
    case ENEMY_DYING:
        SetAnim(5, 3, 0);
        break;
    case ENEMY_SKILL:
        SetAnim(4, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleLurker3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(200);
        if (!m_target) {
            ChangeState(ENEMY_IDLE);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_skillId = 22;
            m_destX = m_target->m_pos.x;
            m_destZ = m_target->m_pos.z;
            g_session.CastMagic(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleTuttle3d (괴물거북)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTuttle3d, "\xb1\xab\xb9\xb0\xb0\xc5\xba\xcf")

CBattleTuttle3d::CBattleTuttle3d()
{
    m_fadeStep = 2;
}

CBattleTuttle3d::~CBattleTuttle3d()
{
}

void CBattleTuttle3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 2, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 3, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo = m_pos;
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(Rand(2) + 2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 30.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(4, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(5, 3, 0);
        break;
    case ENEMY_CAST:
        SetAnim(6, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleTuttle3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc6\xf7\xc8\xbf")    // "포효"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbe\xc6\xc4\xa7\xc0\xcc\xbd\xbd")    // "아침이슬"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb0\xf8\xc6\xf7")    // "공포"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleCentipede3d (지네)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleCentipede3d, "\xc1\xf6\xb3\xd7")

CBattleCentipede3d::CBattleCentipede3d()
{
    m_fadeStep = 2;
}

CBattleCentipede3d::~CBattleCentipede3d()
{
}

void CBattleCentipede3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 3, 3);
        break;
    case ENEMY_APPROACH:
        SetAnim(0, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(1, 1, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 30.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(5, 1, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(4, 2, 0);
        break;
    case ENEMY_CAST:
        SetAnim(2, 1, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleCentipede3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb8\xc5\xbf\xec_\xba\xd2\xb0\xe1\xc7\xd1_\xc0\xd4\xb1\xe8")    // "매우_불결한_입김"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc7\xc1\xb8\xae\xc2\xa1_\xbe\xc6\xc0\xcc")    // "프리징_아이"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb4\xeb\xc1\xf6\xc0\xc7_\xc3\xe0\xba\xb9")    // "대지의_축복"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xba\xbd\xba\xb7\xaf\xbf\xee_\xba\xfb")    // "성스러운_빛"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_MAGIC:
        if (g_magicTable.GetMagicTypeInfo(m_skillId)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xbb\xfe\xbf\xf6")    // "화이어_샤워"
            ChangeState(ENEMY_CAST);
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleTiamath3d (티아마스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTiamath3d, "\xc6\xbc\xbe\xc6\xb8\xb6\xbd\xba")

CBattleTiamath3d::CBattleTiamath3d()
{
    m_fadeStep = 2;
}

CBattleTiamath3d::~CBattleTiamath3d()
{
}

void CBattleTiamath3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 3, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(0, 1, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(0, 1, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_SKILL:
        SetAnim(1, 1, 0);
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 10.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(3, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(4, 4, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleTiamath3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        if (Rand(10) < 3) {
            SkillStart(50);
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb5\xe5\xb8\xb1_\xb7\xb9\xc0\xcc\xc0\xfa")    // "드릴_레이저"
                ChangeState(ENEMY_CAST);
            else
                ChangeState(ENEMY_IDLE);
        } else {
            ChangeState(ENEMY_APPROACH);
        }
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleTreasureBox3d (저주받은_상자)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTreasureBox3d, "\xc0\xfa\xc1\xd6\xb9\xde\xc0\xba_\xbb\xf3\xc0\xda")

CBattleTreasureBox3d::CBattleTreasureBox3d()
{
    m_fadeStep = 2;
}

CBattleTreasureBox3d::~CBattleTreasureBox3d()
{
}

void CBattleTreasureBox3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 4, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 4, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 10.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(3, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(4, 5, 0);
        break;
    case ENEMY_CAST:
        SetAnim(2, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleTreasureBox3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbb\xe7\xbd\xc5\xc0\xc7_\xb9\xcc\xbc\xd2")    // "사신의_미소"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb8\xc5\xbf\xec_\xba\xd2\xb0\xe1\xc7\xd1_\xc0\xd4\xb1\xe8")    // "매우_불결한_입김"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleTreasureBox2_3d (미믹)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTreasureBox2_3d, "\xb9\xcc\xb9\xcd")

CBattleTreasureBox2_3d::CBattleTreasureBox2_3d()
{
}

CBattleTreasureBox2_3d::~CBattleTreasureBox2_3d()
{
}

void CBattleTreasureBox2_3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 4, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 4, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 10.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(3, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(4, 5, 0);
        break;
    case ENEMY_CAST:
        SetAnim(2, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleTreasureBox2_3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbb\xe7\xbd\xc5\xc0\xc7_\xc0\xce\xb5\xb5")    // "사신의_인도"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc7\xef_\xc0\xce\xba\xf1\xc5\xd7\xc0\xcc\xbc\xc7")    // "헬_인비테이션"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleCrazyKnifeMonster3d (제노사)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleCrazyKnifeMonster3d, "\xc1\xa6\xb3\xeb\xbb\xe7")

CBattleCrazyKnifeMonster3d::CBattleCrazyKnifeMonster3d()
{
}

CBattleCrazyKnifeMonster3d::~CBattleCrazyKnifeMonster3d()
{
}

void CBattleCrazyKnifeMonster3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 3);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 3, 3);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 15.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(8, 3, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(9, 1, 0);
        break;
    case ENEMY_RUSH1:
    case ENEMY_RUSH2:
    case ENEMY_RUSH3:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_CAST:
        SetAnim(6, 5, 0);
        break;
    case ENEMY_CAST2:
        SetAnim(2, 4, 0);
        break;
    case ENEMY_CAST3:
        SetAnim(3, 5, 0);
        break;
    case ENEMY_CAST4:
        SetAnim(6, 5, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleCrazyKnifeMonster3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        SkillStart(100);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc4\xae\xc3\xe3")    // "칼춤"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xba\xd2\xb2\xc9_\xba\xa3\xb1\xe2")    // "불꽃_베기"
            ChangeState(ENEMY_RUSH2);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xba\xd2\xb2\xc9_\xc2\xee\xb8\xa3\xb1\xe2")    // "불꽃_찌르기"
            ChangeState(ENEMY_RUSH3);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbe\xc6\xc4\xa7\xc0\xcc\xbd\xbd")    // "아침이슬"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_MAGIC:
        if (g_magicTable.GetMagicTypeInfo(m_skillId)->name == "\xc8\xad\xc0\xcc\xbe\xee_\xbb\xfe\xbf\xf6")    // "화이어_샤워"
            ChangeState(ENEMY_CAST);
        break;
    case ENEMY_RUSH1:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST2);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH2:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST3);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH3:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST4);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST2:
        m_hitKind = 1;
        if (m_modelFrame == 97)
            m_hitKind = 2;
        CastState();
        break;
    case ENEMY_CAST3:
        m_hitKind = 1;
        if (m_modelFrame == 119)
            m_hitKind = 2;
        CastState();
        break;
    case ENEMY_CAST4:
        m_hitKind = 2;
        CastState();
        break;
    case ENEMY_CAST:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleGhostKnife3d (유령검)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGhostKnife3d, "\xc0\xaf\xb7\xc9\xb0\xcb")

CBattleGhostKnife3d::CBattleGhostKnife3d()
{
    m_fadeStep = 2;
}

CBattleGhostKnife3d::~CBattleGhostKnife3d()
{
}

void CBattleGhostKnife3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 3, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(0, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(1, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 10.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(3, 1, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(3, 3, 0);
        break;
    case ENEMY_RUSH1:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_RUSH2:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_CAST:
        SetAnim(2, 2, 0);
        break;
    case ENEMY_CAST2:
        SetAnim(1, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleGhostKnife3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc4\xae\xc3\xe3")    // "칼춤"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xd2\xbf\xef_\xbd\xbd\xb7\xa1\xbd\xac")    // "소울_슬래쉬"
            ChangeState(ENEMY_RUSH2);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc7\xc1\xb8\xae\xc2\xa1_\xbe\xc6\xc0\xcc")    // "프리징_아이"
            ChangeState(ENEMY_CAST2);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH1:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST:
        m_hitKind = 1;
        if (m_modelFrame == 89)
            m_hitKind = 2;
        CastState();
        break;
    case ENEMY_RUSH2:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST2);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST2:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleSpearEvil3d (사도_창)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSpearEvil3d, "\xbb\xe7\xb5\xb5_\xc3\xa2")

CBattleSpearEvil3d::CBattleSpearEvil3d()
{
    m_flashMode = 2;
    m_flashAlpha = 64;
    m_fadeStep = 1;
    m_94 = 0;
}

CBattleSpearEvil3d::~CBattleSpearEvil3d()
{
}

void CBattleSpearEvil3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 2, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(8, 1, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(4, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 20.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(8, 3, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(7, 2, 0);
        break;
    case ENEMY_RUSH1:
        SetAnim(5, 1, 0);
        m_228 = 1;
        break;
    case ENEMY_RUSH2:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_CAST:
        SetAnim(4, 2, 0);
        break;
    case ENEMY_CAST2:
        SetAnim(6, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleSpearEvil3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(100);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc0\xdb\xbb\xec_\xc2\xee\xb8\xa3\xb1\xe2")    // "작살_찌르기"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb1\xed\xb0\xd4_\xc2\xee\xb8\xa3\xb1\xe2")    // "깊게_찌르기"
            ChangeState(ENEMY_RUSH2);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbe\xc6\xc4\xa7\xc0\xcc\xbd\xbd")    // "아침이슬"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_MAGIC:
        if (g_magicTable.GetMagicTypeInfo(m_skillId)->name == "\xb8\xde\xc5\xd7\xbf\xc0_\xbd\xba\xc6\xae\xb6\xf3\xc0\xcc\xc5\xa9")    // "메테오_스트라이크"
            ChangeState(ENEMY_CAST);
        else if (g_magicTable.GetMagicTypeInfo(m_skillId)->name == "\xc7\xc7\xb4\xd0\xbd\xba")    // "피닉스"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH1:
    {
        float step = 0.0f;
        float dist = 0.0f;
        if (m_modelFrame >= 12)
            step = g_session.ScaleSpeed(4.5f, m_slot, m_isParty);
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        if (m_modelFrame == 27)
            m_animDone = 1;
        if (dist > 10.0f)
            Walk(step);
        if (dist < 20.0f && m_tick >= dist + 5.0f) {
            if (m_228) {
                m_228 = 0;
                m_animDone = 0;
                m_hitKind = 2;
                if (m_useSkill)
                    g_session.CastSkill(m_slot, m_isParty);
                else
                    g_session.CastMagic(m_slot, m_isParty);
            }
            if (m_animDone)
                ChangeState(ENEMY_IDLE);
        }
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH2:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.0f > dist)
            ChangeState(ENEMY_CAST2);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST:
        CastState();
        break;
    case ENEMY_CAST2:
        m_hitKind = 1;
        if (m_modelFrame == 128)
            m_hitKind = 2;
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleKnifeEvil3d (사도_칼)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleKnifeEvil3d, "\xbb\xe7\xb5\xb5_\xc4\xae")

CBattleKnifeEvil3d::CBattleKnifeEvil3d()
{
    m_flashMode = 1;
    m_flashAlpha = 64;
    m_fadeStep = 1;
}

CBattleKnifeEvil3d::~CBattleKnifeEvil3d()
{
}

void CBattleKnifeEvil3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 2, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(3, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(3, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(4, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 20.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(1, 1, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(3, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(5, 1, 0);
        break;
    case ENEMY_RUSH1:
        SetAnim(3, 2, 2);
        break;
    case ENEMY_CAST:
    case ENEMY_CAST2:
        SetAnim(4, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleKnifeEvil3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xba\xbd\xba\xb7\xaf\xbf\xee_\xba\xfb")    // "성스러운_빛"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xd2\xbf\xef_\xbd\xbd\xb7\xa1\xbd\xac")    // "소울_슬래쉬"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbe\xc6\xc4\xa7\xc0\xcc\xbd\xbd")    // "아침이슬"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_MAGIC:
        m_hitImmuneTicks = 50;
        if (g_magicTable.GetMagicTypeInfo(m_skillId)->name == "\xb3\xeb\xb9\xd9_\xbd\xba\xc5\xe8")    // "노바_스톰"
            ChangeState(ENEMY_CAST);
        else if (g_magicTable.GetMagicTypeInfo(m_skillId)->name == "\xb6\xf3\xb9\xd9_\xbf\xa1\xb8\xb6\xb3\xd7\xc0\xcc\xbc\xc7")    // "라바_에마네이션"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH1:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (m_modelFrame == 48)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xc0\xb8\xa5\xb9\xdf.wav");
#else
            PlayWave("sado_ohlnbl.wav");
#endif
        if (m_modelFrame == 73)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbb\xe7\xb5\xb5_\xbf\xde\xb9\xdf.wav");
#else
            PlayWave("sado_lebl.wav");
#endif
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST2);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST:
        CastState();
        break;
    case ENEMY_CAST2:
        m_hitKind = 2;
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleGhostKnifeKnight3d (유령기사_칼)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGhostKnifeKnight3d, "\xc0\xaf\xb7\xc9\xb1\xe2\xbb\xe7_\xc4\xae")

CBattleGhostKnifeKnight3d::CBattleGhostKnifeKnight3d()
{
    m_fadeStep = 1;
}

CBattleGhostKnifeKnight3d::~CBattleGhostKnifeKnight3d()
{
}

void CBattleGhostKnifeKnight3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 3, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(2, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(2, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(2, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(Rand(2) + 3, 3, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 20.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(6, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(2, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(7, 3, 0);
        break;
    case ENEMY_RUSH1:
        SetAnim(2, 2, 2);
        break;
    case ENEMY_CAST:
        SetAnim(3, 3, 0);
        break;
    case ENEMY_CAST2:
        SetAnim(5, 3, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleGhostKnifeKnight3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb8\xc5\xba\xa3\xb1\xe2")    // "매베기"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc0\xcf\xb7\xba\xc6\xae\xb8\xaf_\xb7\xb9\xc0\xcc\xc0\xfa")    // "일렉트릭_레이저"
            ChangeState(ENEMY_CAST2);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH1:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST:
        m_hitKind = 1;
        if (m_modelFrame == 96)
            m_hitKind = 2;
        CastState();
        break;
    case ENEMY_CAST2:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}

// ---------------------------------------------------------------------
// CBattleGhostSpearKnight3d (유령기사_창)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGhostSpearKnight3d, "\xc0\xaf\xb7\xc9\xb1\xe2\xbb\xe7_\xc3\xa2")

CBattleGhostSpearKnight3d::CBattleGhostSpearKnight3d()
{
    m_fadeStep = 1;
}

CBattleGhostSpearKnight3d::~CBattleGhostSpearKnight3d()
{
}

void CBattleGhostSpearKnight3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 3, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(1, 2, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 20.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(5, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(6, 3, 0);
        break;
    case ENEMY_RUSH1:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_RUSH2:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_CAST:
        SetAnim(2, 3, 0);
        break;
    case ENEMY_CAST2:
        SetAnim(3, 2, 0);
        m_inAir = 1;
        m_vel.y = -3.7f;
        break;
    case ENEMY_CAST3:
        SetAnim(4, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleGhostSpearKnight3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_SKILL:
        SkillStart(100);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb1\xed\xb0\xd4_\xc2\xee\xb8\xa3\xb1\xe2")    // "깊게_찌르기"
            ChangeState(ENEMY_RUSH1);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb9\xd9\xb6\xf7_\xb8\xf4\xbe\xc6\xc4\xa1\xb1\xe2")    // "바람_몰아치기"
            ChangeState(ENEMY_RUSH2);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc0\xcf\xb7\xba\xc6\xae\xb8\xaf_\xb7\xb9\xc0\xcc\xc0\xfa")    // "일렉트릭_레이저"
            ChangeState(ENEMY_CAST3);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_RUSH1:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty);
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_RUSH2:
    {
        float step = g_session.ScaleSpeed(1.25f, m_slot, m_isParty);
        float reach = g_session.AttackReach(m_slot, m_isParty) + 10.0f;
        float dist = 0.0f;
        if (m_target) {
            dist = m_target->Distance2d(m_pos.x, m_pos.z);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        Walk(step);
        if (reach / 2.5f > dist)
            ChangeState(ENEMY_CAST2);
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(ENEMY_IDLE);
        }
        break;
    }
    case ENEMY_CAST:
        m_hitKind = 1;
        if (m_modelFrame == 106)
            m_hitKind = 2;
        CastState();
        break;
    case ENEMY_CAST2:
    {
        float step = g_session.ScaleSpeed(0.5f, m_slot, m_isParty);
        Walk(step);
        if (!m_inAir)
            CastState();
        break;
    }
    case ENEMY_CAST3:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}
