// battle_formula.cpp - the spell side of a battle
// (CSession::CastMagic, MagicHit, SupportMagic, MagicEffect, MagicDamage
// and the small spell helpers next to them).
//
// A spell runs in three steps. On the cast frame of the animation,
// CastMagic creates the spell objects (CBattleMagic). When one of
// them reaches a fighter, it calls MagicHit, which hands the hit to
// MagicEffect unless the target is only an illusion. MagicEffect applies
// the spell: the status bits of the spell record, then a switch on the
// spell id (damage through MagicDamage, healing and cures through
// SupportMagic, a few named special cases).

#include "Common.h"
#include <stdlib.h>
#include "App.h"
#include "UI.h"
#include "BattleActor.h"
#include "BattleEnemy.h"
#include "BattleMagic.h"
#include "ArcturusFrame.h"
#include "ArcturusActor.h"
#include "3dContext.h"
#include "Ground.h"
#include "Item.h"
#include "Magic.h"
#include "Monster.h"
#include "Session.h"
#include "PlaneConsts.h"

// The ground height under (x, z) on the battle map.
// The macro arguments are not put in parentheses on purpose: VC6 loads a
// parenthesized float argument through the FPU (fld/fstp) instead of
// copying it, which the original code does not do.
#define GROUND_AT(x, z) g_gameFrame->GetWorld()->m_ground->GetHeight(x, z)
#define NEW_MAGIC(user, target) g_gameFrame->GetWorld()->CreateMagic(user, target, magicId)

