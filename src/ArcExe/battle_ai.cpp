// battle_ai.cpp - the battle AI of CSession. It decides what a
// fighter that is not under direct control does next.
//
// The only caller of Decide is the turn code, which hands the decision
// record m_decision to the fighter's battle object. Enemies pick a
// behaviour from their #tactics by HP band; party members from their
// tactic word. The behaviours fill in m_decision with the help of the
// target choosers below.

#include "Common.h"
#include "App.h"
#include "ArcturusActor.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "BattleActor.h"
#include "Magic.h"
#include "Item.h"
#include "Skill.h"
#include "Session.h"
#include "PlaneConsts.h"

// choose a behaviour for fighter `index` (an enemy record, or
// a party slot when isPlayer) and run it.
void CSession::AiDecide(int index, int isPlayer)
{
    if (isPlayer) {
        int slot = m_party[index];
        int tac = m_chars[slot].m_tactic;
        if (tac == 0 && (m_chars[slot].m_status & 8) == 0)
            ShowError("\xc0\xcc\xb7\xb1..");
        int high;
        int upp;
        int lower;
        int bt;
        switch (tac) {
        case 0:
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            high = m_tacticPreset[tac - 1] >> 24 & 0xFF;
            upp = m_tacticPreset[tac - 1] >> 16 & 0xFF;
            lower = m_tacticPreset[tac - 1] >> 8 & 0xFF;
            bt = m_tacticPreset[tac - 1] & 0xFF;
            break;
        case 5:
            high = m_chars[slot].m_customTactic >> 24 & 0xFF;
            upp = m_chars[slot].m_customTactic >> 16 & 0xFF;
            lower = m_chars[slot].m_customTactic >> 8 & 0xFF;
            bt = m_chars[slot].m_customTactic & 0xFF;
            break;
        default:
            ShowError("Invalid tacticsId \xb6\xf3\xb3\xd7");
        }
        int rt = (m_chars[slot].m_hp + m_chars[slot].m_mp) * 100
                  / (m_chars[slot].m_maxHp + m_chars[slot].m_maxMp);
        int bv;
        if (rt > 75)
            bv = high;
        else if (rt > 50)
            bv = upp;
        else if (rt > 25)
            bv = lower;
        else
            bv = bt;
        if (m_chars[slot].m_status & 8)
            bv = 5;
        switch (bv) {
        case 0:
            AiAttack(index, isPlayer);
            break;
        case 1:
            AiAttackReady(index, isPlayer);
            break;
        case 2:
            AiDefend(index, isPlayer);
            break;
        case 3:
            AiByAverageLevel(index, isPlayer);
            break;
        case 4:
            AiFlee(index, isPlayer);
            break;
        case 5:
            AiPanic(index, isPlayer);
            break;
        default:
            ShowError("Invalid Tactics.............");
            Trace(bv);
        }
    } else {
        int high = m_enemies[index].m_tactics[0];
        int upp = m_enemies[index].m_tactics[1];
        int lower = m_enemies[index].m_tactics[2];
        int bt = m_enemies[index].m_tactics[3];
        int rt = (m_enemies[index].m_hp + m_enemies[index].m_bp) * 100
                  / (m_enemies[index].m_maxHp + m_enemies[index].m_maxBp);
        int bv;
        if (rt > 75)
            bv = high;
        else if (rt > 50)
            bv = upp;
        else if (rt > 25)
            bv = lower;
        else
            bv = bt;
        if (m_enemies[index].m_type == "\xc4\xed\xbd\xba\xc4\xda_\xbf\xa1\xb9\xd0")
            bv = 6;
        if (m_enemies[index].m_status & 8)
            bv = 5;
        if (g_session.IsBoss(index))
            bv = 7;
        switch (bv) {
        case 0:
            AiAttack(index, isPlayer);
            break;
        case 1:
            AiAttackReady(index, isPlayer);
            break;
        case 2:
            AiDefend(index, isPlayer);
            break;
        case 3:
            AiByAverageLevel(index, isPlayer);
            break;
        case 4:
            AiFlee(index, isPlayer);
            break;
        case 5:
            AiPanic(index, isPlayer);
            break;
        case 6:
            AiEmil(index, isPlayer);
            break;
        case 7:
            AiBoss(index, isPlayer);
            break;
        default:
            ShowError("Invalid enemy Tactics.............");
            Trace(bv);
        }
    }
}

// the action for ability slot `slot` of enemy `k`: magic (9)
// when the slot's flag is set, else a skill (10).
void CSession::AiSetAbilityAction(int k, int slot)
{
    if (m_enemies[k].m_isMagic[slot])
        m_decision.m_action = 9;
    else
        m_decision.m_action = 10;
}

// pick the target for the spell or skill already in
// m_decision. A healing spell or a supporting skill goes to the fighter
// that needs it most, or else to the caster itself; otherwise the
// ability's target type decides: 0 a random opponent, 2 a random member
// of the own side, anything else the nearest opponent.
void CSession::AiPickAbilityTarget(int index, int isPlayer)
{
    CBattleActor* heal = g_session.HealTarget(isPlayer);
    if (m_decision.m_action == 9) {
        if (g_magicTable.GetMagicTypeInfo(m_decision.m_id)->kind == 1) {
            if (heal)
                m_decision.m_target = heal;
            else if (isPlayer)
                m_decision.m_target = m_chars[m_party[index]].m_battleObj;
            else
                m_decision.m_target = m_enemies[index].m_battleObj;
        } else if (g_magicTable.GetMagicTypeInfo(m_decision.m_id)->targetType == 0) {
            if (isPlayer)
                m_decision.m_target = RandomPartyFighter();
            else
                m_decision.m_target = RandomEnemyFighter();
        } else if (g_magicTable.GetMagicTypeInfo(m_decision.m_id)->targetType == 2) {
            if (isPlayer)
                m_decision.m_target = RandomEnemyFighter();
            else
                m_decision.m_target = RandomPartyFighter();
        } else if (isPlayer) {
            m_decision.m_target = NearestEnemy(index, isPlayer);
        } else {
            m_decision.m_target = NearestPartyFighter(index, isPlayer);
        }
    } else {
        if (g_skillTable.GetSkillTypeInfo(m_decision.m_id)->classType == 2) {
            if (heal)
                m_decision.m_target = heal;
            else if (isPlayer)
                m_decision.m_target = m_chars[m_party[index]].m_battleObj;
            else
                m_decision.m_target = m_enemies[index].m_battleObj;
        } else if (g_skillTable.GetSkillTypeInfo(m_decision.m_id)->targetType == 0) {
            if (isPlayer)
                m_decision.m_target = RandomPartyFighter();
            else
                m_decision.m_target = RandomEnemyFighter();
        } else if (g_skillTable.GetSkillTypeInfo(m_decision.m_id)->targetType == 2) {
            if (isPlayer)
                m_decision.m_target = RandomEnemyFighter();
            else
                m_decision.m_target = RandomPartyFighter();
        } else if (isPlayer) {
            m_decision.m_target = NearestEnemy(index, isPlayer);
        } else {
            m_decision.m_target = NearestPartyFighter(index, isPlayer);
        }
    }
}

// up to `tries` random draws over enemy k's five ability
// slots; the first filled slot becomes the decision.
void CSession::AiTryAbility(int k, int tries)
{
    for (int i = 0; i < tries; i++) {
        int slot = Rand(5);
        if (m_enemies[k].m_abilityId[slot] != -1) {
            AiSetAbilityAction(k, slot);
            m_decision.m_id = m_enemies[k].m_abilityId[slot];
            return;
        }
    }
}

