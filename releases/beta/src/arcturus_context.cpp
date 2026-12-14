// arcturus_context.cpp - CArcturusContext (0043B150 (trial 00439510)-0043D010), part 1:
// the map loader, the party, the zones and the lookups. The battle and
// the cutscene functions follow below.
//
// The later game's version (src/ArcExe/arcturus_context.cpp) is the same
// code grown larger; where a function here is an exact match of it the
// body is the same, the trial's differences are:
//   - Load has no quad tree, no 3D field enemies or models, and takes
//     the model/sprite pointers from the managers instead of names;
//   - the party is not kept in a list and has no night variants;
//   - nothing is locked or unlocked in the resource manager.

#include "Common.h"
#include <direct.h>
#include <math.h>
#include <string.h>
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "ArcturusFrame.h"
#include "Ground.h"
#include "ResPal.h"
#include "TextRes.h"
#include "WorldRes.h"
#include "Model.h"
#include "SprMgr.h"
#include "GameData.h"
#include "BattleActors.h"
#include "MacroRes.h"
#include "window.h"

IMPLEMENT_FACTORY(CArcturusContext)     // static registrar at 0056FD90

// (the script labels are looked up in place: FindLabel(name + suffix) + 1,
// and 0 (not found) made -1 again, as retail at 00439D0D..)

// 0043B4D0 (Beta only, written from the Beta bytes; name from its error text): make a
// copy of `src` for the slime's split. The copy takes the first enemy-table entry without
// an actor, a field-by-field copy of `src`'s entry, `src`'s name, sheets, ground height
// and place, and joins the battle standing.
CBattleEnemy* CArcturusContext::MakeCloneEnemy(CBattleEnemy* src)
{
    if (m_foes.size() >= 6)
        return 0;
    CBattleEnemy* enemy = (CBattleEnemy*)GetNameMap()->CreateActor(src->m_name);
    enemy->Reset();
    int i;
    for (i = 0; i < 6; i++)
    {
        if (g_gameData.m_enemies[i].m_actor == 0)
            break;
    }
    if (i >= 6)
    {
        ErrorBox("Damn it Error in CArcturusContext :: MakeCloneEnemy()");
        delete enemy;
        return 0;
    }
    CEnemySlot* slot = &g_gameData.m_enemies[i];
    enemy->m_slot = slot;
    // the entry is copied field by field (retail's store order; the strings with strcpy)
    CEnemySlot copy = *src->m_slot;
    slot->m_actor = copy.m_actor;
    strcpy(slot->m_stats.m_name, copy.m_stats.m_name);
    strcpy(slot->m_stats.m_sprName, copy.m_stats.m_sprName);
    strcpy(slot->m_stats.m_actName, copy.m_stats.m_actName);
    slot->m_hp = copy.m_hp;
    slot->m_stats.m_x28 = copy.m_stats.m_x28;
    slot->m_x08 = copy.m_x08;
    slot->m_maxHp = copy.m_maxHp;
    slot->m_stats.m_x2C = copy.m_stats.m_x2C;
    slot->m_x0C = copy.m_x0C;
    slot->m_stats.m_xD4 = copy.m_stats.m_xD4;
    slot->m_stats.m_xD0 = copy.m_stats.m_xD0;
    slot->m_stats.m_attack = copy.m_stats.m_attack;
    slot->m_stats.m_xD8 = copy.m_stats.m_xD8;
    slot->m_stats.m_xE0 = copy.m_stats.m_xE0;
    slot->m_stats.m_xE4 = copy.m_stats.m_xE4;
    slot->m_stats.m_xE8 = copy.m_stats.m_xE8;
    slot->m_stats.m_speed = copy.m_stats.m_speed;
    slot->m_stats.m_xF0 = copy.m_stats.m_xF0;
    slot->m_stats.m_xF4 = copy.m_stats.m_xF4;
    slot->m_stats.m_xF8 = copy.m_stats.m_xF8;
    slot->m_stats.m_xFC = copy.m_stats.m_xFC;
    slot->m_stats.m_x100 = copy.m_stats.m_x100;
    enemy->m_slot->m_actor = enemy;
    enemy->m_name = src->m_name;
    enemy->m_spr = src->m_spr;
    enemy->m_act = src->m_act;
    enemy->m_groundY = src->m_groundY;
    enemy->m_pos = src->m_pos;
    enemy->m_index = i;
    enemy->ChangeState(10000);
    m_battle.push_back(enemy);
    m_foes.push_back(enemy);
    return enemy;
}

