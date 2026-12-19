// arcturus_context.cpp - CArcturusContext is the world of a field map
// and of the battle that runs on it: on top of C3dContext's ground,
// actors and models it keeps the map's script, the cutscene actors, the
// trigger zones, the effects, the party, the field enemies and the
// battle lists.
//
// The method names other than Load, Clear and Update are descriptive;
// the binary has no names for them.

#include "Common.h"
#include "Session.h"
#include "3dContext.h"
#include "BattleActor.h"
#include "BattleBullet.h"
#include "BattleItem.h"
#include "BattleMagic.h"
#include "BattleSkill.h"
#include "Actor.h"
#include "BattleEnemy.h"
#include "Effect2d.h"
#include "Monster.h"
#include "App.h"
#include "Player.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "GameData.h"
#include "ResMgr.h"
#include "Attr.h"
#include "Arcturus3dActor.h"
#include "TriggerZone.h"
#include "MacroActor.h"
#include "Villager.h"
#include "MacroRes.h"
#include "3dFieldModel.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "Music.h"
#include "WorldRes.h"
#include "TextRes.h"
#include "FieldEnemy.h"
#include "ParticleMaker.h"
#include "SoundSource.h"
#include "Ground.h"
#include "Model.h"
#include "Actor3d.h"
#include <math.h>
#include "PlaneConsts.h"

// The running-battle fighter counts are g_session.m_enemyCount
// and g_session.m_battlePartyCount. They are not freestanding globals.
extern float g_brightness;          // 006642F0 (textures.cpp)

// The static registrar instance (no script name).
IMPLEMENT_FACTORY(CArcturusContext)

CArcturusContext::CArcturusContext()
{
    m_world = NULL;
}

CArcturusContext::~CArcturusContext()
{
}

// The illusion double of `actor` (the illusion spell): made once and kept
// at actor+0x1C0, then placed next to the actor again on every cast.
CBattleIllusion* CArcturusContext::AddIllusion(CBattleActor* actor)
{
    CBattleIllusion* illusion = NULL;
    if (actor->m_illusion != NULL)
    {
        illusion = (CBattleIllusion*)actor->m_illusion;
    }
    else
    {
        illusion = new CBattleIllusion;
        actor->m_illusion = illusion;
        m_battle.push_back(illusion);
    }
    illusion->Init(actor);
    return illusion;
}

// The battle object makers: new, the class's set-up, then the object
// joins the battle list.
CBattleBullet* CArcturusContext::CreateBullet(CBattleActor* src, CBattleActor* dst, int kind)
{
    CBattleBullet* bullet = new CBattleBullet;
    bullet->Init(src, dst, kind);
    m_battle.push_back(bullet);
    return bullet;
}

CBattleItem* CArcturusContext::CreateItem(CBattleActor* user, CBattleActor* target, int item)
{
    CBattleItem* obj = new CBattleItem;
    obj->Init(user, target, item);
    m_battle.push_back(obj);
    return obj;
}

CBattleMagic* CArcturusContext::CreateMagic(CBattleActor* user, CBattleActor* target, int spell)
{
    CBattleMagic* magic = new CBattleMagic;
    magic->Init(user, target, spell, 0);
    m_battle.push_back(magic);
    return magic;
}

// A summon is also kept in the recall list (RandomRecall picks from it).
CBattleRecall* CArcturusContext::MakeRecall(CBattleActor* src, CBattleActor* dst, int kind)
{
    CBattleRecall* recall = new CBattleRecall;
    recall->Setup(src, dst, kind, 0);
    m_battle.push_back(recall);
    m_recalls.push_back(recall);
    return recall;
}

CBattleSkill* CArcturusContext::CreateSkill(CBattleActor* user, CBattleActor* target, int skill)
{
    CBattleSkill* obj = new CBattleSkill;
    obj->Init(user, target, skill);
    m_battle.push_back(obj);
    return obj;
}

// The battle command intrudeplayer: party member `name` joins the
// running fight. Not with four fighters already, and not when the
// scarab test fails. The battle class is "battle" + the English name.
CBattleActor* CArcturusContext::IntrudePlayer(std::string name)
{
    if (m_party13C.size() >= 4)
        return NULL;
    if (!g_session.CheckScarab(m_party13C.size()))
        return NULL;

    int chr = g_session.FindCharacter(name);
    int slot = g_session.GetPartySlot(chr);
    std::string tmp("battle");
    tmp += g_session.m_chars[chr].m_engName;
    CBattlePlayer* actor = (CBattlePlayer*)GetNameMap()->CreateActor(tmp.c_str());
    actor->Reset();
    actor->m_char = &g_session.m_chars[chr];
    actor->m_char->ResetBattle();
    actor->m_char->m_inBattle = 1;
    actor->Preload();
    actor->m_charId = chr;
    actor->m_190 = slot;
    actor->m_slot = slot;
    actor->m_ownerSlot = slot;
    actor->m_char->m_battleObj = actor;
    g_session.ShowCharStatus(actor->m_char, 0);
    if (actor->m_char->m_status & 0x80)
        actor->m_char->m_hp = 0;
    if (actor->m_char->m_hp <= 0)
        actor->ChangeState(0x2718);
    else
        actor->ChangeState(0x272E);
    m_battle.push_back(actor);
    m_party13C.push_back(actor);
    m_party148.push_back(actor);
    g_session.m_battlePartyCount++;
    g_session.UpdateBattleSpeeds();
    return actor;
}

// The battle command intrudeenemy: a monster of type `typeName` called
// `name` joins the running fight in the first free enemy slot E(k).
CBattleActor* CArcturusContext::MakeEnemy(std::string name, std::string typeName)
{
    if (m_foes.size() < 6)
    {
        int found = 0;
        int slot;
        for (slot = 0; slot < 6; slot++)
        {
            if (g_session.m_enemies[slot].m_battleObj == NULL)
            {
                found = 1;
                break;
            }
        }
        if (!found)
        {
            ShowError("Damn it Error in CArcturusContext :: MakeEnemy(string name, string typeName)");
            return NULL;
        }

        CBattleEnemy* actor = (CBattleEnemy*)GetNameMap()->CreateActor(typeName);
        MonsterTypeInfo info = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(typeName.c_str()));
        SetupEnemy(actor, &info, slot);
        actor->m_data->m_name = name.c_str();
        actor->m_data->m_type = typeName.c_str();
        g_session.ShowEnemyStatus((CEnemyRecord*)actor->m_data, 0);
        m_battle.push_back(actor);
        m_foes.push_back(actor);
        g_session.m_enemyCount++;
        g_session.UpdateBattleSpeeds();
        return actor;
    }
    return NULL;
}

// A fresh copy of enemy `src` (same type, same
// record, full HP and BP) in the first free enemy slot.
CBattleActor* CArcturusContext::MakeCloneEnemy(CBattleEnemy* src)
{
    if (m_foes.size() < 6)
    {
        int found = 0;
        int k;
        for (k = 0; k < 6; k++)
        {
            if (g_session.m_enemies[k].m_battleObj == NULL)
            {
                found = 1;
                break;
            }
        }
        if (!found)
        {
            ShowError("Damn it Error in CArcturusContext :: MakeCloneEnemy()");
            return NULL;
        }

        CBattleEnemy* actor = (CBattleEnemy*)GetNameMap()->CreateActor(src->m_data->m_type.c_str());
        actor->Reset();
        actor->m_data = &g_session.m_enemies[k];
        *actor->m_data = *src->m_data;
        actor->m_data->m_hp = actor->m_data->m_maxHp;
        actor->m_data->m_bp = actor->m_data->m_maxBp;
        actor->m_data->m_battleObj = actor;
        actor->m_name = src->m_name;
        actor->m_sprName = src->m_sprName;
        actor->m_resName = src->m_resName;
        actor->Preload();
        actor->m_groundY = src->m_groundY;
        actor->m_pos = src->m_pos;
        actor->m_190 = k;
        actor->m_slot = k;
        actor->m_battleOn = src->m_battleOn;
        actor->ChangeState(0x2710);
        m_battle.push_back(actor);
        m_foes.push_back(actor);
        g_session.m_enemyCount++;
        g_session.UpdateBattleSpeeds();
        return actor;
    }
    return NULL;
}

// From <direct.h> (not in this include set).
extern "C" char* __cdecl _getcwd(char* buffer, int maxlen);