// the cast frame of a fighter's spell. The spell objects
// (CBattleMagic) are created here; most spells make one object,
// some make a pattern of them. The spell name is shown over the caster.
void CSession::CastMagic(int index, int isPlayer)
{
    int i;
    int j;
    CBattleActor* actor = NULL;
    if (isPlayer) {
        int id = m_party[index];
        actor = m_chars[id].m_battleObj;
    } else {
        actor = m_enemies[index].m_battleObj;
    }
    // The spell is read before the NULL test.
    int magicId = actor->m_skillId;
    if (actor != NULL) {
        if (actor->m_target != NULL) {
            if (actor->m_target->m_isParty) {
                // A knocked-out party member can only receive Resurrection
                // ("\xb8\xae\xc0\xfa\xb7\xba\xbc\xc7").
                if (actor->m_target->m_state == BATTLE_STATE_DOWN) {
                    if (g_magicTable.GetMagicTypeInfo(magicId)->name != "\xb8\xae\xc0\xfa\xb7\xba\xbc\xc7")
                        return;
                }
            } else if (actor->m_target->m_state == BATTLE_STATE_DOWN) {
                return;
            }
        }
    } else {
        ShowError("srcActor == NULL");
        return;
    }
    switch (magicId) {
    case 0x14: {
        CBattleMagic* m = NEW_MAGIC(actor, actor);
        m->m_pos.x = actor->m_destX + 4.99f;
        m->m_pos.z = actor->m_destZ + 4.99f;
        m->m_pos.y = GROUND_AT(actor->m_destX, actor->m_destZ);
        break;
    }
    case 0x15:
        for (i = -1; i < 2; i++) {
            for (j = -1; j < 2; j++) {
                int a = abs(i);
                int b = abs(j);
                if (a == b || a == 0 || b == 0) {
                    CBattleMagic* m = NEW_MAGIC(actor, actor);
                    m->m_pos.x = i * 20 + actor->m_destX + 4.99f;
                    m->m_pos.z = j * 20 + actor->m_destZ + 4.99f;
                    m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
                    m->m_delay = (a > b ? a : b) * 15;
                }
            }
        }
        break;
    case 0x16:
        for (i = -2; i < 3; i++) {
            for (j = -2; j < 3; j++) {
                int a = abs(i);
                int b = abs(j);
                if (a == b || a == 0 || b == 0) {
                    CBattleMagic* m = NEW_MAGIC(actor, actor);
                    m->m_pos.x = i * 20 + actor->m_destX + 4.99f;
                    m->m_pos.z = j * 20 + actor->m_destZ + 4.99f;
                    m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
                    m->m_delay = (a > b ? a : b) * 15;
                }
            }
        }
        break;
    case 0x1D: {
        CBattleActor* t = actor->m_target;
        for (i = 0; i < 4; i++) {
            CBattleMagic* m = NULL;
            if (t->m_reflectMagic) {
                t->Message(NULL, MSG_SET_MAGIC_REFLECT, 0, 0, 0);
                m = NEW_MAGIC(t, actor);
                m->m_rot.y = i * 90;
            } else if (t->m_blockMagic) {
                t->Message(NULL, MSG_SET_MAGIC_BLOCK, 0, 0, 0);
            } else {
                m = NEW_MAGIC(actor, t);
                m->m_rot.y = i * 90;
            }
        }
        break;
    }
    case 0x1F:
        for (i = 0; i < 70; i++) {
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = Rand(180) + g_gameFrame->m_game.m_centerX - 90.0f;
            m->m_pos.z = Rand(180) + g_gameFrame->m_game.m_centerZ - 90.0f;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z) - 150.0f;
            m->m_inAir = 1;
            m->m_vel.Set(0.0f, 1.0f, 0.0f);
            m->m_delay = i * 5;
        }
        break;
    case 0x20:
        for (i = 0; i < 70; i++) {
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = Rand(180) + g_gameFrame->m_game.m_centerX - 90.0f;
            m->m_pos.z = Rand(180) + g_gameFrame->m_game.m_centerZ - 90.0f;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z) - 150.0f;
            m->m_inAir = 1;
            m->m_vel.Set(0.0f, 1.0f, 0.0f);
            m->m_delay = i * 5;
        }
        break;
    case 0x23:
        for (i = 0; i < 30; i++) {
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = Rand(180) + g_gameFrame->m_game.m_centerX - 90.0f;
            m->m_pos.z = Rand(180) + g_gameFrame->m_game.m_centerZ - 90.0f;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
            m->m_delay = i * 4;
        }
        break;
    case 0x26: {
        CBattleActor* t = actor->m_target;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 2; j++) {
                if (t->m_reflectMagic) {
                    t->Message(NULL, MSG_SET_MAGIC_REFLECT, 0, 0, 0);
                    CBattleMagic* m = NEW_MAGIC(t, actor);
                    m->m_pos.x = actor->m_pos.x - 20.0f + i * 40;
                    m->m_pos.z = actor->m_pos.z - 20.0f + j * 40;
                    m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
                } else if (t->m_blockMagic) {
                    t->Message(NULL, MSG_SET_MAGIC_BLOCK, 0, 0, 0);
                } else {
                    CBattleMagic* m = NEW_MAGIC(actor, t);
                    m->m_pos.x = t->m_pos.x - 20.0f + i * 40;
                    m->m_pos.z = t->m_pos.z - 20.0f + j * 40;
                    m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
                }
            }
        }
        break;
    }
    case 0x29:
        for (i = 0; i < 30; i++) {
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = actor->m_pos.x;
            m->m_pos.z = actor->m_pos.z;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z) - 15.0f;
            m->m_point = m->m_pos;
            m->m_delay = Rand(100);
            m->m_rot.x = Rand(360);
            m->m_speed = (Rand(10) + 5) * (i % 2 ? -1 : 1);
        }
        break;
    case 0x2A:
        for (i = 0; i < 2; i++) {
            CBattleActor* t = actor->m_target;
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            // The parentheses are not redundant for VC6 /O2: the 2001 family keeps
            // fld m_fieldSize; fmul 0.5; fimul, which needs them; the /Od builds
            // compile both spellings to the same object.
            m->m_pos.x = (g_gameFrame->m_game.m_fieldSize / 2.0f) * (i ? 1 : -1) + actor->m_pos.x;
            m->m_pos.z = g_gameFrame->m_game.m_fieldSize / 2.0f + actor->m_pos.z;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z) - 5.0f;
            m->FaceTo(actor->m_pos.x, actor->m_pos.z);
        }
        break;
    case 0x2B: {
        float angle = 0;
        for (i = 0; i < 4; i++) {
            CBattleActor* t = actor->m_target;
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = actor->m_pos.x;
            m->m_pos.z = actor->m_pos.z;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z) - 5.0f;
            m->m_baseAngle = angle;
            m->m_angleStep = 3.0f;
            m->m_phase = 0;
            m->m_rot.y = m->m_baseAngle;
            m->m_rot.z = 0;
            m->m_delay = 0;
            for (j = 1; j < 12; j++) {
                CBattleActor* t2 = actor->m_target;
                CBattleMagic* m2 = NEW_MAGIC(actor, actor);
                m2->m_pos.x = actor->m_pos.x;
                m2->m_pos.z = actor->m_pos.z;
                m2->m_pos.y = GROUND_AT(m2->m_pos.x, m2->m_pos.z) - 5.0f;
                m2->m_baseAngle = angle;
                m2->m_angleStep = 3.0f;
                m2->m_phase = 1;
                m2->m_rot.y = m2->m_baseAngle;
                m2->m_rot.z = 0;
                m2->m_delay = j * 8;
            }
            angle += 90.0f;
        }
        break;
    }
    case 0x2C: {
        CBattleActor* t = actor->m_target;
        CBattleMagic* m = NEW_MAGIC(actor, actor);
        m->m_pos.x = actor->m_pos.x - g_gameFrame->m_game.m_fieldSize / 2.5f;
        m->m_pos.z = g_gameFrame->m_game.m_fieldSize / 2.5f + actor->m_pos.z;
        m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
        m->FaceTo(g_gameFrame->m_game.m_centerX, g_gameFrame->m_game.m_centerZ);
        m->m_baseAngle = m->m_rot.y;
        m->m_rot.z = 0;
        m->m_angleStep = 1.5f;
        break;
    }
    case 0x2D: {
        CBattleActor* t = actor->m_target;
        CBattleMagic* m = NEW_MAGIC(actor, actor);
        m->m_pos.x = actor->m_pos.x;
        m->m_pos.z = actor->m_pos.z;
        m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z) - 5.0f;
        m->m_rot.y = 0;
        m->m_radius = 0;
        for (i = 1; i < 10; i++) {
            CBattleActor* t2 = actor->m_target;
            CBattleMagic* m2 = NEW_MAGIC(actor, actor);
            m2->m_pos.x = actor->m_pos.x;
            m2->m_pos.z = actor->m_pos.z;
            m2->m_pos.y = GROUND_AT(m2->m_pos.x, m2->m_pos.z) - 5.0f;
            m2->m_rot.y = 0;
            m2->m_radius = 0;
            m2->m_phase = 1;
            m2->m_delay = i * 6;
        }
        break;
    }
    case 0x2E:
        for (i = 0; i < 25; i++) {
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerX;
            m->m_pos.z = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerZ;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
            m->m_delay = i * 10;
        }
        break;
    case 0x2F:
        for (i = 0; i < 80; i++) {
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerX;
            m->m_pos.z = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerZ;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
            m->m_delay = i * 3;
        }
        break;
    case 0x34:
        for (i = 0; i < 25; i++) {
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerX;
            m->m_pos.z = (Rand(9) - 4) * 20 + g_gameFrame->m_game.m_centerZ;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
            m->m_delay = Rand(100);
        }
        break;
    case 0x39: {
        CBattleActor* t = actor->m_target;
        for (j = -5; j <= 5; j++) {
            for (i = -5; i <= 5; i++) {
                float x = i * 10 + actor->m_pos.x;
                float z = j * 10 + actor->m_pos.z;
                if (GROUND_AT(x, z) > g_gameFrame->GetWorld()->m_34) {
                    if (t->m_reflectMagic) {
                        t->Message(NULL, MSG_SET_MAGIC_REFLECT, 0, 0, 0);
                        CBattleMagic* m = NEW_MAGIC(t, actor);
                        m->m_pos.x = x;
                        m->m_pos.z = z;
                        m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
                        m->m_phase = 0;
                        m->m_point.x = g_gameFrame->m_game.m_centerX;
                        m->m_point.z = g_gameFrame->m_game.m_centerZ;
                        m->m_point.y = GROUND_AT(g_gameFrame->m_game.m_centerX, g_gameFrame->m_game.m_centerZ) - 85.0f;
                    } else if (t->m_blockMagic) {
                        t->Message(NULL, MSG_SET_MAGIC_BLOCK, 0, 0, 0);
                    } else {
                        CBattleMagic* m = NEW_MAGIC(actor, t);
                        m->m_pos.x = x;
                        m->m_pos.z = z;
                        m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
                        m->m_phase = 0;
                        m->m_point.x = g_gameFrame->m_game.m_centerX;
                        m->m_point.z = g_gameFrame->m_game.m_centerZ;
                        m->m_point.y = GROUND_AT(g_gameFrame->m_game.m_centerX, g_gameFrame->m_game.m_centerZ) - 85.0f;
                    }
                }
            }
        }
        break;
    }
    case 0xC: case 0xD: case 0x17: case 0x18: case 0x35:
    case 0x3A: case 0x3B: case 0x3C: {
        CBattleActor* t = actor->m_target;
        CBattleMagic* m = NEW_MAGIC(actor, actor);
        m->m_pos.x = actor->m_pos.x;
        m->m_pos.z = actor->m_pos.z;
        m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
        m->m_rot.y = 0;
        m->m_radius = 0;
        break;
    }
    case 0x3D:
        SpawnRecall(index, isPlayer, 6);
        break;
    default:
        // The other spells are placed by their target kind.
        switch (g_magicTable.GetMagicTypeInfo(magicId)->targetType) {
        case 1:     // all allies
            if (isPlayer) {
                for (i = 0; i < m_battlePartyCount; i++) {
                    if (m_chars[m_party[i]].m_battleObj) {
                        CBattleActor* t = m_chars[m_party[i]].m_battleObj;
                        NEW_MAGIC(actor, t);
                    }
                }
            } else {
                for (i = 0; i < 6; i++) {
                    if (m_enemies[i].m_battleObj) {
                        CBattleActor* t = m_enemies[i].m_battleObj;
                        NEW_MAGIC(actor, t);
                    }
                }
            }
            break;
        case 3:     // all enemies
            if (isPlayer) {
                for (i = 0; i < 6; i++) {
                    if (m_enemies[i].m_battleObj) {
                        CBattleActor* t = m_enemies[i].m_battleObj;
                        NEW_MAGIC(actor, t);
                    }
                }
            } else {
                for (i = 0; i < m_battlePartyCount; i++) {
                    if (m_chars[m_party[i]].m_battleObj) {
                        CBattleActor* t = m_chars[m_party[i]].m_battleObj;
                        NEW_MAGIC(actor, t);
                    }
                }
            }
            break;
        case 0:     // one ally
        case 2: {   // one enemy
            CBattleActor* t = actor->m_target;
            if (t->m_reflectMagic) {
                t->Message(NULL, MSG_SET_MAGIC_REFLECT, 0, 0, 0);
                NEW_MAGIC(t, actor);
            } else if (t->m_blockMagic) {
                t->Message(NULL, MSG_SET_MAGIC_BLOCK, 0, 0, 0);
            } else {
                NEW_MAGIC(actor, t);
            }
            break;
        }
        case 4: {   // a point: the caster's walk target
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = actor->m_destX;
            m->m_pos.z = actor->m_destZ;
            m->m_pos.y = GROUND_AT(actor->m_destX, actor->m_destZ);
            break;
        }
        case 5: {   // the battlefield centre
            CBattleActor* t = actor->m_target;
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = g_gameFrame->m_game.m_centerX;
            m->m_pos.z = g_gameFrame->m_game.m_centerZ;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
            break;
        }
        case 6: {   // the environment: also the centre
            CBattleActor* t = actor->m_target;
            CBattleMagic* m = NEW_MAGIC(actor, actor);
            m->m_pos.x = g_gameFrame->m_game.m_centerX;
            m->m_pos.z = g_gameFrame->m_game.m_centerZ;
            m->m_pos.y = GROUND_AT(m->m_pos.x, m->m_pos.z);
            break;
        }
        }
    }
