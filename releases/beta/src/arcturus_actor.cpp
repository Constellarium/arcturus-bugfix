// arcturus_actor.cpp - CArcturusActor, the base of the sprite actors of the
// field and the battle (00433A40 (trial 00433B50)-trial 00434F30; its Draw is in actor_draw.cpp).
// The later game's version (src/ArcExe/fieldactors.cpp) adds the emotion
// icon, the afterimage and the footsteps; the trial's has only the script
// start, the facing and the effect presets. Distance2d, Distance3d and Walk
// (00433DC0 (trial 00433DB0), 00433DF0 (trial 00433DE0), 00433E30 (trial 00433E20)) are the same bytes as the later game's and
// are shared.

#include "Common.h"
#include "CCaption.h"
#include "BattleActors.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ResPal.h"
#include "Ground.h"
#include "Frame3d.h"
#include "window.h"
#include "PickList.h"
#include <math.h>

IMPLEMENT_FACTORY_NAMED(CArcturusActor, "arcturusactor")    // registrar initializer 00433A40 (trial 00433B50), atexit 00433BC0 (trial 00433CD0)

#define DEG2RAD 0.017453289f      // 00483490; a literal (see BUILD.md)
static const float RAD2DEG = 57.29578f;         // 004836D0

// 00433DB0 (trial 00433DA0)
CArcturusContext* CArcturusActor::GetWorld()
{
    return (CArcturusContext*)g_scene->Get3dContext();
}

// trial 00434010
C3dFrame* CArcturusActor::GetScene()
{
    return g_scene;
}

// 00433BE0 (trial 00433CF0)
CArcturusActor::CArcturusActor()
{
    m_visible = 1;
    m_baseAction = 0;
    m_x88 = 0;
    m_destX = 0;
    m_destZ = 0;
    m_flag74 = 1;
    m_x80 = 1;
}

// 00433C30 (trial 00433D30)
CArcturusActor::~CArcturusActor()
{
}

// 00433D90 (trial 00433D80): face the point (x, z); the picture's front is -z.
void CArcturusActor::FaceTo(float x, float z)
{
    m_rot.y = (float)(atan2((double)(x - m_pos.x), -(double)(z - m_pos.z)) * RAD2DEG);
}

// trial 00433E50
void CArcturusActor::Message(CActor* sender, int msg, int a, int b, int c)
{
    C3dContext* world = g_scene->Get3dContext();    // inline in retail (no call to 00433DB0 (trial 00433DA0))
    switch (msg)
    {
    case 1:
        m_visible = 1;
        break;
    case 2:
        m_visible = 0;
        break;
    case 3:
        m_pos.x = (float)a;
        m_pos.z = (float)b;
        if (c == -1)
        {
            m_groundY = world->GetGroundHeight(&m_pos);
            m_pos.y = m_groundY;
        }
        else
            m_pos.y = (float)c;
        break;
    case 5:
        m_rot.y = (float)a;
        break;
    case 6:
        FaceTo(((C2dActor*)sender)->m_pos.x, ((C2dActor*)sender)->m_pos.z);
        break;
    case 0xB:
        if (m_initLine != -1)
            ((CArcturusFrame*)GetScene())->RunScript(m_initLine, m_name);
        break;
    case 0x17:
        m_flag74 = a;
        break;
    }
}

// 00434770 (trial 00434020): play the sound `name` (from the map's resources). In the
// Beta one free __stdcall function: the battle UI calls it with `push name; call`
// and no `this` (CMenu::OnConfirm 00457CB4); the trial had a CArcturusActor member
// and a free copy in title.cpp (trial 00467900), and the Beta has neither.
// Placeholder name: the later game's PlayWave.
void __stdcall PlayWave(const char* name)
{
    CWave* wave = dynamic_cast<CWave*>(g_scene->GetRes(std::string(name)));
    wave->Play(0);                                  // build fix: the Beta CWave plays through FMOD (Play(0) as 00434770 calls it)
}

// The same body as a CArcturusActor member (see Actor2d.h): retail has one copy.
void CArcturusActor::PlayWave(const char* name)
{
    CWave* wave = dynamic_cast<CWave*>(g_scene->GetRes(std::string(name)));
    wave->Play(0);
}

// And as a CCaption member (see CCaption.h): the battle menu widgets call it so.
void CCaption::PlayWave(const char* name)
{
    CWave* wave = dynamic_cast<CWave*>(g_scene->GetRes(std::string(name)));
    wave->Play(0);
}

