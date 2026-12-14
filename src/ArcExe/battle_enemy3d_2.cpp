// battle_enemy3d_2.cpp - twelve 3D ground monsters. Each one is a
// CBattleGroundEnemy3d with its own animation table (slot 15, ChangeState:
// which .rma action, frame rate and end rule each state plays) and its own
// AI states (slot 7, StateStep), built from the helpers in battle_base.cpp.
// The skill states pick the cast state by comparing the skill's name.

#include "Common.h"
#include "BattleEnemy3d2.h"
#include "Skill.h"
#include "Magic.h"
#include "PlaneConsts.h"

// ---------------------------------------------------------------------
// CBattleGardian3d (가디안)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGardian3d, "\xb0\xa1\xb5\xf0\xbe\xc8")

CBattleGardian3d::CBattleGardian3d()
{
    m_fadeStep = 2;
}

CBattleGardian3d::~CBattleGardian3d()
{
}

void CBattleGardian3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(1, 2, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(7, 2, 2);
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
        SetAnim(3, 1, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(15.0f, 20.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(4, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(2, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(6, 1, 0);
        break;
    case ENEMY_CAST:
        SetAnim(3, 1, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleGardian3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_272F:
        if (m_animDone)
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(100);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb4\xeb\xc1\xf6\xc1\xf8_\xc0\xcf\xc0\xb8\xc5\xb0\xb1\xe2")    // "대지진_일으키기"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc0\xcf\xb7\xba\xc6\xae\xb8\xaf_\xb7\xb9\xc0\xcc\xc0\xfa")    // "일렉트릭_레이저"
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
// CBattleMessiah3d (메시아)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleMessiah3d, "\xb8\xde\xbd\xc3\xbe\xc6")

CBattleMessiah3d::CBattleMessiah3d()
{
    m_fadeStep = 2;
}

CBattleMessiah3d::~CBattleMessiah3d()
{
}

void CBattleMessiah3d::ChangeState(int state)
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
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(6, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 20.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(6, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_DYING:
        SetAnim(7, 4, 0);
        break;
    case ENEMY_CAST:
        SetAnim(Rand(4) + 2, 2, 0);
        break;
    case ENEMY_CAST2:
        SetAnim(1, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleMessiah3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_ATTACK:
        if (MeleeState()) {
            m_skillId = 0x36;
            m_useSkill = 1;
            ChangeState(ENEMY_CAST);
        }
        break;
    case ENEMY_SKILL:
        SkillStart(100);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb5\xf4\xb8\xae\xc6\xae_\xb7\xb9\xc0\xcc\xc0\xfa")    // "딜리트_레이저"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xba\xbd\xba\xb7\xaf\xbf\xee_\xba\xfb")    // "성스러운_빛"
            ChangeState(ENEMY_CAST2);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbd\xc5\xc0\xc7_\xba\xd0\xb3\xeb")    // "신의_분노"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbc\xda\xbe\xc6\xbf\xc0\xb8\xa3\xb4\xc2_\xbb\xf9\xb9\xb0")    // "솟아오르는_샘물"
            ChangeState(ENEMY_CAST);
        else
            ChangeState(ENEMY_IDLE);
        break;
    case ENEMY_CAST:
    case ENEMY_CAST2:
        CastState();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}


// ---------------------------------------------------------------------
// CBattleBiyolen33d (비요른3)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBiyolen33d, "\xba\xf1\xbf\xe4\xb8\xa5" "3")

CBattleBiyolen33d::CBattleBiyolen33d()
{
}

CBattleBiyolen33d::~CBattleBiyolen33d()
{
}

void CBattleBiyolen33d::ChangeState(int state)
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
        SetAnim(1, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(Rand(2) + 2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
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

int CBattleBiyolen33d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbd\xc3\xb7\xc3")    // "시련"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbf\xf8\xb8\xc1\xc7\xcf\xb4\xc2_\xc0\xda\xb5\xe9")    // "원망하는_자들"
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
// CBattleBiyolen13d (비요른1)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBiyolen13d, "\xba\xf1\xbf\xe4\xb8\xa5" "1")

CBattleBiyolen13d::CBattleBiyolen13d()
{
}

CBattleBiyolen13d::~CBattleBiyolen13d()
{
}

void CBattleBiyolen13d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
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
        SetAnim(Rand(2) + 2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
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
        SetAnim(5, 3, 0);
        break;
    case ENEMY_CAST:
        SetAnim(Rand(2) + 2, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleBiyolen13d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb7\xb9\xb5\xe5_\xb9\xae")    // "레드_문"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc8\xed\xc7\xf7")    // "흡혈"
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
// CBattleBiyolen23d (비요른2)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBiyolen23d, "\xba\xf1\xbf\xe4\xb8\xa5" "2")

CBattleBiyolen23d::CBattleBiyolen23d()
{
}

CBattleBiyolen23d::~CBattleBiyolen23d()
{
}

void CBattleBiyolen23d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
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
        SetAnim(Rand(2) + 2, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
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
        SetAnim(5, 3, 0);
        break;
    case ENEMY_CAST:
        SetAnim(Rand(2) + 2, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleBiyolen23d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbd\xc3\xb7\xc3")    // "시련"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbf\xf8\xb8\xc1\xc7\xcf\xb4\xc2_\xc0\xda\xb5\xe9")    // "원망하는_자들"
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
// CBattleGoat3d (산양)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleGoat3d, "\xbb\xea\xbe\xe7")

CBattleGoat3d::CBattleGoat3d()
{
}

CBattleGoat3d::~CBattleGoat3d()
{
}

void CBattleGoat3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 3, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 2, 2);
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
        HitReaction(10.0f, 5.0f);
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
        SetAnim(4, 3, 0);
        break;
    case ENEMY_CAST:
        SetAnim(2, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleGoat3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb7\xb9\xc0\xcc\xc1\xf6_\xb8\xb6\xc0\xce\xb5\xe5")    // "레이지_마인드"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xbd\xc5\xc0\xbd\xbc\xd2\xb8\xae")    // "신음소리"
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
// CBattleBeholder3d (비홀더)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleBeholder3d, "\xba\xf1\xc8\xa6\xb4\xf5")

CBattleBeholder3d::CBattleBeholder3d()
{
    m_fadeStep = 1;
}

CBattleBeholder3d::~CBattleBeholder3d()
{
}

void CBattleBeholder3d::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 5, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 5, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(0, 4, 2);
        m_walkTo.Set(Rand(20) + m_pos.x - 10.0f, 0.0f, Rand(20) + m_pos.z - 10.0f);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(0, 4, 2);
        break;
    case ENEMY_272C:
        SetAnim(0, 3, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(1, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(2, 2, 0);
        break;
    case ENEMY_STEP_BACK:
        SetAnim(0, 4, 2);
        break;
    case ENEMY_DYING:
        SetAnim(3, 4, 0);
        break;
    case ENEMY_CAST:
        SetAnim(1, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleBeholder3d::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_SKILL:
        SkillStart(50);
        if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc7\xc1\xb8\xae\xc2\xa1_\xbe\xc6\xc0\xcc")    // "프리징_아이"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xc7\xef_\xc0\xce\xba\xf1\xc5\xd7\xc0\xcc\xbc\xc7")    // "헬_인비테이션"
            ChangeState(ENEMY_CAST);
        else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xb7\xb9\xc0\xcc\xc1\xf6_\xb8\xb6\xc0\xce\xb5\xe5")    // "레이지_마인드"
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
// CBattleHammer (아르테미스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleHammer, "\xbe\xc6\xb8\xa3\xc5\xd7\xb9\xcc\xbd\xba")

CBattleHammer::CBattleHammer()
{
}

CBattleHammer::~CBattleHammer()
{
}

void CBattleHammer::ChangeState(int state)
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
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(2, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(3, 1, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(2, 2, 0);
        break;
    case ENEMY_DYING:
        SetAnim(2, 5, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleHammer::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}


// ---------------------------------------------------------------------
// CBattleRhinoceros (와일드버팔로)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleRhinoceros, "\xbf\xcd\xc0\xcf\xb5\xe5\xb9\xf6\xc6\xc8\xb7\xce")

CBattleRhinoceros::CBattleRhinoceros()
{
}

CBattleRhinoceros::~CBattleRhinoceros()
{
}

void CBattleRhinoceros::ChangeState(int state)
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
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 1, 2);
        break;
    case ENEMY_272C:
        SetAnim(2, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(3, 2, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(2, 1, 0);
        break;
    case ENEMY_DYING:
        SetAnim(2, 5, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleRhinoceros::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}


// ---------------------------------------------------------------------
// CBattleSeaHorse (발러스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSeaHorse, "\xb9\xdf\xb7\xaf\xbd\xba")

CBattleSeaHorse::CBattleSeaHorse()
{
}

CBattleSeaHorse::~CBattleSeaHorse()
{
}

void CBattleSeaHorse::ChangeState(int state)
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
        SetAnim(0, 2, 2);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(0, 2, 2);
        break;
    case ENEMY_272C:
        SetAnim(1, 2, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 1, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(1, 1, 0);
        break;
    case ENEMY_DYING:
        SetAnim(1, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleSeaHorse::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}


// ---------------------------------------------------------------------
// CBattleWaterElf (미디안)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleWaterElf, "\xb9\xcc\xb5\xf0\xbe\xc8")

CBattleWaterElf::CBattleWaterElf()
{
}

CBattleWaterElf::~CBattleWaterElf()
{
}

void CBattleWaterElf::ChangeState(int state)
{
    m_animDone = 0;
    m_inHitReaction = 0;
    m_94 = 0;
    switch (state) {
    case ENEMY_272F:
        SetAnim(0, 1, 0);
        break;
    case ENEMY_IDLE:
        SetAnim(0, 1, 2);
        break;
    case ENEMY_APPROACH:
        SetAnim(0, 1, 2);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(0, 1, 2);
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
        HitReaction(10.0f, 5.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(1, 1, 0);
        break;
    case ENEMY_CAST:
        SetAnim(3, 1, 0);
        break;
    case ENEMY_DYING:
        SetAnim(1, 2, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleWaterElf::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    case ENEMY_MAGIC:
        if (g_magicTable.GetMagicTypeInfo(m_skillId)->name == "\xb3\xeb\xb9\xd9_\xbd\xba\xc5\xe8")    // "노바_스톰"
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
// CBattleLakesis (라케시스)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleLakesis, "\xb6\xf3\xc4\xc9\xbd\xc3\xbd\xba")

CBattleLakesis::CBattleLakesis()
{
}

CBattleLakesis::~CBattleLakesis()
{
}

void CBattleLakesis::ChangeState(int state)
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
        SetAnim(1, 2, 0);
        break;
    case ENEMY_MOVE:
    case ENEMY_WALK_TO:
        SetAnim(1, 2, 0);
        break;
    case ENEMY_272C:
        SetAnim(3, 3, 2);
        break;
    case ENEMY_ATTACK:
        SetAnim(2, 1, 0);
        m_hitImmuneTicks = Rand(15) + 5;
        break;
    case ENEMY_HIT:
    case ENEMY_HIT2:
        HitReaction(10.0f, 5.0f);
        m_inHitReaction = 1;
        m_state = ENEMY_IDLE;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(3, 3, 0);
        break;
    case ENEMY_DYING:
        SetAnim(3, 5, 0);
        break;
    }
    CBattleEnemy3d::ChangeState(state);
}

int CBattleLakesis::StateStep(int state)
{
    m_hitKind = 0;
    switch (state) {
    case ENEMY_IDLE:
        IdleTargeting();
        break;
    default:
        return CBattleGroundEnemy3d::StateStep(state);
    }
    return 1;
}