#if defined(ARC_FAMILY_2001)
    // The 2001 family does not translate (the argument is passed as is).
    actor->ShowCaption(g_magicTable.GetMagicTypeInfo(actor->m_skillId)->name.c_str());
#else
    actor->ShowCaption(Translate(g_magicTable.GetMagicTypeInfo(actor->m_skillId)->name.c_str()));
#endif
}

// a spell hit from one fighter on another. An illusion double
// only shows the spell; its hit does nothing.
void CSession::MagicHit(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                        int spell, CActor* sender, int illusion)
{
    if (illusion)
        return;
    MagicEffect(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, spell, sender);
}

// The heal and cure spells 0-2 and 5-10. The magic page of the menu calls it too, with both
// isPlayer flags set (casting from the diary).
void CSession::SupportMagic(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                            int spell)
{
    // The status before the spell: a heal on an undead target is
    // checked against it at the end.
    int prevStatus;
    if (dstIsPlayer)
        prevStatus = m_chars[m_party[dstIndex]].m_status;
    else
        prevStatus = m_enemies[dstIndex].m_status;

    // The status bits the spell record sets (#stateid), one at a time.
    int setBits = g_magicTable.GetMagicTypeInfo(spell)->stateBits;
    if (setBits) {
        if (dstIsPlayer) {
            for (int k = 0; k < 8; k++) {
                int mask = 1 << k;
                int bit = setBits & mask;
                if (bit)
                    SetStatus(&m_chars[m_party[dstIndex]], bit, 1);
            }
        } else {
            for (int k = 0; k < 8; k++) {
                int mask = 1 << k;
                int bit = setBits & mask;
                if (bit)
                    SetEnemyStatus(&m_enemies[dstIndex], bit, 1);
            }
        }
    }
    // ...and the bits it clears (#restorestateid).
    int clearBits = g_magicTable.GetMagicTypeInfo(spell)->restoreBits;
    if (clearBits) {
        if (dstIsPlayer) {
            for (int k = 0; k < 8; k++) {
                int mask = 1 << k;
                int bit = clearBits & mask;
                if (bit)
                    SetStatus(&m_chars[m_party[dstIndex]], bit, 0);
            }
        } else {
            for (int k = 0; k < 8; k++) {
                int mask = 1 << k;
                int bit = clearBits & mask;
                if (bit)
                    SetEnemyStatus(&m_enemies[dstIndex], bit, 0);
            }
        }
    }

    // The surgical gloves ("\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9") on the caster work the
    // spell twice. srcIndex is always read as a party slot, even for an
    // enemy caster (bug).
    int times = 1;
    // BUG-BATTLE-006: surgical gloves are checked on the wrong caster when an enemy heals.
    if (srcIsPlayer
        && (g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetAccessory1())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"
            || g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetAccessory2())->m_key == "\xbc\xf6\xbc\xfa\xc0\xe5\xb0\xa9"))
        times = 2;

    for (int i = 0; i < times; i++) {
        switch (spell) {
        case 0:     // 25 % of the HP
            if (dstIsPlayer) {
                m_chars[m_party[dstIndex]].m_hp += m_chars[m_party[dstIndex]].m_maxHp / 4;
                if (m_chars[m_party[dstIndex]].m_hp > m_chars[m_party[dstIndex]].m_maxHp)
                    m_chars[m_party[dstIndex]].m_hp = m_chars[m_party[dstIndex]].m_maxHp;
            } else {
                m_enemies[dstIndex].m_hp += m_enemies[dstIndex].m_maxHp / 4;
                if (m_enemies[dstIndex].m_hp > m_enemies[dstIndex].m_maxHp)
                    m_enemies[dstIndex].m_hp = m_enemies[dstIndex].m_maxHp;
            }
            break;
        case 1:     // 50 % of the HP
            if (dstIsPlayer) {
                m_chars[m_party[dstIndex]].m_hp += m_chars[m_party[dstIndex]].m_maxHp / 2;
                if (m_chars[m_party[dstIndex]].m_hp > m_chars[m_party[dstIndex]].m_maxHp)
                    m_chars[m_party[dstIndex]].m_hp = m_chars[m_party[dstIndex]].m_maxHp;
            } else {
                m_enemies[dstIndex].m_hp += m_enemies[dstIndex].m_maxHp / 2;
                if (m_enemies[dstIndex].m_hp > m_enemies[dstIndex].m_maxHp)
                    m_enemies[dstIndex].m_hp = m_enemies[dstIndex].m_maxHp;
            }
            break;
        case 2:     // all of the HP
            if (dstIsPlayer)
                m_chars[m_party[dstIndex]].m_hp = m_chars[m_party[dstIndex]].m_maxHp;
            else
                m_enemies[dstIndex].m_hp = m_enemies[dstIndex].m_maxHp;
            break;
        case 5:     // cure everything but poison and curse
            if (dstIsPlayer) {
                SetStatus(&m_chars[m_party[dstIndex]], 0x08, 0);   // PANIC
                SetStatus(&m_chars[m_party[dstIndex]], 0x20, 0);   // STONE
                SetStatus(&m_chars[m_party[dstIndex]], 0x40, 0);   // UNDEAD
                SetStatus(&m_chars[m_party[dstIndex]], 0x80, 0);   // DYING
            } else {
                SetEnemyStatus(&m_enemies[dstIndex], 0x08, 0);
                SetEnemyStatus(&m_enemies[dstIndex], 0x20, 0);
                SetEnemyStatus(&m_enemies[dstIndex], 0x40, 0);
                SetEnemyStatus(&m_enemies[dstIndex], 0x80, 0);
            }
            break;
        case 6:     // cure the curse
            if (dstIsPlayer)
                SetStatus(&m_chars[m_party[dstIndex]], 0x10, 0);
            else
                SetEnemyStatus(&m_enemies[dstIndex], 0x10, 0);
            break;
        case 7:     // cure "unable to fight"
            if (dstIsPlayer)
                SetStatus(&m_chars[m_party[dstIndex]], 0x80, 0);
            else
                SetEnemyStatus(&m_enemies[dstIndex], 0x80, 0);
            break;
        // 8-10 are the whole-party versions of 0-2. Spreading them over
        // the party is the caller's job; here they are copies.
        case 8:
            if (dstIsPlayer) {
                m_chars[m_party[dstIndex]].m_hp += m_chars[m_party[dstIndex]].m_maxHp / 4;
                if (m_chars[m_party[dstIndex]].m_hp > m_chars[m_party[dstIndex]].m_maxHp)
                    m_chars[m_party[dstIndex]].m_hp = m_chars[m_party[dstIndex]].m_maxHp;
            } else {
                m_enemies[dstIndex].m_hp += m_enemies[dstIndex].m_maxHp / 4;
                if (m_enemies[dstIndex].m_hp > m_enemies[dstIndex].m_maxHp)
                    m_enemies[dstIndex].m_hp = m_enemies[dstIndex].m_maxHp;
            }
            break;
        case 9:
            if (dstIsPlayer) {
                m_chars[m_party[dstIndex]].m_hp += m_chars[m_party[dstIndex]].m_maxHp / 2;
                if (m_chars[m_party[dstIndex]].m_hp > m_chars[m_party[dstIndex]].m_maxHp)
                    m_chars[m_party[dstIndex]].m_hp = m_chars[m_party[dstIndex]].m_maxHp;
            } else {
                m_enemies[dstIndex].m_hp += m_enemies[dstIndex].m_maxHp / 2;
                if (m_enemies[dstIndex].m_hp > m_enemies[dstIndex].m_maxHp)
                    m_enemies[dstIndex].m_hp = m_enemies[dstIndex].m_maxHp;
            }
            break;
        case 10:
            if (dstIsPlayer)
                m_chars[m_party[dstIndex]].m_hp = m_chars[m_party[dstIndex]].m_maxHp;
            else
                m_enemies[dstIndex].m_hp = m_enemies[dstIndex].m_maxHp;
            break;
        default:
            // 3 and 4 (attack up and down) only work in battle.
            // "This magic cannot be used from the diary."
            ShowError("\xb4\xd9\xc0\xcc\xbe\xee\xb8\xae\xbf\xa1\xbc\xad\xb4\xc2 \xbe\xb5 \xbc\xf6 \xbe\xf8\xb4\xc2 \xb8\xb6\xb9\xfd\xc0\xd4\xb4\xcf\xb4\xd9.");
            break;
        }
    }

    // Healing an undead target knocks it out, after the HP were raised.
    switch (spell) {
    case 0: case 1: case 2: case 8: case 9: case 10:
        if (prevStatus & 0x40) {
            if (dstIsPlayer)
                SetStatus(&m_chars[m_party[dstIndex]], 0x80, 1);
            else
                SetEnemyStatus(&m_enemies[dstIndex], 0x80, 1);
        }
    }
}