// up to 100 random draws over enemy k's ability slots for one
// that fits: mode 0 an ability whose target type is `kind`, mode 1 a
// supporting one (a skill of class 1, a spell with state effects), mode
// 2 a healing one (a skill of class 2, a spell of class 2). The match
// becomes the decision, with its target.
void CSession::AiTryAbilityOfKind(int k, int kind, int mode)
{
    for (int i = 0; i < 100; i++) {
        int slot = Rand(5);
        if (m_enemies[k].m_abilityId[slot] != -1) {
            if (m_enemies[k].m_isMagic[slot]) {
                if (mode == 0) {
                    if (g_magicTable.GetMagicTypeInfo(m_enemies[k].m_abilityId[slot])->targetType == kind) {
                        AiSetAbilityAction(k, slot);
                        m_decision.m_id = m_enemies[k].m_abilityId[slot];
                        AiPickAbilityTarget(k, 0);
                        return;
                    }
                } else if (mode == 1) {
                    if (g_magicTable.GetMagicTypeInfo(m_enemies[k].m_abilityId[slot])->stateBits != 0) {
                        AiSetAbilityAction(k, slot);
                        m_decision.m_id = m_enemies[k].m_abilityId[slot];
                        AiPickAbilityTarget(k, 0);
                        return;
                    }
                } else if (mode == 2) {
                    if (g_magicTable.GetMagicTypeInfo(m_enemies[k].m_abilityId[slot])->kind == mode) {
                        AiSetAbilityAction(k, slot);
                        m_decision.m_id = m_enemies[k].m_abilityId[slot];
                        AiPickAbilityTarget(k, 0);
                        return;
                    }
                }
            } else {
                if (mode == 0) {
                    if (g_skillTable.GetSkillTypeInfo(m_enemies[k].m_abilityId[slot])->targetType == kind) {
                        AiSetAbilityAction(k, slot);
                        m_decision.m_id = m_enemies[k].m_abilityId[slot];
                        AiPickAbilityTarget(k, 0);
                        return;
                    }
                } else if (mode == 1) {
                    if (g_skillTable.GetSkillTypeInfo(m_enemies[k].m_abilityId[slot])->classType == mode) {
                        AiSetAbilityAction(k, slot);
                        m_decision.m_id = m_enemies[k].m_abilityId[slot];
                        AiPickAbilityTarget(k, 0);
                        return;
                    }
                } else if (mode == 2) {
                    if (g_skillTable.GetSkillTypeInfo(m_enemies[k].m_abilityId[slot])->classType == mode) {
                        AiSetAbilityAction(k, slot);
                        m_decision.m_id = m_enemies[k].m_abilityId[slot];
                        AiPickAbilityTarget(k, 0);
                        return;
                    }
                }
            }
        }
    }
}

// the support choice. It looks over the fighter's abilities
// for a healing one, one of target type 3, one of target type 5 and a
// status one (pairs of "found" and "which"), then takes, in order:
// healing for an undead party member (enemies only: it hurts them),
// healing for the side's weakest fighter, a type-3 or a type-5 ability
// on a coin toss each, a status ability on a fighter without one. An
// enemy falls back to a healing ability; a party member to an attack
// (AiChooseAttack).
void CSession::AiChooseSupport(int index, int isPlayer)
{
    int heal[2] = {0};
    int t3[2] = {0};
    int ty5[2] = {0};
    int stat[2] = {0};
    int why = 0;
    CBattleActor* und = g_session.UndeadPartyFighter();
    CBattleActor* party = g_session.UnaffectedPartyFighter();
    CBattleActor* foes = g_session.UnaffectedEnemy();
    CBattleActor* lowhp = g_session.HealTarget(isPlayer);
    if (isPlayer) {
        for (int i = 0; i < g_magicTable.GetCount(); i++) {
            if (m_chars[m_party[index]].m_learned[i] != 0) {
                if (m_chars[m_party[index]].m_usesMagic) {
                    if (g_magicTable.GetMagicTypeInfo(i)->kind == 1) {
                        if (g_session.CanCast(index, i, &why)) {
                            heal[0] = 1;
                            heal[1] = i;
                        }
                    } else if (g_magicTable.GetMagicTypeInfo(i)->stateBits) {
                        if (g_session.CanCast(index, i, &why)) {
                            stat[0] = 1;
                            stat[1] = i;
                        }
                    } else if (g_magicTable.GetMagicTypeInfo(i)->targetType == 3) {
                        if (g_session.CanCast(index, i, &why)) {
                            t3[0] = 1;
                            t3[1] = i;
                        }
                    } else if (g_magicTable.GetMagicTypeInfo(i)->targetType == 5
                               && g_session.CanCast(index, i, &why)) {
                        ty5[0] = 1;
                        ty5[1] = i;
                    }
                } else {
                    if (g_skillTable.GetSkillTypeInfo(i)->classType == 2 && g_session.CanUseSkill(index, i)) {
                        heal[0] = 1;
                        heal[1] = i;
                    }
                    if (g_skillTable.GetSkillTypeInfo(i)->stateBits && g_session.CanUseSkill(index, i)) {
                        stat[0] = 1;
                        stat[1] = i;
                    }
                }
            }
        }
        if (lowhp && heal[0]) {
            if (m_chars[m_party[index]].m_usesMagic)
                m_decision.m_action = 9;
            else
                m_decision.m_action = 10;
            m_decision.m_target = lowhp;
            m_decision.m_id = heal[1];
        } else if (foes && stat[0]) {
            if (m_chars[m_party[index]].m_usesMagic)
                m_decision.m_action = 9;
            else
                m_decision.m_action = 10;
            m_decision.m_target = foes;
            m_decision.m_id = stat[1];
        } else if (Rand(2) && t3[0]) {
            if (m_chars[m_party[index]].m_usesMagic)
                m_decision.m_action = 9;
            else
                m_decision.m_action = 10;
            m_decision.m_id = t3[1];
        } else if (Rand(2) && ty5[0]) {
            if (m_chars[m_party[index]].m_usesMagic)
                m_decision.m_action = 9;
            else
                m_decision.m_action = 10;
            m_decision.m_id = ty5[1];
        } else {
            AiChooseAttack(index, isPlayer);
        }
    } else {
        for (int i = 0; i < 5 && m_enemies[index].m_abilityId[i] != -1; i++) {
            // BUG-AI-003: enemy support choice reads records by slot number instead of ability id.
            int abId = m_enemies[index].m_abilityId[i];
            if (m_enemies[index].m_isMagic[i]) {
                if (g_magicTable.GetMagicTypeInfo(abId)->kind == 1) {
                    heal[0] = 1;
                    heal[1] = i;
                }
                if (g_magicTable.GetMagicTypeInfo(abId)->targetType == 3)
                    t3[0] = 1;
                if (g_magicTable.GetMagicTypeInfo(abId)->targetType == 5)
                    ty5[0] = 1;
                if (g_magicTable.GetMagicTypeInfo(abId)->stateBits)
                    stat[0] = 1;
            } else {
                if (g_skillTable.GetSkillTypeInfo(abId)->classType == 2) {
                    heal[0] = 1;
                    heal[1] = i;
                }
                if (g_skillTable.GetSkillTypeInfo(abId)->targetType == 3)
                    t3[0] = 1;
                if (g_skillTable.GetSkillTypeInfo(abId)->targetType == 5)
                    ty5[0] = 1;
                if (g_skillTable.GetSkillTypeInfo(abId)->stateBits)
                    stat[0] = 1;
            }
        }
        if (und && heal[0]) {
            AiSetAbilityAction(index, heal[1]);
            m_decision.m_target = und;
            m_decision.m_id = m_enemies[index].m_abilityId[heal[1]];
        } else if (lowhp && heal[0]) {
            AiSetAbilityAction(index, heal[1]);
            m_decision.m_target = lowhp;
            m_decision.m_id = m_enemies[index].m_abilityId[heal[1]];
        } else if (Rand(2) && t3[0]) {
            AiTryAbilityOfKind(index, 3, 0);
        } else if (Rand(2) && ty5[0]) {
            AiTryAbilityOfKind(index, 5, 0);
        } else if (party && stat[0]) {
            AiTryAbilityOfKind(index, 0, 1);
            m_decision.m_target = party;
        } else {
            AiTryAbilityOfKind(index, 0, 2);
        }
    }
}