// Slot 3: load the map that the running frame names. The frame's "rsw"
// resource is the world file; it points at the ground, the attribute map
// and the script. Then every object of the world is made: the 3D models,
// the villagers and trigger zones, the field enemies, the particle makers
// and the sound sources, and finally the party.
//
// BUG kept: the check before the script is read tests the length of the
// ground's file name instead of the script's, so a world without a script
// name is not caught (it is read as the empty name and fails below).
void CArcturusContext::Load()
{
    m_focus = NULL;
    char heal[0x50];
    _getcwd(heal, 0x50);

    // the "rsw" resource of the frame (no null check)
    C3dWorldRes* world = dynamic_cast<C3dWorldRes*>(g_scene->GetByType("rsw"));
    CTextRes* script;
    if (world->m_gnd.size() == 0)
    {
        ErrorBox("scr \xc6\xc4\xc0\xcf\xc0\xcc rsw \xb3\xbb\xbf\xa1 \xc1\xf6\xc1\xa4\xb5\xc7\xbe\xee\xc0\xd6\xc1\xf6 \xbe\xca\xbd\xc0\xb4\xcf\xb4\xd9");    // "scr 파일이 rsw 내에 지정되어있지 않습니다"
        return;
    }
    script = dynamic_cast<CTextRes*>(g_scene->GetRes(world->m_scr));
    if (script == NULL)
    {
        ErrorBox("scr \xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2\xbf\xa1 \xbd\xc7\xc6\xd0");    // "scr 파일 읽기에 실패"
        return;
    }
    if (world->m_gnd.size() == 0)
    {
        ErrorBox("gnd \xc6\xc4\xc0\xcf\xc0\xcc rsw \xb3\xbb\xbf\xa1 \xc1\xf6\xc1\xa4\xb5\xc7\xbe\xee \xc0\xd6\xc1\xf6 \xbe\xca\xbd\xc0\xb4\xcf\xb4\xd9");    // "gnd 파일이 rsw 내에 지정되어 있지 않습니다"
        return;
    }
    m_ground = dynamic_cast<C3dGround*>(g_scene->GetRes(world->m_gnd));
    if (m_ground == NULL)
    {
        ErrorBox("ground \xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2\xbf\xa1 \xbd\xc7\xc6\xd0");    // "ground 파일 읽기에 실패"
        return;
    }
    if (world->m_gat.size() == 0)
    {
        ErrorBox("attr \xc6\xc4\xc0\xcf\xc0\xcc rsw \xb3\xbb\xbf\xa1 \xc1\xf6\xc1\xa4\xb5\xc7\xbe\xee \xc0\xd6\xc1\xf6 \xbe\xca\xbd\xc0\xb4\xcf\xb4\xd9");    // "attr 파일이 rsw 내에 지정되어 있지 않습니다"
        return;
    }
    m_attr = dynamic_cast<C3dAttr*>(g_scene->GetRes(world->m_gat));
    if (m_attr == NULL)
    {
        ErrorBox("attr \xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2\xbf\xa1 \xbd\xc7\xc6\xd0");    // "attr 파일 읽기에 실패"
        return;
    }
    m_attr->m_unit = 5;

    // the world's z range goes to the frame's x limits and its x range
    // to the z limits (the camera's follow clamp reads them so)
    g_scene->m_minX = (float)world->m_minZ;
    g_scene->m_maxX = (float)world->m_maxZ;
    g_scene->m_minZ = (float)world->m_minX;
    g_scene->m_maxZ = (float)world->m_maxX;

    CVector dir = world->m_lightDir;
    CVector diffuse = world->m_diffuse;
    CVector ambient = world->m_ambient;

    // The 3D models.
    std::list<CRswModel*>::iterator mi = world->m_models.begin();
    while (mi != world->m_models.end())
    {
        CRswModel* rec = *mi;
        C3dModelRes* model = g_models.Get(rec->m_file);
        if (model == NULL)
        {
            ErrorBox("\xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");    // "모델파일이 없습니다"
            ErrorBox(rec->m_file);
            mi++;
            continue;
        }
        C3dModelNode* root = model->FindNode(rec->m_node);
        if (root == NULL)
        {
            ErrorBox("\xb8\xf0\xb5\xa8\xb3\xeb\xb5\xe5\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");    // "모델노드가 없습니다"
            ErrorBox(rec->m_file);
            ErrorBox(rec->m_node);
            mi++;
            continue;
        }
        CArcturus3dActor* ent = (CArcturus3dActor*)GetNameMap()->CreateActor("arcturus3dactor");
        ent->Reset();
        m_models.push_back(ent);
        ent->m_animLen = model->m_animLen;
        ent->m_shadeType = model->m_shadeType;
        ent->m_animSpeed = rec->m_animSpeed;
        ent->m_position = rec->m_pos;
        ent->m_rot = rec->m_rot;
        ent->m_scale = rec->m_scale;
        ent->SetModel(root);
        ent->SetAnimFrame(ent->m_animFrame);
        ent->m_name = rec->m_name;
        // copy the model's volume boxes (as pointers, the model keeps them)
        ent->m_boxes = model->m_boxes;
        ent->m_msgLine = script->FindLabel(std::string(rec->m_name) + std::string("::Msg")) + 1;
        if (ent->m_msgLine == 0)
            ent->m_msgLine = -1;
        ent->m_actionLine = script->FindLabel(std::string(rec->m_name) + std::string("::Action")) + 1;
        if (ent->m_actionLine == 0)
            ent->m_actionLine = -1;
        ent->m_initLine = script->FindLabel(std::string(rec->m_name) + std::string("::Init")) + 1;
        if (ent->m_initLine == 0)
            ent->m_initLine = -1;
        CVector light = world->m_lightDir;
        ent->Light(&light, &diffuse, &ambient);
        ent->Message(NULL, 0xB, 0, 0, 0);               // run ::Init
        if (rec->m_animType == 1)
            ent->Message(NULL, 0xA, 0, 0, 0);           // start the animation
        mi++;
    }
    CVector light = world->m_lightDir;
    m_ground->BuildLighting(&light, &diffuse, &ambient);   // trial 00414B40

    // The villagers and the trigger zones.
    std::list<CRswActor*>::iterator ai = world->m_actors.begin();
    while (ai != world->m_actors.end())
    {
        CRswActor* rec = *ai;
        if (rec->m_type == 0)
        {
            std::string spr = rec->m_spr;
            CVillager* v;
            if (spr == "\xc1\xa5\xbc\xd2.spr")                  // "젖소.spr" (cow)
                v = (CVillager*)GetNameMap()->CreateActor("cow");
            else if (spr == "\xba\xf1\xb5\xd1\xb1\xe2.spr")     // "비둘기.spr" (dove)
                v = (CVillager*)GetNameMap()->CreateActor("dove");
            else
                v = (CVillager*)GetNameMap()->CreateActor("villager");
            v->m_spr = g_sprMgr.GetSprite(spr);
            spr.replace(spr.find("."), 4, ".act");
            v->m_act = g_sprMgr.GetAct(spr);
            v->m_mode = rec->m_faceTalker;
            v->m_leashX = rec->m_sizeX;
            v->m_x8C = rec->m_AC;
            v->m_leashZ = rec->m_sizeZ;
            v->m_x94 = rec->m_B4;
            v->m_pos = rec->m_pos;
            v->m_homeX = v->m_pos.x;
            v->m_homeZ = v->m_pos.z;
            v->m_name = rec->m_name;
            v->m_msgLine = script->FindLabel(std::string(rec->m_name) + std::string("::Msg")) + 1;
            if (v->m_msgLine == 0)
                v->m_msgLine = -1;
            v->m_talkLine = script->FindLabel(std::string(rec->m_name) + std::string("::Talk")) + 1;
            if (v->m_talkLine == 0)
                v->m_talkLine = -1;
            v->m_walkLine = script->FindLabel(std::string(rec->m_name) + std::string("::Walk")) + 1;
            if (v->m_walkLine == 0)
                v->m_walkLine = -1;
            v->m_initLine = script->FindLabel(std::string(rec->m_name) + std::string("::Init")) + 1;
            if (v->m_initLine == 0)
                v->m_initLine = -1;
            v->Reset();
            m_actors.push_front(v);
            v->Message(NULL, 0xB, 0, 0, 0);
        }
        else if (rec->m_type == 2)
        {
            CTriggerZone* zone = new CTriggerZone;
            zone->m_x = rec->m_pos.x;
            zone->m_y = rec->m_pos.y;
            zone->m_z = rec->m_pos.z;
            zone->m_halfX = rec->m_sizeX;
            zone->m_halfZ = rec->m_sizeZ;
            zone->m_name = rec->m_name;
            zone->m_enterLine = script->FindLabel(std::string(rec->m_name) + std::string("::Enter")) + 1;
            if (zone->m_enterLine == 0)
                zone->m_enterLine = -1;
            zone->m_leaveLine = script->FindLabel(std::string(rec->m_name) + std::string("::Leave")) + 1;
            if (zone->m_leaveLine == 0)
                zone->m_leaveLine = -1;
            zone->m_initLine = script->FindLabel(std::string(rec->m_name) + std::string("::Init")) + 1;
            if (zone->m_initLine == 0)
                zone->m_initLine = -1;
            m_zones.push_back(zone);
        }
        ai++;
    }

    // The field enemies.
    std::list<CRswEnemy*>::iterator ei = world->m_enemies.begin();
    while (ei != world->m_enemies.end())
    {
        CRswEnemy* rec = *ei;
        CFieldEnemy* e = new CFieldEnemy;
        e->Reset();
        e->m_name = rec->m_name;
        std::string spr = rec->m_spr;
        e->m_spr = g_sprMgr.GetSprite(spr);
        spr.replace(spr.find("."), 4, ".act");
        e->m_act = g_sprMgr.GetAct(spr);
        e->m_pos = rec->m_pos;
        e->m_originX = rec->m_pos.x;
        e->m_originZ = rec->m_pos.z;
        e->m_rot.Set(0, 0, 0);
        e->m_initLine = script->FindLabel(std::string(rec->m_name) + std::string("::Init")) + 1;
        if (e->m_initLine == 0)
            e->m_initLine = -1;
        e->m_enterLine = script->FindLabel(std::string(rec->m_name) + std::string("::Enter")) + 1;
        if (e->m_enterLine == 0)
            e->m_enterLine = -1;
        e->m_battleLine = script->FindLabel(std::string(rec->m_name) + std::string("::Battle")) + 1;
        if (e->m_battleLine == 0)
            e->m_battleLine = -1;
        e->m_box[0] = (int)rec->m_A4;
        e->m_box[1] = (int)rec->m_A8;
        e->m_box[2] = (int)rec->m_AC;
        e->m_box[3] = (int)rec->m_B0;
        e->m_state = 0;
        e->m_tick = 0;
        m_actors.push_front(e);
        e->Message(NULL, 0xB, 0, 0, 0);
        ei++;
    }

    // The particle makers.
    std::list<CRswEmitter*>::iterator pi = world->m_emitters.begin();
    while (pi != world->m_emitters.end())
    {
        CRswEmitter* rec = *pi;
        CParticleMaker* pm = new CParticleMaker;
        pm->Reset();
        pm->m_name = rec->m_name;
        pm->m_pos = rec->m_pos;
        pm->m_rot.Set(0, 0, 0);
        pm->m_type = rec->m_type;
        pm->m_initLine = script->FindLabel(std::string(rec->m_name) + std::string("::Init")) + 1;
        if (pm->m_initLine == 0)
            pm->m_initLine = -1;
        m_effects.push_back(pm);
        pm->Message(NULL, 0xB, 0, 0, 0);
        pi++;
    }

    // The sound sources.
    std::list<CRswSound*>::iterator si = world->m_sounds.begin();
    while (si != world->m_sounds.end())
    {
        CRswSound* rec = *si;
        CSoundSource* s = new CSoundSource;
        s->Reset();
        s->m_name = rec->m_name;
        s->m_wave = g_scene->GetRes(rec->m_file);
        s->m_pos = rec->m_pos;
        s->m_rot.Set(0, 0, 0);
        s->m_volume = rec->m_volume;
        s->m_initLine = script->FindLabel(std::string(rec->m_name) + std::string("::Init")) + 1;
        if (s->m_initLine == 0)
            s->m_initLine = -1;
        m_actors.push_front(s);
        s->Message(NULL, 0xB, 0, 0, 0);
        si++;
    }

    m_waterLevel = world->m_waterLevel;
    SpawnParty();
}