// Short names for the target's records in MagicEffect.
#define DST_CHAR    m_chars[m_party[dstIndex]]
#define DST_ENEMY   m_enemies[dstIndex]

// what spell `spell` does to its target: the status bits of
// the spell record, the damage (attack spells), the event flag, then the
// spell's own effect. `sender` is
// the spell object; it is passed on in the messages to the target.
void CSession::MagicEffect(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                           int spell, CActor* sender)
{
    CBattleActor* srcActor = NULL;
    int casterElement;
    if (srcIsPlayer) {
        srcActor = m_chars[m_party[srcIndex]].m_battleObj;
        // Stat 9 of the weapon: the element of the caster's attacks.
        casterElement = g_itemTable.GetItem(m_chars[m_party[srcIndex]].GetWeapon())->Get(9);
    } else {
        srcActor = m_enemies[srcIndex].m_battleObj;
        casterElement = m_enemies[srcIndex].m_element;
    }
    // BUG-BATTLE-024: the spell's dead-target check looks at the caster's target, not at the fighter being hit.
    CBattleActor* hitActor = dstIsPlayer ? DST_CHAR.m_battleObj : DST_ENEMY.m_battleObj;
    if (hitActor != NULL && hitActor->m_state == 0x272B) {
        if (!srcIsPlayer || !dstIsPlayer
            || g_magicTable.GetMagicTypeInfo(spell)->name != "\xb8\xae\xc0\xfa\xb7\xba\xbc\xc7")
            return;
    }

    CBattleActor* defender = NULL;
    int prevStatus;
    if (dstIsPlayer) {
        defender = DST_CHAR.m_battleObj;
        prevStatus = DST_CHAR.m_status;
        if (defender->m_hitImmuneTicks)
            return;
    } else {
        defender = DST_ENEMY.m_battleObj;
        prevStatus = DST_ENEMY.m_status;
        if (defender->m_hitImmuneTicks)
            return;
    }

    std::string spellKey = g_magicTable.GetMagicTypeInfo(spell)->name;

    // The status bits of the spell record. The support spells (0-2, 5-10)
    // leave this to SupportMagic, which applies them itself.
    switch (spell) {
    case 0: case 1: case 2:
    case 5: case 6: case 7: case 8: case 9: case 10:
        break;
    default: {
        int setBits = g_magicTable.GetMagicTypeInfo(spell)->stateBits;
        if (setBits) {
            if (dstIsPlayer) {
                for (int k = 0; k < 8; k++) {
                    int mask = 1 << k;
                    int bit = setBits & mask;
                    if (bit)
                        SetStatus(&DST_CHAR, bit, 1);
                }
            } else {
                for (int k = 0; k < 8; k++) {
                    int mask = 1 << k;
                    int bit = setBits & mask;
                    if (bit)
                        SetEnemyStatus(&DST_ENEMY, bit, 1);
                }
            }
        }
        int clearBits = g_magicTable.GetMagicTypeInfo(spell)->restoreBits;
        if (clearBits) {
            if (dstIsPlayer) {
                for (int k = 0; k < 8; k++) {
                    int mask = 1 << k;
                    int bit = clearBits & mask;
                    if (bit)
                        SetStatus(&DST_CHAR, bit, 0);
                }
            } else {
                for (int k = 0; k < 8; k++) {
                    int mask = 1 << k;
                    int bit = clearBits & mask;
                    if (bit)
                        SetEnemyStatus(&DST_ENEMY, bit, 0);
                }
            }
        }
        break;
    }
    }

    // Attack spells (record kind 0) work out their damage.
    int spellDamage = 0;
    if (g_magicTable.GetMagicTypeInfo(spell)->kind == 0)
        spellDamage = MagicDamage(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, spell);

    // Event flag "__magicattack" + target + spell name.
    if (dstIsPlayer)
        SetMagicAttackFlag(DST_CHAR.m_engName, spellKey);
    else
        SetMagicAttackFlag(DST_ENEMY.m_name, spellKey);

    switch (spell) {
    case 0: case 1: case 2:
    case 5: case 6: case 7: case 8: case 9: case 10:
        SupportMagic(srcIndex, srcIsPlayer, dstIndex, dstIsPlayer, spell);
        break;
    case 3:     // attack +15 %
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct0 = 115;
            DST_CHAR.UpdateStats();
        } else {
            int atk = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(DST_ENEMY.m_type.c_str())).phyAtk;
            DST_ENEMY.m_attack = atk * 115 / 100;
        }
        break;
    case 4:     // attack -15 %, not on the special bosses
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct0 = 85;
            DST_CHAR.UpdateStats();
        } else if (!IsBoss(dstIndex)) {
            int atk = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(DST_ENEMY.m_type.c_str())).phyAtk;
            DST_ENEMY.m_attack = atk * 85 / 100;
        }
        break;
    case 14:    // defence +20 %
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct1 = 120;
            DST_CHAR.UpdateStats();
        } else {
            int def = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(DST_ENEMY.m_type.c_str())).phyDef;
            DST_ENEMY.m_stat6C = def * 120 / 100;
        }
        break;
    case 15:
        break;
    case 17: case 19:   // speed -15 %, not on the special bosses
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct3 = 85;
            DST_CHAR.UpdateStats();
        } else if (!IsBoss(dstIndex)) {
            int spd = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(DST_ENEMY.m_type.c_str())).spd;
            DST_ENEMY.m_speed = spd * 85 / 100;
        }
        UpdateBattleSpeeds();
        break;
    case 18:    // speed +15 %
        if (dstIsPlayer) {
            DST_CHAR.m_battlePct3 = 115;
            DST_CHAR.UpdateStats();
        } else {
            int spd = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(DST_ENEMY.m_type.c_str())).spd;
            DST_ENEMY.m_speed = spd * 115 / 100;
        }
        UpdateBattleSpeeds();
        break;
    case 27:    // 1 % of HP and MP (BP) back
        if (dstIsPlayer) {
            DST_CHAR.m_hp += DST_CHAR.m_maxHp / 100 + 1;
            if (DST_CHAR.m_hp > DST_CHAR.m_maxHp)
                DST_CHAR.m_hp = DST_CHAR.m_maxHp;
            DST_CHAR.m_mp += DST_CHAR.m_maxMp / 100 + 1;
            if (DST_CHAR.m_mp > DST_CHAR.m_maxMp)
                DST_CHAR.m_mp = DST_CHAR.m_maxMp;
        } else if (((CBattleEnemy*)defender)->m_1E8 == 0) {
            DST_ENEMY.m_hp += DST_ENEMY.m_maxHp / 100 + 1;
            if (DST_ENEMY.m_hp > DST_ENEMY.m_maxHp)
                DST_ENEMY.m_hp = DST_ENEMY.m_maxHp;
            DST_ENEMY.m_bp += DST_ENEMY.m_maxBp / 100 + 1;
            if (DST_ENEMY.m_bp > DST_ENEMY.m_maxBp)
                DST_ENEMY.m_bp = DST_ENEMY.m_maxBp;
        }
        break;
    case 30:    // half of the MP (BP)
        if (dstIsPlayer)
            DST_CHAR.m_mp = DST_CHAR.m_mp / 2;
        else
            DST_ENEMY.m_bp = DST_ENEMY.m_bp / 2;
        break;
    case 12:    // hits only enemies of element 3; nothing on the party
        if (dstIsPlayer) {
        } else if (DST_ENEMY.m_element == 3) {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 0);
        }
        break;
    case 13: case 59:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2745, 0, 0, 0);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(sender, 0x2745, 0, 0, 0);
        }
        break;
    case 60:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 0);
            t->Message(sender, 0x2745, 0, 0, 0);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 0);
            t->Message(sender, 0x2745, 0, 0, 0);
        }
        break;
    case 20: case 21: case 22:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 0);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 2);
        }
        break;
    case 23:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2746, 0, 0, 0);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            if (((CBattleEnemy*)t)->m_1E8 == 0)
                t->Message(sender, 0x2746, 0, 0, 0);
        }
        break;
    case 24:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 0);
            t->Message(sender, 0x2746, 0, 0, 0);
            t->ShowDamage(spellDamage, 1, 0, 0, 0, 0, 0);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            if (((CBattleEnemy*)t)->m_1E8 == 0) {
                t->Message(sender, 0x2742, spellDamage, 0, 0);
                t->Message(sender, 0x2746, 0, 0, 0);
                t->ShowDamage(spellDamage, 0, 0, 0, 0, 0, 0);
            }
        }
        break;
    case 25:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2748, spellDamage, 0, 0);
            t->SpawnEffect(0xD8);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            if (((CBattleEnemy*)t)->m_1E8 == 0) {
                t->Message(sender, 0x2748, spellDamage, 0, 0);
                t->SpawnEffect(0xD8);
            }
        }
        break;
    case 26:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2747, 0, 0, 0);
            t->SpawnEffect(0xDA);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            if (((CBattleEnemy*)t)->m_1E8 == 0) {
                t->Message(sender, 0x2747, 0, 0, 0);
                t->SpawnEffect(0xDA);
            }
        }
        break;
    case 28:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2749, 0, 0, 0);
        } else if (((CBattleEnemy*)defender)->m_1E8 == 0) {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(sender, 0x2749, 0, 0, 0);
        }
        break;
    case 33:    // stone at half HP or less
        if (dstIsPlayer) {
            if (DST_CHAR.m_hp <= DST_CHAR.m_maxHp / 2) {
                CBattleActor* t = DST_CHAR.m_battleObj;     // not used
                SetStatus(&DST_CHAR, 0x20, 1);
            }
        } else {
            if (DST_ENEMY.m_hp <= DST_ENEMY.m_maxHp / 2) {
                CBattleActor* t = DST_ENEMY.m_battleObj;    // not used
                SetEnemyStatus(&DST_ENEMY, 0x20, 1);
            }
        }
        break;
    case 11: case 16: case 29: case 31: case 32:
    case 34: case 35: case 36: case 37: case 38: case 39: case 40: case 41:
    case 42: case 43: case 44: case 45: case 46: case 47: case 48: case 49:
    case 50: case 51: case 52: case 53: case 57: case 58:
        // Plain damage. The Amber Blast armour
        // ("\xbe\xda\xb9\xf6\xba\xea\xb7\xa1\xbd\xba\xc6\xae") sends 20 % of it back.
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 0);
            if (g_itemTable.GetItem(m_chars[m_party[t->m_slot]].GetBody())->m_key == "\xbe\xda\xb9\xf6\xba\xea\xb7\xa1\xbd\xba\xc6\xae") {
                if (srcIsPlayer) {
                    CBattleActor* s = m_chars[m_party[srcIndex]].m_battleObj;
                    s->Message(sender, 0x2742, spellDamage * 20 / 100, 0, 0);
                } else {
                    CBattleActor* s = m_enemies[srcIndex].m_battleObj;
                    s->Message(sender, 0x2742, spellDamage * 20 / 100, 0, 0);
                }
            }
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(sender, 0x2742, spellDamage, 0, 0);
        }
        break;
    case 54:    // an illusion double of the target
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            g_gameFrame->GetWorld()->AddIllusion(t);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            g_gameFrame->GetWorld()->AddIllusion(t);
        }
        break;
    case 55:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(NULL, 0x274B, 1, 0, 0);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(NULL, 0x274B, 1, 0, 0);
        }
        break;
    case 56:
        if (dstIsPlayer) {
            CBattleActor* t = DST_CHAR.m_battleObj;
            t->Message(NULL, 0x274C, 1, 0, 0);
        } else {
            CBattleActor* t = DST_ENEMY.m_battleObj;
            t->Message(NULL, 0x274C, 1, 0, 0);
        }
        break;
    default:
        ShowError("Invalid Magic");
        Trace(spell);
        break;
    }

    // A heal (or spell 27) on an undead target knocks it out.
    switch (spell) {
    case 0: case 1: case 2: case 8: case 9: case 10: case 27:
        if (prevStatus & 0x40) {
            if (dstIsPlayer)
                SetStatus(&DST_CHAR, 0x80, 1);
            else
                SetEnemyStatus(&DST_ENEMY, 0x80, 1);
        }
    }

    // A holy weapon against an undead target.
    if (casterElement == 5 && (prevStatus & 0x40))
        defender->Message(NULL, 0x2739, 0, 0, 0);
}