// the attack choice. Up to three rounds look for the ability
// with the most damage against a single opponent (rounds skip the ids
// found in rounds 0 and 1); an ability that would knock an opponent out
// ends the search. A party member also gets two rounds over the attack
// items (type 9) in the bag. Then one of the five candidate slots is
// drawn at random; an empty draw leaves m_decision as it was.
void CSession::AiChooseAttack(int index, int isPlayer)
{
    int match = 0;
    int round = 0;
    int ids[5];
    ids[0] = -1;
    ids[1] = -1;
    ids[2] = -1;
    ids[3] = -1;
    ids[4] = -1;
    int acn[5];
    acn[0] = -1;
    acn[1] = -1;
    acn[2] = -1;
    acn[3] = -1;
    acn[4] = -1;
    CBattleActor* foes[5];
    int max;
    int motiv = 0;
    if (isPlayer) {
        for (round = 0; round < 3; round++) {
            max = 0;
            match = 0;
            if (m_chars[m_party[index]].m_usesMagic) {
                for (int i = 0; i < g_magicTable.GetCount(); i++) {
                    if (i != ids[0] && i != ids[1]
                        && m_chars[m_party[index]].m_learned[i] != 0
                        && g_magicTable.GetMagicTypeInfo(i)->kind == 0
                        && g_session.CanCast(index, i, &motiv)
                        && g_magicTable.GetMagicTypeInfo(i)->targetType != 4) {
                        for (int j = 0; j < 6; j++) {
                            if (m_enemies[j].m_battleObj
                                && m_enemies[j].m_battleObj->m_state != BATTLE_STATE_DOWN
                                && m_enemies[j].m_battleObj->m_state != 0x2760
                                && m_enemies[j].m_battleObj->m_state != 0x2718) {
                                if (m_enemies[j].m_hp < MagicDamage(index, 1, j, 0, i)) {
                                    ids[round] = i;
                                    acn[round] = 9;
                                    foes[round] = m_enemies[j].m_battleObj;
                                    match = 1;
                                    break;
                                }
                                if (max < MagicDamage(index, 1, j, 0, i)) {
                                    ids[round] = i;
                                    acn[round] = 9;
                                    foes[round] = m_enemies[j].m_battleObj;
                                    max = MagicDamage(index, 1, j, 0, i);
                                }
                            }
                        }
                    }
                }
            } else {
                for (int i = 0; i < g_skillTable.GetCount(); i++) {
                    if (i != ids[0] && i != ids[1]
                        && m_chars[m_party[index]].m_learned[i] != 0
                        && g_skillTable.GetSkillTypeInfo(i)->classType == 0
                        && g_session.CanUseSkill(index, i)
                        && g_skillTable.GetSkillTypeInfo(i)->targetType != 4) {
                        for (int j = 0; j < 6; j++) {
                            if (m_enemies[j].m_battleObj
                                && m_enemies[j].m_battleObj->m_state != BATTLE_STATE_DOWN
                                && m_enemies[j].m_battleObj->m_state != 0x2760
                                && m_enemies[j].m_battleObj->m_state != 0x2718) {
                                if (m_enemies[j].m_hp < SkillDamage(index, 1, j, 0, i)) {
                                    ids[round] = i;
                                    acn[round] = 10;
                                    foes[round] = m_enemies[j].m_battleObj;
                                    match = 1;
                                    break;
                                }
                                if (max < SkillDamage(index, 1, j, 0, i)) {
                                    ids[round] = i;
                                    acn[round] = 10;
                                    foes[round] = m_enemies[j].m_battleObj;
                                    max = SkillDamage(index, 1, j, 0, i);
                                }
                            }
                        }
                    }
                }
            }
            if (match)
                break;
        }
        for (round = 3; round < 5; round++) {
            max = 0;
            match = 0;
            for (int i = 0; i < g_itemTable.GetCount(); i++) {
                if (i != ids[3] && GetItemCount(i) > 0
                    && g_itemTable.GetItem(i)->m_type == 9) {
                    for (int j = 0; j < 6; j++) {
                        if (m_enemies[j].m_battleObj
                            && m_enemies[j].m_battleObj->m_state != BATTLE_STATE_DOWN
                            && m_enemies[j].m_battleObj->m_state != 0x2760
                            && m_enemies[j].m_battleObj->m_state != 0x2718) {
                            if (m_enemies[j].m_hp < g_itemTable.GetItem(i)->Param(1)) {
                                ids[round] = i;
                                acn[round] = 3;
                                foes[round] = m_enemies[j].m_battleObj;
                                match = 1;
                                break;
                            }
                            if (max < g_itemTable.GetItem(i)->Param(1)) {
                                ids[round] = i;
                                acn[round] = 3;
                                foes[round] = m_enemies[j].m_battleObj;
                                max = g_itemTable.GetItem(i)->Param(1);
                            }
                        }
                    }
                }
                if (match)
                    break;
            }
        }
        int pick = Rand(5);
        if (ids[pick] > -1) {
            m_decision.m_action = acn[pick];
            m_decision.m_target = foes[pick];
            m_decision.m_id = ids[pick];
        }
    } else {
        int count = 0;
        for (round = 0; round < 3; round++) {
            max = 0;
            int spl = -1;
            for (int i = 0; i < 5 && m_enemies[index].m_abilityId[i] != -1; i++) {
                spl = m_enemies[index].m_abilityId[i];
                if (spl != ids[0] && spl != ids[1]) {
                    if (m_enemies[index].m_isMagic[i]) {
                        if (g_magicTable.GetMagicTypeInfo(m_enemies[index].m_abilityId[i])->kind == 0
                            && g_magicTable.GetMagicTypeInfo(m_enemies[index].m_abilityId[i])->targetType != 4) {
                            for (int j = 0; j < m_battlePartyCount; j++) {
                                if (m_chars[m_party[j]].m_battleObj
                                    && m_chars[m_party[j]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
                                    if (m_chars[m_party[j]].m_hp <= MagicDamage(index, 0, j, 1, spl)) {
                                        ids[round] = spl;
                                        acn[round] = 9;
                                        foes[round] = m_chars[m_party[j]].m_battleObj;
                                        match = 1;
                                    } else if (max <= MagicDamage(index, 0, j, 1, spl)) {
                                        ids[round] = spl;
                                        acn[round] = 9;
                                        foes[round] = m_chars[m_party[j]].m_battleObj;
                                        max = MagicDamage(index, 0, j, 1, spl);
                                    }
                                }
                            }
                        }
                    } else if ((g_skillTable.GetSkillTypeInfo(spl)->classType == 0
                                || g_skillTable.GetSkillTypeInfo(spl)->classType == 1)
                               // BUG-AI-004: enemy attack choice does not exclude area skills.
                               && g_skillTable.GetSkillTypeInfo(spl)->targetType != 0
                               && g_skillTable.GetSkillTypeInfo(spl)->targetType != 1
                               && g_skillTable.GetSkillTypeInfo(spl)->targetType != 4) {
                        for (int j = 0; j < m_battlePartyCount; j++) {
                            if (m_chars[m_party[j]].m_battleObj
                                && m_chars[m_party[j]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
                                if (m_chars[m_party[j]].m_hp <= SkillDamage(index, 0, j, 1, spl)) {
                                    ids[round] = spl;
                                    acn[round] = 10;
                                    foes[round] = m_chars[m_party[j]].m_battleObj;
                                    match = 1;
                                } else if (max <= SkillDamage(index, 0, j, 1, spl)) {
                                    ids[round] = spl;
                                    acn[round] = 10;
                                    foes[round] = m_chars[m_party[j]].m_battleObj;
                                    max = SkillDamage(index, 0, j, 1, spl);
                                }
                            }
                        }
                    }
                }
                count = i + 1;
                if (match)
                    break;
            }
        }
        int roll = Rand(count);
        if (ids[roll] != -1) {
            m_decision.m_action = acn[roll];
            m_decision.m_target = foes[roll];
            m_decision.m_id = ids[roll];
        }
    }
}

// a random living enemy fighter. The draw is over the enemy
// count, but every enemy with a battle object is counted, knocked out
// or not; when the draw lands on no living one, the first living enemy
// is taken. Null when none is alive.
CBattleActor* CSession::RandomEnemyFighter()
{
    int pick = Rand(m_enemyCount);
    int num = 0;
    CBattleActor* found = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj) {
            if (m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
                && m_enemies[i].m_battleObj->m_state != 0x2760
                && m_enemies[i].m_battleObj->m_state != 0x2718
                && pick == num) {
                found = m_enemies[i].m_battleObj;
                break;
            }
            num++;
        }
    }
    if (!found) {
        for (int i = 0; i < 6; i++) {
            if (m_enemies[i].m_battleObj
                && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
                && m_enemies[i].m_battleObj->m_state != 0x2760
                && m_enemies[i].m_battleObj->m_state != 0x2718)
            {
                found = m_enemies[i].m_battleObj;
                break;
            }
        }
    }
    return found;
}