// Put the party on the map at the spawn globals: the leader as "player"
// (the focus and the camera's target), and every other member as
// "partyplayer" on the same spot facing the same way, each following
// the one before it. A spawn height of -1 means "on the ground".
void CArcturusContext::SpawnParty()
{
    CPlayer* leader = (CPlayer*)GetNameMap()->CreateActor("player");
    leader->Reset();
    leader->m_name = g_gameData.m_chars[g_gameData.m_partyOrder[0]].m_name;
    leader->m_spr = g_sprMgr.GetSprite(g_gameData.m_chars[g_gameData.m_partyOrder[0]].m_sprName);
    leader->m_act = g_sprMgr.GetAct(g_gameData.m_chars[g_gameData.m_partyOrder[0]].m_actName);
    if (g_startY == -1.0f)
        g_startY = m_attr->GetHeight(g_startX, g_startZ);
    leader->m_pos.Set(g_startX, g_startY, g_startZ);
    leader->m_rot.Set(0, 0, 0);
    m_focus = leader;
    ((CArcturusView*)g_scene->m_view)->m_follow = leader;
    m_actors.push_front(leader);

    CPlayer* prev = dynamic_cast<CPlayer*>(m_focus);
    for (int i = 1; i < g_gameData.m_partySize; i++)
    {
        CPartyPlayer* follower = (CPartyPlayer*)GetNameMap()->CreateActor("partyplayer");
        follower->Reset();
        follower->m_name = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_name;
        follower->m_spr = g_sprMgr.GetSprite(g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_sprName);
        follower->m_act = g_sprMgr.GetAct(g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_actName);
        follower->m_pos = ((C2dActor*)m_focus)->m_pos;
        follower->m_rot = ((C2dActor*)m_focus)->m_rot;
        follower->m_action = 0;
        follower->m_frame = 0;
        follower->m_leader = prev;
        prev->m_follower = follower;
        prev = follower;            // retail stores it before the push_front call
        m_actors.push_front(follower);
    }
}

