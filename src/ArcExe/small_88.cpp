// small_88.cpp - placing a summon on the battlefield (CSession::SpawnRecall).
//
// The skill and magic factories call this with the caster's (index, isPlayer)
// pair and a summon kind. Kinds 0-5 come from skills 0xB0-0xB5 (Juggler,
// Efreet, Tiamas, human-faced bird, reaper, guardian spirit), kind 6 from
// spell 0x3D (Bazerald). The names are from the skill and magic description
// files.

#include "Common.h"
#include "BattleActor.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Ground.h"
#include "Session.h"

void CSession::SpawnRecall(int index, int isPlayer, int kind)
{
    CBattleActor* caster = NULL;
    if (isPlayer) {
        int id = m_party[index];
        caster = m_chars[id].m_battleObj;
    } else {
        caster = m_enemies[index].m_battleObj;
    }

    if (caster != NULL) {
        if (caster->m_target != NULL
            && caster->m_target->m_state == BATTLE_STATE_DOWN)
            return;
    } else {
        ShowError("srcActor == NULL");
        return;
    }

    switch (kind) {
    case 0: {
        CBattleRecall* first = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
        first->m_pos.x = caster->m_destX;
        first->m_pos.z = caster->m_destZ;
        first->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(first->m_pos.x, first->m_pos.z);
        for (int i = -1; i < 2; i += 2) {
            for (int j = -1; j < 2; j += 2) {
                CBattleRecall* copy = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
                copy->m_pos.x = i * 10 + caster->m_destX;
                copy->m_pos.z = j * 10 + caster->m_destZ;
                copy->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(copy->m_pos.x, copy->m_pos.z);
            }
        }
        break;
    }
    case 1: {
        CBattleRecall* recall = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
        recall->m_pos.x = caster->m_destX;
        recall->m_pos.z = caster->m_destZ;
        recall->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(caster->m_destX, caster->m_destZ);
        break;
    }
    case 2: {
        CBattleRecall* recall = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
        recall->m_pos.x = caster->m_destX;
        recall->m_pos.z = caster->m_destZ;
        recall->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(caster->m_destX, caster->m_destZ);
        break;
    }
    case 3: {
        CBattleRecall* recall = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
        recall->m_pos.x = caster->m_destX;
        recall->m_pos.z = caster->m_destZ;
        recall->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(caster->m_destX, caster->m_destZ);
        break;
    }
    case 4: {
        CBattleRecall* recall = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
        recall->m_pos.x = caster->m_destX;
        recall->m_pos.z = caster->m_destZ;
        recall->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(caster->m_destX, caster->m_destZ);
        break;
    }
    case 5: {
        CBattleRecall* recall = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
        recall->m_pos.x = g_gameFrame->m_game.m_centerX;
        recall->m_pos.z = g_gameFrame->m_game.m_centerZ;
        recall->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(recall->m_pos.x, recall->m_pos.z);
        break;
    }
    case 6: {
        CBattleRecall* recall = g_gameFrame->GetWorld()->MakeRecall(caster, caster, kind);
        recall->m_pos.x = caster->m_destX;
        recall->m_pos.z = caster->m_destZ;
        recall->m_pos.y = g_gameFrame->GetWorld()->m_ground->GetHeight(caster->m_destX, caster->m_destZ);
        break;
    }
    }
}