// a random living party fighter: the draw counts living
// fighters only; when it overshoots, the first living one. Null when
// none is alive.
CBattleActor* CSession::RandomPartyFighter()
{
    int count = m_battlePartyCount;
    int pick = Rand(count);
    int num = 0;
    CBattleActor* found = 0;
    for (int i = 0; i < count; i++) {
        if (m_chars[m_party[i]].m_battleObj) {
            int state = m_chars[m_party[i]].m_battleObj->m_state;
            if (m_chars[m_party[i]].m_battleObj && state != BATTLE_STATE_DOWN) {
                if (pick == num) {
                    found = m_chars[m_party[i]].m_battleObj;
                    break;
                }
                num++;
            }
        }
    }
    if (!found) {
        for (int i = 0; i < count; i++) {
            if (m_chars[m_party[i]].m_battleObj) {
                int state = m_chars[m_party[i]].m_battleObj->m_state;
                if (m_chars[m_party[i]].m_battleObj && state != BATTLE_STATE_DOWN) {
                    found = m_chars[m_party[i]].m_battleObj;
                    break;
                }
            }
        }
    }
    return found;
}

// a random living enemy other than the caller (for a party
// caller every living enemy counts). An enemy caller draws over one
// fewer than the enemy count; a knocked-out enemy caller leaves the
// draw unset. When the draw lands on no one, the first living enemy,
// which may be the caller itself.
CBattleActor* CSession::RandomOtherEnemy(int index, int isPlayer)
{
    CBattleActor* actor;
    int pick;
    if (isPlayer) {
        int id = m_party[index];
        actor = m_chars[id].m_battleObj;
        pick = Rand(m_enemyCount);
    } else {
        actor = m_enemies[index].m_battleObj;
        if (m_enemies[index].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[index].m_battleObj->m_state != 0x2760
            && m_enemies[index].m_battleObj->m_state != 0x2718)
            pick = Rand(m_enemyCount - 1);
    }
    CBattleActor* sel = 0;
    int n = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj && m_enemies[i].m_battleObj != actor
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718) {
            if (pick == n) {
                sel = m_enemies[i].m_battleObj;
                break;
            }
            n++;
        }
    }
    if (!sel) {
        for (int i = 0; i < 6; i++) {
            if (m_enemies[i].m_battleObj
                && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
                && m_enemies[i].m_battleObj->m_state != 0x2760
                && m_enemies[i].m_battleObj->m_state != 0x2718) {
                sel = m_enemies[i].m_battleObj;
                break;
            }
        }
    }
    return sel;
}

// a random living party fighter other than the caller (for an
// enemy caller every living fighter counts); the party mirror of
// the enemy version above. A knocked-out enemy caller leaves the draw unset. The
// knock-out test is written twice.
CBattleActor* CSession::RandomOtherPartyFighter(int index, int isPlayer)
{
    int count = m_battlePartyCount;
    CBattleActor* sel = 0;
    CBattleActor* me;
    int pick;
    if (isPlayer) {
        int id = m_party[index];
        me = m_chars[id].m_battleObj;
        pick = Rand(count - 1);
    } else {
        me = m_enemies[index].m_battleObj;
        if (m_enemies[index].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[index].m_battleObj->m_state != 0x2760
            && m_enemies[index].m_battleObj->m_state != 0x2718)
            pick = Rand(count);
    }
    int n = 0;
    for (int i = 0; i < m_battlePartyCount; i++) {
        if (m_chars[m_party[i]].m_battleObj && m_chars[m_party[i]].m_battleObj != me
            && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int state = m_chars[m_party[i]].m_battleObj->m_state;
            if (state != BATTLE_STATE_DOWN) {
                if (pick == n) {
                    sel = m_chars[m_party[i]].m_battleObj;
                    break;
                }
                n++;
            }
        }
    }
    if (!sel) {
        for (int i = 0; i < m_battlePartyCount; i++) {
            if (m_chars[m_party[i]].m_battleObj
                && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
                int state = m_chars[m_party[i]].m_battleObj->m_state;
                if (state != BATTLE_STATE_DOWN) {
                    sel = m_chars[m_party[i]].m_battleObj;
                    break;
                }
            }
        }
    }
    return sel;
}

// of the living enemies whose distance from the caller, cut
// to a whole number, is below `range`, the one with the fullest action
// gauge. Null when the caller has no battle object or no one is in
// range with a gauge above 0.
CBattleActor* CSession::ReadiestEnemy(float range, int index, int isPlayer)
{
    CVector pos;
    if (isPlayer) {
        int id = m_party[index];
        if (!m_chars[id].m_battleObj)
            return 0;
        pos = m_chars[id].m_battleObj->m_pos;
    } else {
        if (!m_enemies[index].m_battleObj)
            return 0;
        pos = m_enemies[index].m_battleObj->m_pos;
    }
    float best = 0.0f;
    CBattleActor* found = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718) {
            int dist = (int)m_enemies[i].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
            if (dist < range) {
                float gauge = m_enemies[i].m_battleObj->m_gauge;
                if (gauge > best) {
                    found = m_enemies[i].m_battleObj;
                    best = gauge;
                }
            }
        }
    }
    return found;
}

// the party mirror of the fullest-gauge enemy chooser above.
CBattleActor* CSession::ReadiestPartyFighter(float range, int index, int isPlayer)
{
    CVector pos;
    if (isPlayer) {
        int id = m_party[index];
        if (!m_chars[id].m_battleObj)
            return 0;
        pos = m_chars[id].m_battleObj->m_pos;
    } else {
        if (!m_enemies[index].m_battleObj)
            return 0;
        pos = m_enemies[index].m_battleObj->m_pos;
    }
    float best = 0.0f;
    CBattleActor* found = 0;
    for (int n = 0; n < m_battlePartyCount; n++) {
        if (m_chars[m_party[n]].m_battleObj
            && m_chars[m_party[n]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int dist = (int)m_chars[m_party[n]].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
            if (dist < range) {
                float gauge = m_chars[m_party[n]].m_battleObj->m_gauge;
                if (gauge > best) {
                    found = m_chars[m_party[n]].m_battleObj;
                    best = gauge;
                }
            }
        }
    }
    return found;
}

// the living enemy nearest to the caller (distance cut to a
// whole number; ties keep the first). Null when the caller has no
// battle object.
CBattleActor* CSession::NearestEnemy(int index, int isPlayer)
{
    int min = 100000;
    CVector pos;
    if (isPlayer) {
        int id = m_party[index];
        if (!m_chars[id].m_battleObj)
            return 0;
        pos = m_chars[id].m_battleObj->m_pos;
    } else {
        if (!m_enemies[index].m_battleObj)
            return 0;
        pos = m_enemies[index].m_battleObj->m_pos;
    }
    CBattleActor* found = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718) {
            int dist = (int)m_enemies[i].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
            if (dist < min) {
                found = m_enemies[i].m_battleObj;
                min = dist;
            }
        }
    }
    return found;
}

// the party mirror of the nearest-enemy chooser above.
CBattleActor* CSession::NearestPartyFighter(int index, int isPlayer)
{
    int min = 100000;
    CVector pos;
    if (isPlayer) {
        int id = m_party[index];
        if (!m_chars[id].m_battleObj)
            return 0;
        pos = m_chars[id].m_battleObj->m_pos;
    } else {
        if (!m_enemies[index].m_battleObj)
            return 0;
        pos = m_enemies[index].m_battleObj->m_pos;
    }
    CBattleActor* hit = 0;
    for (int slot = 0; slot < m_battlePartyCount; slot++) {
        if (m_chars[m_party[slot]].m_battleObj
            && m_chars[m_party[slot]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int dist = (int)m_chars[m_party[slot]].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
            if (dist < min) {
                hit = m_chars[m_party[slot]].m_battleObj;
                min = dist;
            }
        }
    }
    return hit;
}

// the living enemy with the highest attack (ties keep the first).
CBattleActor* CSession::StrongestEnemy()
{
    int best = 0;
    CBattleActor* found = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718) {
            int attack = m_enemies[i].m_attack;
            if (attack > best) {
                found = m_enemies[i].m_battleObj;
                best = attack;
            }
        }
    }
    return found;
}