// Keep the leader's position in the spawn globals and take the followers
// off the map.
void CArcturusContext::RebuildFollowers()
{
    // m_focus is read again for each (retail reloads [edi+0x30])
    g_startX = ((C2dActor*)m_focus)->m_pos.x;
    g_startY = ((C2dActor*)m_focus)->m_pos.y;
    g_startZ = ((C2dActor*)m_focus)->m_pos.z;
    CPlayer* p = ((CPlayer*)m_focus)->m_follower;
    while (p != NULL)
    {
        CPlayer* next = p->m_follower;
        RemoveActor(p);
        p = next;
    }
}

// The same for the whole party, the leader included.
void CArcturusContext::RemoveParty()
{
    // m_focus is read again for each (retail reloads [edi+0x30])
    g_startX = ((C2dActor*)m_focus)->m_pos.x;
    g_startY = ((C2dActor*)m_focus)->m_pos.y;
    g_startZ = ((C2dActor*)m_focus)->m_pos.z;
    CPlayer* p = (CPlayer*)m_focus;
    while (p != NULL)
    {
        CPlayer* next = p->m_follower;
        RemoveActor(p);
        p = next;
    }
}

// Delete every particle maker.
void CArcturusContext::DeleteEffects()
{
    std::list<CArcturusActor*>::iterator it = m_effects.begin();
    while (it != m_effects.end())
    {
        if (*it != NULL)
            delete *it;
        it++;
    }
    m_effects.erase(m_effects.begin(), m_effects.end());
}