// Load the map named by the world-script key "world": the .rsw and the .scr, .gnd and .gat it names, then
// every placed object of the .rsw lists. A missing file shows a message
// and stops the load half-way. The working directory is read into a
// buffer that is never used.
void CArcturusContext::Load()
{
    m_mapName = g_gameFrame->GetWorldValue("world");
    m_focus = NULL;
    char heal[0x50];
    _getcwd(heal, 0x50);

    m_world = dynamic_cast<C3dWorldRes*>(GetResMgr()->Get(m_mapName + ".rsw"));
    // DVD keeps this literal with no code refs (orphan / dropped
    // debug line). Sit it between the two ".rsw" literals from Get and the
    // dead c_str below so .data order matches.
    "loading world : %s\n";
    (m_mapName + ".rsw").c_str();
    if (m_world == NULL)
    {
        ShowError("rsw \xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2\xbf\xa1 \xbd\xc7\xc6\xd0");    // "rsw 파일 읽기에 실패"
        return;
    }
    GetResMgr()->Lock(m_world);

    if (!m_world->m_scr.empty())
        m_script = dynamic_cast<CTextRes*>(GetResMgr()->Get(m_world->m_scr));
    else
    {
        ShowError("scr \xc6\xc4\xc0\xcf\xc0\xcc rsw \xb3\xbb\xbf\xa1 \xc1\xf6\xc1\xa4\xb5\xc7\xbe\xee\xc0\xd6\xc1\xf6 \xbe\xca\xbd\xc0\xb4\xcf\xb4\xd9");    // "scr 파일이 rsw 내에 지정되어있지 않습니다"
        return;
    }
    if (m_script == NULL)
    {
        ShowError("scr \xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2\xbf\xa1 \xbd\xc7\xc6\xd0");    // "scr 파일 읽기에 실패"
        return;
    }
    GetResMgr()->Lock(m_script);

    if (!m_world->m_gnd.empty())
        m_ground = dynamic_cast<C3dGround*>(GetResMgr()->Get(m_world->m_gnd));
    else
    {
        ShowError("gnd \xc6\xc4\xc0\xcf\xc0\xcc rsw \xb3\xbb\xbf\xa1 \xc1\xf6\xc1\xa4\xb5\xc7\xbe\xee \xc0\xd6\xc1\xf6 \xbe\xca\xbd\xc0\xb4\xcf\xb4\xd9");    // "gnd 파일이 rsw 내에 지정되어 있지 않습니다"
        return;
    }
    if (m_ground == NULL)
    {
        ShowError("ground \xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2\xbf\xa1 \xbd\xc7\xc6\xd0");    // "ground 파일 읽기에 실패"
        return;
    }
    GetResMgr()->Lock((CRes*)m_ground);
    if (g_gameFrame->HasWorldValue("seawater"))
    {
        m_ground->m_waterAnimTicks = 2;
        m_ground->m_wavePitch = 0x32;
        m_ground->m_waveSpeed = 6;
        m_ground->m_waterHeight = 3.0f;
    }

    if (!m_world->m_gat.empty())
        m_attr = dynamic_cast<C3dAttr*>(GetResMgr()->Get(m_world->m_gat));
    else
    {
        ShowError("attr \xc6\xc4\xc0\xcf\xc0\xcc rsw \xb3\xbb\xbf\xa1 \xc1\xf6\xc1\xa4\xb5\xc7\xbe\xee \xc0\xd6\xc1\xf6 \xbe\xca\xbd\xc0\xb4\xcf\xb4\xd9");    // "attr 파일이 rsw 내에 지정되어 있지 않습니다"
        return;
    }
    if (m_attr == NULL)
    {
        ShowError("attr \xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2\xbf\xa1 \xbd\xc7\xc6\xd0");    // "attr 파일 읽기에 실패"
        return;
    }
    GetResMgr()->Lock((CRes*)m_attr);
    m_attr->m_cellSize = 5;

    // The .rsw z range goes to the frame x range and the x range to z.
    g_gameFrame->m_minX = m_world->m_minX;
    g_gameFrame->m_maxX = m_world->m_maxX;
    g_gameFrame->m_minZ = m_world->m_minZ;
    g_gameFrame->m_maxZ = m_world->m_maxZ;

    std::string lo;
    CVector buf = m_world->m_lightDir;
    CVector best = m_world->m_diffuse;
    CVector foe = m_world->m_ambient;

    // The 3D models.
    std::list<CRswModel*>::iterator aux = m_world->m_models.begin();
    while (aux != m_world->m_models.end())
    {
        CRswModel* node = *aux;
        C3dModelRes* num = dynamic_cast<C3dModelRes*>(GetResMgr()->Get(node->m_file));
        if (num == NULL)
        {
            ShowError("\xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");    // "모델파일이 없습니다"
            ShowError(node->m_file);
            aux++;
            continue;
        }
        C3dModelNode* root = num->FindNode(node->m_node);
        if (root == NULL)
        {
            ShowError("\xb8\xf0\xb5\xa8\xb3\xeb\xb5\xe5\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");    // "모델노드가 없습니다"
            ShowError(node->m_file);
            ShowError(node->m_node);
            aux++;
            continue;
        }
        lo = std::string(node->m_file);
        CArcturus3dActor* ent;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        if (lo == "\xbc\xd2\xc7\xb0\\\xb0\xa8\xbf\xc1\xb9\xae.rsm")
#else
        if (lo == "sofm\\jaildr.rsm")
#endif
            ent = (CArcturus3dActor*)GetNameMap()->CreateActor("movingdoor1");
        else
            ent = (CArcturus3dActor*)GetNameMap()->CreateActor("arcturus3dactor");
        ent->Reset();
        m_models.push_back(ent);
        ent->m_name = node->m_name;
        ent->m_animLen = num->m_animLen;
        ent->m_shadeType = num->m_shadeType;
        ent->m_animSpeed = node->m_animSpeed;
        ent->CopyBoxes(num->m_boxes);
        ent->SetPlacement(node->m_rot.x, node->m_rot.y, node->m_rot.z,
                            node->m_pos.x, node->m_pos.y, node->m_pos.z,
                            node->m_scale.x, node->m_scale.y, node->m_scale.z);
        ent->SetModel(root);
        ent->SetAnimFrame(ent->m_animFrame);
        ent->m_blockType = node->m_blockType;
        ent->m_msgLine = m_script->FindLabel(node->m_name + std::string("::Msg")) + 1;
        if (ent->m_msgLine == 0)
            ent->m_msgLine = -1;
        ent->m_actionLine = m_script->FindLabel(node->m_name + std::string("::Action")) + 1;
        if (ent->m_actionLine == 0)
            ent->m_actionLine = -1;
        ent->m_initLine = m_script->FindLabel(node->m_name + std::string("::Init")) + 1;
        if (ent->m_initLine == 0)
            ent->m_initLine = -1;
        buf = m_world->m_lightDir;
        ent->Light(buf, best, foe);
        if (node->m_animType == 1)
            ent->Message(NULL, 0xA, 0, 0, 0);
        aux++;
    }
    buf = m_world->m_lightDir;
    m_ground->BuildLighting(buf, best, foe);
    BuildQuadTree();

    // The placed actors and the trigger zones.
    std::list<CRswActor*>::iterator ret = m_world->m_actors.begin();
    while (ret != m_world->m_actors.end())
    {
        CRswActor* rec = *ret;
        CVillager* num;
        CTriggerZone* zone;
        switch (rec->m_type)
        {
        case 0:
        {
            lo = std::string(rec->m_spr);
            if (lo == "dove.spr")
            {
                num = (CVillager*)GetNameMap()->CreateActor("dove");
                num->m_94 = 0;
            }
            else if (lo == "crow.spr")
            {
                num = (CVillager*)GetNameMap()->CreateActor("crow");
                num->m_94 = 0;
            }
            else
                num = (CVillager*)GetNameMap()->CreateActor("villager");
            num->m_sprName = lo;
            num->m_baseSpr = lo;
            lo.replace(lo.find("."), 4, ".act");
            num->m_resName = lo;
            num->m_baseAct = lo;
            num->m_leashX = rec->m_sizeX;
            num->m_134 = rec->m_AC;
            num->m_leashZ = rec->m_sizeZ;
            num->m_13C = rec->m_B4;
            num->m_pos = rec->m_pos;
            num->m_homeX = num->m_pos.x;
            num->m_homeZ = num->m_pos.z;
            num->m_name = rec->m_name;
            num->m_kind = rec->m_kind;
            num->m_msgLine = m_script->FindLabel(rec->m_name + std::string("::Msg"));
            if (num->m_msgLine != -1)
                num->m_msgLine++;
            num->m_talkLine = m_script->FindLabel(rec->m_name + std::string("::Talk"));
            if (num->m_talkLine != -1)
                num->m_talkLine++;
            num->m_walkLine = m_script->FindLabel(rec->m_name + std::string("::Walk"));
            if (num->m_walkLine != -1)
                num->m_walkLine++;
            num->m_initLine = m_script->FindLabel(rec->m_name + std::string("::Init"));
            if (num->m_initLine != -1)
                num->m_initLine++;
            num->Reset();
            m_actors.push_front((CUnkActorPlaceholder*)num);
            break;
        }
        case 2:
        {
            zone = new CTriggerZone;
            zone->m_x = rec->m_pos.x;
            zone->m_y = rec->m_pos.y;
            zone->m_z = rec->m_pos.z;
            zone->m_halfX = rec->m_sizeX;
            zone->m_halfZ = rec->m_sizeZ;
            zone->m_name = rec->m_name;
            zone->m_enterLine = m_script->FindLabel(rec->m_name + std::string("::Enter"));
            if (zone->m_enterLine != -1)
                zone->m_enterLine++;
            zone->m_leaveLine = m_script->FindLabel(rec->m_name + std::string("::Leave"));
            if (zone->m_leaveLine != -1)
                zone->m_leaveLine++;
            zone->m_initLine = m_script->FindLabel(rec->m_name + std::string("::Init"));
            if (zone->m_initLine != -1)
                zone->m_initLine++;
            m_triggers.push_back(zone);
            break;
        }
        }
        ret++;
    }

    // Message 0xB runs the ::Init scripts.
    std::list<C3dActor*>::iterator res = m_models.begin();
    while (res != m_models.end())
    {
        (*res)->Message(NULL, 0xB, 0, 0, 0);
        res++;
    }
    std::list<CUnkActorPlaceholder*>::iterator tmp = m_actors.begin();
    while (tmp != m_actors.end())
    {
        ((CActor*)*tmp)->Message(NULL, 0xB, 0, 0, 0);
        tmp++;
    }

    // The field enemies.
    std::list<CRswEnemy*>::iterator one = m_world->m_enemies.begin();
    while (one != m_world->m_enemies.end())
    {
        CRswEnemy* ent = *one;
        CFieldEnemy* e = new CFieldEnemy;
        e->Reset();
        e->m_name = ent->m_name;
        lo = std::string(ent->m_spr);
        e->m_sprName = lo;
        lo.replace(lo.find("."), 4, ".act");
        e->m_resName = lo;
        e->m_pos = ent->m_pos;
        e->m_destX = ent->m_pos.x;
        e->m_destZ = ent->m_pos.z;
        e->m_rot.Set(0, 0, 0);
        e->m_initLine = m_script->FindLabel(ent->m_name + std::string("::Init"));
        if (e->m_initLine != -1)
            e->m_initLine++;
        e->m_enterLine = m_script->FindLabel(ent->m_name + std::string("::Enter"));
        if (e->m_enterLine != -1)
            e->m_enterLine++;
        e->m_battleLine = m_script->FindLabel(ent->m_name + std::string("::Battle"));
        if (e->m_battleLine != -1)
            e->m_battleLine++;
        e->m_eventLine = m_script->FindLabel(ent->m_name + std::string("::Event"));
        if (e->m_eventLine != -1)
            e->m_eventLine++;
        e->m_speed = ent->m_speed;
        e->m_158 = ent->m_speed;
        e->m_15C = ent->m_A8;
        e->m_160 = ent->m_AC;
        e->m_164 = ent->m_B0;
        e->SetState(0);
        m_actors.push_front((CUnkActorPlaceholder*)e);
        m_enemies.push_front(e);
        e->Message(NULL, 0xB, 0, 0, 0);
        one++;
    }

    // The particle makers.
    std::list<CRswEmitter*>::iterator k = m_world->m_emitters.begin();
    while (k != m_world->m_emitters.end())
    {
        CRswEmitter* rec = *k;
        CParticleMaker* num = new CParticleMaker;
        num->Reset();
        num->m_name = rec->m_name;
        num->m_pos = rec->m_pos;
        num->m_rot.Set(0, 0, 0);
        num->m_type = rec->m_type;
        if (num->m_type == 2)
            num->m_visible = 0;
        num->m_initLine = m_script->FindLabel(rec->m_name + std::string("::Init"));
        if (num->m_initLine != -1)
            num->m_initLine++;
        m_effects.push_back(num);
        num->Message(NULL, 0xB, 0, 0, 0);
        k++;
    }

    // The sound sources.
    std::list<CRswSound*>::iterator si = m_world->m_sounds.begin();
    while (si != m_world->m_sounds.end())
    {
        CRswSound* spec = *si;
        CSoundSource* s = new CSoundSource;
        s->Reset();
        s->m_name = spec->m_name;
        s->m_wave = (CWave*)GetResMgr()->Get(spec->m_file);
        s->m_pos = spec->m_pos;
        s->m_rot.Set(0, 0, 0);
        s->m_volume = spec->m_volume;
        s->m_radius = spec->m_radius;
        s->m_initLine = m_script->FindLabel(spec->m_name + std::string("::Init"));
        if (s->m_initLine != -1)
            s->m_initLine++;
        m_actors.push_front((CUnkActorPlaceholder*)s);
        s->Message(NULL, 0xB, 0, 0, 0);
        si++;
    }

    // The 3D field enemies.
    std::list<CRswObject*>::iterator idx = m_world->m_3dEnemies.begin();
    while (idx != m_world->m_3dEnemies.end())
    {
        CRswObject* ent = *idx;
        C3dFieldEnemy* e = new C3dFieldEnemy;
        e->Reset();
        e->m_name = ent->m_name;
        e->m_model = (C3dAnimModelRes*)GetResMgr()->Get(ent->m_file);
        e->m_pos = ent->m_pos;
        e->m_destX = ent->m_pos.x;
        e->m_destZ = ent->m_pos.z;
        e->m_rot.Set(0, 0, 0);
        e->m_speed = ent->m_rot.x;
        e->m_ticksPerFrame = ent->m_C8;
        if (e->m_ticksPerFrame == 0)
            e->m_ticksPerFrame = 1;
        e->m_idleStart = ent->m_anim[0];
        e->m_idleEnd = ent->m_anim[1];
        e->m_walkStart = ent->m_anim[2];
        e->m_walkEnd = ent->m_anim[3];
        e->m_initLine = m_script->FindLabel(ent->m_name + std::string("::Init"));
        if (e->m_initLine != -1)
            e->m_initLine++;
        e->m_battleLine = m_script->FindLabel(ent->m_name + std::string("::Battle"));
        if (e->m_battleLine != -1)
            e->m_battleLine++;
        e->m_eventLine = m_script->FindLabel(ent->m_name + std::string("::Event"));
        if (e->m_eventLine != -1)
            e->m_eventLine++;
        m_actors.push_front((CUnkActorPlaceholder*)e);
        e->SetState(0);
        e->Message(NULL, 0xB, 0, 0, 0);
        m_enemies.push_front(e);
        idx++;
    }

    // The 3D field models.
    idx = m_world->m_3dModels.begin();
    while (idx != m_world->m_3dModels.end())
    {
        CRswObject* rec = *idx;
        C3dFieldModel* m = new C3dFieldModel;
        m->Reset();
        m->m_name = rec->m_name;
        m->m_model = (C3dAnimModelRes*)GetResMgr()->Get(rec->m_file);
        m->m_pos = rec->m_pos;
        m->m_rot = rec->m_rot;
        m->m_speed = rec->m_C8;
        m->m_initLine = m_script->FindLabel(rec->m_name + std::string("::Init"));
        if (m->m_initLine != -1)
            m->m_initLine++;
        m_actors.push_front((CUnkActorPlaceholder*)m);
        m->SetState(0);
        m->Message(NULL, 0xB, 0, 0, 0);
        idx++;
    }

    m_34 = m_world->m_waterLevel;
    if (g_gameFrame->HasWorldValue("playstartx"))
        g_partyX = atof(g_gameFrame->GetWorldValue("playstartx").c_str());
    if (g_gameFrame->HasWorldValue("playstartz"))
        g_partyZ = atof(g_gameFrame->GetWorldValue("playstartz").c_str());
    SpawnParty();
    C3dContext::Load();
}