// the living party fighter with the highest attack.
CBattleActor* CSession::StrongestPartyFighter()
{
    int best = 0;
    CBattleActor* found = 0;
    for (int n = 0; n < m_battlePartyCount; n++) {
        if (m_chars[m_party[n]].m_battleObj
            && m_chars[m_party[n]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int attack = m_chars[m_party[n]].m_attack;
            if (attack > best) {
                found = m_chars[m_party[n]].m_battleObj;
                best = attack;
            }
        }
    }
    return found;
}

// the living enemy with the least HP + BP (below 10000).
CBattleActor* CSession::WeakestEnemy()
{
    int best = 10000;
    CBattleActor* found = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718) {
            int left = m_enemies[i].m_hp + m_enemies[i].m_bp;
            if (left < best) {
                found = m_enemies[i].m_battleObj;
                best = left;
            }
        }
    }
    return found;
}

// the living party fighter that has lost the most, as the
// missing HP percent plus the missing MP percent. A tie with the best
// so far is taken on a coin flip.
CBattleActor* CSession::MostDrainedPartyFighter()
{
    int best = 0;
    CBattleActor* result = 0;
    for (int i = 0; i < m_battlePartyCount; i++) {
        if (m_chars[m_party[i]].m_battleObj
            && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int lack = 0;
            lack += 100 - m_chars[m_party[i]].m_hp * 100 / m_chars[m_party[i]].m_maxHp;
            lack += 100 - m_chars[m_party[i]].m_mp * 100 / m_chars[m_party[i]].m_maxMp;
            if (best <= lack) {
                if (result && best == lack && !Rand(2))
                    continue;
                result = m_chars[m_party[i]].m_battleObj;
                best = lack;
            }
        }
    }
    return result;
}

// the living party fighter with the least HP + MP (below 10000).
CBattleActor* CSession::WeakestPartyFighter()
{
    int best = 10000;
    CBattleActor* result = 0;
    for (int i = 0; i < m_battlePartyCount; i++) {
        if (m_chars[m_party[i]].m_battleObj
            && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int left = m_chars[m_party[i]].m_hp + m_chars[m_party[i]].m_mp;
            if (left < best) {
                result = m_chars[m_party[i]].m_battleObj;
                best = left;
            }
        }
    }
    return result;
}

// the living enemy with the highest speed.
CBattleActor* CSession::FastestEnemy()
{
    int best = 0;
    CBattleActor* found = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718) {
            int speed = m_enemies[i].m_speed;
            if (speed > best) {
                found = m_enemies[i].m_battleObj;
                best = speed;
            }
        }
    }
    return found;
}

// the living party fighter with the highest speed.
CBattleActor* CSession::FastestPartyFighter()
{
    int best = 0;
    CBattleActor* found = 0;
    for (int n = 0; n < m_battlePartyCount; n++) {
        if (m_chars[m_party[n]].m_battleObj
            && m_chars[m_party[n]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int speed = m_chars[m_party[n]].m_speed;
            if (speed > best) {
                found = m_chars[m_party[n]].m_battleObj;
                best = speed;
            }
        }
    }
    return found;
}

// the living enemy with the most HP + BP.
CBattleActor* CSession::HealthiestEnemy()
{
    int best = 0;
    CBattleActor* found = 0;
    for (int idx = 0; idx < 6; idx++) {
        if (m_enemies[idx].m_battleObj
            && m_enemies[idx].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[idx].m_battleObj->m_state != 0x2760
            && m_enemies[idx].m_battleObj->m_state != 0x2718) {
            int left = m_enemies[idx].m_hp + m_enemies[idx].m_bp;
            if (left > best) {
                found = m_enemies[idx].m_battleObj;
                best = left;
            }
        }
    }
    return found;
}

// the living party fighter with the most HP + MP.
CBattleActor* CSession::HealthiestPartyFighter()
{
    int most = 0;
    CBattleActor* result = 0;
    for (int i = 0; i < m_battlePartyCount; i++) {
        if (m_chars[m_party[i]].m_battleObj
            && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            int left = m_chars[m_party[i]].m_hp + m_chars[m_party[i]].m_mp;
            if (left > most) {
                result = m_chars[m_party[i]].m_battleObj;
                most = left;
            }
        }
    }
    return result;
}

// whether a fighter of either side is going for this one - its
// target is this fighter, it is not idle and its blow has not started yet.
int CSession::IsTargeted(int index, int isPlayer)
{
    CBattleActor* me;
    int i;

    if (isPlayer)
        me = m_chars[m_party[index]].m_battleObj;
    else
        me = m_enemies[index].m_battleObj;

    for (i = 0; i < m_battlePartyCount; i++) {
        CBattleActor* fighter = m_chars[m_party[i]].m_battleObj;
        if (fighter) {
            CBattleActor* target = fighter->m_target;
            if (target == me && fighter->m_state != 10000 && fighter->m_inHitReaction == 0)
                return 1;
        }
    }
    for (i = 0; i < 6; i++) {
        CBattleActor* fighter = m_enemies[i].m_battleObj;
        if (fighter) {
            CBattleActor* target = fighter->m_target;
            if (target == me && fighter->m_state != 10000 && fighter->m_inHitReaction == 0)
                return 1;
        }
    }
    return 0;
}

// the enemy party slot `slot` should counter - the nearest enemy,
// if it is in weapon reach, up and either in a hit reaction or (when the member
// counters idle enemies too) idle. 0 when there is none.
CBattleActor* CSession::PartyCounterTarget(int slot)
{
    CBattleActor* enemy = NearestEnemy(slot, 1);
    if (enemy) {
        int member = m_party[slot];
        float reach = AttackReach(slot, 1);
        CBattleActor* self = m_chars[member].m_battleObj;
        float dist = self->Distance2d(enemy->m_pos.x, enemy->m_pos.z);
        if (dist >= reach)
            return 0;
        if (enemy->m_state == 0x2718 || enemy->m_state == BATTLE_STATE_DOWN || enemy->m_state == 0x2760)
            return 0;
        if (enemy->m_inHitReaction == 0 && enemy->m_state != 10000)
            return 0;
        if (m_chars[member].m_counterIdle == 0 && enemy->m_state == 10000)
            return 0;
    }
    return enemy;
}

// the same for enemy `k` against the nearest party fighter,
// without the idle setting.
CBattleActor* CSession::EnemyCounterTarget(int k)
{
    CBattleActor* fighter = NearestPartyFighter(k, 0);
    if (fighter) {
        float reach = AttackReach(k, 0);
        CBattleActor* me = m_enemies[k].m_battleObj;
        float dist = me->Distance2d(fighter->m_pos.x, fighter->m_pos.z);
        if (dist >= reach)
            return 0;
        if (fighter->m_state == 0x2718 || fighter->m_state == BATTLE_STATE_DOWN || fighter->m_state == 0x2760)
            return 0;
        if (fighter->m_inHitReaction == 0 && fighter->m_state != 10000)
            return 0;
    }
    return fighter;
}

// the weapon reach of a fighter in units: item value 0x18 of the
// member's weapon, or the enemy's own reach, both in tenths.
float CSession::AttackReach(int index, int isPlayer)
{
    float reach;
    if (isPlayer) {
        int id = m_party[index];
        return reach = g_itemTable.m_items[m_chars[id].m_weapon]->Get(0x18) / 10.0f;
    } else {
        return reach = m_enemies[index].m_reach / 10.0f;
    }
}

// whether `item` is on the #splashweapon list.
int CSession::IsSplashWeapon(int item)
{
    int found = 0;
    int wpn;
    for (int i = 0; (wpn = m_splashWeapons[i]) != 0; i++) {
        if (wpn == item)
            found = 1;
    }
    return found;
}

// fire the shot of a ranged weapon from a fighter at its target,
// unless the target is already down.
void CSession::ShootBullet(int index, int isPlayer)
{
    CBattleActor* src = 0;
    if (isPlayer) {
        int id = m_party[index];
        src = m_chars[id].m_battleObj;
    } else {
        src = m_enemies[index].m_battleObj;
    }
    if (src != NULL) {
        if (src->m_target->m_state == BATTLE_STATE_DOWN)
            return;
    } else {
        ShowError("srcActor == NULL");
    }
    CBattleActor* dst = src->m_target;
    int kind = src->m_1B0;
    g_gameFrame->GetWorld()->CreateBullet(src, dst, kind);
}

// the last party fighter that is up and undead (status 0x40).
CBattleActor* CSession::UndeadPartyFighter()
{
    CBattleActor* found = 0;
    for (int n = 0; n < m_battlePartyCount; n++) {
        if (m_chars[m_party[n]].m_battleObj
            && m_chars[m_party[n]].m_battleObj->m_state != BATTLE_STATE_DOWN
            && (m_chars[m_party[n]].m_status & 0x40))
            found = m_chars[m_party[n]].m_battleObj;
    }
    return found;
}

// whom to heal - the fighter of the side (`isPlayer`) that is
// up, below 80 % of its HP and has the least HP.
CBattleActor* CSession::HealTarget(int isPlayer)
{
    CBattleActor* found = 0;
    int best = 100000;
    if (isPlayer) {
        // BUG-AI-001: the party heal target is ranked by enemy HP.
        for (int j = 0; j < m_battlePartyCount; j++) {
            if (m_chars[m_party[j]].m_battleObj
                && m_chars[m_party[j]].m_battleObj->m_state != BATTLE_STATE_DOWN
                && m_chars[m_party[j]].m_hp < m_chars[m_party[j]].m_maxHp * 0.8
                && m_chars[m_party[j]].m_hp < best) {
                found = m_chars[m_party[j]].m_battleObj;
                best = m_chars[m_party[j]].m_hp;
            }
        }
    } else {
        for (int i = 0; i < 6; i++) {
            if (m_enemies[i].m_battleObj
                && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
                && m_enemies[i].m_battleObj->m_state != 0x2760
                && m_enemies[i].m_battleObj->m_state != 0x2718
                && m_enemies[i].m_hp < m_enemies[i].m_maxHp * 0.8
                && m_enemies[i].m_hp < best) {
                found = m_enemies[i].m_battleObj;
                best = m_enemies[i].m_hp;
            }
        }
    }
    return found;
}

// the last party fighter that is up and has no status bits.
CBattleActor* CSession::UnaffectedPartyFighter()
{
    CBattleActor* found = 0;
    for (int n = 0; n < m_battlePartyCount; n++) {
        if (m_chars[m_party[n]].m_battleObj
            && m_chars[m_party[n]].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_chars[m_party[n]].m_status == 0)
            found = m_chars[m_party[n]].m_battleObj;
    }
    return found;
}

// the same for the enemies.
CBattleActor* CSession::UnaffectedEnemy()
{
    CBattleActor* found = 0;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718
            && m_enemies[i].m_status == 0)
            found = m_enemies[i].m_battleObj;
    }
    return found;
}