// Slot 4: free everything the map and the battle made, then the base
// version (the 3D models and the 2D actors).
void CArcturusContext::Clear()
{
    std::list<CTriggerZone*>::iterator zi = m_zones.begin();
    while (zi != m_zones.end())
    {
        if (*zi != NULL)
            delete *zi;
        zi++;
    }
    m_zones.erase(m_zones.begin(), m_zones.end());

    DeleteEffects();

    std::list<CMacroActor*>::iterator mi = m_macroActors.begin();
    while (mi != m_macroActors.end())
    {
        if (*mi != NULL)
            delete *mi;
        mi++;
    }
    m_macroActors.erase(m_macroActors.begin(), m_macroActors.end());

    EndBattle();
    C3dContext::Clear();
}

// Tick every 3D model.
void CArcturusContext::TickModels()
{
    std::list<C3dActor*>::iterator it = m_models.begin();
    while (it != m_models.end())
    {
        (*it)->Update();
        it++;
    }
}

// Let every trigger zone look at the leader.
void CArcturusContext::TestZones()
{
    std::list<CTriggerZone*>::iterator it = m_zones.begin();
    while (it != m_zones.end())
    {
        (*it)->Test(m_focus);
        it++;
    }
}

// The talk target: the first other actor within 8 units (x + z) of the
// point 8 units in front of `actor`.
CActor* CArcturusContext::FindTalkTarget(C2dActor* actor)
{
    CVector p = actor->m_pos;
    p.x += sin(DegToRad(actor->m_rot.y)) * 8.0;
    p.z -= cos(DegToRad(actor->m_rot.y)) * 8.0;
    std::list<CActor*>::iterator idx = m_actors.begin();
    while (idx != m_actors.end())
    {
        C2dActor* other = (C2dActor*)*idx;
        if (other != actor
            && abs((int)(p.x - other->m_pos.x)) + abs((int)(p.z - other->m_pos.z)) < 8
            && abs((int)(p.y - other->m_pos.y)) < 8)
            return other;
        idx++;
    }
    return NULL;
}