// 00433C80: from src/ArcExe fieldactors.cpp; Beta bytes identical (evidence: 00433C80;
// the view and its yaw spelled with this tree's names).
int CArcturusActor::PickDirection(float angle)
{
    int a = (int)(((CArcturusFrame*)g_scene)->Get3dView()->m_cur.yaw - angle);
    while (a < 0)
        a += 360;
    while (a >= 360)
        a -= 360;
    return a / 90;
}

// 00434900 (trial 004341B0): the effect sets of the battle. Each makes one or more battle
// effects (SpawnEffect: table entry, kind, offset from the actor, screen
// offset, flag) at this actor; the ones that are followed by a store set
// the effect's own members. Only the battle actors make effects (the
// base SpawnEffect makes none).
void CArcturusActor::SpawnPreset(int id)
{
    CBattleEffect* e;
    int i;
    switch (id)
    {
    case 0:
        SpawnEffect(0, 6, 0, 0, 0, 0, 0, 0);
        SpawnEffect(0xC, 6, 0, 0, 0, 0, 0, 0);
        break;
    case 1:
        for (i = 0; i < 360; i += 18)
        {
            e = (CBattleEffect*)SpawnEffect(9, 7, 0, 0, 0, 0, 0, 0);
            e->m_angle = i;
        }
        break;
    case 2:
        for (i = 90; i != 0; i--)
            SpawnEffect(10, 9, 0, 0, 0, 0, 0, 0);
        break;
    case 3:
        for (i = 0; i < 360; i += 18)
        {
            e = (CBattleEffect*)SpawnEffect(8, 0xB, 0, 0, 0, 0, 0, 0);
            e->m_angle = i;
            double a = i * (double)DEG2RAD;
            e->m_vel.x = (float)(cos(a) * 0.5);
            e->m_vel.z = (float)(sin(a) * 0.5);
        }
        break;
    case 4:
        e = (CBattleEffect*)SpawnEffect(0x1B, 4, 0, 0, 0, 0, 0, 0);
        e->m_xE8 = 1;
        e->m_xEC = 6;
        break;
    case 5:  SpawnEffect(10, 0xC, 0, 0, 0, 0, 0, 0); break;
    case 6:  SpawnEffect(10, 0xD, 0, 0, 0, 0, 0, 0); break;
    case 7:  SpawnEffect(10, 0xF, 0, 0, 0, 0, 0, 0); break;
    case 8:  SpawnEffect(2, 0, 0, 0, 0, 0, 0, 0); break;
    case 10: SpawnEffect(8, 0x12, 0, 0, 0, 0, 0, 0); break;
    case 0xB: SpawnEffect(10, 0x13, 0, 0, 0, 0, 0, 0); break;
    case 0xC: SpawnEffect(10, 0x14, 0, 0, 0, 0, 0, 0); break;
    case 0xD: SpawnEffect(10, 0x16, 0, 0, 0, 0, 0, 0); break;
    case 0xE: SpawnEffect(10, 0x18, 0, 0, 0, 0, 0, 0); break;
    case 0xF: SpawnEffect(10, 0x1A, 0, 0, 0, 0, 0, 0); break;
    case 0x10: SpawnEffect(10, 0x1C, 0, 0, 0, 0, 0, 0); break;
    case 0x11: SpawnEffect(10, 0x1E, 0, 0, 0, 0, 0, 0); break;
    case 0x12: SpawnEffect(10, 0x1F, 0, 0, 0, 0, 0, 0); break;
    case 0x13: SpawnEffect(10, 0x20, 0, 0, 0, 0, 0, 0); break;
    case 0x14: SpawnEffect(10, 0x21, 0, 0, 0, 0, 0, 0); break;
    case 0x15: SpawnEffect(0x19, 0x22, 0, 0, 0, 0, 0, 0); break;
    case 0x16: SpawnEffect(10, 0x25, 0, 0, 0, 0, 0, 0); break;
    case 0x17: SpawnEffect(9, 0x25, 0, 0, 0, 0, 0, 0); break;
    case 0x18: SpawnEffect(9, 0x26, 0, 0, 0, 0, 0, 0); break;
    case 0x19: SpawnEffect(9, 0x28, 0, 0, 0, 0, 0, 0); break;
    case 0x1A: SpawnEffect(7, 0x2A, 0, 0, 0, 0, 0, 0); break;
    case 0x1B: SpawnEffect(7, 0x2C, 0, 0, 0, 0, 0, 0); break;
    case 0x1C: SpawnEffect(8, 0x2E, 0, 0, 0, 0, 0, 0); break;
    case 0x1D: SpawnEffect(8, 0x2F, 0, 0, 0, 0, 0, 0); break;
    case 0x1E: SpawnEffect(0xE, 0x30, 0, 0, 0, 0, 0, 0); break;
    case 0x1F:
        e = (CBattleEffect*)SpawnEffect(0x1C, 0x33, 0, 0, 0, 0, 0, 0);
        e->m_halfH = 0;
        e->m_halfW = 0;
        break;
    case 0x20:
    {
        // a ring of six flashes round the actor, a sixth of a turn apart
        static const double ring[6] = { 0.0, 1.0471973419189455, 2.094394683837891,
                                        3.141592025756836, 4.188789367675782, 5.235986709594727 };
        SpawnEffect(0x1D, 0x34, 0, 0, 0, 0, 0, 0);
        for (i = 0; i < 6; i++)
        {
            e = (CBattleEffect*)SpawnEffect(0x1D, 0x34, (float)(sin(ring[i]) * 10.0), 0,
                                            (float)(cos(ring[i]) * -10.0), 0, 0, 0);
            e->m_halfW = 0x1C;
            e->m_halfH = 0x1C;
        }
        break;
    }
    case 0x21:
    {
        // grass blades on every land cell round the actor (the ground that is above the water)
        C3dGround* ground = (C3dGround*)g_scene->GetRes(std::string("gnd"));
        int unit = ground->m_unit;
        C3dContext* world = (C3dContext*)g_scene->m_context;    // inline in retail (member read: 379 -> 378 diffs)
        int cellsX = ground->m_width;
        int cellsZ = ground->m_height;
        float waterLevel = world->m_waterLevel;
        int offX = unit / 2 - (int)m_pos.x % unit;
        int offZ = unit / 2 - (int)m_pos.z % unit;
        float reach = (float)(unit * 5);
        int x = (int)((float)offX + m_pos.x - reach);
        while ((float)x <= reach + (float)offX + m_pos.x)
        {
            int z = (int)((float)offZ + m_pos.z - reach);
            while ((float)z <= (float)offZ + m_pos.z + reach)
            {
                if (x < cellsX * unit / 2 && -(cellsX * unit / 2) < x
                    && -(cellsZ * unit / 2) < z && z < cellsZ * unit / 2)
                {
                    CVector p;
                    p.x = (float)x;
                    p.y = 0.0f;
                    p.z = (float)z;
                    if (waterLevel < world->GetGroundHeight(&p))
                    {
                        e = (CBattleEffect*)SpawnEffect(0x1F, 0x35, 0, 0, 0, 0, 0, 0);
                        e->m_pos.x = (float)x;
                        e->m_pos.z = (float)z;
                        e->m_pos.y = waterLevel;
                    }
                }
                z += unit;
            }
            x += unit;
        }
        break;
    }
    case 0x22:
    {
        // a flash where the target was told to stand (its destination), on the ground
        CArcturusActor* target = (CArcturusActor*)m_baseAction;
        e = (CBattleEffect*)SpawnEffect(0x1C, 0x37, 0, 0, 0, 0, 0, 0);
        e->m_halfH = 0;
        e->m_halfW = 0;
        e->m_pos.x = (float)target->m_destX;
        e->m_pos.z = (float)target->m_destZ;
        CVector p;
        p.x = (float)target->m_destX;
        p.y = 0.0f;
        p.z = (float)target->m_destZ;
        e->m_pos.y = GetWorld()->GetGroundHeight(&p) - 10.0f;  // call 00433DB0 (trial 00433DA0) at 00434AFE
        break;
    }
    }
}