// the party fighter that is up and nearest to the enemies on
// average (the sum of the ground distances divided by the enemy count).
CBattleActor* CSession::CentralPartyFighter()
{
    CVector pos;
    CBattleActor* found = 0;
    float cur = 10000.0f;
    for (int i = 0; i < m_battlePartyCount; i++) {
        if (m_chars[m_party[i]].m_battleObj
            && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
            float sum = 0.0f;
            pos = m_chars[m_party[i]].m_battleObj->m_pos;
            for (int j = 0; j < 6; j++) {
                if (m_enemies[j].m_battleObj)
                    sum += m_enemies[j].m_battleObj->Distance2d(pos.x, pos.z);
            }
            if (cur > sum / m_enemyCount) {
                cur = sum / m_enemyCount;
                found = m_chars[m_party[i]].m_battleObj;
            }
        }
    }
    return found;
}

// whether enemy `k` has left the arena, the square of 55 units
// around the battlefield centre.
int CSession::IsOutsideArena(int k)
{
    if (m_enemies[k].m_battleObj == 0)
        return 0;
    if (m_enemies[k].m_battleObj->m_pos.x > g_gameFrame->m_game.m_centerX + 55.0f
        || m_enemies[k].m_battleObj->m_pos.x < g_gameFrame->m_game.m_centerX - 55.0f
        || m_enemies[k].m_battleObj->m_pos.z > g_gameFrame->m_game.m_centerZ + 55.0f
        || m_enemies[k].m_battleObj->m_pos.z < g_gameFrame->m_game.m_centerZ - 55.0f)
        return 1;
    return 0;
}

// the party fighter that is up and has the lowest defence.
CBattleActor* CSession::WeakestDefensePartyFighter()
{
    CBattleActor* found = 0;
    int best = 100000;
    for (int i = 0; i < m_battlePartyCount; i++) {
        if (m_chars[m_party[i]].m_battleObj
            && m_chars[m_party[i]].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_chars[m_party[i]].m_defense < best) {
            best = m_chars[m_party[i]].m_defense;
            found = m_chars[m_party[i]].m_battleObj;
        }
    }
    return found;
}

// the enemy that is up and has the lowest value at +0x6C (the
// stat the defence spell scales, so probably its defence).
CBattleActor* CSession::LowestStatEnemy()
{
    CBattleActor* found = 0;
    int best = 100000;
    for (int i = 0; i < 6; i++) {
        if (m_enemies[i].m_battleObj
            && m_enemies[i].m_battleObj->m_state != BATTLE_STATE_DOWN
            && m_enemies[i].m_battleObj->m_state != 0x2760
            && m_enemies[i].m_battleObj->m_state != 0x2718
            && m_enemies[i].m_stat6C < best) {
            best = m_enemies[i].m_stat6C;
            found = m_enemies[i].m_battleObj;
        }
    }
    return found;
}

// a party fighter that is up and below 60 % of its HP eats -
// the decision becomes the last food item (type 7) the party carries,
// used on itself. Enemies (`isPlayer` 0) never do.
void CSession::AiUseFood(int slot, int isPlayer)
{
    if (isPlayer
        && m_chars[m_party[slot]].m_battleObj
        && m_chars[m_party[slot]].m_battleObj->m_state != BATTLE_STATE_DOWN
        && m_chars[m_party[slot]].m_hp < m_chars[m_party[slot]].m_maxHp * 0.6) {
        for (int i = 0; i < g_itemTable.GetCount(); i++) {
            if (GetItemCount(i) && g_itemTable.GetItem(i)->m_type == 7) {
                m_decision.m_target = m_chars[m_party[slot]].m_battleObj;
                m_decision.m_action = 3;
                m_decision.m_id = i;
            }
        }
    }
}