// The first model with an ::Action label whose x/z box (widened by 5)
// holds the point 7 units in front of `actor`.
CArcturus3dActor* CArcturusContext::FindActionModel(C2dActor* actor)
{
    CVector p = actor->m_pos;
    p.x += sin(DegToRad(actor->m_rot.y)) * 7.0;
    p.z -= cos(DegToRad(actor->m_rot.y)) * 7.0;
    std::list<C3dActor*>::iterator idx = m_models.begin();
    while (idx != m_models.end())
    {
        CArcturus3dActor* model = (CArcturus3dActor*)*idx;
        if (model->m_actionLine != -1
            && p.x < model->m_xHi + model->m_position.x + 5.0f
            && model->m_xLo + model->m_position.x - 5.0f < p.x
            && p.z < model->m_zHi + model->m_position.z + 5.0f
            && model->m_zLo + model->m_position.z - 5.0f < p.z)
            return model;
        idx++;
    }
    return NULL;
}

// The map actor called `name`.
CActor* CArcturusContext::FindMapActor(std::string name)
{
    std::list<CActor*>::iterator it = m_actors.begin();
    while (it != m_actors.end())
    {
        CArcturusActor* actor = (CArcturusActor*)*it;
        if (actor->m_name == name)
            return actor;
        it++;
    }
    return NULL;
}

// The 3D model called `name`.
CActor* CArcturusContext::FindModel(std::string name)
{
    std::list<C3dActor*>::iterator it = m_models.begin();
    while (it != m_models.end())
    {
        if ((*it)->m_name == name)
            return *it;
        it++;
    }
    return NULL;
}

// The trigger zone called `name`.
CTriggerZone* CArcturusContext::FindZone(std::string name)
{
    std::list<CTriggerZone*>::iterator it = m_zones.begin();
    while (it != m_zones.end())
    {
        CTriggerZone* zone = *it;
        if (zone->m_name == name)
            return zone;
        it++;
    }
    return NULL;
}

float CArcturusContext::FlatDistanceToFocus(C2dActor* actor)
{
    C2dActor* focus = (C2dActor*)m_focus;
    float dx = actor->m_pos.x - focus->m_pos.x;
    float dz = actor->m_pos.z - focus->m_pos.z;
    return sqrt(dx * dx + dz * dz);
}

C2dActor* CArcturusContext::GetFocus()
{
    return (C2dActor*)m_focus;
}

// ---------------------------------------------------------------------
// The battle. StartBattle makes the enemies and the party members of a
// battle that the frame has set up; they live in m_battle (all of them),
// m_foes (the enemies) and m_party (the party members).