#undef DST_CHAR
#undef DST_ENEMY

// fourteen empty methods, 13 bytes each, with no
// callers. The bodies were empty in the source (or emptied before
// release); only the argument counts (the ret sizes) are known. They are
// __thiscall, but their class is not known; they are put on CSession
// here because they sit in this file.
void CSession::Empty5E8512(int a, int b, int c, int d) {}
void CSession::Empty5E851F(int a, int b, int c, int d) {}
void CSession::Empty5E852C(int a, int b, int c) {}
void CSession::Empty5E8539(int a, int b, int c) {}
void CSession::Empty5E8546(int a, int b, int c, int d) {}
void CSession::Empty5E8553(int a, int b, int c) {}
void CSession::Empty5E8560(int a, int b, int c) {}
void CSession::Empty5E856D(int a, int b, int c, int d) {}
void CSession::Empty5E857A(int a, int b, int c, int d) {}
void CSession::Empty5E8587(int a, int b, int c) {}
void CSession::Empty5E8594(int a, int b, int c) {}
void CSession::Empty5E85A1(int a, int b, int c, int d) {}
void CSession::Empty5E85AE(int a, int b, int c) {}
void CSession::Empty5E85BB(int a, int b, int c) {}

// Sizz cannot learn the pure water spells and Ai cannot learn
// the pure wind spells; those belong to the other of the pair.
int CSession::CanLearnMagic(int charId, int spell)
{
    if (m_chars[charId].m_engName == "sizz" || m_chars[charId].m_engName == "sizz2") {
        if (g_magicTable.GetMagicTypeInfo(spell)->costWater != 0
            && g_magicTable.GetMagicTypeInfo(spell)->costFire == 0
            && g_magicTable.GetMagicTypeInfo(spell)->costWind == 0
            && g_magicTable.GetMagicTypeInfo(spell)->costEarth == 0)
            return 0;
    }
    if (m_chars[charId].m_engName == "ai") {
        if (g_magicTable.GetMagicTypeInfo(spell)->costWater == 0
            && g_magicTable.GetMagicTypeInfo(spell)->costFire == 0
            && g_magicTable.GetMagicTypeInfo(spell)->costWind != 0
            && g_magicTable.GetMagicTypeInfo(spell)->costEarth == 0)
            return 0;
    }
    return 1;
}