// behaviour 0, attack. The party attacks the enemy with the
// lowest +0x6C value. An enemy goes for a random or the nearest party
// fighter with a plain attack; by its level it may use one of its
// abilities instead, more often the higher the level, and above level
// 45 a spell or skill attack (AiChooseAttack). From level 45 on a plain
// attack is aimed at the party fighter nearest to all enemies.
void CSession::AiAttack(int index, int isPlayer)
{
    m_decision.Reset();
    if (isPlayer) {
        m_decision.m_action = 0;
        m_decision.m_target = LowestStatEnemy();
        AiChooseAttack(index, isPlayer);
    } else {
        if (Rand(2))
            m_decision.m_target = RandomPartyFighter();
        else
            m_decision.m_target = NearestPartyFighter(index, isPlayer);
        m_decision.m_action = 0;
        CBattleActor* central = CentralPartyFighter();
        if (m_enemies[index].m_level < 15) {
            if (Rand(99) < 7 && m_enemies[index].m_abilityId[0] >= 0) {
                AiTryAbility(index, 5);
                if (m_decision.m_id >= 0)
                    AiPickAbilityTarget(index, isPlayer);
            } else {
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 30) {
            if (Rand(99) < 15 && m_enemies[index].m_abilityId[0] >= 0) {
                AiTryAbility(index, 5);
                if (m_decision.m_id >= 0)
                    AiPickAbilityTarget(index, isPlayer);
            } else {
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 45) {
            if (Rand(99) < 20 && m_enemies[index].m_abilityId[0] >= 0) {
                if (Rand(9) < 2) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseAttack(index, isPlayer);
                }
            } else {
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 60) {
            if (Rand(99) < 30 && m_enemies[index].m_abilityId[0] >= 0) {
                if (Rand(9) < 4) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseAttack(index, isPlayer);
                }
            } else {
                if (central)
                    m_decision.m_target = central;
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 75) {
            if (Rand(99) < 35 && m_enemies[index].m_abilityId[0] >= 0) {
                if (Rand(9) < 6) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseAttack(index, isPlayer);
                }
            } else {
                if (central)
                    m_decision.m_target = central;
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 90) {
            if (Rand(99) < 45 && m_enemies[index].m_abilityId[0] >= 0) {
                if (Rand(9) < 8) {
                    AiTryAbility(index, 100);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseAttack(index, isPlayer);
                }
            } else {
                if (central)
                    m_decision.m_target = central;
                m_decision.m_action = 0;
            }
        } else {
            if (m_enemies[index].m_abilityId[0] >= 0) {
                AiChooseAttack(index, isPlayer);
            } else {
                if (central)
                    m_decision.m_target = central;
                m_decision.m_action = 0;
            }
        }
    }
}

// behaviour 1, attack whoever is ready. The party attacks the
// enemy with the fullest gauge within 30 units; without one it picks an
// attack on the nearest enemy (AiChooseAttack). It then eats if low on HP
// (AiUseFood). An enemy goes for the party fighter with the fullest gauge
// within 30 units, else the nearest one, and by its level may use an
// ability or a spell or skill attack; from level 60 on it prefers the
// party fighter with the lowest defence.
void CSession::AiAttackReady(int index, int isPlayer)
{
    m_decision.Reset();
    if (isPlayer) {
        CBattleActor* ready = g_session.ReadiestEnemy(30.0f, index, isPlayer);
        if (ready) {
            m_decision.m_action = 0;
            m_decision.m_target = ready;
        } else {
            m_decision.m_action = 0;
            m_decision.m_target = NearestEnemy(index, isPlayer);
            AiChooseAttack(index, isPlayer);
        }
        AiUseFood(index, isPlayer);
    } else {
        CBattleActor* weak = WeakestDefensePartyFighter();
        CBattleActor* ready = g_session.ReadiestPartyFighter(30.0f, index, isPlayer);
        if (ready)
            m_decision.m_target = ready;
        else
            m_decision.m_target = NearestPartyFighter(index, isPlayer);
        m_decision.m_action = 0;
        if (m_enemies[index].m_level < 20) {
            if (Rand(10) < 1 && m_enemies[index].m_abilityId[0] >= 0) {
                AiTryAbility(index, 5);
                if (m_decision.m_id >= 0)
                    AiPickAbilityTarget(index, isPlayer);
            } else {
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 40) {
            if (Rand(10) < 2 && m_enemies[index].m_abilityId[0] >= 0) {
                AiTryAbility(index, 5);
                if (m_decision.m_id >= 0)
                    AiPickAbilityTarget(index, isPlayer);
            } else {
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 60) {
            if (Rand(10) < 3 && m_enemies[index].m_abilityId[0] >= 0) {
                if (Rand(9) < 3) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseAttack(index, isPlayer);
                }
            } else {
                m_decision.m_action = 0;
            }
        } else if (m_enemies[index].m_level < 80) {
            if (weak)
                m_decision.m_target = weak;
            if (Rand(10) < 4 && m_enemies[index].m_abilityId[0] >= 0) {
                if (Rand(9) < 6) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseAttack(index, isPlayer);
                }
            } else {
                m_decision.m_action = 0;
            }
        } else {
            if (weak)
                m_decision.m_target = weak;
            if (Rand(10) < 5 && m_enemies[index].m_abilityId[0] >= 0) {
                if (Rand(9) < 9) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseAttack(index, isPlayer);
                }
            } else {
                m_decision.m_action = 0;
            }
        }
    }
}

// behaviour 2, defend. A party fighter with a full gauge attacks
// the nearest enemy; otherwise it guards while someone is going for it,
// else attacks the enemy with the fullest gauge within 30 units or the
// nearest one. A defensive enemy (#type 2) guards six times in ten and
// whenever it is targeted; otherwise it attacks the nearest party
// fighter, and half the time tries one of its abilities (2 tries).
void CSession::AiDefend(int index, int isPlayer)
{
    m_decision.Reset();
    CBattleActor* ready = g_session.ReadiestEnemy(30.0f, index, isPlayer);
    if (isPlayer) {
        if (m_chars[m_party[index]].m_gauge >= 100) {
            m_decision.m_action = 0;
            m_decision.m_target = NearestEnemy(index, isPlayer);
        } else if (IsTargeted(index, isPlayer)) {
            m_decision.m_action = 1;
        } else if (ready) {
            m_decision.m_action = 0;
            m_decision.m_target = ready;
        } else {
            m_decision.m_action = 0;
            m_decision.m_target = NearestEnemy(index, isPlayer);
        }
    } else {
        if (Rand(10) < 6 && g_session.m_enemies[index].m_aiType == 2) {
            m_decision.m_action = 1;
        } else {
            m_decision.m_action = 0;
            m_decision.m_target = NearestPartyFighter(index, isPlayer);
            if (Rand(2)) {
                AiTryAbility(index, 2);
                if (m_decision.m_id >= 0)
                    AiPickAbilityTarget(index, isPlayer);
            }
        }
        if (IsTargeted(index, isPlayer) && g_session.m_enemies[index].m_aiType == 2)
            m_decision.m_action = 1;
    }
}

// behaviour 3, by the average enemy level. The party attacks the
// nearest enemy and may support (AiChooseSupport). An enemy attacks the
// nearest party fighter; seven times in ten it weighs the average level
// of all enemies: the higher it is, the less often it keeps the plain
// attack and the more often it supports instead of using an ability.
// The average-level AI divides by the live enemy count, which is
// g_session.m_enemyCount. An empty list (count 0) hits the division below.
void CSession::AiByAverageLevel(int index, int isPlayer)
{
    m_decision.Reset();
    if (isPlayer) {
        m_decision.m_action = 0;
        m_decision.m_target = NearestEnemy(index, isPlayer);
        AiChooseSupport(index, isPlayer);
    } else {
        m_decision.m_action = 0;
        m_decision.m_target = NearestPartyFighter(index, isPlayer);
        if (Rand(10) < 3) {
            m_decision.m_action = 0;
        } else {
            int sum = 0;
            int size = 0;
            for (int i = 0; i < m_enemyCount; i++) {
                sum += m_enemies[i].m_level;
                size++;
            }
            if (sum / size < 11) {
                if (Rand(7) < 6) {
                    m_decision.m_action = 0;
                    m_decision.m_target = NearestPartyFighter(index, isPlayer);
                } else {
                    if (Rand(9) < 9) {
                        AiTryAbility(index, 5);
                        if (m_decision.m_id >= 0)
                            AiPickAbilityTarget(index, isPlayer);
                    } else {
                        AiChooseSupport(index, isPlayer);
                    }
                }
            } else if (sum / size < 21) {
                if (Rand(7) < 5) {
                    m_decision.m_action = 0;
                    m_decision.m_target = NearestPartyFighter(index, isPlayer);
                } else {
                    if (Rand(9) < 8) {
                        AiTryAbility(index, 5);
                        if (m_decision.m_id >= 0)
                            AiPickAbilityTarget(index, isPlayer);
                    } else {
                        AiChooseSupport(index, isPlayer);
                    }
                }
            } else if (sum / size < 31) {
                if (Rand(7) < 4) {
                    m_decision.m_action = 0;
                    m_decision.m_target = NearestPartyFighter(index, isPlayer);
                } else {
                    if (Rand(9) < 7) {
                        AiTryAbility(index, 5);
                        if (m_decision.m_id >= 0)
                            AiPickAbilityTarget(index, isPlayer);
                    } else {
                        AiChooseSupport(index, isPlayer);
                    }
                }
            } else if (sum / size < 41) {
                if (Rand(7) < 3) {
                    m_decision.m_action = 0;
                    m_decision.m_target = NearestPartyFighter(index, isPlayer);
                } else {
                    if (Rand(9) < 6) {
                        AiTryAbility(index, 5);
                        if (m_decision.m_id >= 0)
                            AiPickAbilityTarget(index, isPlayer);
                    } else {
                        AiChooseSupport(index, isPlayer);
                    }
                }
            } else if (sum / size < 51) {
                if (Rand(7) < 2) {
                    m_decision.m_action = 0;
                    m_decision.m_target = NearestPartyFighter(index, isPlayer);
                } else {
                    if (Rand(9) < 5) {
                        AiTryAbility(index, 5);
                        if (m_decision.m_id >= 0)
                            AiPickAbilityTarget(index, isPlayer);
                    } else {
                        AiChooseSupport(index, isPlayer);
                    }
                }
            } else if (sum / size < 61) {
                if (Rand(7) < 1) {
                    m_decision.m_action = 0;
                    m_decision.m_target = NearestPartyFighter(index, isPlayer);
                } else {
                    if (Rand(9) < 4) {
                        AiTryAbility(index, 5);
                        if (m_decision.m_id >= 0)
                            AiPickAbilityTarget(index, isPlayer);
                    } else {
                        AiChooseSupport(index, isPlayer);
                    }
                }
            } else if (sum / size < 71) {
                if (Rand(9) < 3) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseSupport(index, isPlayer);
                }
            } else if (sum / size < 81) {
                if (Rand(9) < 2) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseSupport(index, isPlayer);
                }
            } else if (sum / size < 91) {
                if (Rand(9) < 1) {
                    AiTryAbility(index, 5);
                    if (m_decision.m_id >= 0)
                        AiPickAbilityTarget(index, isPlayer);
                } else {
                    AiChooseSupport(index, isPlayer);
                }
            } else {
                AiChooseSupport(index, isPlayer);
            }
        }
    }
}