// Put the party on the map at the spawn globals: the leader as "player"
// (the focus and camera target), each other member as "partyplayer"
// 2.8 units per place behind it. At night ("night" key) the sprite and
// action names get the -night variants. The followers get the leader's
// y without a ground query (bug).
void CArcturusContext::SpawnParty()
{
    int night = g_gameFrame->GetWorldInt("night");
    std::string spr;
    std::string tmp;

    CPlayer* num = (CPlayer*)GetNameMap()->CreateActor("player");
    num->Reset();
    num->m_name = g_session.m_chars[g_session.m_party[0]].m_engName;
    num->m_char = &g_session.m_chars[g_session.m_party[0]];
    spr = g_session.m_chars[g_session.m_party[0]].m_sprName;
    tmp = g_session.m_chars[g_session.m_party[0]].m_actName;
    if (night)
    {
        spr.resize(spr.size() - 4);
        spr += "-night.spr";
        tmp.resize(tmp.size() - 4);
        tmp += "-night.act";
    }
    num->m_sprName = spr;
    num->m_resName = tmp;
    GetResMgr()->Lock(GetResMgr()->Get(spr.c_str()));
    GetResMgr()->Lock(GetResMgr()->Get(tmp.c_str()));
    // BUG-FIELD-004: a party placed on the ground counts models too, and
    // each follower gets its own ground below.
    bool onGround = (g_partyY == -1.0f);
    if (onGround)
    {
        CVector spot(g_partyX, 0, g_partyZ);
        g_partyY = GetPlacementHeight(&spot);
    }

    CArcturusView* view = (CArcturusView*)g_gameFrame->GetView();
    num->m_pos.Set(g_partyX, g_partyY, g_partyZ);
    num->m_rot.Set(0, g_arrivalFacing, 0);
    num->m_targetFacing = g_arrivalFacing;
    num->m_facing = g_arrivalFacing;
    m_focus = num;
    view->m_follow = m_focus;
    m_actors.push_front((CUnkActorPlaceholder*)num);
    m_party.push_front(num);

    CPlayer* idx = dynamic_cast<CPlayer*>(m_focus);
    for (int i = 1; i < g_session.m_partySize; i++)
    {
        CPartyPlayer* follower = (CPartyPlayer*)GetNameMap()->CreateActor("partyplayer");
        follower->Reset();
        follower->m_name = g_session.m_chars[g_session.m_party[i]].m_engName;
        follower->m_char = &g_session.m_chars[g_session.m_party[i]];
        spr = g_session.m_chars[g_session.m_party[i]].m_sprName;
        tmp = g_session.m_chars[g_session.m_party[i]].m_actName;
        if (night)
        {
            spr.resize(spr.size() - 4);
            spr += "-night.spr";
            tmp.resize(tmp.size() - 4);
            tmp += "-night.act";
        }
        GetResMgr()->Lock(GetResMgr()->Get(spr.c_str()));
        GetResMgr()->Lock(GetResMgr()->Get(tmp.c_str()));
        follower->m_sprName = spr;
        follower->m_resName = tmp;
        follower->m_pos.x = m_focus->m_pos.x - sin(DegToRad(m_focus->m_rot.y)) * 2.8f * i;
        follower->m_pos.y = m_focus->m_pos.y;
        follower->m_pos.z = m_focus->m_pos.z + cos(DegToRad(m_focus->m_rot.y)) * 2.8f * i;
        if (onGround)
            follower->m_pos.y = GetPlacementHeight(&follower->m_pos);
        follower->m_rot = m_focus->m_rot;
        follower->m_targetFacing = g_arrivalFacing;
        follower->m_facing = g_arrivalFacing;
        follower->m_action = 0;
        follower->m_frame = 0;
        follower->m_leader = idx;
        idx->m_follower = follower;
        idx = follower;
        m_actors.push_front((CUnkActorPlaceholder*)follower);
        m_party.push_front(follower);
    }
}