// trial 0043BB80: `setup` names the enemies and gives the places. The two empty
// calls at the start (trial 00467B70, one with the argument 8) are stripped
// debug output.
void CArcturusContext::StartBattle(int kind, CBattleSetup* setup)
{
    EmptyVirtual();
    EmptyVirtual(8);
    CEnemySlot* slot = g_gameData.m_enemies;
    for (int i = 0; i < setup->m_foeCount; i++, slot++)
    {
        std::string* name = &setup->m_foeName[i];
        CBattleEnemy* enemy = (CBattleEnemy*)GetNameMap()->CreateActor(*name);
        CMonsterInfo* info = &g_monsters[FindMonster(name->c_str())];
        enemy->Reset();
        enemy->m_slot = slot;
        slot->m_hp = info->m_hp;
        enemy->m_slot->m_maxHp = info->m_hp;
        enemy->m_name = *name;
        enemy->m_spr = g_sprMgr.GetSprite(info->m_sprName);
        enemy->m_act = g_sprMgr.GetAct(info->m_actName);
        if (m_attr->GetType(setup->m_foePos[i].x, setup->m_foePos[i].z) == 1)
        {
            ErrorBox("oops - battle enemy");
            ErrorBoxCaption(i);
        }
        enemy->m_groundY = m_attr->GetHeight(setup->m_foePos[i].x, setup->m_foePos[i].z);
        enemy->m_pos.Set(setup->m_foePos[i].x, enemy->m_groundY, setup->m_foePos[i].z);
        // the enemies face the first party member
        enemy->FaceTo(setup->m_playerPos[0].x, setup->m_playerPos[0].z);
        enemy->m_index = i;
        enemy->ChangeState(10000);
        m_battle.push_back(enemy);
        m_foes.push_back(enemy);
    }

    for (int k = 0; k < g_gameData.m_partySize; k++)
    {
        const char* cls;
        if (k == 0)
            cls = "battlesizz";
        else if (k == 1)
            cls = "battlemaria";
        else
            cls = "battleelluard";
        CBattlePlayer* player = (CBattlePlayer*)GetNameMap()->CreateActor(cls);
        player->Reset();
        if (k == 0)
        {
            player->m_char = &g_gameData.m_chars[0];
            player->m_spr = g_sprMgr.GetSprite("Sizz\xc1\xf6\xc6\xce\xc0\xcc.spr");     // "Sizz지팡이.spr"
            player->m_act = g_sprMgr.GetAct("Sizz\xc1\xf6\xc6\xce\xc0\xcc.act");        // "Sizz지팡이.act"
        }
        else if (k == 1)
        {
            player->m_char = &g_gameData.m_chars[1];
            player->m_spr = g_sprMgr.GetSprite("Maria\xb8\xf1\xb0\xcb.spr");              // "Maria목검.spr"
            player->m_act = g_sprMgr.GetAct("Maria\xb8\xf1\xb0\xcb.act");                 // "Maria목검.act"
        }
        else
        {
            player->m_char = &g_gameData.m_chars[2];
            player->m_spr = g_sprMgr.GetSprite("Elluard\xb0\xa1\xc1\xd7\xc3\xa4\xc2\xef.spr");   // "Elluard가죽채찍.spr"
            player->m_act = g_sprMgr.GetAct("Elluard\xb0\xa1\xc1\xd7\xc3\xa4\xc2\xef.act");      // "Elluard가죽채찍.act"
        }
        // a member without hit points does not fight
        if (player->m_char->m_hp < 1)
        {
            delete player;
            continue;
        }
        if (m_attr->GetType(setup->m_playerPos[k].x, setup->m_playerPos[k].z) == 1)
        {
            ErrorBox("oops - battle player");
            ErrorBoxCaption(k);
            ErrorBoxCaption((int)setup->m_playerPos[k].x);
            ErrorBoxCaption((int)setup->m_playerPos[k].z);
        }
        player->m_charIndex = g_gameData.m_partyOrder[k];
        player->m_groundY = m_attr->GetHeight(setup->m_playerPos[k].x, setup->m_playerPos[k].z);
        player->m_pos.Set(setup->m_playerPos[k].x, player->m_groundY, setup->m_playerPos[k].z);
        // the party faces the first enemy
        player->FaceTo(setup->m_foePos[0].x, setup->m_foePos[0].z);
        player->m_index = k;
        player->ChangeState(10000);
        ((CArcturusFrame*)g_scene)->m_battleLeader = player;     // the last one that is set stays
        m_battle.push_back(player);
        m_party.push_back(player);
    }
}

// trial 0043C230: delete every battle object and empty the lists.
void CArcturusContext::EndBattle()
{
    std::list<CActor*>::iterator it = m_battle.begin();
    while (it != m_battle.end())
    {
        if (*it != NULL)
            delete *it;
        it++;
    }
    m_battle.erase(m_battle.begin(), m_battle.end());
    m_party.erase(m_party.begin(), m_party.end());
    m_foes.erase(m_foes.begin(), m_foes.end());

    it = m_recalls.begin();
    while (it != m_recalls.end())
    {
        if (*it != NULL)
            delete *it;
        it++;
    }
    m_recalls.erase(m_recalls.begin(), m_recalls.end());

    // A music-CD leftover: when the frame has a "playcd" value this reads
    // it between two empty calls (trial 00467B70) and does nothing with it.
    if (g_scene->HasVar("playcd"))
    {
        EmptyVirtual();
        EmptyVirtual(g_scene->GetVarInt("playcd"));     // 0043C3F0: push eax
    }
}

// Tick the battle: every object in m_battle updates; one that returns
// false first leaves the party and the enemy list (and is asked again the
// next time round, since the list position is kept), and is deleted when
// it is in neither. Then the recalls update and the finished ones go.
void CArcturusContext::UpdateBattle()
{
    std::list<CActor*>::iterator it = m_battle.begin();
    std::list<CActor*>::iterator pi;
    std::list<CActor*>::iterator fi;
    while (it != m_battle.end())
    {
        if (!(*it)->Update())
        {
            for (pi = m_party.begin(); pi != m_party.end(); pi++)
            {
                if (*it == *pi)
                {
                    m_party.erase(pi);
                    goto next;
                }
            }
            for (fi = m_foes.begin(); fi != m_foes.end(); fi++)
            {
                if (*it == *fi)
                {
                    m_foes.erase(fi);
                    goto next;
                }
            }
            delete *it;
            m_battle.erase(it++);
        next:
            ;
        }
        else
            it++;
    }

    it = m_recalls.begin();
    while (it != m_recalls.end())
    {
        if (!(*it)->Update())       // as TickEffects: the erase arm first, step before the unlink
        {
            if (*it != NULL)
                delete *it;
            m_recalls.erase(it++);
        }
        else
            it++;
    }
}

