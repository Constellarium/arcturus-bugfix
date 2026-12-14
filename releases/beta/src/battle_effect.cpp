// battle_effect.cpp - CBattleEffect (code 004481E0 (trial 00443A10)-00448270 (trial 00447C00)): the sparks,
// hits and spells of the battle. An effect is one of 34 table entries (the
// textures it plays, in 0048F4B0) moved by one of 58 kinds of motion. The
// actor classes are in battle_actor.cpp.

#include "Common.h"
#include "BattleActors.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "ActRes.h"
#include "ResPal.h"              // build fix: C3dAttr::GetHeight
#include "ResSpr.h"
#include "SprMgr.h"
#include "TextureMgr.h"
#include "Frame3d.h"
#include "window.h"
#include <list>
#include <math.h>
#include <stdlib.h>

#define DEG_TO_RAD 0.017453289f           // 00483490; a literal (see BUILD.md)

// An entry of the table at 0048F4B0 (0x60 bytes): how many textures the effect
// has, its half size on the screen (a negative width or height turns the
// picture over) and the texture files.
struct CEffectDef
{
    int         m_frames;
    int         m_halfW;
    int         m_halfH;
    const char* m_files[21];
};

static const CEffectDef g_effectDefs[34] =
{
    { 21, 164, 164, {
        "core0000.tga", "core0001.tga", "core0002.tga", "core0003.tga", "core0004.tga",
        "core0005.tga", "core0006.tga", "core0007.tga", "core0008.tga", "core0009.tga",
        "core0010.tga", "core0011.tga", "core0012.tga", "core0013.tga", "core0014.tga",
        "core0015.tga", "core0016.tga", "core0017.tga", "core0018.tga", "core0019.tga",
        "core0020.tga",
    } },   // 0
    { 6, 6, 6, {
        "par0.tga", "par1.tga", "par2.tga", "par3.tga", "par4.tga", "par5.tga",
    } },   // 1
    { 6, 128, 128, {
        "dead0001.tga", "dead0002.tga", "dead0003.tga", "dead0004.tga", "dead0005.tga",
        "dead0006.tga",
    } },   // 2
    { 4, 92, -92, {
        "cuta0000.tga", "cuta0001.tga", "cuta0002.tga", "cuta0003.tga",
    } },   // 3
    { 4, -92, -92, {
        "cuta0000.tga", "cuta0001.tga", "cuta0002.tga", "cuta0003.tga",
    } },   // 4
    { 1, 46, 46, {
        "g_particle.tga",
    } },   // 5
    { 1, 6, 6, {
        "g_particle.tga",
    } },   // 6
    { 1, 108, 108, {
        "y_particle_05.tga",
    } },   // 7
    { 1, 64, 64, {
        "m_particle.tga",
    } },   // 8
    { 1, 24, 24, {
        "r_particle.tga",
    } },   // 9
    { 1, 20, 20, {
        "b_particle.tga",
    } },   // 10
    { 1, 64, 64, {
        "w_particle_00.tga",
    } },   // 11
    { 21, 164, 164, {
        "part0000.tga", "part0001.tga", "part0002.tga", "part0003.tga", "part0004.tga",
        "part0005.tga", "part0006.tga", "part0007.tga", "part0008.tga", "part0009.tga",
        "part0010.tga", "part0011.tga", "part0012.tga", "part0013.tga", "part0014.tga",
        "part0015.tga", "part0016.tga", "part0017.tga", "part0018.tga", "part0019.tga",
        "part0020.tga",
    } },   // 12
    { 11, 32, 32, {
        "move0000.tga", "move0001.tga", "move0002.tga", "move0003.tga", "move0004.tga",
        "move0005.tga", "move0006.tga", "move0007.tga", "move0008.tga", "move0009.tga",
        "move0010.tga",
    } },   // 13
    { 1, 8, 8, {
        "particle2.tga",
    } },   // 14
    { 1, 16, 16, {
        "particle2.tga",
    } },   // 15
    { 11, 64, 64, {
        "test01.tga", "test02.tga", "test03.tga", "test04.tga", "test05.tga", "test06.tga",
        "test07.tga", "test08.tga", "test08.tga", "test10.tga", NULL,
    } },   // 16
    { 2, 32, -128, {
        "light0-01.tga", "light0-02.tga",
    } },   // 17
    { 2, 32, -128, {
        "light1-01.tga", "light1-02.tga",
    } },   // 18
    { 2, 32, -128, {
        "light2-01.tga", "light2-02.tga",
    } },   // 19
    { 2, 32, -128, {
        "light3-01.tga", "light3-02.tga",
    } },   // 20
    { 2, 32, -128, {
        "light4-01.tga", "light4-02.tga",
    } },   // 21
    { 2, 32, -128, {
        "light5-01.tga", "light5-02.tga",
    } },   // 22
    { 1, 64, 64, {
        "particle_red.tga",
    } },   // 23
    { 1, 64, 64, {
        "particle_yellow.tga",
    } },   // 24
    { 1, 64, 64, {
        "particle_blue.tga",
    } },   // 25
    { 1, 64, 64, {
        "particle_cerulean.tga",
    } },   // 26
    { 9, 128, -128, {
        "attack01.tga", "attack02.tga", "attack03.tga", "attack04.tga", "attack05.tga",
        "attack06.tga", "attack07.tga", "attack08.tga", "attack09.tga",
    } },   // 27
    { 1, 64, 64, {
        "teleport.tga",
    } },   // 28
    { 1, 64, 64, {
        "dust.tga",
    } },   // 29
    { 6, 128, -256, {
        "w_eff00.tga", "w_eff01.tga", "w_eff02.tga", "w_eff03.tga", "w_eff04.tga", "w_eff05.tga",
    } },   // 30
    { 5, 42, 42, {
        "water_ball00.tga", "water_ball01.tga", "water_ball02.tga", "water_ball03.tga",
        "water_ball04.tga",
    } },   // 31
    { 2, 64, 64, {
        "water_ball_to_fly00.tga", "water_ball_to_fly01.tga",
    } },   // 32
    { 3, 64, 64, {
        "water_fly00.tga", "water_fly01.tga", "water_fly02.tga",
    } },   // 33
};

// The world is CArcturusActor::GetWorld (00433DB0 (trial 00433DA0)) where retail calls it,
// g_scene->m_context read in place elsewhere (no static helper in retail).

CBattleEffect::CBattleEffect()              // 004481E0 (trial 00443A10)
{
    m_xE8 = 0;
    m_xEC = 0;
    m_onScreen = 0;
    m_frame = 0;
    m_tick = 0;
    m_frameTick = 0;
    m_frameDelay = 0;
    m_animDone = 0;
    m_endRule = 0;
    m_state = 0;
    m_color = 0xFFFFFFFF;
    m_rot = 1;
}