// Keep the leader's position in the spawn globals, then take the
// followers off the map (their sprite resources are unlocked).
void CArcturusContext::RebuildFollowers()
{
    g_partyX = m_focus->m_pos.x;
    g_partyY = m_focus->m_pos.y;
    g_partyZ = m_focus->m_pos.z;
    CPlayer* next = (CPlayer*)m_focus;
    CPlayer* p = (CPlayer*)m_focus;
    p = p->m_follower;
    while (p)
    {
        next = p->m_follower;
        GetResMgr()->Unlock(GetResMgr()->Get(p->m_sprName.c_str()));
        GetResMgr()->Unlock(GetResMgr()->Get(p->m_resName.c_str()));
        RemoveActor(p);
        p = next;
    }
    m_party.erase(m_party.begin(), m_party.end());
}

// The same for the whole party, the leader included (bug:
// the globals are also the next map's arrival point).
void CArcturusContext::RemoveParty()
{
    g_partyX = m_focus->m_pos.x;
    g_partyY = m_focus->m_pos.y;
    g_partyZ = m_focus->m_pos.z;
    CPlayer* next = (CPlayer*)m_focus;
    CPlayer* p = (CPlayer*)m_focus;
    while (p)
    {
        next = p->m_follower;
        GetResMgr()->Unlock(GetResMgr()->Get(p->m_sprName.c_str()));
        GetResMgr()->Unlock(GetResMgr()->Get(p->m_resName.c_str()));
        RemoveActor(p);
        p = next;
    }
    m_party.erase(m_party.begin(), m_party.end());
}

void CArcturusContext::DeleteEffects()
{
    std::list<CArcturusActor*>::iterator it = m_effects.begin();
    while (it != m_effects.end())
    {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = NULL;
#endif
        it++;
    }
    m_effects.erase(m_effects.begin(), m_effects.end());
}

// Slot 4: free everything the map and the battle made, then the base
// version (the 3D models and the 2D actors).
void CArcturusContext::Clear()
{
    std::list<CTriggerZone*>::iterator zone = m_triggers.begin();
    while (zone != m_triggers.end())
    {
        delete *zone;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *zone = NULL;
#endif
        zone++;
    }
    m_triggers.erase(m_triggers.begin(), m_triggers.end());

    std::list<CMacroActor*>::iterator macro = m_macroActors.begin();
    while (macro != m_macroActors.end())
    {
        delete *macro;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *macro = NULL;
#endif
        macro++;
    }
    m_macroActors.erase(m_macroActors.begin(), m_macroActors.end());

    DeleteEffects();
    m_party.erase(m_party.begin(), m_party.end());
    m_enemies.erase(m_enemies.begin(), m_enemies.end());
    GetResMgr()->Unlock((CRes*)m_world);
    GetResMgr()->Unlock((CRes*)m_script);
    GetResMgr()->Unlock((CRes*)m_ground);
    GetResMgr()->Unlock((CRes*)m_attr);

    std::list<CBattleObject*>::iterator idx = m_battle.begin();
    while (idx != m_battle.end())
    {
        (*idx)->Message(NULL, 0x273A, 0, 0, 0);
        delete *idx;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *idx = NULL;
#endif
        idx++;
    }
    m_battle.erase(m_battle.begin(), m_battle.end());
    m_party13C.erase(m_party13C.begin(), m_party13C.end());
    m_party148.erase(m_party148.begin(), m_party148.end());
    m_foes.erase(m_foes.begin(), m_foes.end());
    m_recalls.erase(m_recalls.begin(), m_recalls.end());
    FreeQuadTree();
    C3dContext::Clear();
}

void CArcturusContext::TickModels()
{
    std::list<C3dActor*>::iterator it = m_models.begin();
    while (it != m_models.end())
    {
        C3dActor* model = *it;
        model->Update();
        it++;
    }
}

void CArcturusContext::TestZones()
{
    std::list<CTriggerZone*>::iterator it = m_triggers.begin();
    while (it != m_triggers.end())
    {
        CTriggerZone* zone = *it;
        zone->Test(m_focus);
        it++;
    }
}

// The first other actor within 8 units of `actor` (x + z Manhattan
// distance, and y). Not called.
CActor* CArcturusContext::FindActorAt(C2dActor* actor)
{
    CVector* p = &actor->m_pos;
    std::list<CUnkActorPlaceholder*>::iterator idx = m_actors.begin();
    while (idx != m_actors.end())
    {
        C2dActor* other = (C2dActor*)*idx;
        if (other != actor
            && abs((int)(p->x - other->m_pos.x)) + abs((int)(p->z - other->m_pos.z)) < 8
            && abs((int)(p->y - other->m_pos.y)) < 8)
            return other;
        idx++;
    }
    return NULL;
}