// the event command addmagic: teach character `charId` the
// spell called `name`. A refusal from CanLearnMagic is silent.
void CSession::AddMagic(int charId, std::string name)
{
    if (m_chars[charId].m_usesMagic != 1) {
        // "Not a magic user"
        ShowError("\xb8\xc5\xc1\xf7\xb8\xc7\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9");
        return;
    }
    int spell = g_magicTable.Find(name.c_str());
    if (spell != -1) {
        if (CanLearnMagic(charId, spell))
            m_chars[charId].m_learned[spell] = 1;
        return;
    } else {
        // "This player cannot have this spell."
        ShowError("\xc0\xcc\xc7\xc3\xb7\xb9\xc0\xcc\xbe\xee\xb0\xa1 \xb0\xa1\xc1\xfa\xbc\xf6\xc0\xd6\xb4\xc2 \xb8\xb6\xb9\xfd\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9.");
    }
}

// forget the spell called `name` (the unequip routine removes
// spells an item granted). An unknown name gives index -1 and clears
// the gauge just before the array (bug).
void CSession::ForgetMagic(int charId, std::string name)
{
    if (m_chars[charId].m_usesMagic != 1) {
        ShowError("\xb8\xc5\xc1\xf7\xb8\xc7\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9");
        return;
    }
    // BUG-BATTLE-025: forgetting an unknown spell writes m_learned[-1].
    int spellId = g_magicTable.Find(name.c_str());
    if (spellId >= 0)
        m_chars[charId].m_learned[spellId] = 0;
}