// Slot 10 of every battle object: its animation tick.
void CArcturusContext::TickBattle()
{
    std::list<CActor*>::iterator it = m_battle.begin();
    while (it != m_battle.end())
    {
        ((CBattleActor*)*it)->TickMenu();
        it++;
    }
}

// A random member of the battle party (0 when it is empty). The later
// game's RandomRecall picks from the recalls instead.
// The Beta reads the list at +0x74 (head 0x118, size 0x11C from the object), which is
// m_foes in this layout (FindZone and FindMacroActor pin the lists around it). The enemy AI
// calls it, so the names m_party / m_foes may be the wrong way round (open). Pick drawn
// once, as the later RandomRecall.
CActor* CArcturusContext::RandomPartyMember()
{
    int n = (int)m_foes.size();
    if (n != 0)
    {
        int pick = rand() % n;
        int i = 0;
        for (std::list<CActor*>::iterator it = m_foes.begin(); it != m_foes.end(); it++, i++)
        {
            if (i == pick)
                return *it;
        }
    }
    return NULL;
}

// ---------------------------------------------------------------------
// The cutscene (macro) actors.

// trial 0043CC20: for every channel of the macro that names a map actor make a
// macro actor that starts where that actor is.
void CArcturusContext::StartMacro(CMacroRes* macro)
{
    for (int i = 0; i < macro->m_channelCount; i++)
    {
        CMacroChannel* channel = &macro->m_channels[i];
        if (channel->m_id.size() == 0)
            continue;
        CMacroActor* actor = (CMacroActor*)GetNameMap()->CreateActor("macroactor");
        CArcturusActor* map = (CArcturusActor*)FindMapActor(channel->m_id);
        if (map == NULL)
        {
            ErrorBox("Macro Actor Channel Not Found");
            ErrorBox(channel->m_id.c_str());
            continue;
        }
        actor->Reset();
        actor->m_mode = 0;
        actor->m_pos = map->m_pos;
        actor->m_pos.y = GetGroundHeight(&actor->m_pos);
        actor->m_groundY = actor->m_pos.y;
        actor->m_rot = map->m_rot;
        actor->m_spr = map->m_spr;
        actor->m_act = map->m_act;
        actor->m_id = channel->m_id;
        actor->m_writeBack = channel->m_writeBack;
        if (channel->m_moveType == 0)
            actor->m_mode = *(int*)((char*)map + 0x80);     // the map actor's first own member
        else if (channel->m_moveType == 1)
            actor->m_mode = 1;
        m_macroActors.push_back(actor);
    }
}

// 00440000 (trial 0043CE30): end the macro: every macro actor with write-back hands its
// pose to its map actor; then all of them are deleted.
void CArcturusContext::EndMacro()
{
    std::list<CMacroActor*>::iterator it = m_macroActors.begin();
    while (it != m_macroActors.end())
    {
        CMacroActor* actor = *it;
        if (actor->m_writeBack != 0)
        {
            CArcturusActor* map = (CArcturusActor*)FindMapActor(actor->m_id);
            map->m_pos = actor->m_pos;
            map->m_groundY = GetGroundHeight(&map->m_pos);
            map->m_rot = actor->m_rot;
            map->m_vel.Set(0, 0, 0);
            map->m_action = actor->m_action;
        }
        if (*it != NULL)
            delete *it;
        it++;
    }
    m_macroActors.erase(m_macroActors.begin(), m_macroActors.end());
}

// 00440120 (trial 0043CF40): tick the macro actors.
void CArcturusContext::UpdateMacro()
{
    std::list<CMacroActor*>::iterator it = m_macroActors.begin();
    while (it != m_macroActors.end())
    {
        (*it)->Update();
        it++;
    }
}

// 00440150 (trial 0043CF70): tick the particle makers; one that returns false is
// unlinked (it is not deleted here).
void CArcturusContext::TickEffects()
{
    std::list<CArcturusActor*>::iterator it = m_effects.begin();
    while (it != m_effects.end())
    {
        if (!(*it)->Update())       // retail: the erase arm first, stepping before the unlink
            m_effects.erase(it++);
        else
            it++;
    }
}

// 004401B0 (trial 0043CFC0): the macro actor that stands in for `id`.
CMacroActor* CArcturusContext::FindMacroActor(std::string id)
{
    std::list<CMacroActor*>::iterator it = m_macroActors.begin();
    while (it != m_macroActors.end())
    {
        CMacroActor* actor = *it;
        if (actor->m_id == id)
            return actor;
        it++;
    }
    return NULL;
}