// The talk target: the first other actor within 8 units of the point
// 8 units in front of `actor`.
CActor* CArcturusContext::FindTalkTarget(C2dActor* actor)
{
    CVector p = actor->m_pos;
    p.x += sin(DegToRad(actor->m_rot.y)) * 8.0;  // compound form: RotP 0x47C5AF (PP compiler); DVD/China code is the same either way
    p.z -= cos(DegToRad(actor->m_rot.y)) * 8.0;
    std::list<CUnkActorPlaceholder*>::iterator idx = m_actors.begin();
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
    p.x += sin(DegToRad(actor->m_rot.y)) * 7.0;  // compound form: RotP 0x47C6D9 (PP compiler); DVD/China code is the same either way
    p.z -= cos(DegToRad(actor->m_rot.y)) * 7.0;
    std::list<C3dActor*>::iterator idx = m_models.begin();
    while (idx != m_models.end())
    {
        CArcturus3dActor* model = (CArcturus3dActor*)*idx;
        if (model->m_actionLine != -1
            && model->m_pos.x + model->m_bounds[5] + 5.0f > p.x
            && model->m_pos.x + model->m_bounds[4] - 5.0f < p.x
            && model->m_pos.z + model->m_bounds[3] + 5.0f > p.z
            && model->m_pos.z + model->m_bounds[2] - 5.0f < p.z)
            return model;
        idx++;
    }
    return NULL;
}

CActor* CArcturusContext::FindMapActor(std::string name)
{
    std::list<CUnkActorPlaceholder*>::iterator tmp = m_actors.begin();
    while (tmp != m_actors.end())
    {
        CArcturusActor* actor = (CArcturusActor*)*tmp;
        if (actor->m_name == name)
            return actor;
        tmp++;
    }
    std::list<CArcturusActor*>::iterator eff = m_effects.begin();
    while (eff != m_effects.end())
    {
        CArcturusActor* effect = (CArcturusActor*)*eff;
        if (effect->m_name == name)
            return effect;
        eff++;
    }
    return NULL;
}

CActor* CArcturusContext::FindModel(std::string name)
{
    std::list<C3dActor*>::iterator it = m_models.begin();
    while (it != m_models.end())
    {
        C3dActor* model = *it;
        if (model->m_name == name)
            return model;
        it++;
    }
    return NULL;
}

CTriggerZone* CArcturusContext::FindZone(std::string name)
{
    std::list<CTriggerZone*>::iterator it = m_triggers.begin();
    while (it != m_triggers.end())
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
    float dx = actor->m_pos.x - m_focus->m_pos.x;
    float dz = actor->m_pos.z - m_focus->m_pos.z;
    return sqrt(dx * dx + dz * dz);
}

float CArcturusContext::DistanceToFocus(C2dActor* actor)
{
    float dx = actor->m_pos.x - m_focus->m_pos.x;
    float dz = actor->m_pos.z - m_focus->m_pos.z;
    float dy = actor->m_pos.y - m_focus->m_pos.y;
    float flat = sqrt(dx * dx + dz * dz);
    return sqrt(dy * dy + flat * flat);
}

C2dActor* CArcturusContext::GetFocus()
{
    return m_focus;
}

CArcturusActor* CArcturusContext::FindFieldEnemy(std::string name)
{
    std::list<CArcturusActor*>::iterator it = m_enemies.begin();
    while (it != m_enemies.end())
    {
        if (name == ((CArcturusActor*)*it)->m_name)
            return (CArcturusActor*)*it;
        it++;
    }
    name += " Field Enemy Not Found";
    ShowError(name.c_str());
    return NULL;
}

void CArcturusContext::SetupEnemy(CBattleEnemy* actor, MonsterTypeInfo* info, int k)
{
    CBattleEnemy* enemy;
    if (info->is3d)
    {
        CBattleEnemy3d* model = (CBattleEnemy3d*)actor;
        model->m_rma = (CRmaRes*)GetResMgr()->Get(info->rmaName.c_str());
    }
    else
    {
        CBattleEnemy* sprite = actor;
        sprite->m_sprName = info->sprName;
        sprite->m_resName = info->actName;
        sprite->Preload();
    }
    enemy = actor;
    enemy->Reset();
    enemy->m_data = &g_session.m_enemies[k];
    enemy->m_data->m_battleObj = enemy;
    enemy->m_data->m_hp = info->hp;
    enemy->m_data->m_maxHp = info->hp;
    enemy->m_data->m_bp = info->shp;
    enemy->m_data->m_maxBp = info->shp;
    enemy->m_data->m_type = info->name;
    enemy->m_data->m_sprName = info->sprName;
    enemy->m_data->m_actName = info->actName;
    enemy->m_data->m_tactics[0] = info->tactics[0];
    enemy->m_data->m_tactics[1] = info->tactics[1];
    enemy->m_data->m_tactics[2] = info->tactics[2];
    enemy->m_data->m_tactics[3] = info->tactics[3];
    enemy->m_data->m_element = info->attr;
    enemy->m_data->m_luck = info->luck;
    enemy->m_data->m_expGain = info->expGain;
    enemy->m_data->m_goldGain = info->goldGain;
    enemy->m_data->m_level = info->level;
    enemy->m_data->m_magicDef = info->magDef;
    enemy->m_data->m_magDefRate = info->magDefRate;
    enemy->m_data->m_attack = info->phyAtk;
    enemy->m_data->m_stat6C = info->phyDef;
    enemy->m_data->m_isMagic[0] = info->isMagic[0];
    enemy->m_data->m_abilityId[0] = info->ability[0];
    enemy->m_data->m_isMagic[1] = info->isMagic[1];
    enemy->m_data->m_abilityId[1] = info->ability[1];
    enemy->m_data->m_isMagic[2] = info->isMagic[2];
    enemy->m_data->m_abilityId[2] = info->ability[2];
    enemy->m_data->m_isMagic[3] = info->isMagic[3];
    enemy->m_data->m_abilityId[3] = info->ability[3];
    enemy->m_data->m_isMagic[4] = info->isMagic[4];
    enemy->m_data->m_abilityId[4] = info->ability[4];
    enemy->m_data->m_speed = info->spd;
    enemy->m_data->m_aiType = info->type;
    enemy->m_data->m_reach = info->range;
    enemy->m_data->m_status = 0;
    enemy->m_captionZoom = info->captionZoom;
    enemy->m_apCaptionZoom = info->apCaptionZoom;
    enemy->m_name = info->name;
    enemy->m_stunDeltaY = info->stunEffectDeltaY;
    enemy->m_shadowScale = info->shadowZoom;
    enemy->m_hitRadius = info->radius;
    enemy->m_190 = k;
    enemy->m_slot = k;
    enemy->ChangeState(0x272F);
}

// BUG-BATTLE-046: validate a battle placement against the walk grid, 3D model boxes,
// and (for random/field battles) the fight's reference elevation.
bool CArcturusContext::FindBattleSpot(float* px, float* pz, float* py, float refX, float refY, float refZ, bool checkHeight)
{
    float tx = *px;
    float tz = *pz;
    if (m_attr->GetCellType(tx, tz) != 1)
    {
        CVector probe(tx, refY, tz);
        float ty = checkHeight ? GetGroundHeightNear(tx, tz, refY) : GetPlacementHeight(&probe);
        if ((!checkHeight || (float)fabs(ty - refY) <= 10.0f) && TestPoint(CVector(tx, ty - 1.0f, tz)) == 0)
        {
            *py = ty;
            return true;
        }
    }

    for (int step = 9; step >= 1; step--)
    {
        float t = step / 10.0f;
        float cx = refX + (tx - refX) * t;
        float cz = refZ + (tz - refZ) * t;
        if (m_attr->GetCellType(cx, cz) == 1)
            continue;
        CVector probe(cx, refY, cz);
        float cy = checkHeight ? GetGroundHeightNear(cx, cz, refY) : GetPlacementHeight(&probe);
        if ((!checkHeight || (float)fabs(cy - refY) <= 10.0f) && TestPoint(CVector(cx, cy - 1.0f, cz)) == 0)
        {
            *px = cx;
            *pz = cz;
            *py = cy;
            return true;
        }
    }

    static const float kRadii[3] = { 6.0f, 12.0f, 18.0f };
    for (int r = 0; r < 3; r++)
    {
        for (int k = 0; k < 8; k++)
        {
            float ang = k * 0.785398f;
            float cx = refX + (float)cos(ang) * kRadii[r];
            float cz = refZ + (float)sin(ang) * kRadii[r];
            if (m_attr->GetCellType(cx, cz) == 1)
                continue;
            CVector probe(cx, refY, cz);
            float cy = checkHeight ? GetGroundHeightNear(cx, cz, refY) : GetPlacementHeight(&probe);
            if ((!checkHeight || (float)fabs(cy - refY) <= 10.0f) && TestPoint(CVector(cx, cy - 1.0f, cz)) == 0)
            {
                *px = cx;
                *pz = cz;
                *py = cy;
                return true;
            }
        }
    }

    *px = refX;
    *pz = refZ;
    *py = refY;
    return false;
}