// trial 00443A80: take the entry's sizes and set the motion up for the kind: the
// starting speeds (a spark is thrown in a random direction), the frame
// delay, the colour, and where the orbit is centred.
void CBattleEffect::Init(int def, int kind, int u0, int u1, int u2, int u3)
{
    m_def = def;
    m_kind = kind;
    m_frames = g_effectDefs[def].m_frames;
    m_halfW = g_effectDefs[def].m_halfW;
    m_halfH = g_effectDefs[def].m_halfH;
    switch (kind)
    {
    case 0:
        m_frameDelay = 1;
        break;
    case 1:
        m_frameDelay = 2;
        if (rand() % 3 == 0)
        {
            m_vel.x = (float)(rand() % 600 - 300) * 0.01f;
            m_inAir = 1;
            m_vel.y = 0.0f;
            m_vel.z = (float)(rand() % 600 - 300) * 0.01f;
        }
        else
        {
            m_vel.x = (float)(rand() % 0x640 - 800) * 0.01f;
            m_inAir = 1;
            m_vel.y = 0.0f;
            m_vel.z = (float)(rand() % 0x640 - 800) * 0.01f;
        }
        break;
    case 2:
        m_frameDelay = 2;
        m_color = 0xFFFFFFFF;
        break;
    case 4:
        m_endRule = 0;
        m_frameDelay = 2;
        break;
    case 5:
        if (rand() % 3 == 0)
        {
            m_vel.x = (float)(rand() % 900 - 450) * 0.01f;
            m_inAir = 1;
            m_vel.z = (float)(rand() % 900 - 450) * 0.01f;
        }
        else
        {
            m_vel.x = (float)(rand() % 0x640 - 800) * 0.01f;
            m_inAir = 1;
            m_vel.z = (float)(rand() % 0x640 - 800) * 0.01f;
        }
        break;
    case 7:
        m_angle = rand() % 360;
        m_anchor = m_pos;
        m_radius = 12;
        m_x104 = 0;
        break;
    case 8:
        m_frameDelay = 2;
        m_x110 = -2.0f;
        m_vel.y = -2.0f;
        m_vel.x = (float)(rand() % 300 - 150) * 0.01f;
        m_inAir = 1;
        m_vel.z = (float)(rand() % 300 - 150) * 0.01f;
        break;
    case 9:
    case 10:
        m_x110 = -2.0f;
        m_vel.y = -2.0f;
        m_vel.x = (float)(rand() % 300 - 150) * 0.01f;
        m_inAir = 1;
        m_vel.z = (float)(rand() % 300 - 150) * 0.01f;
        break;
    case 0xB:
    {
        int angle = rand() % 360;
        m_x110 = -3.0f;
        m_vel.y = -3.0f;
        m_angle = angle;
        float turn = (float)angle * DEG_TO_RAD;
        m_vel.x = (float)(cos(turn) * 0.5);
        m_vel.z = (float)(sin(turn) * 0.5);
        m_anchor = m_pos;
        m_radius = 3;
        m_x104 = 0;
        m_inAir = 1;
        break;
    }
    case 0xE:
        m_angle = rand() % 360;
        m_anchor = m_pos;
        m_radius = 7;
        m_x104 = 0;
        break;
    case 0x10:
    case 0x11:
        m_angle = rand() % 360;
        m_anchor = m_pos;
        m_radius = 0xE;
        m_x104 = 0;
        break;
    case 0x12:
        m_angle = rand() % 360;
        m_x100 = rand() % 0xB5 - 0x5A;
        m_anchor = m_pos;
        m_anchor.y = m_anchor.y - 5.0f;
        m_radius = 0xE;
        m_x104 = 0;
        break;
    case 0x14: case 0x16: case 0x18: case 0x1A: case 0x1C:
        m_pos.y = m_pos.y + 20.0f;
        break;
    case 0x15: case 0x17: case 0x19: case 0x1B: case 0x1D: case 0x23:
        m_angle = rand() % 360;
        m_anchor = m_pos;
        m_radius = 0;
        m_x104 = 0;
        break;
    case 0x20: case 0x21: case 0x22: case 0x25: case 0x26:
        m_pos.y = m_pos.y + 10.0f;
        break;
    case 0x2A:
        m_pos.y = m_pos.y - 30.0f;
        break;
    case 0x29:
    case 0x2B:
        m_angle = rand() % 360;
        m_anchor = m_pos;
        m_radius = 0;
        m_x104 = 0;
        m_vel.y = 0.0f;
        m_x110 = -3.0f;
        m_inAir = 1;
        rand();
        m_frameDelay = 5;
        m_endRule = 1;
        m_state = rand() % 0x1E + 0x50;
        break;
    case 0x2C:
        m_pos.y = m_pos.y - 25.0f;
        break;
    case 0x2E:
        m_vel.y = -1.5f;
        m_inAir = 1;
        break;
    case 0x30:
        m_frameDelay = 3;
        m_endRule = 1;
        break;
    case 0x31:
        m_angle = rand() % 360;
        m_anchor = m_pos;
        m_radius = 3;
        m_x104 = 0;
        m_endRule = 1;
        break;
    case 0x32:
        m_angle = rand() % 360;
        m_anchor = m_pos;
        m_radius = 0;
        m_x104 = 0;
        m_inAir = 1;
        break;
    case 0x33:
    case 0x37:
        m_color = 0xFFFFFFFF;
        m_radius = 10;
        break;
    case 0x34:
        m_vel.y = -0.2f;
        m_angle = 0;
        m_inAir = 1;
        break;
    case 0x35:
    {
        int r = rand();
        m_inAir = 1;
        m_state = 0;
        m_endRule = 1;
        m_color = 0x99FFFFFF;
        m_vel.y = -3.0f - (float)(r % 100) * 0.01f;
        break;
    }
    case 0x38:
    case 0x39:
        m_color = 0x00FFFFFF;
        break;
    }

    // The kinds that are drawn black (a smoke or a shadow) ...
    switch (m_kind)
    {
    case 0xC: case 0xD: case 0xF: case 0x13: case 0x14: case 0x16: case 0x18: case 0x1A: case 0x1C:
    case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22: case 0x25: case 0x2C: case 0x2F: case 0x30:
        m_color = 0;
        break;
    }
    // ... and the kinds that glow.
    switch (m_kind)
    {
    case 7: case 0xB: case 0xE: case 0x10: case 0x11: case 0x12: case 0x15: case 0x17: case 0x19:
    case 0x1B: case 0x1D: case 0x23: case 0x24: case 0x27: case 0x29: case 0x2D: case 0x31:
        m_x94 = 1;
        break;
    }
    if (m_x94 != 0)
        m_color = 0x0FFFFFFF;
}

// trial 004473D0
void CBattleEffect::Message(CActor* sender, int msg, int a, int b, int c)
{
    switch (msg)
    {
    case 0x2718:
        m_x90 = a;
        return;
    case 0x2719:
        m_xE8 = a;
        m_xEC = b;
        return;
    case 0x271A:
        m_onScreen = 1;
        return;
    case 0x271B:
        m_angle = a;
        return;
    case 0x271C:
        m_x100 = a;
        return;
    case 0x271D:
        m_pos.x = (float)a;
        m_pos.y = (float)b;
        m_pos.z = (float)c;
        return;
    case 0x271E:
        m_anchor.x = (float)a;
        m_anchor.y = (float)b;
        m_anchor.z = (float)c;
        return;
    default:
        CBattleActor::Message(sender, msg, a, b, c);
        return;
    }
}

// trial 004474B0
void CBattleEffect::AdvanceEffectFrame()
{
    if (m_animDone == 0)
    {
        int t = m_frameTick;
        m_frameTick = t + 1;
        if (t >= m_frameDelay)    // retail cmp t,delay / jl
        {
            m_frameTick = 0;
            m_frame++;
            if (m_frame >= m_frames)    // retail cmp frame,frames / jl
            {
                if (m_endRule == 0)
                {
                    m_animDone = 1;
                    m_frame = m_frames - 1;
                    return;
                }
                if (m_endRule == 1)
                    m_frame = 0;
            }
        }
    }
}

// trial 00447520
void CBattleEffect::Drift(float drag)
{
    m_pos.x = m_pos.x + m_vel.x;
    m_pos.z = m_vel.z + m_pos.z;
    // retail compares the velocity first (fld vel / fcomp drag / test ah,0x41)
    if (m_vel.x > drag)
        m_vel.x = m_vel.x - drag;
    else if (m_vel.x < -drag)
        m_vel.x = drag + m_vel.x;
    if (m_vel.z > drag)
    {
        m_vel.z = m_vel.z - drag;
        return;
    }
    if (m_vel.z < -drag)
        m_vel.z = drag + m_vel.z;
}