// behaviour 4, flee. A party fighter with a full gauge attacks
// the nearest enemy, otherwise it moves to the point mirrored away from
// the nearest enemy; then it may eat (AiUseFood). An enemy that has left
// the arena escapes; otherwise it moves away from the nearest party
// fighter - but the step is scaled by 0, so it stays where it is
// (bug).
void CSession::AiFlee(int index, int isPlayer)
{
    m_decision.Reset();
    if (isPlayer) {
        if (m_chars[m_party[index]].m_gauge >= 100) {
            m_decision.m_action = 0;
            m_decision.m_target = NearestEnemy(index, isPlayer);
        } else {
            CBattleActor* enemy = NearestEnemy(index, isPlayer);
            m_decision.m_x = m_chars[m_party[index]].m_battleObj->m_pos.x
                           + (m_chars[m_party[index]].m_battleObj->m_pos.x - enemy->m_pos.x);
            m_decision.m_z = m_chars[m_party[index]].m_battleObj->m_pos.z
                           + (m_chars[m_party[index]].m_battleObj->m_pos.z - enemy->m_pos.z);
            m_decision.m_action = 2;
        }
        AiUseFood(index, isPlayer);
    } else {
        if (IsOutsideArena(index)) {
            m_decision.m_action = 4;
        } else {
            CBattleActor* fighter = NearestPartyFighter(index, isPlayer);
            // BUG-AI-002: fleeing enemies multiply the retreat vector by 0.0f and stand still.
            m_decision.m_x = m_enemies[index].m_battleObj->m_pos.x
                           + (m_enemies[index].m_battleObj->m_pos.x - fighter->m_pos.x);
            m_decision.m_z = m_enemies[index].m_battleObj->m_pos.z
                           + (m_enemies[index].m_battleObj->m_pos.z - fighter->m_pos.z);
            m_decision.m_action = 2;
        }
    }
}

// behaviour 5, panic (confusion). The fighter attacks whoever
// stands nearest to it, friend or foe, skipping itself and anyone down,
// dying or gone. Party fighters count as targets while they have a
// battle object and are not down.
void CSession::AiPanic(int index, int isPlayer)
{
    m_decision.Reset();
    if (isPlayer) {
        int best = 100000;
        CVector pos;
        if (!m_chars[m_party[index]].m_battleObj)
            return;
        pos = m_chars[m_party[index]].m_battleObj->m_pos;
        CBattleActor* found = 0;
        for (int idx = 0; idx < 6; idx++) {
            if (m_enemies[idx].m_battleObj
                && m_enemies[idx].m_battleObj->m_state != BATTLE_STATE_DOWN
                && m_enemies[idx].m_battleObj->m_state != 0x2760
                && m_enemies[idx].m_battleObj->m_state != 0x2718) {
                int dist = (int)m_enemies[idx].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
                if (dist < best) {
                    found = m_enemies[idx].m_battleObj;
                    best = dist;
                }
            }
        }
        for (int j = 0; j < m_battlePartyCount; j++) {
            if (m_chars[m_party[j]].m_battleObj
                && m_chars[m_party[j]].m_battleObj->m_state != BATTLE_STATE_DOWN
                && j != index) {
                int dist = (int)m_chars[m_party[j]].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
                if (dist < best) {
                    found = m_chars[m_party[j]].m_battleObj;
                    best = dist;
                }
            }
        }
        m_decision.m_target = found;
        m_decision.m_action = 0;
    } else {
        int best = 100000;
        CVector pos;
        if (!m_enemies[index].m_battleObj)
            return;
        pos = m_enemies[index].m_battleObj->m_pos;
        CBattleActor* found = 0;
        for (int idx = 0; idx < 6; idx++) {
            if (m_enemies[idx].m_battleObj
                && m_enemies[idx].m_battleObj->m_state != BATTLE_STATE_DOWN
                && m_enemies[idx].m_battleObj->m_state != 0x2760
                && m_enemies[idx].m_battleObj->m_state != 0x2718
                && idx != index) {
                int dist = (int)m_enemies[idx].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
                if (dist < best) {
                    found = m_enemies[idx].m_battleObj;
                    best = dist;
                }
            }
        }
        for (int j = 0; j < m_battlePartyCount; j++) {
            if (m_chars[m_party[j]].m_battleObj
                && m_chars[m_party[j]].m_battleObj->m_state != BATTLE_STATE_DOWN) {
                int dist = (int)m_chars[m_party[j]].m_battleObj->Distance3d(pos.x, pos.y, pos.z);
                if (dist < best) {
                    found = m_chars[m_party[j]].m_battleObj;
                    best = dist;
                }
            }
        }
        m_decision.m_target = found;
        m_decision.m_action = 0;
    }
}

// behaviour 6, Emil (enemy only). Tries an ability three times;
// with none it backs away from the nearest party fighter - with the same
// zero step as AiFlee, so it stands still (bug).
void CSession::AiEmil(int index, int isPlayer)
{
    m_decision.Reset();
    if (isPlayer)
        return;
    AiTryAbility(index, 3);
    if (!m_enemies[index].m_battleObj)
        return;
    if (m_decision.m_id < 0) {
        CBattleActor* fighter = NearestPartyFighter(index, isPlayer);
        // BUG-AI-002: retreating enemies multiply the retreat vector by 0.0f and stand still.
        m_decision.m_x = m_enemies[index].m_battleObj->m_pos.x
                       + (m_enemies[index].m_battleObj->m_pos.x - fighter->m_pos.x);
        m_decision.m_z = m_enemies[index].m_battleObj->m_pos.z
                       + (m_enemies[index].m_battleObj->m_pos.z - fighter->m_pos.z);
        m_decision.m_action = 2;
    } else {
        AiPickAbilityTarget(index, isPlayer);
    }
}

// behaviour 7, boss (enemy only): up to 100 tries for an ability,
// then picks its target.
void CSession::AiBoss(int index, int isPlayer)
{
    m_decision.Reset();
    if (isPlayer)
        return;
    AiTryAbility(index, 100);
    AiPickAbilityTarget(index, isPlayer);
}