// ---- Beta vtable slots 9-13 ------------------------------------------------

// 00435720 (Beta): the base makes a CBattleEffect2 and gives it to the world's
// effect list (+0xE4; CBattleActor's own goes to the battle list). Same body
// as the trial's CBattleActor::SpawnEffect (00442B90).
CActor* CArcturusActor::SpawnEffect(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    CBattleEffect* effect = new CBattleEffect2;
    effect->m_pos = m_pos;
    effect->m_pos.x = dx + effect->m_pos.x;
    effect->m_pos.y = (dy - 10.0f) + effect->m_pos.y;
    effect->m_pos.z = dz + effect->m_pos.z;
    effect->m_anchor = effect->m_pos;
    effect->m_offX = offX;
    effect->m_offY = offY;
    ((CArcturusContext*)g_scene->Get3dContext())->m_effects.push_back(effect);
    effect->m_owner = this;
    effect->m_baseAction = m_baseAction;    // read before flag (retail)
    effect->m_x94 = flag;
    effect->Init(def, kind, 0, 0, 0, 0);
    return effect;
}

// 00435930 (Beta): the base has no nature effects or bullets. The three slots
// have identical bodies; retail keeps one copy.
CActor* CArcturusActor::SpawnNature(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    ErrorBox("oops");
    return 0;
}