// trial 004475A0
void CBattleEffect::Fall(float gravity)     // Beta slot 16 (the trial's Bounce)
{
    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
    m_groundY = world->GetGroundHeight(&m_pos);
    if (m_inAir != 0)                   // (retail: je to the landing, the flight falls through)
    {
        m_pos.y = m_pos.y + m_vel.y;
        m_vel.y = gravity * 0.3f + m_vel.y;
        if (m_vel.y >= 0.0f)
        {
            if (world->m_attr->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
                m_inAir = 0;
        }
    }
    else
    {
        float ground = world->GetGroundHeight(&m_pos);
        if (ground < m_pos.y + 3.0f)
        {
            m_pos.y = ground;
            return;
        }
        gravity = gravity * 0.3f;
        m_inAir = 1;
        m_vel.y = gravity;
    }
}

// trial 00444200: the star of a hit (kind 2) that is drawn at the owner's picture is put on the
// side of it that the camera sees the owner from, and turned over on the near side.
void CBattleEffect::TickMenu()
{
    if (m_kind != 2)
        return;
    if (m_onScreen == 0)
        return;
    if (m_owner == NULL)
        return;
    CArcturusView* view = (CArcturusView*)g_scene->m_view;
    int angle = (int)(((CArcturusActor*)m_owner)->m_rot.y - view->m_cur.yaw);
    if (angle >= 360)                   // unsigned divisions below (retail mul)
        angle = angle - (angle / 360U) * 360;
    if (angle < 0)
        angle = angle + ((359 - angle) / 360U) * 360;
    if (angle < 90)
    {
        m_offX = 25;
        m_offY = 0;
    }
    else if (angle < 180)
    {
        m_offX = 30;
        m_offY = -70;
    }
    else if (angle < 270)
    {
        m_offX = -30;
        m_offY = -70;
    }
    else
    {
        m_offX = -25;
        m_offY = 0;
    }
    if (angle < 180)
        m_halfW = -abs(m_halfW);
    else
        m_halfW = abs(m_halfW);
}

// The next four are bodies that several kinds of motion in Update have in
// common (the original has them inline in the 12 KB switch).

// trial 00444320: the motion of an effect, by its kind (the 58 cases of the switch).
// Most kinds either fly the sprite along a path, or are a one-off that makes a
// whole burst of other effects (SpawnEffect) and ends at once. Returning false
// asks the world to delete the effect.
//
// In the cases the numbers are the table entry `m_def` (the sprites the spawned
// effects use), the kind of the effects it makes and the angle they are sent to
// with message 0x271B (they orbit m_anchor, which message 0x271E sets).
bool CBattleEffect::Update()
{
    // a delayed effect waits first
    if (m_x90 > 0)
    {
        m_x90--;
        return true;
    }
    if (m_tick == m_xE8 && m_xEC != 0)
        m_x90 = m_xEC;
    AdvanceEffectFrame();
    TickMenu();
    // a glowing effect brightens over its first 30 ticks
    if (m_x94 != 0 && m_tick < 30)
        m_color += 0x8000000;

    CBattleEffect* e;
    CBattleEffect* e1;
    CBattleEffect* e2;
    CBattleEffect* e3;
    CBattleEffect* e4;
    int a;
    int i;
    switch (m_kind)
    {
    case 0:
        // ten sparks of two kinds, then gone
        if (m_animDone != 0)
        {
            for (i = 10; i != 0; i--)
            {
                SpawnEffect(0xE, 5, 0.0f, 15.0f, 0.0f, 0, 0, 0);
                SpawnEffect(0xF, 5, 0.0f, 15.0f, 0.0f, 0, 0, 0);
            }
            return false;
        }
        break;
    case 1:
        if (m_animDone != 0)
            return false;
        m_pos.x += m_vel.x;
        m_pos.z += m_vel.z;
        break;
    case 2:
    case 6:
        if (m_animDone != 0)
            return false;
        break;
    case 3:
        if (m_tick >= 12)
            return false;
        break;
    case 4:
        // at tick 3 a shower of 30 small sparks, in random directions
        if (m_tick == 3)
        {
            for (i = 30; i != 0; i--)
            {
                e = (CBattleEffect*)SpawnEffect(0x18, 5, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->m_pos.y += 10.0f;
                e->m_halfW = e->m_halfH = rand() % 9 + 8;
                e->m_vel.x = (float)(rand() % 600 - 300) * 0.01f;
                e->m_vel.z = (float)(rand() % 600 - 300) * 0.01f;
                e->m_vel.y = (float)(rand() % 600 - 300) * 0.01f;
            }
        }
        if (m_tick >= 0x30)
            return false;
        if (m_tick > 0x21)
            m_color -= 0xF000000;
        break;
    case 5:
        Drift(1.2f);
        m_pos.y += m_vel.y;
        if (m_tick >= 15)
            return false;
        m_color -= 0xF000000;
        break;
    case 7:
        // spirals up round the anchor, closing in while it climbs
        m_angle += 3;
        m_x104 = (int)((m_anchor.y - m_pos.y) * 0.3);
        m_pos.y -= 0.5f;
        m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.x);
        m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.z);
        if (m_anchor.y - m_pos.y > 30.0f)
            return false;
        break;
    case 8:
        if (m_animDone != 0)
            return false;
        Fall(0.5f);
        m_pos.x = m_pos.x + m_vel.x;
        m_pos.z = m_vel.z + m_pos.z;
        if (m_inAir == 0)
        {
            if (m_x110 < -1.0f)
            {
                m_x110 = m_x110 + 1.0f;
                m_inAir = 1;
            }
            else if (m_x110 > 1.0f)
            {
                m_x110 = m_x110 - 1.0f;
                m_inAir = 1;
            }
            else
                m_x110 = 0.0f;
            m_vel.y = m_x110;
            if (m_vel.x > 0.1f)
                m_vel.x = m_vel.x - 0.1f;
            else if (m_vel.x < -0.1f)
                m_vel.x = m_vel.x + 0.1f;
            else
                m_vel.x = 0.0f;
            if (m_vel.z > 0.1f)
                m_vel.z = m_vel.z - 0.1f;
            else if (m_vel.z < -0.1f)
                m_vel.z = m_vel.z + 0.1f;
            else
                m_vel.z = 0.0f;
        }
        break;
    case 9:
        if (rand() % 0x1E + 0x5A <= m_tick)
        {
            SpawnEffect(0xB, 10, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            SpawnEffect(0xB, 10, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            return false;
        }
        Fall(0.5f);
        m_pos.x = m_pos.x + m_vel.x;
        m_pos.z = m_vel.z + m_pos.z;
        if (m_inAir == 0)
        {
            if (m_x110 < -1.0f)
            {
                m_x110 = m_x110 + 0.5f;
                m_inAir = 1;
            }
            else if (m_x110 > 1.0f)
            {
                m_x110 = m_x110 - 0.5f;
                m_inAir = 1;
            }
            else
                m_x110 = 0.0f;
            m_vel.y = m_x110;
            if (m_vel.x > 0.1f)
                m_vel.x = m_vel.x - 0.1f;
            else if (m_vel.x < -0.1f)
                m_vel.x = m_vel.x + 0.1f;
            else
                m_vel.x = 0.0f;
            if (m_vel.z > 0.1f)
                m_vel.z = m_vel.z - 0.1f;
            else if (m_vel.z < -0.1f)
                m_vel.z = m_vel.z + 0.1f;
            else
                m_vel.z = 0.0f;
        }
        break;
    case 10:
    case 11:
        if (rand() % 0x1E + 0x5A <= m_tick)
            return false;
        Fall(0.5f);
        m_pos.x = m_pos.x + m_vel.x;
        m_pos.z = m_vel.z + m_pos.z;
        if (m_inAir == 0)
        {
            if (m_x110 < -1.0f)
            {
                m_x110 = m_x110 + 0.5f;
                m_inAir = 1;
            }
            else if (m_x110 > 1.0f)
            {
                m_x110 = m_x110 - 0.5f;
                m_inAir = 1;
            }
            else
                m_x110 = 0.0f;
            m_vel.y = m_x110;
            if (m_vel.x > 0.1f)
                m_vel.x = m_vel.x - 0.1f;
            else if (m_vel.x < -0.1f)
                m_vel.x = m_vel.x + 0.1f;
            else
                m_vel.x = 0.0f;
            if (m_vel.z > 0.1f)
                m_vel.z = m_vel.z - 0.1f;
            else if (m_vel.z < -0.1f)
                m_vel.z = m_vel.z + 0.1f;
            else
                m_vel.z = 0.0f;
        }
        break;
    case 0xC:
        // every 6 ticks three effects, a third of a turn apart
        if (m_tick % 6 == 0)
        {
            e1 = (CBattleEffect*)SpawnEffect(m_def, 7, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e2 = (CBattleEffect*)SpawnEffect(m_def, 7, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e3 = (CBattleEffect*)SpawnEffect(m_def, 7, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e1->Message(this, 0x271B, 0, 0, 0);
            e2->Message(this, 0x271B, 0x78, 0, 0);
            e3->Message(this, 0x271B, 0xF0, 0, 0);
        }
        if (m_tick > 0x5A)
            return false;
        break;
    case 0xD:
        // every 12 ticks a ring of six
        if (m_tick % 12 == 0)
        {
            for (a = 0; a < 360; a += 60)
            {
                e = (CBattleEffect*)SpawnEffect(m_def, 0xE, 0.0f, 10.0f, 0.0f, 0, 0, 0);
                e->Message(this, 0x271B, a, 0, 0);
            }
        }
        if (m_tick > 0x78)
            return false;
        break;
    case 0xE:
        // a wave round the anchor that falls
        m_x104 = (int)(sin((m_anchor.y - m_pos.y) * 5.0f * 0.1570796) * 7.0);
        m_pos.y -= 0.15f;
        m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.x);
        m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.z);
        if (m_anchor.y - m_pos.y > 20.0f)
            return false;
        break;
    case 0xF:
        // every 12 ticks two pairs, a half turn apart
        if (m_tick % 12 == 0)
        {
            e1 = (CBattleEffect*)SpawnEffect(m_def, 0x10, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e2 = (CBattleEffect*)SpawnEffect(m_def, 0x10, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e3 = (CBattleEffect*)SpawnEffect(m_def, 0x11, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e4 = (CBattleEffect*)SpawnEffect(m_def, 0x11, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e1->Message(this, 0x271B, 0, 0, 0);
            e2->Message(this, 0x271B, 0xB4, 0, 0);
            e3->Message(this, 0x271B, 0, 0, 0);
            e4->Message(this, 0x271B, 0xB4, 0, 0);
        }
        if (m_tick > 0x5A)
            return false;
        break;
    case 0x10:
        // a circle in the x-y plane round the anchor
        m_x104 = 0;
        m_angle += 3;
        m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.x);
        m_pos.y = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.y + 3.0);
        if (m_tick > 100)
            return false;
        break;
    case 0x11:
        // and one in the y-z plane
        m_x104 = 0;
        m_angle += 3;
        m_pos.z = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.z);
        m_pos.y = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.y + 3.0);
        if (m_tick > 100)
            return false;
        break;
    case 0x12:
        {
            // a ball: it turns about the y axis while it rolls round the x axis
            int roll = m_x100 + 3;
            int turn = m_angle + 1;
            m_angle = turn;
            m_x100 = roll;
            m_x104 = 0;
            float radiusAtRoll = (float)(cos((float)roll * DEG_TO_RAD) * (float)m_radius);
            float turnRad = (float)turn * DEG_TO_RAD;
            m_pos.x = (float)(sin(turnRad) * radiusAtRoll + m_anchor.x);
            m_pos.y = (float)(sin((float)roll * DEG_TO_RAD) * (float)m_radius + m_anchor.y);
            m_pos.z = (float)(cos(turnRad) * radiusAtRoll + m_anchor.z);
            if (m_tick > 0x78)
                return false;
        }
        break;
    case 0x13:
        // every 12 ticks a ring of six, each told to turn in (message 0x271C)
        if (m_tick % 12 == 0)
        {
            for (a = 0; a < 360; a += 60)
            {
                e = (CBattleEffect*)SpawnEffect(m_def, 0x12, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->Message(this, 0x271B, a, 0, 0);
                e->Message(this, 0x271C, 0x5A, 0, 0);
            }
        }
        if (m_tick > 0x5A)
            return false;
        break;
    case 0x14:
        // every 12 ticks a ring of twenty
        if (m_tick % 12 == 0)
        {
            for (a = 0; a < 360; a += 18)
            {
                e = (CBattleEffect*)SpawnEffect(m_def, 0x15, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->Message(0, 0x271B, a, 0, 0);
            }
        }
        if (m_tick > 0x5A)
            return false;
        break;
    case 0x15:
        // spirals up round the anchor like kind 7, closing in faster
        m_angle += 3;
        m_x104 = (int)((m_anchor.y - m_pos.y) * 0.39);
        m_pos.y -= 0.6f;
        m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.x);
        m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.z);
        if (m_anchor.y - m_pos.y > 39.0f)
            return false;
        break;
    case 0x16:
        if (m_tick % 12 == 0)
        {
            for (a = 0; a < 360; a += 18)
            {
                e = (CBattleEffect*)SpawnEffect(m_def, 0x17, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->Message(0, 0x271B, a, 0, 0);
            }
        }
        if (m_tick > 0x5A)
            return false;
        break;
    case 0x17:
        // closes in as the square root of the height left
        m_angle += 3;
        m_x104 = (int)(sqrt(m_anchor.y - m_pos.y) * 2.5);
        m_pos.y -= 0.5f;
        m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.x);
        m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.z);
        if (m_anchor.y - m_pos.y > 39.0f)
            return false;
        break;
    case 0x18:
        if (m_tick % 12 == 0)
        {
            for (a = 0; a < 360; a += 18)
            {
                e = (CBattleEffect*)SpawnEffect(m_def, 0x19, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->Message(0, 0x271B, a, 0, 0);
            }
        }
        if (m_tick > 0x5A)
            return false;
        break;
    case 0x19:
        // the radius swells and shrinks with a parabola of the height
        {
            m_angle += 3;
            float rise = m_anchor.y - m_pos.y;
            m_x104 = (int)(15.0 - (double)((rise - 20.0f) * (rise - 20.0f)) * 0.0375);
            m_pos.y -= 0.5f;
            m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.x);
            m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)(m_radius + m_x104) + m_anchor.z);
            if (m_anchor.y - m_pos.y > 39.0f)
                return false;
        }
        break;
    case 0x1A:
        // a ball of 7 x 20 effects: rings of twenty (every 18 degrees) whose radius follows
        // 15 - 0.0375 y^2, stacked 6 apart; they are placed (0x271D) and anchored (0x271E) in one
        {
            int y;
            for (y = -20; y < 22; y += 6)
            {
                int radius = (int)(15.0 - (double)(y * y) * 0.0375);
                float height = (float)(y + 20);
                for (a = 0; a < 360; a += 18)
                {
                    e = (CBattleEffect*)SpawnEffect(m_def, 0x1B, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    e->Message(0, 0x271B, a, 0, 0);
                    m_x104 = radius;
                    double sine = sin((float)a * DEG_TO_RAD);
                    double cosine = cos((float)a * DEG_TO_RAD);
                    e->Message(0, 0x271D, (int)(cosine * (double)radius + m_pos.x),
                               (int)((m_pos.y - 10.0f) - height), (int)(sine * (double)radius + m_pos.z));
                    e->Message(0, 0x271E, (int)((float)m_x104 * cosine + m_pos.x),
                               (int)((m_pos.y - 10.0f) - height), (int)((float)m_x104 * sine + m_pos.z));
                }
            }
        }
        return false;
    case 0x1B:
        // 90 ticks of shaking round the anchor, then it flies off
        if (m_tick < 0x5A)
        {
            m_pos.y = (float)(rand() % 3) + m_anchor.y - 1.0f;
            m_pos.x = (float)(rand() % 3) + m_anchor.x - 1.0f;
            m_pos.z = (float)(rand() % 3) + m_anchor.z - 1.0f;
        }
        else if (m_tick == 0x5A)
        {
            m_vel.x = (float)(rand() % 0x15 - 10);
            m_vel.y = (float)(rand() % 0x15 - 10);
            m_vel.z = (float)(rand() % 0x15 - 10);
        }
        else
        {
            m_pos.x += m_vel.x;
            m_pos.y += m_vel.y;
            m_pos.z += m_vel.z;
        }
        if (m_tick > 0x78)
            return false;
        break;
    case 0x1C:
        // a dome of rings, wider with the square root of the height
        for (i = 0; i < 0x2A; i += 6)
        {
            int radius = (int)(sqrt((double)i) * 2.5);
            float height = (float)i;
            for (a = 0; a < 360; a += 18)
            {
                e = (CBattleEffect*)SpawnEffect(m_def, 0x1B, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->Message(0, 0x271B, a, 0, 0);
                m_x104 = radius;
                e->m_radius = radius;
                double sine = sin((float)a * DEG_TO_RAD);
                double cosine = cos((float)a * DEG_TO_RAD);
                e->Message(0, 0x271D, (int)((float)m_x104 * cosine + m_pos.x),
                           (int)(m_pos.y - height), (int)((float)m_x104 * sine + m_pos.z));
                e->Message(0, 0x271E, (int)((float)m_x104 * cosine + m_pos.x),
                           (int)(m_pos.y - height), (int)((float)m_x104 * sine + m_pos.z));
            }
        }
        return false;
    case 0x1D:
        // turns slowly round the anchor for 90 ticks, then flies off like kind 0x1B
        if (m_tick < 0x5A)
        {
            m_angle = (int)((double)m_angle + 1.75);
            m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.x);
            m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.z);
        }
        else if (m_tick == 0x5A)
        {
            m_vel.x = (float)(rand() % 0x15 - 10);
            m_vel.y = (float)(rand() % 0x15 - 10);
            m_vel.z = (float)(rand() % 0x15 - 10);
        }
        else
        {
            m_pos.x += m_vel.x;
            m_pos.y += m_vel.y;
            m_pos.z += m_vel.z;
        }
        if (m_tick > 0x6E)
            return false;
        break;
    case 0x1E:
        // a ball of rings like kind 0x1A, of effects of kind 0x1D
        {
            int y;
            for (y = -20; y < 22; y += 6)
            {
                int radius = (int)(15.0 - (double)(y * y) * 0.0375);
                float height = (float)(y + 20);
                for (a = 0; a < 360; a += 18)
                {
                    e = (CBattleEffect*)SpawnEffect(m_def, 0x1D, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    e->Message(0, 0x271B, a, 0, 0);
                    m_x104 = radius;
                    e->m_radius = radius;
                    {
                        float turn = (float)a * DEG_TO_RAD;
                        e->Message(0, 0x271D, (int)((float)radius * cos(turn) + m_pos.x),
                                   (int)(m_pos.y - height), (int)((float)radius * sin(turn) + m_pos.z));
                    }
                }
            }
        }
        return false;
    case 0x1F:
        // a dome of rings of kind 0x1D, wider with the square root of the height
        {
            int y = 0;
            for (i = 0; y < 0x2A; i++, y += 6)
            {
                int radius = (int)(sqrt((double)i * 2.5) * 3.7);
                float height = (float)y;
                for (a = 0; a < 360; a += 18)
                {
                    e = (CBattleEffect*)SpawnEffect(m_def, 0x1D, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    e->Message(0, 0x271B, a, 0, 0);
                    m_x104 = radius;
                    e->m_radius = radius;
                    {
                        float turn = (float)a * DEG_TO_RAD;
                        e->Message(0, 0x271D, (int)((float)radius * cos(turn) + m_pos.x),
                                   (int)(m_pos.y - height), (int)((float)radius * sin(turn) + m_pos.z));
                    }
                }
            }
        }
        return false;
    case 0x20:
        // a spindle of rings (growing, then shrinking) of kind 0x1D
        {
            int up = 0;
            int y = 0;
            for (i = 8; i > -1; i--, up++, y += 6)
            {
                int radius = (int)((double)(i > 3 ? up : i) * 4.5);
                float height = (float)y;
                for (a = 0; a < 360; a += 18)
                {
                    e = (CBattleEffect*)SpawnEffect(m_def, 0x1D, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    e->Message(0, 0x271B, a, 0, 0);
                    m_x104 = radius;
                    e->m_radius = radius;
                    {
                        float turn = (float)a * DEG_TO_RAD;
                        e->Message(0, 0x271D, (int)((float)radius * cos(turn) + m_pos.x),
                                   (int)(m_pos.y - height), (int)((float)radius * sin(turn) + m_pos.z));
                    }
                }
            }
        }
        return false;
    case 0x21:
        // a circle of 20, 15 across, standing in the x-y plane at the actor
        for (a = 0; a < 360; a += 18)
        {
            e = (CBattleEffect*)SpawnEffect(m_def, 0x1D, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            double edgeX = cos((float)a * DEG_TO_RAD) * 15.0;
            e->Message(0, 0x271D, (int)(m_pos.x + edgeX),
                       (int)(sin((float)a * DEG_TO_RAD) * 15.0 + m_pos.y), (int)m_pos.z);
            e->Message(0, 0x271B, 0, 0, 0);
            e->m_radius = (int)edgeX;
        }
        return false;
    case 0x22:
        // two single effects (above and 36 below), then rings of rough radius
        e = (CBattleEffect*)SpawnEffect(m_def, 0x23, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        e->Message(0, 0x271B, 0, 0, 0);
        m_x104 = (int)(cos(-1.570796) * 10.0);
        e->m_radius = m_x104;
        {
            double sine0 = sin(0.0);
            double cosine0 = cos(0.0);
            e->Message(0, 0x271D, (int)((float)m_x104 * cosine0 + m_pos.x), (int)m_pos.y,
                       (int)((float)m_x104 * sine0 + m_pos.z));
            e = (CBattleEffect*)SpawnEffect(m_def, 0x23, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e->Message(0, 0x271B, 0, 0, 0);
            m_x104 = (int)(cos(1.570796) * 10.0);
            e->m_radius = m_x104;
            e->Message(0, 0x271D, (int)((float)m_x104 * cosine0 + m_pos.x), (int)(m_pos.y - 36.0f),
                       (int)((float)m_x104 * sine0 + m_pos.z));
        }
        {
            int ring = 1;
            int y;
            for (y = 4; y < 0x18; y += 4, ring++)
            {
                double edge = cos((double)(ring - 3) * 0.5235986666666667) * 10.0;
                float height = (float)y;
                for (a = 0; a < 360; a += 0x18)
                {
                    e = (CBattleEffect*)SpawnEffect(m_def, 0x23, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    e->Message(0, 0x271B, a + rand() % 3 - 1, 0, 0);
                    int radius = (int)((double)(rand() % 3) + edge - 1.0);
                    m_x104 = radius;
                    e->m_radius = radius;
                    {
                        float turn = (float)a * DEG_TO_RAD;
                        e->Message(0, 0x271D, (int)((float)radius * cos(turn) + m_pos.x),
                                   (int)(m_pos.y - height), (int)((float)radius * sin(turn) + m_pos.z));
                    }
                }
            }
        }
        return false;
    case 0x23:
        // swirls round the anchor for 10 ticks, then draws in to it, fading
        // and shrinking
        i = m_tick;
        if (i < 10)
        {
            m_angle = (int)((double)m_angle + 1.25);
            m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.x);
            m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.z);
        }
        else if (i < 0x46)
        {
            m_angle = (int)((double)m_angle + 1.25);
            m_pos.x = (float)((m_pos.x - m_anchor.x) * 0.95 + m_anchor.x);
            m_pos.y = (float)((m_pos.y - m_anchor.y) * 0.95 + m_anchor.y);
            m_pos.z = (float)((m_pos.z - m_anchor.z) * 0.95 + m_anchor.z);
        }
        if (i > 10)
            m_color += 0x4000000;
        m_halfW--;
        m_halfH--;
        if (i > 0x46)
            return false;
        break;
    case 0x24:
        m_pos.y -= 0.1f;
        if (m_tick > 30)
            m_color -= 0x8000000;
        if (m_tick > 0x3C)
            return false;
        break;
    case 0x25:
        // like kind 0x22 for effects of kind 0x24, with whole rings
        e = (CBattleEffect*)SpawnEffect(m_def, 0x24, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        e->Message(0, 0x271B, 0, 0, 0);
        m_x104 = (int)(cos(-1.570796) * 10.0);
        e->m_radius = m_x104;
        {
            double sine0 = sin(0.0);
            double cosine0 = cos(0.0);
            e->Message(0, 0x271D, (int)((float)m_x104 * cosine0 + m_pos.x), (int)m_pos.y,
                       (int)((float)m_x104 * sine0 + m_pos.z));
            e = (CBattleEffect*)SpawnEffect(m_def, 0x24, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e->Message(0, 0x271B, 0, 0, 0);
            m_x104 = (int)(cos(1.570796) * 10.0);
            e->m_radius = m_x104;
            e->Message(0, 0x271D, (int)((float)m_x104 * cosine0 + m_pos.x), (int)(m_pos.y - 24.0f),
                       (int)((float)m_x104 * sine0 + m_pos.z));
        }
        {
            int ring = 1;
            int y;
            for (y = 4; y < 0x18; y += 4, ring++)
            {
                int radius = (int)(cos((double)(ring - 3) * 0.5235986666666667) * 10.0);
                float height = (float)y;
                for (a = 0; a < 360; a += 0x18)
                {
                    e = (CBattleEffect*)SpawnEffect(m_def, 0x24, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    e->Message(0, 0x271B, a, 0, 0);
                    m_x104 = radius;
                    e->m_radius = radius;
                    {
                        float turn = (float)a * DEG_TO_RAD;
                        e->Message(0, 0x271D, (int)((float)radius * cos(turn) + m_pos.x),
                                   (int)(m_pos.y - height), (int)((float)radius * sin(turn) + m_pos.z));
                    }
                }
            }
        }
        return false;
    case 0x26:
        // like kind 0x25 for effects of kind 0x27, which also take an anchor
        e = (CBattleEffect*)SpawnEffect(m_def, 0x27, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        e->Message(0, 0x271B, 0, 0, 0);
        m_x104 = (int)(cos(-1.570796) * 10.0);
        e->m_radius = m_x104;
        {
            double sine0 = sin(0.0);
            double cosine0 = cos(0.0);
            e->Message(0, 0x271D, (int)((float)m_x104 * cosine0 + m_pos.x), (int)m_pos.y,
                       (int)((float)m_x104 * sine0 + m_pos.z));
            e->Message(0, 0x271E, (int)((float)m_x104 * cosine0 + m_pos.x), (int)m_pos.y,
                       (int)((float)m_x104 * sine0 + m_pos.z));
            e = (CBattleEffect*)SpawnEffect(m_def, 0x27, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e->Message(0, 0x271B, 0, 0, 0);
            m_x104 = (int)(cos(1.570796) * 10.0);
            e->m_radius = m_x104;
            e->Message(0, 0x271D, (int)((float)m_x104 * cosine0 + m_pos.x), (int)(m_pos.y - 24.0f),
                       (int)((float)m_x104 * sine0 + m_pos.z));
            e->Message(0, 0x271E, (int)((float)m_x104 * cosine0 + m_pos.x), (int)(m_pos.y - 24.0f),
                       (int)((float)m_x104 * sine0 + m_pos.z));
        }
        {
            int ring = 1;
            int y;
            for (y = 4; y < 0x18; y += 4, ring++)
            {
                int radius = (int)(cos((double)(ring - 3) * 0.5235986666666667) * 10.0);
                float height = (float)y;
                for (a = 0; a < 360; a += 0x18)
                {
                    e = (CBattleEffect*)SpawnEffect(m_def, 0x27, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    e->Message(0, 0x271B, a, 0, 0);
                    m_x104 = radius;
                    e->m_radius = radius;
                    {
                        float turn = (float)a * DEG_TO_RAD;
                        e->Message(0, 0x271D, (int)((float)radius * cos(turn) + m_pos.x),
                                   (int)(m_pos.y - height), (int)((float)radius * sin(turn) + m_pos.z));
                    }
                    e->Message(0, 0x271E, (int)((float)m_x104 * cos((float)a * DEG_TO_RAD) + m_pos.x),
                               (int)(m_pos.y - height), (int)((float)m_x104 * sin((float)a * DEG_TO_RAD) + m_pos.z));
                }
            }
        }
        return false;
    case 0x27:
        // draws in to the anchor, spiralling, fading after 30 ticks
        m_pos.y -= 0.1f;
        {
            double rad = sqrt(m_anchor.y - m_pos.y) * 2.0 + (double)m_radius;
            m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * rad + m_anchor.x);
            m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * rad + m_anchor.z);
        }
        if (m_tick > 30)
            m_color -= 0x8000000;
        if (m_tick > 0x3C)
            return false;
        break;
    case 0x28:
        // a ring of ten round the target's head
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            m_pos.y = target->m_pos.y - 35.0f;
            for (a = 0; a < 360; a += 36)
            {
                e = (CBattleEffect*)SpawnEffect(m_def, 0x29, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->m_angle = a;
                m_x104 = 9;
                e->m_radius = 9;
                float turn = (float)a * DEG_TO_RAD;
                e->m_pos.x = (float)(cos(turn) * (double)m_x104 + m_pos.x);
                e->m_pos.y = m_pos.y;
                e->m_pos.z = (float)(sin(turn) * (double)m_x104 + m_pos.z);
            }
        }
        return false;
    case 0x29:
        // circles the target until the state the spell set, then drops on it and hits
        // every foe within 20
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            if (m_tick < m_state)
            {
                m_angle = (int)((double)m_angle + 1.75);
                m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)m_radius + target->m_pos.x);
                m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)m_radius + target->m_pos.z);
            }
            else if (m_tick > m_state)
            {
                Fall(0.5f);
                target = (CArcturusActor*)m_baseAction;
                if (target->m_pos.y < m_pos.y || m_inAir == 0)
                {
                    {
                        CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
                        std::list<CActor*>::iterator it;
                        SpawnPreset(8);
                        for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
                        {
                            CArcturusActor* foe = (CArcturusActor*)*it;
                            if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 20.0f)
                            {
                                foe->Message(this, 0x2715, 3, 0, 0);
                                PlayWave("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // (physical damage 1)
                            }
                        }
                    }
                    return false;
                }
            }
        }
        if (m_tick > 0xE6)
            return false;
        break;
    case 0x2A:
        // follows the target; every 40 ticks a puff above it
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            m_pos.x = target->m_pos.x;
            m_pos.z = target->m_pos.z;
            if (m_tick % 0x28 == 0x27)
            {
                e = (CBattleEffect*)SpawnEffect(8, 0x2B, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->m_pos.y += 10.0f;
            }
        }
        if (m_tick > 0xFA)
            return false;
        break;
    case 0x2B:
        // follows the target and falls on it
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            m_pos.x = target->m_pos.x;
            m_pos.z = target->m_pos.z;
            Fall(0.5f);
            target = (CArcturusActor*)m_baseAction;
            if (target->m_pos.y < m_pos.y || m_inAir == 0)
            {
                {
                    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
                    std::list<CActor*>::iterator it;
                    SpawnPreset(8);
                    for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
                    {
                        CArcturusActor* foe = (CArcturusActor*)*it;
                        if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 20.0f)
                        {
                            foe->Message(this, 0x2715, 3, 0, 0);
                            PlayWave("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // (physical damage 1)
                        }
                    }
                }
                return false;
            }
        }
        if (m_tick > 0xE6)
            return false;
        break;
    case 0x2C:
        // follows the target, 30 above; puffs at ticks 9 and 19 and every tenth after
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            m_pos.x = target->m_pos.x;
            m_pos.y = target->m_pos.y - 30.0f;
            m_pos.z = target->m_pos.z;
            if (m_tick % 10 == 9)
            {
                e = (CBattleEffect*)SpawnEffect(8, 0x2D, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                e->m_pos.y += 10.0f;
                if (m_tick == 9)
                {
                    e->m_pos.x -= 4.0f;
                    e->m_pos.z += 5.0f;
                }
                if (m_tick == 0x13)
                {
                    e->m_pos.x += 2.0f;
                    e->m_pos.z += 7.0f;
                }
            }
        }
        if (m_tick > 0x23)
            return false;
        break;
    case 0x2D:
        // follows the target; after 25 ticks it falls on it and hits (power 3)
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            if (m_tick > 0x19)
            {
                Fall(0.5f);
                target = (CArcturusActor*)m_baseAction;
                if (target->m_pos.y < m_pos.y || m_inAir == 0)
                {
                    {
                        CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
                        std::list<CActor*>::iterator it;
                        SpawnPreset(8);
                        for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
                        {
                            CArcturusActor* foe = (CArcturusActor*)*it;
                            if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 20.0f)
                            {
                                foe->Message(this, 0x2715, 3, 0, 0);
                                PlayWave("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // (physical damage 1)
                            }
                        }
                    }
                    return false;
                }
            }
        }
        if (m_tick > 0xE6)
            return false;
        break;
    case 0x2E:
        // drifts to the target (a twentieth of the way a tick) and hits (power 1) when it comes down
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            Fall(0.2f);
            target = (CArcturusActor*)m_baseAction;
            m_pos.x = (float)((target->m_pos.x - m_pos.x) * 0.05 + m_pos.x);
            m_pos.z = (float)((target->m_pos.z - m_pos.z) * 0.05 + m_pos.z);
            if (m_vel.y > 0.0f && (target->m_pos.y < m_pos.y || m_inAir == 0))
            {
                {
                    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
                    std::list<CActor*>::iterator it;
                    SpawnPreset(8);
                    for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
                    {
                        CArcturusActor* foe = (CArcturusActor*)*it;
                        if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 20.0f)
                        {
                            foe->Message(this, 0x2715, 1, 0, 0);
                            PlayWave("\xb9\xb0\xb8\xae\xb5\xa5\xb9\xcc\xc1\xf6" "1.wav");    // (physical damage 1)
                        }
                    }
                }
                return false;
            }
        }
        if (m_tick > 0xE6)
            return false;
        break;
    case 0x2F:
        // hangs 20 above the target, making a puff every 30 ticks
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            m_pos.y = target->m_pos.y - 20.0f;
            if (m_tick % 0x1E == 0x1D)
                SpawnEffect(m_def, 0x2E, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        }
        if (m_tick > 0xA0)
            return false;
        break;
    case 0x30:
        // the healing spell: a ring of six lights every 10 ticks, sparkles falling
        // round the target every 20, a sound and a message to the target at the
        // start; it ends after 120 ticks
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            if (target == 0)
                return false;
            if (target->m_state == 0x271B)
                return false;
            m_pos.x = target->m_pos.x;
            m_pos.z = target->m_pos.z;
            if (m_tick % 10 == 9)
            {
                int turnDeg = 0;
                int n = 0;
                for (a = 0; a < 180; a += 30)
                {
                    e = (CBattleEffect*)target->SpawnEffect(0x11 + n, 0x31, 0.0f, 10.0f, 0.0f, 0, 0, 0);
                    e->m_angle = a;
                    m_x104 = 5;
                    e->m_radius = 5;
                    float turn = (float)turnDeg * DEG_TO_RAD;
                    e->m_pos.x = (float)(cos(turn) * (double)m_x104 + m_pos.x);
                    e->m_pos.y = m_pos.y - 5.0f;
                    e->m_pos.z = (float)(sin(turn) * (double)m_x104 + m_pos.z);
                    e->m_anchor.x = m_pos.x;
                    e->m_anchor.y = m_pos.y - 5.0f;
                    e->m_anchor.z = m_pos.z;
                    turnDeg += 45;
                    n++;
                }
            }
            if (m_tick % 20 == 3 && m_tick > 30)
            {
                for (a = 0; a < 360; a += 36)
                {
                    e = (CBattleEffect*)target->SpawnEffect(0xE + rand() % 2, 0x32, 0.0f, 60.0f, 0.0f, 0, 0, 0);
                    e->m_angle = a;
                    m_x104 = 3;
                    e->m_radius = 3;
                    e->m_pos.x = (float)(cos((float)e->m_angle * DEG_TO_RAD) * (double)m_x104 + m_pos.x);
                    e->m_pos.y = (float)(rand() % 3) + m_pos.y - 10.0f;
                    e->m_pos.z = (float)(sin((float)e->m_angle * DEG_TO_RAD) * (double)m_x104 + m_pos.z);
                    e->m_vel.x = (float)(cos((float)e->m_angle * DEG_TO_RAD) / (double)(rand() % 5 + 0x17));
                    e->m_vel.y = -0.25f;
                    e->m_vel.z = (float)(sin((float)e->m_angle * DEG_TO_RAD) / (double)(rand() % 5 + 0x17));
                }
            }
            if (m_tick == 0)
            {
                target->Message(this, 0x272D, 0, 0, 0);
                target->Message(this, 0x272E, 1, 0, 0);
                // 회복마법.wav
                PlayWave("\xc8\xb8\xba\xb9\xb8\xb6\xb9\xfd.wav");
            }
            if (m_tick % 3 == 0)
                target->Message(this, 0x272B, 1, 0, 0);
            if (m_tick % 30 == 0)
            {
                CArcturusContext* world = GetWorld();   // call 00433DB0 (trial 00433DA0)
                std::list<CActor*>::iterator it;
                for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
                {
                    CArcturusActor* foe = (CArcturusActor*)*it;
                    if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 40.0f)
                        foe->Message(this, 0x2715, 0, 0, 0);
                }
            }
            if (m_tick > 0x78)
            {
                target->Message(this, 0x272E, 0, 0, 0);
                return false;
            }
        }
        break;
    case 0x31:
        // one of the six lights: turns back round the anchor; fades out in the end
        {
            m_angle -= 3;
            DWORD color = m_color;
            m_pos.x = (float)(cos((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.x);
            m_pos.z = (float)(sin((float)m_angle * DEG_TO_RAD) * (float)m_radius + m_anchor.z);
            if (color < 0x9FFFFFF)
                return false;
            if (m_tick > 0x69)
            {
                m_color = color - 0x8000000;
                m_tick++;
                return true;
            }
        }
        break;
    case 0x32:
        // a sparkle of the healing spell: drifts, and dims once it is falling
        Fall(0.013f);
        m_pos.x = m_vel.x + m_pos.x;
        m_pos.z = m_vel.z + m_pos.z;
        if (m_vel.y > -0.2)
            m_color -= 0x3000000;
        if (m_color < 0x4FFFFFF)
            return false;
        break;
    case 0x33:
        // the big healing glow over the target: swells, shoots sparks round
        // itself, then shrinks and fades
        m_rot += 3;
        if (m_rot >= 360)
            m_rot -= 360;
        if (m_state == 0)
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            m_pos.x = target->m_pos.x;
            m_pos.y = target->m_pos.y - 10.0f;
            m_pos.z = target->m_pos.z;
            if (m_tick % 2 == 0)
            {
                m_halfW++;
                m_halfH++;
            }
            if (m_tick == 0)
            {
                target->Message(this, 0x272D, 0, 0, 0);
                target->Message(this, 0x272E, 1, 0, 0);
            }
            if (m_halfW == 0x50)
            {
                target->Message(0, 0x2723, 0, 0, 0);
                m_state = 1;
            }
            for (i = 2; i != 0; i--)
            {
                e = (CBattleEffect*)target->SpawnEffect(0x18, 0x38, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                float yaw = (float)(rand() % 360);
                float pitch = (float)(rand() % 181 - 90);
                double dist = (float)(rand() % 50) * 0.01f + 13.0f;
                pitch = pitch * DEG_TO_RAD;
                yaw = yaw * DEG_TO_RAD;
                e->m_pos.x = (float)(dist * cos(pitch) * sin(yaw) + e->m_anchor.x);
                e->m_pos.y = (float)(dist * sin(pitch) + e->m_anchor.y);
                e->m_pos.z = (float)(dist * cos(pitch) * cos(yaw) + e->m_anchor.z);
                e->m_halfW = rand() % 9 + 8;
                e->m_halfH = e->m_halfW;
            }
            m_tick++;
            return true;
        }
        if (m_tick % 3 == 0)
        {
            m_halfW -= 2;
            m_halfH -= 2;
        }
        m_color -= 0x2000000;
        if (m_halfW < 1 || m_color < 0x2000000)
        {
            ((CArcturusActor*)m_baseAction)->Message(this, 0x272E, 0, 0, 0);
            return false;
        }
        break;
    case 0x34:
        // the glow of the healing spell's end: grows by a jittering amount,
        // fading, and calls (message 0x272C) the foes near it every 30 ticks
        if (m_color < 0x2FFFFFF)
            return false;
        m_color -= 0x1000000;
        if (m_tick % 2 == 0)
        {
            m_halfW += 2 - rand() % 2;
            m_halfH += 2 - rand() % 2;
        }
        if (m_tick % 30 == 0)
        {
            CArcturusContext* world = GetWorld();   // call 00433DB0 (trial 00433DA0)
            std::list<CActor*>::iterator it;
            for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
            {
                CArcturusActor* foe = (CArcturusActor*)*it;
                if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 25.0f)
                    foe->Message(this, 0x272C, 0, 0, 0);
            }
        }
        break;
    case 0x35:
        // a water drop: it falls (state 0), splashes about (1) and then flies
        // to the target (2); a third of the ticks leave a sparkle behind
        if (rand() % 3 == 0)
        {
            e = (CBattleEffect*)SpawnEffect(0x1F, 0x3A, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            e->m_halfW = rand() % 5 + 7;
            e->m_halfH = e->m_halfW;
            e->m_pos.x = (float)(rand() % 10 - 5) + e->m_pos.x;
            e->m_pos.y = (float)(rand() % 10 + 5) + e->m_pos.y;
            e->m_pos.z = (float)(rand() % 10 - 5) + e->m_pos.z;
        }
        switch (m_state)
        {
        case 0:
            if (((CArcturusActor*)m_baseAction)->m_pos.y - 15.0f > m_pos.y)
                m_state = 1;
            Fall(0.2f);
            m_rot = 0x87;
            m_tick++;
            return true;
        case 1:
            a = rand() % 20;
            if (a == 0 || a == 1)
                m_state = 2;
            // 물소리2.wav
            PlayWave("\xb9\xb0\xbc\xd2\xb8\xae" "2.wav");
            m_tick++;
            return true;
        case 2:
            {
                CArcturusActor* target;
                Fall(0.2f);
                target = (CArcturusActor*)m_baseAction;
                FaceTo(target->m_pos.x, target->m_pos.z);
                target = (CArcturusActor*)m_baseAction;
                m_pos.x = (float)((target->m_pos.x - m_pos.x) * 0.05 + m_pos.x);
                m_pos.z = (float)((target->m_pos.z - m_pos.z) * 0.05 + m_pos.z);
                if ((Distance2d(target->m_pos.x, target->m_pos.z) < 10.0f
                        && ((CArcturusActor*)m_baseAction)->m_pos.y - 3.4f < m_pos.y)
                    || m_inAir == 0)
                {
                    CArcturusContext* world = GetWorld();   // call 00433DB0 (trial 00433DA0)
                    std::list<CActor*>::iterator it;
                    for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
                    {
                        CArcturusActor* foe = (CArcturusActor*)*it;
                        if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 20.0f)
                        {
                            foe->Message(this, 0x2715, 1, 0, 0);
                            // 물소리3.wav
                            PlayWave("\xb9\xb0\xbc\xd2\xb8\xae" "3.wav");
                            SpawnPreset(8);
                        }
                    }
                    return false;
                }
            }
            break;
        }
        break;
    case 0x36:
        // fades by a step every 5 ticks; calls (message 0x2715, power 1) the
        // foes within 40 of it every 30 ticks
        {
            DWORD color = m_color;
            if (color < 0x2FFFFFF)
                return false;
            if (m_tick % 5 == 0)
                m_color = color - 0x1000000;
            if (m_tick % 30 == 0)
            {
                CArcturusContext* world = GetWorld();   // call 00433DB0 (trial 00433DA0)
                std::list<CActor*>::iterator it;
                for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)
                {
                    CArcturusActor* foe = (CArcturusActor*)*it;
                    if (Distance2d(foe->m_pos.x, foe->m_pos.z) < 40.0f)
                        foe->Message(this, 0x2715, 1, 0, 0);
                }
            }
        }
        break;
    case 0x37:
        // the same glow as 0x33 but turning the other way: it swells making
        // orbiting sparks (kind 0x39) round its own place, then follows the target
        // while it shrinks
        m_rot -= 3;
        if (m_rot < 0)
            m_rot += 360;
        if (m_state == 0)
        {
            if (m_tick % 2 == 0)
            {
                m_halfW++;
                m_halfH++;
            }
            if (m_halfW == 0x50)
                m_state = 1;
            for (i = 2; i != 0; i--)
            {
                e = (CBattleEffect*)SpawnEffect(0x18, 0x39, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                float yaw = (float)(rand() % 360);
                float pitch = (float)(rand() % 181 - 90);
                double dist = (float)(rand() % 50) * 0.01f + 6.0f;
                float high = e->m_pos.y + 10.0f;
                e->m_pos.y = high;
                pitch = pitch * DEG_TO_RAD;
                yaw = yaw * DEG_TO_RAD;
                e->m_anchor.x = (float)(dist * cos(pitch) * sin(yaw) + e->m_pos.x);
                e->m_anchor.y = (float)(dist * sin(pitch) + high);
                e->m_anchor.z = (float)(dist * cos(pitch) * cos(yaw) + e->m_pos.z);
                e->m_halfW = rand() % 9 + 8;
                e->m_halfH = e->m_halfW;
            }
            m_tick++;
            return true;
        }
        {
            CArcturusActor* target = (CArcturusActor*)m_baseAction;
            m_pos.x = target->m_pos.x;
            m_pos.y = target->m_pos.y - 10.0f;
            m_pos.z = target->m_pos.z;
        }
        if (m_tick % 3 == 0)
        {
            m_halfW -= 2;
            m_halfH -= 2;
        }
        m_color -= 0x2000000;
        if (m_halfW < 1 || m_color < 0x2000000)
            return false;
        break;
    case 0x38:
        // flies from where it was made to its anchor: it is given a speed
        // of an eightieth of the way a tick, fades in (state 1) and then out (2)
        switch (m_state)
        {
        case 0:
            m_state = 1;
            m_tick++;
            m_vel.x = (m_anchor.x - m_pos.x) * 0.0125f;
            m_vel.y = (m_anchor.y - m_pos.y) * 0.0125f;
            m_vel.z = (m_anchor.z - m_pos.z) * 0.0125f;
            return true;
        case 1:
            m_color += 0x9000000;
            if (m_color > 0xF0FFFFFE)
                m_state = 2;
            m_pos.x = m_vel.x + m_pos.x;
            m_pos.y = m_vel.y + m_pos.y;
            m_pos.z = m_vel.z + m_pos.z;
            break;
        case 2:
            m_color -= 0x4000000;
            m_pos.x = m_pos.x + m_vel.x;
            m_pos.y = m_vel.y + m_pos.y;
            m_pos.z = m_vel.z + m_pos.z;
            if (m_color < 0x4FFFFFF)
                return false;
            if (abs((int)(m_anchor.x - m_pos.x)) < abs((int)(m_vel.x + m_vel.x)))
                return false;
            break;
        }
        break;
    case 0x39:
        // flies to its anchor at a fiftieth of the way a tick, fading out
        switch (m_state)
        {
        case 0:
            m_state = 1;
            m_color = 0xFFFFFFFF;
            m_tick++;
            m_vel.x = (m_anchor.x - m_pos.x) * 0.02f;
            m_vel.y = (m_anchor.y - m_pos.y) * 0.02f;
            m_vel.z = (m_anchor.z - m_pos.z) * 0.02f;
            return true;
        case 1:
            m_color -= 0x2000000;
            m_pos.x = m_pos.x + m_vel.x;
            m_pos.y = m_vel.y + m_pos.y;
            m_pos.z = m_vel.z + m_pos.z;
            if (m_color < 0x2FFFFFF)
                return false;
            if (abs((int)(m_anchor.x - m_pos.x)) < abs((int)(m_vel.x + m_vel.x)))
                return false;
            break;
        }
        break;
    case 0x3A:
        m_color -= 0x8000000;
        if (m_color < 0x8FFFFFF)
            return false;
        break;
    }
    m_tick++;
    return true;
}