void CArcturusContext::PlaceEnemy(CBattleEnemy* actor, MonsterTypeInfo* info, CArcturusScriptTables* set, int k, float refX, float refY, float refZ)
{
    SetupEnemy(actor, info, k);
    actor->m_data->m_name = set->m_enemyName[k].c_str();
    actor->m_data->m_type = info->name;
    g_session.ShowEnemyStatus(actor->m_data, 0);
    actor->m_name = info->name;
    // BUG-BATTLE-046: validate enemy spawn against both walk grid and 3D model boxes at the battle's elevation.
    float px = set->m_positions[k + 4].x;
    float pz = set->m_positions[k + 4].z;
    float py = refY;
    FindBattleSpot(&px, &pz, &py, refX, refY, refZ, set->m_battleType != 1);
    set->m_positions[k + 4].x = px;
    set->m_positions[k + 4].z = pz;
    actor->m_groundY = py;
    actor->m_pos.Set(px, py, pz);
    actor->FaceTo(set->m_positions[0].x, set->m_positions[0].z);
}

// Start a battle from script tables `t` around (x, z): build the ten
// standing points (party 0..3, enemies 4..9), create the fixed and the
// random enemies, then the party fighters (standing on their cutscene
// or field actors when one with the same name exists).
void CArcturusContext::StartBattle(int kind, CArcturusScriptTables* t, float x, float z)
{
    GetResMgr()->MarkAll();
    g_textures.MarkAllKept();
    g_tgaTextures.MarkAllKept();
    CArcturusView* view = (CArcturusView*)g_gameFrame->GetView();
    view->m_10C = view->m_follow;
    view->m_follow = NULL;
    m_saved34 = m_34;
#if defined(ARC_FAMILY_2001)
    // The 2001 family first ends whatever battle is
    // still listed, as EndBattle does: message 0x273A and delete for every
    // battle object, then (after the arena clamps) the
    // four battle lists are emptied. m_recalls is not touched.
    {
        std::list<CBattleObject*>::iterator tmp = m_battle.begin();
        while (tmp != m_battle.end())
        {
            (*tmp)->Message(NULL, 0x273A, 0, 0, 0);
            delete *tmp;
            tmp++;
        }
    }
#endif

    if (t->m_typeArg1 > 50)
        t->m_typeArg1 = 50;
    if (t->m_typeArg2 > 50)
        t->m_typeArg2 = 50;
#if defined(ARC_FAMILY_2001)
    m_battle.erase(m_battle.begin(), m_battle.end());
    m_party13C.erase(m_party13C.begin(), m_party13C.end());
    m_party148.erase(m_party148.begin(), m_party148.end());
    m_foes.erase(m_foes.begin(), m_foes.end());
#endif

    int i;
    if (t->m_battleType == 0)
    {
        int tmp = t->m_typeArg1 / 2;
        int qw = tmp / 2;
        int hd = t->m_typeArg2 / 2;
        int aux = hd / 2;
        t->m_positions[0].Set(x - tmp, 0, z + hd);
        t->m_positions[1].Set(x - tmp, 0, z - hd);
        t->m_positions[2].Set(x + tmp, 0, z + hd);
        t->m_positions[3].Set(x + tmp, 0, z - hd);
        t->m_positions[4].Set(x - qw, 0, z + aux);
        t->m_positions[5].Set(x + qw, 0, z - aux);
        t->m_positions[6].Set(x - qw, 0, z - aux);
        t->m_positions[7].Set(x + qw, 0, z + aux);
        t->m_positions[8].Set(x, 0, z + hd);
        t->m_positions[9].Set(x, 0, z - hd);
    }
    if (t->m_battleType == 2)
    {
        int tmp = t->m_typeArg1 / 2;
        int qw = tmp / 2;
        int hd = t->m_typeArg2 / 2;
        int aux = hd / 2;
        t->m_positions[0].Set(m_focus->m_pos.x - tmp, 0, m_focus->m_pos.z + hd);
        t->m_positions[1].Set(m_focus->m_pos.x - tmp, 0, m_focus->m_pos.z - hd);
        t->m_positions[2].Set(m_focus->m_pos.x + tmp, 0, m_focus->m_pos.z + hd);
        t->m_positions[3].Set(m_focus->m_pos.x + tmp, 0, m_focus->m_pos.z - hd);
        t->m_positions[4].Set(m_focus->m_pos.x - qw, 0, m_focus->m_pos.z + aux);
        t->m_positions[5].Set(m_focus->m_pos.x + qw, 0, m_focus->m_pos.z - aux);
        t->m_positions[6].Set(m_focus->m_pos.x - qw, 0, m_focus->m_pos.z - aux);
        t->m_positions[7].Set(m_focus->m_pos.x + qw, 0, m_focus->m_pos.z + aux);
        t->m_positions[8].Set(m_focus->m_pos.x, 0, m_focus->m_pos.z + hd);
        t->m_positions[9].Set(m_focus->m_pos.x, 0, m_focus->m_pos.z - hd);
    }

    // BUG-BATTLE-046: determine the battle's reference elevation (preserving bridge deck heights).
    float refX = x;
    float refZ = z;
    CVector refProbe(x, 0.0f, z);
    float refY = GetPlacementHeight(&refProbe);
    if (t->m_battleType == 2 && m_focus != NULL)
    {
        refX = m_focus->m_pos.x;
        refZ = m_focus->m_pos.z;
        refY = m_focus->m_pos.y;
    }
    else if (!m_party.empty())
    {
        CPlayer* leader = m_party.front();
        float ddx = leader->m_pos.x - x;
        float ddz = leader->m_pos.z - z;
        if (ddx * ddx + ddz * ddz < 2500.0f)
            refY = leader->m_pos.y;
    }

    for (i = 0; i < 6; i++)
    {
        g_session.m_enemies[i].m_battleObj = NULL;
        g_session.m_enemies[i].m_60 = 0;
    }

    for (i = 0; i < t->m_enemyCount; i++)
    {
        MonsterTypeInfo info = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(t->m_enemyModel[i].c_str()));
        MonsterTypeInfo* num = &info;
        int index = g_monsterTable.FindName(t->m_enemyModel[i].c_str());
        if (g_session.m_monsterDiary[index] < 2)
            g_session.SetDiaryMonster(index, 2);
        CBattleEnemy* actor = (CBattleEnemy*)GetNameMap()->CreateActor(t->m_enemyModel[i]);
        PlaceEnemy(actor, num, t, i, refX, refY, refZ);
        m_battle.push_back(actor);
        m_foes.push_back(actor);
    }

    // BUG-BATTLE-037: random enemies can fill more than the 6 enemy slots.
    i = t->m_enemyCount;
    for (int j = 0; i < 6; j++)
    {
        if (j >= t->m_randomCount)
            break;
        int size = Rand(t->m_randomWeight[j] + 1);
        for (int c = 0; c < size && i < 6; c++)
        {
            CBattleEnemy* actor = (CBattleEnemy*)GetNameMap()->CreateActor(t->m_randomEnemy[j]);
            MonsterTypeInfo info = g_monsterTable.GetMonsterTypeInfo(g_monsterTable.Find(t->m_randomEnemy[j].c_str()));
            PlaceEnemy(actor, &info, t, i, refX, refY, refZ);
            actor->m_data->m_name = "__NoName";
            m_battle.push_back(actor);
            m_foes.push_back(actor);
            i++;
        }
    }
    g_session.m_enemyCount = i;
    g_session.m_battlePartyCount = 0;

    for (i = 0; i <= 14; i++)
    {
        g_session.m_chars[i].ResetBattle();
        g_session.BuildBattleSprite(i);
    }

    for (i = 0; i < g_session.m_partySize; i++)
    {
        if (i >= 4)
            break;
        int no = g_session.m_party[i];
        std::string cls("battle");
        cls += g_session.m_chars[no].m_engName;
        CBattlePlayer* actor = (CBattlePlayer*)GetNameMap()->CreateActor(cls.c_str());
        actor->Reset();
        actor->m_char = &g_session.m_chars[no];
        g_session.ShowCharStatus(actor->m_char, 0);
        actor->m_name = actor->m_char->m_engName;
        actor->Preload();
#if defined(ARC_FAMILY_2001)
        // The 2001 family: a blocked party
        // point is walked out like an enemy's in PlaceEnemy (up to 20 steps of
        // 10 towards the centre, then "Adjust Fail"), not reset to
        // (x, z).
        int tries = 0;
        while (m_attr->GetCellType(t->m_positions[i].x, t->m_positions[i].z) == 1)
        {
            if (tries >= 20)
            {
                ShowError("Adjust Fail");
                break;
            }
            if (tries % 2 == 0)
                t->m_positions[i].x += (g_gameFrame->m_game.m_centerX > t->m_positions[i].x ? 1 : -1) * 10;
            else
                t->m_positions[i].z += (g_gameFrame->m_game.m_centerZ > t->m_positions[i].z ? 1 : -1) * 10;
            tries++;
        }
        // A point that had to move takes one more step on
        // both axes.
        if (tries > 0)
        {
            t->m_positions[i].x += (g_gameFrame->m_game.m_centerX > t->m_positions[i].x ? 1 : -1) * 10;
            t->m_positions[i].z += (g_gameFrame->m_game.m_centerZ > t->m_positions[i].z ? 1 : -1) * 10;
        }
#else
        // BUG-BATTLE-046: validate party landing spot against walk grid, 3D model boxes, and battle elevation.
        {
            float px = t->m_positions[i].x;
            float pz = t->m_positions[i].z;
            float py = refY;
            FindBattleSpot(&px, &pz, &py, refX, refY, refZ, t->m_battleType != 1);
            t->m_positions[i].x = px;
            t->m_positions[i].z = pz;
        }
#endif
        actor->m_charId = no;
        actor->m_190 = i;
        actor->m_slot = i;
        actor->m_ownerSlot = i;
        actor->m_char->m_battleObj = actor;
        actor->FaceTo(t->m_positions[4].x, t->m_positions[4].z);
        actor->m_destX = t->m_positions[i].x;
        actor->m_destZ = t->m_positions[i].z;

        int found = 0;
        if (g_gameFrame->m_prevState == 6)
        {
            std::list<CMacroActor*>::iterator it = m_macroActors.begin();
            while (it != m_macroActors.end())
            {
                if (((CArcturusActor*)*it)->m_name == actor->m_char->m_engName)
                {
                    // BUG-BATTLE-046: preserve the actor's surface height (e.g. on a bridge) instead of dropping to terrain.
                    actor->m_groundY = ((CArcturusActor*)*it)->m_pos.y;
                    actor->m_pos.Set(((CArcturusActor*)*it)->m_pos.x, actor->m_groundY, ((CArcturusActor*)*it)->m_pos.z);
                    found = 1;
                    break;
                }
                it++;
            }
        }
        else
        {
            std::list<CPlayer*>::iterator it = m_party.begin();
            while (it != m_party.end())
            {
                if ((*it)->m_name == actor->m_char->m_engName)
                {
                    // BUG-BATTLE-046: preserve the party member's surface height (e.g. on a bridge) instead of dropping to terrain.
                    actor->m_groundY = (*it)->m_pos.y;
                    actor->m_pos.Set((*it)->m_pos.x, actor->m_groundY, (*it)->m_pos.z);
                    found = 1;
                    break;
                }
                it++;
            }
        }
        if (!found)
        {
            actor->m_groundY = GetGroundHeightNear(actor->m_destX, actor->m_destZ, refY);
            actor->m_pos.Set(actor->m_destX, actor->m_groundY, actor->m_destZ);
        }
        if (actor->m_char->m_status & 0x80)
            actor->m_char->m_hp = 0;
        if (actor->m_char->m_hp <= 0)
            actor->ChangeState(0x2718);
        else
            actor->ChangeState(0x272E);
        g_gameFrame->m_game.m_actingMember = actor;
        m_party13C.push_back(actor);
        m_battle.push_back(actor);
        m_party148.push_back(actor);
        g_session.m_battlePartyCount++;
    }

    // Nobody standing: everyone comes back with 1 HP.
    {
        bool allDown = true;
        std::list<CBattlePlayer*>::iterator it = m_party13C.begin();
        while (it != m_party13C.end())
        {
            if ((*it)->m_state != 0x2718)
            {
                allDown = false;
                break;
            }
            it++;
        }
        if (allDown)
        {
            it = m_party13C.begin();
            while (it != m_party13C.end())
            {
                g_session.SetStatus((*it)->m_char, 0x80, 0);
                (*it)->m_char->m_hp = 1;
                (*it)->ChangeState(0x272E);
                it++;
            }
        }
    }
    g_session.UpdateBattleSpeeds();
}