// magic defence: the final defence of a party member, the
// magic defence of an enemy.
int CSession::MagicDefense(int index, int isPlayer)
{
    int def = 0;
    if (isPlayer) {
        int c = m_party[index];
        def += m_chars[c].GetDefense();
    } else
        def += m_enemies[index].m_magicDef;
    return def;
}

// magic attack: the caster's base (magic power, or an
// enemy's attack) plus the spell's #power, or times #power percent when
// the power was written as a percentage. Curse halves it.
int CSession::MagicAttack(int index, int isPlayer, int spell)
{
    int atk = 0;
    int status;
    if (isPlayer) {
        int c = m_party[index];
        if (g_magicTable.GetMagicTypeInfo(spell)->powerSign) {
            atk += m_chars[c].GetMagicPower();
            atk *= g_magicTable.GetMagicTypeInfo(spell)->power;
            atk /= 100;
        } else {
            atk += m_chars[c].GetMagicPower();
            atk += g_magicTable.GetMagicTypeInfo(spell)->power;
        }
        status = m_chars[c].m_status;
    } else {
        if (g_magicTable.GetMagicTypeInfo(spell)->powerSign) {
            atk += m_enemies[index].m_attack;
            atk *= g_magicTable.GetMagicTypeInfo(spell)->power;
            atk /= 100;
        } else {
            atk += m_enemies[index].m_attack;
            atk += g_magicTable.GetMagicTypeInfo(spell)->power;
        }
        status = m_enemies[index].m_status;
    }
    if (status & 0x10)      // CURSE
        atk /= 2;
    return atk;
}