// trial 00447650: queue a turned rectangle with the effect's texture for this frame, and a
// dark copy of it (a third of the colour) flat on the ground under it.
void CBattleEffect::Draw(CRC* rc, const CMatrix* view)
{
    if (m_visible == 0)
        return;
    CVector at;
    at.Transform(m_pos, *view);
    if (at.z < 1.0f)
        at.z = 1.0f;
    float rhw = 1.0f / (at.z - 2.0f);
    float scale = rhw * rc->m_scaleX * (1.0f / 7.0f);
    float x, y;
    if (m_onScreen == 0)
    {
        x = at.x * rc->m_scaleX * rhw + (float)rc->m_projX;
        y = at.y * rc->m_scaleY * rhw + (float)rc->m_projY;
    }
    else
    {
        // drawn where the owner's picture is, plus the offset
        x = (float)(((CArcturusActor*)m_owner)->m_x68 + m_offX);
        y = (float)(((CArcturusActor*)m_owner)->m_x6C + m_offY);
    }
    CQueuedRotQuad quad;
    float halfW = (float)m_halfW * scale;
    float halfH = (float)m_halfH * scale;
    quad.top = y - halfH;
    quad.left = x - halfW;
    quad.bottom = halfH + y;
    quad.right = halfW + x;
    quad.rhw = rhw;
    quad.angle = m_rot;
    quad.color = m_color;
    quad.texture = g_textures.Get(g_effectDefs[m_def].m_files[m_frame]);
    rc->m_rotQuads.push_back(quad);

    // The shadow, on the ground half a unit under the point.
    CVector under(m_pos.x, m_groundY - 0.5f, m_pos.z);
    CVector ground;
    ground.Transform(under, *view);
    if (ground.z < 1.0f)
        ground.z = 1.0f;
    float groundRhw = 1.0f / (ground.z - 2.0f);
    float groundX = ground.x * rc->m_scaleX * groundRhw + (float)rc->m_projX;
    float groundY = ground.y * rc->m_scaleY * groundRhw + (float)rc->m_projY;
    float groundScale = groundRhw * rc->m_scaleX * (1.0f / 7.0f);
    CQueuedRotQuad shadow;
    float shadowW = (float)m_halfW * groundScale;
    float shadowH = groundScale * (float)m_halfH * 0.5f;
    shadow.top = groundY - shadowH;
    shadow.left = groundX - shadowW;
    shadow.bottom = shadowH + groundY;
    shadow.right = shadowW + groundX;
    shadow.rhw = groundRhw;
    shadow.angle = m_rot;
    shadow.color = m_color / 3;
    shadow.texture = g_textures.Get(g_effectDefs[m_def].m_files[m_frame]);
    rc->m_rotQuads.push_back(shadow);
}