// Leave the battle: restore the camera and the water level, play the
// victory music, delete every battle object, clear the battle state of
// the session, free what the battle loaded, and move fallen members to
// the end of the party.
void CArcturusContext::EndBattle()
{
    CArcturusView* view = (CArcturusView*)g_gameFrame->GetView();
    view->m_follow = view->m_10C;
    m_34 = m_saved34;
    g_brightness = 1.0f;
    if (g_gameFrame->m_quakeTime)
    {
        g_gameFrame->m_fxCounter = 0;
        g_gameFrame->m_quakeTime = 0;
        g_gameFrame->m_fxMode = 0;
    }
    if (g_gameFrame->m_battleMusic && m_party13C.size() && !m_foes.size())
        PlayMusic(g_musicGroup, 4);

    std::list<CBattleObject*>::iterator tmp = m_battle.begin();
    while (tmp != m_battle.end())
    {
        (*tmp)->Message(NULL, 0x273A, 0, 0, 0);
        delete *tmp;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *tmp = NULL;
#endif
        tmp++;
    }
    m_battle.erase(m_battle.begin(), m_battle.end());
    m_party13C.erase(m_party13C.begin(), m_party13C.end());
    m_party148.erase(m_party148.begin(), m_party148.end());
    m_foes.erase(m_foes.begin(), m_foes.end());
    m_recalls.erase(m_recalls.begin(), m_recalls.end());

    int i;
    for (i = 0; i < 6; i++)
        g_session.m_enemies[i].m_battleObj = NULL;
    for (int j = 0; j < 32; j++)
        g_session.m_chars[j].ResetBattle();
    g_session.m_battleVars.erase(g_session.m_battleVars.begin(), g_session.m_battleVars.end());
    g_session.m_eventFlags.erase(g_session.m_eventFlags.begin(), g_session.m_eventFlags.end());
    GetResMgr()->SweepUnmarked();
    g_textures.PurgeNew();
    g_tgaTextures.PurgeNew();

    for (i = 0; i < g_session.m_partySize; i++)
    {
        if (g_session.m_chars[g_session.m_party[i]].m_status & 0x80)
        {
            g_gameFrame->GetWorld()->RemoveParty();
            g_session.SwapToLast(i);
            g_gameFrame->GetWorld()->SpawnParty();
        }
    }

    std::list<CPlayer*>::iterator p = m_party.begin();
    while (p != m_party.end())
    {
        (*p)->m_blink = 120;
        p++;
    }
}

void CArcturusContext::UpdateBattle()
{
    std::list<CBattleObject*>::iterator tmp = m_battle.begin();
    std::list<CBattleEnemy*>::iterator e;
    std::list<CBattlePlayer*>::iterator num;
    std::list<CBattleRecall*>::iterator r;
    int alive;
    while (tmp != m_battle.end()) {
        CArcturusActor* actor = (CArcturusActor*)*tmp;
        if (actor->m_afterimage && actor->m_tick % 5 == 0) {
            if (actor->m_vel.x != 0.0f || actor->m_vel.y != 0.0f || actor->m_vel.z != 0.0f) {
                CBlurActor* blur = new CBlurActor;
                blur->CopyFrom(actor);
                m_effects.push_back(blur);
            }
        }
        alive = (*tmp)->Update();
        if (!alive) {
            for (num = m_party13C.begin(); num != m_party13C.end(); num++) {
                if (*tmp == *num) {
                    m_party13C.erase(num);
                    g_gameFrame->Message(NULL, 0xB, 0, 0, 0);
                    goto next;
                }
            }
            for (e = m_foes.begin(); e != m_foes.end(); e++) {
                if (*tmp == *e) {
                    m_foes.erase(e);
                    goto next;
                }
            }
            for (r = m_recalls.begin(); r != m_recalls.end(); r++) {
                if (*tmp == *r) {
                    m_recalls.erase(r);
                    goto next;
                }
            }
            delete *tmp;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *tmp = NULL;
#endif
            tmp = m_battle.erase(tmp);
        next:
            ;
        } else {
            tmp++;
        }
    }
}