// the damage of attack spell `spell` from one fighter on
// another. The plan is the one of melee damage.
int CSession::MagicDamage(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                          int spell)
{
    int atkBoost;       // percent applied to the final damage
    int atkLevel;
    int defense;        // the target's magic defence
    int vicElement;     // the target's element
    int magAtk;         // the caster's magic attack
    float fromY;        // the caster's height
    int result;
    int defLevel;
    int srcElem;        // the spell's element
    int flag;           // set when the gap reached the table end (not read)
    int defBonus;       // percent applied to the target's defence
    float dstHeight;

    flag = 0;
    result = 0;
    atkLevel = GetLevel(srcIndex, srcIsPlayer);
    defLevel = GetLevel(dstIndex, dstIsPlayer);
    atkBoost = 100;
    defBonus = 100;
    // 1. Level gap: an enemy above a party target hits harder; a party
    // caster below an enemy target meets a stronger defence.
    if (!srcIsPlayer && dstIsPlayer && atkLevel > defLevel) {
        int gap = atkLevel - defLevel - 1;
        if (gap >= 25)
            gap = 24;
        atkBoost += m_levelFactor[gap];
    }
    if (!dstIsPlayer && srcIsPlayer && defLevel > atkLevel) {
        int gap = defLevel - atkLevel - 1;
        if (gap >= 25) {
            gap = 24;
            flag = 1;
        }
        defBonus += m_levelFactor[gap];
    }
    // 2. and 3. The magic attack; a ruby necklace on a party target
    // takes a fifth off.
    magAtk = MagicAttack(srcIndex, srcIsPlayer, spell);
    if (dstIsPlayer
        && g_itemTable.GetItem(m_chars[m_party[dstIndex]].GetNeck())->m_key
               == "\xb7\xe7\xba\xf1\xb3\xd7\xc5\xac\xb8\xae\xbd\xba")
        magAtk = magAtk * 80 / 100;
    // 4. and 5. Magic defence and the base damage.
    defense = MagicDefense(dstIndex, dstIsPlayer) * defBonus / 100;
    {
        // The levels again, read directly this time.
        int dstLv;
        int srcLv;
        if (srcIsPlayer)
            srcLv = m_chars[m_party[srcIndex]].m_level;
        else
            srcLv = m_enemies[srcIndex].m_level;
        if (dstIsPlayer)
            dstLv = m_chars[m_party[dstIndex]].m_level;
        else
            dstLv = m_enemies[dstIndex].m_level;
        result = BaseDamage(magAtk, srcLv, defense, dstLv, srcIsPlayer, dstIsPlayer);
    }
    if (result < 0)
        result = 0;
    // 6. Element. The fire test reads a party record even for an enemy
    // target (the same test as in skill damage).
    srcElem = g_magicTable.GetMagicTypeInfo(spell)->element;
    vicElement = DefenseElement(dstIndex, dstIsPlayer);
    result = ElementDamage(result, srcElem, vicElement);
    // BUG-BATTLE-044: spell damage reads a party flag for enemy targets.
    if (dstIsPlayer && m_chars[m_party[dstIndex]].m_flag6F8 && srcElem == 3)
        result /= 2;
    // 7. Height, a random spread of -10 % .. +10 %, the level boost, and
    // the enemy divisor.
    fromY = GetHeight(srcIndex, srcIsPlayer);
    dstHeight = GetHeight(dstIndex, dstIsPlayer);
    result = HeightSpread(result, fromY, dstHeight);
    result = result + Rand(result / 5) - result / 10;
    result = result * atkBoost / 100;
    if (!srcIsPlayer) {
        result /= 3;
        if (!dstIsPlayer)
            result *= 3;
    }
    return result ? result : 1;
}

// -1 for either kind of fighter. No callers; perhaps a
// placeholder for a spell choice that was never written.
int CSession::NoMagic(int index, int isPlayer)
{
    if (isPlayer) {
        int none = -1;
        return none;
    } else {
        int none = -1;
        return none;
    }
}

// the spell with the highest #power that the fighter can use,
// or -1. No callers. A party member's spells are read from the second
// array as a list that ends at the first 0 (see Session.h).
int CSession::StrongestMagic(int index, int isPlayer)
{
    if (isPlayer) {
        int c = m_party[index];
        int power;
        int choice;
        int id;
        int i;
        if (m_chars[c].m_usesMagic == 0)
            // "Oops, a skill user." The search carries on regardless.
            ShowError("\xbe\xd1 \xbd\xba\xc5\xb3\xb8\xc7\xc0\xd4\xb4\xcf\xb4\xd9.");
        power = 0;
        choice = -1;
        for (i = 0; (id = m_chars[c].m_abilityList[i]) != 0; i++) {
            if (g_magicTable.GetMagicTypeInfo(id)->power > power) {
                int why = 0;
                if (CanCast(index, id, &why)) {
                    power = g_magicTable.GetMagicTypeInfo(id)->power;
                    choice = id;
                }
            }
        }
        return choice;
    } else {
        int power;
        int choice;
        int i;
        power = 0;
        choice = -1;
        for (i = 0; i < 5; i++) {
            if (m_enemies[index].m_isMagic[i]
                && m_enemies[index].m_abilityId[i] != -1
                && g_magicTable.GetMagicTypeInfo(m_enemies[index].m_abilityId[i])->power > power) {
                power = g_magicTable.GetMagicTypeInfo(m_enemies[index].m_abilityId[i])->power;
                choice = m_enemies[index].m_abilityId[i];
            }
        }
        return choice;
    }
}

// the same for the lowest #power. The enemy branch starts
// from 0 instead of 10000, so it never finds a spell (bug).
int CSession::WeakestMagic(int index, int isPlayer)
{
    if (isPlayer) {
        int c = m_party[index];
        int power;
        int choice;
        int id;
        int i;
        if (m_chars[c].m_usesMagic == 0)
            ShowError("\xbe\xd1 \xbd\xba\xc5\xb3\xb8\xc7\xc0\xd4\xb4\xcf\xb4\xd9.");
        power = 10000;
        choice = -1;
        for (i = 0; (id = m_chars[c].m_abilityList[i]) != 0; i++) {
            if (g_magicTable.GetMagicTypeInfo(id)->power < power) {
                int why = 0;
                if (CanCast(index, id, &why)) {
                    power = g_magicTable.GetMagicTypeInfo(id)->power;
                    choice = id;
                }
            }
        }
        return choice;
    } else {
        int power;
        int choice;
        int i;
        // BUG-BATTLE-026: the weakest-spell search never finds an enemy spell.
        power = 10000;
        choice = -1;
        for (i = 0; i < 5; i++) {
            if (m_enemies[index].m_isMagic[i]
                && m_enemies[index].m_abilityId[i] != -1
                && g_magicTable.GetMagicTypeInfo(m_enemies[index].m_abilityId[i])->power < power) {
                power = g_magicTable.GetMagicTypeInfo(m_enemies[index].m_abilityId[i])->power;
                choice = m_enemies[index].m_abilityId[i];
            }
        }
        return choice;
    }
}

// does the fighter have the spell? A party member must have
// learned it; an enemy must carry it in one of its five spell entries.
int CSession::HasMagic(int index, int isPlayer, int spell)
{
    int i;
    if (isPlayer)
        return m_chars[m_party[index]].m_learned[spell];
    for (i = 0; i < 5; i++)
        if (m_enemies[index].m_isMagic[i] && m_enemies[index].m_abilityId[i] == spell)
            return 1;
    return 0;
}

// has character `charId` learned `spell`? Always 0 when
// `check` is 0.
int CSession::KnowsMagic(int charId, int check, int spell)
{
    if (check)
        return m_chars[charId].m_learned[spell];
    return 0;
}