// ---- Beta effect classes: NOT the Beta code yet ---------------------------
// build fix: placeholders so the exe links. The real bodies are 004494B0 /
// 00448EF0 (CBattleEffect2), 0044C980 / 0044C7E0 (CBattleNature and
// CBattleEnemyBullet, one copy each), 0044BCD0 / 0044BB30 (CBattlePlayerBullet);
// inventory status todo.
bool CBattleEffect2::Update() { return CBattleEffect::Update(); }
void CBattleEffect2::Init(int def, int kind, int u0, int u1, int u2, int u3) { CBattleEffect::Init(def, kind, u0, u1, u2, u3); }
bool CBattleNature::Update() { return CBattleEffect::Update(); }
void CBattleNature::Init(int def, int kind, int u0, int u1, int u2, int u3) { CBattleEffect::Init(def, kind, u0, u1, u2, u3); }
bool CBattlePlayerBullet::Update() { return CBattleEffect::Update(); }
void CBattlePlayerBullet::Init(int def, int kind, int u0, int u1, int u2, int u3) { CBattleEffect::Init(def, kind, u0, u1, u2, u3); }
bool CBattleEnemyBullet::Update() { return CBattleEffect::Update(); }
void CBattleEnemyBullet::Init(int def, int kind, int u0, int u1, int u2, int u3) { CBattleEffect::Init(def, kind, u0, u1, u2, u3); }