void CArcturusContext::AnimateBattle()
{
    std::list<CBattleObject*>::iterator it = m_battle.begin();
    while (it != m_battle.end()) {
        ((CBattleActor*)*it)->AdvanceFrame();
        it++;
    }
}

void CArcturusContext::TickBattle()
{
    std::list<CBattleObject*>::iterator it = m_battle.begin();
    while (it != m_battle.end()) {
        ((CArcturusActor*)*it)->Slot10();
        it++;
    }
}

void CArcturusContext::Broadcast(int code)
{
    std::list<CBattlePlayer*>::iterator p = m_party13C.begin();
    while (p != m_party13C.end()) {
        (*p)->Message(NULL, code, 0, 0, 0);
        p++;
    }
    std::list<CBattleEnemy*>::iterator e = m_foes.begin();
    while (e != m_foes.end()) {
        (*e)->Message(NULL, code, 0, 0, 0);
        e++;
    }
}

void CArcturusContext::StartMacro(CMacroRes* macro)
{
    GetResMgr()->MarkAll();
    g_textures.MarkAllKept();
    g_tgaTextures.MarkAllKept();
    GetView()->m_10C = GetView()->m_follow;
    GetView()->m_follow = NULL;
    for (int i = 0; i < macro->m_channelCount; i++) {
        if (!macro->m_channels[i].m_id.empty()) {
            CArcturusActor* actor = (CArcturusActor*)FindMapActor(macro->m_channels[i].m_id);
            if (actor == NULL) {
                ShowError("Macro Actor Channel Not Found");
                ShowError(macro->m_channels[i].m_id.c_str());
            } else if (actor->m_is3d == 0) {
                CMacroActor* a = (CMacroActor*)GetNameMap()->CreateActor("macroactor");
                a->Reset();
                a->m_lookMode = 0;
                a->m_pos = actor->m_pos;
                a->m_groundY = GetGroundHeight(&a->m_pos);
                a->m_pos.y = a->m_groundY;
                a->m_rot = actor->m_rot;
                a->m_sprName = actor->m_sprName;
                a->m_resName = actor->m_resName;
                a->m_channelId = macro->m_channels[i].m_id;
                a->m_writeBack = macro->m_channels[i].m_writeBack;
                a->m_name = actor->m_name;
                switch (macro->m_channels[i].m_moveType) {
                case 0:
                    a->m_lookMode = ((CVillager*)actor)->m_kind;
                    break;
                case 1:
                    a->m_lookMode = 1;
                    break;
                }
                m_macroActors.push_back(a);
            } else if (actor->m_is3d == 1) {
                C3dFieldModel* val = (C3dFieldModel*)actor;
                CMacroActor3d* a = (CMacroActor3d*)GetNameMap()->CreateActor("macroactor3d");
                a->Message(NULL, 0xB, 0, 0, 0);
                a->m_pos = val->m_pos;
                a->m_is3d = val->m_is3d;
                a->m_model = val->m_model;
                a->m_modelFrame = val->m_modelFrame;
                a->m_playing = val->m_playing;
                a->m_groundY = GetGroundHeight(&a->m_pos);
                a->m_rot = val->m_rot;
                a->m_targetRot = val->m_targetRot;
                a->m_sprName = val->m_sprName;
                a->m_resName = val->m_resName;
                a->m_state = val->m_state;
                a->m_tick = val->m_tick;
                a->m_modelFrame = val->m_modelFrame;
                a->m_repeat = val->m_repeat;
                a->m_visible = val->m_visible;
                a->m_rotateForever = val->m_rotateForever;
                a->m_accel = val->m_accel;
                a->m_target = val->m_target;
                a->m_rotSpeed = val->m_rotSpeed;
                a->m_curAction = val->m_curAction;
                a->m_actionSpeed = val->m_actionSpeed;
                a->m_lookMode = val->m_gravityOn;
                a->m_gravity = val->m_gravity;
                a->m_spring = val->m_spring;
                a->m_friction = val->m_friction;
                a->m_rsxEffect = val->m_rsxEffect;
                a->m_effectToggle = val->m_effectToggle;
                a->m_alphaOpaque = val->m_alphaOpaque;
                for (int idx = 0; idx < val->m_actions.size(); idx++) {
                    a->m_actions[idx].first = val->m_actions[idx].first;
                    a->m_actions[idx].second = val->m_actions[idx].second;
                }
                a->m_channelId = macro->m_channels[i].m_id;
                a->m_writeBack = macro->m_channels[i].m_writeBack;
                m_macroActors.push_back(a);
            }
        }
    }
}

CArcturusView* CArcturusContext::GetView()
{
    return (CArcturusView*)g_gameFrame->CFrame::GetView();
}

void CArcturusContext::EndMacro()
{
    std::list<CMacroActor*>::iterator it = m_macroActors.begin();
    while (it != m_macroActors.end()) {
        CMacroActor* a = *it;
        if (a->m_writeBack) {
            CArcturusActor* actor = (CArcturusActor*)FindMapActor(a->m_channelId);
            // BUG-RSA-024: write-back does not check that the map actor exists.
            if (actor) {
                actor->m_pos = a->m_pos;
                actor->m_groundY = GetGroundHeight(&actor->m_pos);
                actor->m_rot = a->m_rot;
                actor->m_vel.Set(0, 0, 0);
                actor->m_action = a->m_action;
            }
        }
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = NULL;
#endif
        it++;
    }
    m_macroActors.erase(m_macroActors.begin(), m_macroActors.end());
    GetView()->m_follow = GetView()->m_10C;
    GetResMgr()->SweepUnmarked();
    g_textures.PurgeNew();
    g_tgaTextures.PurgeNew();
}

void CArcturusContext::Update()
{
    std::list<CUnkActorPlaceholder*>::iterator it = m_actors.begin();
    while (it != m_actors.end()) {
        CArcturusActor* actor = (CArcturusActor*)*it;
        if (actor->m_afterimage && actor->m_tick % 5 == 0) {
            if (actor->m_vel.x != 0.0f || actor->m_vel.y != 0.0f || actor->m_vel.z != 0.0f) {
                CBlurActor* blur = new CBlurActor;
                blur->CopyFrom(actor);
                m_effects.push_back(blur);
            }
        }
        it++;
    }
    C3dContext::Update();
}

void CArcturusContext::UpdateMacro()
{
    std::list<CMacroActor*>::iterator it = m_macroActors.begin();
    while (it != m_macroActors.end()) {
        CMacroActor* actor = *it;
        if (actor->m_afterimage && actor->m_tick % 5 == 0) {
            if (actor->m_vel.x != 0.0f || actor->m_vel.y != 0.0f || actor->m_vel.z != 0.0f) {
                CBlurActor* blur = new CBlurActor;
                blur->CopyFrom(*it);
                m_effects.push_back(blur);
            }
        }
        int alive = (*it)->Update();
        if (!alive) {
            delete *it;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *it = NULL;
#endif
            it = m_macroActors.erase(it);
        } else {
            it++;
        }
    }
}

void CArcturusContext::UpdateAfterimages()
{
    std::list<CArcturusActor*>::iterator it = m_effects.begin();
    while (it != m_effects.end()) {
        CArcturusActor* actor = (CArcturusActor*)*it;
        if (actor->m_afterimage && actor->m_tick % 5 == 0) {
            if (actor->m_vel.x != 0.0f || actor->m_vel.y != 0.0f || actor->m_vel.z != 0.0f) {
                CBlurActor* blur = new CBlurActor;
                blur->CopyFrom((CArcturusActor*)*it);
                m_effects.push_back(blur);
            }
        }
        int alive = actor->Update();
        if (!alive) {
            delete *it;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *it = NULL;
#endif
            it = m_effects.erase(it);
        } else {
            it++;
        }
    }
}

void CArcturusContext::TickEffects()
{
    std::list<CArcturusActor*>::iterator it = m_effects.begin();
    while (it != m_effects.end()) {
        CArcturusActor* actor = (CArcturusActor*)*it;
        actor->Slot10();
        it++;
    }
}

CMacroActor* CArcturusContext::FindMacroActor(std::string id)
{
    std::list<CMacroActor*>::iterator it = m_macroActors.begin();
    while (it != m_macroActors.end()) {
        CMacroActor* actor = *it;
        if (actor->m_channelId == id)
            return actor;
        it++;
    }
    return NULL;
}

CBattleRecall* CArcturusContext::RandomRecall()
{
    int pick = Rand(m_recalls.size());
    int i = 0;
    for (std::list<CBattleRecall*>::iterator it = m_recalls.begin(); it != m_recalls.end(); it++, i++) {
        if (i == pick)
            return *it;
    }
    return NULL;
}