CActor* CArcturusActor::SpawnPlayerBullet(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    ErrorBox("oops");
    return 0;
}

CActor* CArcturusActor::SpawnEnemyBullet(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    ErrorBox("oops");
    return 0;
}

// 00435950: from src/ArcExe fieldactors.cpp; Beta bytes identical (evidence: 00435950 ?AddPickRect@CArcturusActor@@UAEXMMMMH@Z game:jewel-sp5-o2:fieldactors.obj exact).
void CArcturusActor::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
    g_pickList.Add((int)x0, (int)x1, (int)y0, (int)y1, 2, this);
}

// ---- Beta movement helpers (written from the Beta bytes) ---------------------------

// 00433E60: the trial's C2dActor::Move for the Beta's actors, with trace output and a
// velocity that a jump (state 5) keeps.
void CArcturusActor::ProcessAccel()
{
    CVector before = m_pos;
    C3dContext* world = g_scene->Get3dContext();

    m_pos.x = m_vel.x + m_pos.x;
    m_pos.z += m_vel.z;

    // (parked: retail copies m_pos into the probe through a pointer register and keeps
    //  only start.y; three spellings tried, see findings)
    CVector probe = m_pos;
    if (m_inAir != 0)
        probe.y -= 0.5f;
    else
        probe.y -= 1.0f;
    CVector start = probe;

    switch (world->TestPoint(probe))
    {
    case 1:
        DebugTrace("ProcessAccel::map\n");
        m_pos = before;
        m_blocked = 1;
        break;
    case 2:
        DebugTrace("ProcessAccel::model\n");
        world->PushOutOfModel(&probe);
        if (world->TestPoint(probe) != 0)
        {
            DebugTrace("ProcessAccel::adjust failed\n");
            m_pos = before;
            m_blocked = 1;
        }
        else
        {
            DebugTrace("ProcessAccel::adjusted\n");
            m_pos.x = probe.x;
            m_pos.y += probe.y - start.y;
            m_pos.z = probe.z;
        }
        break;
    case 3:
        DebugTrace("ProcessAccel::block\n");
        world->SlideOutOfCell(&probe);
        if (world->TestPoint(probe) != 0)
        {
            m_pos = before;
            m_blocked = 1;
        }
        else
        {
            m_pos.x = probe.x;
            m_pos.y += probe.y - start.y;
            m_pos.z = probe.z;
        }
        break;
    }
    if (m_state != 5)
    {
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
    }
}

// 00434040: the ground under the actor; a jump (state 5) falls back and lands in state 0.
void CArcturusActor::ProcessFall()
{
    float ground = g_scene->Get3dContext()->GetGroundHeight(&m_pos);
    m_groundY = ground;
    if (m_state == 5)
    {
        m_pos.y += m_vel.y;
        m_vel.y += 0.3f;
        if (m_vel.y >= 0.0f && m_pos.y > ground)
        {
            m_inAir = 0;
            m_pos.y = ground;
            m_state = 0;
            m_tick = 0;
        }
    }
    else if (m_inAir != 0)
    {
        m_pos.y += m_vel.y;
        m_vel.y += 0.3f;
        if (m_vel.y >= 0.0f && m_pos.y > ground)
        {
            m_inAir = 0;
            m_pos.y = ground;
        }
    }
    else
    {
        if (ground < m_pos.y + 3.0f)
        {
            m_pos.y = ground;
            return;
        }
        m_inAir = 1;
        m_vel.y = 0.3f;
    }
}
