// effects.cpp - the small field effects: CParticleEffect ("particleeffect"),
// CParticleMaker ("particle"), CSoundSource ("sound") and CEffectSpr
// ("effectspr"). Code 00437720 (trial 004375D0)-trial 004387D0 of the 1999 trial; CEffectSpr's
// drawing is the field-actor sprite routine in actor_draw.cpp.
//
// The particle makers are the map's water and smoke spots. A maker owns no
// picture; it makes CParticleEffects (flat textured squares) and the context
// ticks them and throws them away when Update returns false.

#include "Common.h"
#include "ArcturusActors.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "RC.h"
#include "TextureMgr.h"
#include "Frame3d.h"
#include <math.h>
#include <stdlib.h>

IMPLEMENT_FACTORY_NAMED(CParticleEffect, "particleeffect")      // static registrar at 00437720 (trial 004375D0)
IMPLEMENT_FACTORY_NAMED(CParticleMaker, "particle")             // trial 00437D20
IMPLEMENT_FACTORY_NAMED(CSoundSource, "sound")                  // trial 004382D0
IMPLEMENT_FACTORY_NAMED(CEffectSpr, "effectspr")                // 00437E50 (trial 00438570)

// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DB0 (trial 00433DA0)).

// ---------------------------------------------------------------------
// CParticleEffect

CParticleEffect::CParticleEffect()          // 00437950 (trial 00437800; Beta store order)
{
    m_vel.Set(0.0f, 0.0f, 0.0f);
    m_color = 0xFFFFFFFF;
    m_halfWidth = 32;
    m_halfHeight = 32;
    m_texture = NULL;
    m_angle = 0;
    m_tick = 0;
}

CParticleEffect::~CParticleEffect()         // trial 00437880
{
}

// trial 00437890
bool CParticleEffect::Update()
{
    switch (m_kind)
    {
    case 0:
        // a drop: it flies and falls
        m_pos += m_vel;
        m_vel.y += 0.05f;
        if (100 < m_tick)
            return false;
        break;
    case 1:
        // smoke: fades in, stays, fades out, turns a degree every third tick
        // the fade is worked out in place (retail has no helper): sixteen
        // steps of alpha in the top nibble, subtracted from white
        // (the ratio is a statement of its own: retail multiplies by the
        // rate and by -16 separately, which one expression would fold)
        if (m_tick > 50)
        {
            float a = (float)(100 - m_tick) * 0.02f;
            m_color = 0x00FFFFFF - ((int)(a * -16.0f) << 28);
        }
        else if (m_tick < 40)
        {
            float a = (float)m_tick * 0.025f;
            m_color = 0x00FFFFFF - ((int)(a * -16.0f) << 28);
        }
        else
            m_color = 0xFFFFFFFF;
        m_pos += m_vel;
        if (m_tick % 3 == 0)
            m_angle++;
        if (100 < m_tick)
            return false;
        break;
    case 2:
        // a ripple: it grows by a pixel a tick and fades after the 25th
        m_halfWidth = m_tick + 10;
        m_halfHeight = m_tick + 10;
        if (m_tick > 25)            // retail: the fade arm first
        {
            float a = (float)(100 - m_tick) * 0.04f;
            m_color = 0x00FFFFFF - ((int)(a * -16.0f) << 28);
        }
        else
            m_color = 0xFFFFFFFF;
        if (50 < m_tick)
            return false;
        break;
    case 3:
        // a turning square that grows, stays and shrinks
        m_angle++;
        if (360 <= m_angle)
            m_angle -= 360;
        if (90 < m_tick)
            return false;
        if (m_tick < 32)
        {
            m_halfWidth = m_tick * 2 + 12;
            m_halfHeight = m_tick * 2 + 12;
        }
        if (60 < m_tick)
        {
            m_halfWidth = (98 - m_tick) * 2;
            m_halfHeight = (98 - m_tick) * 2;
            m_color += 0xF8000000;
        }
        break;
    }
    m_tick++;
    return true;
}

// trial 00437A60
void CParticleEffect::Draw(CRC* rc, const CMatrix* view)
{
    CVector p;
    p.Transform(m_pos, *view);
    if (p.z < 1.0f)
        p.z = 1.0f;
    float rhw = 1.0f / (p.z - 2.0f);
    float scale = rhw * rc->m_scaleX * (1.0f / 7.0f);
    float screenX = p.x * rc->m_scaleX * rhw + (float)rc->m_projX;
    float screenY = p.y * rc->m_scaleY * rhw + (float)rc->m_projY;
    float halfWidth = (float)m_halfWidth * scale;
    float halfHeight = scale * (float)m_halfHeight;

    CQueuedRotQuad quad;
    // retail x87 order: top, bottom, left, right
    quad.top = screenY - halfHeight;
    quad.bottom = halfHeight + screenY;
    quad.left = screenX - halfWidth;
    quad.right = halfWidth + screenX;
    quad.rhw = rhw;
    quad.texture = m_texture;       // retail loads +0x98, +0x94, +0x90 in this order
    quad.color = m_color;
    quad.angle = m_angle;
    rc->m_rotQuads.push_back(quad);
}

// ---------------------------------------------------------------------
// CParticleMaker

CParticleMaker::CParticleMaker()            // trial 00437F50
{
    m_tick = 0;
}

CParticleMaker::~CParticleMaker()           // trial 00437F70
{
}

// trial 00437F80: type 0 splashes (nine drops and a ripple), type 1 smokes.
bool CParticleMaker::Update()
{
    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
    if (m_type == 0)
    {
        if (m_tick % 67 == 0)
        {
            for (int i = 0; i < 9; i++)
            {
                CParticleEffect* drop = new CParticleEffect;
                drop->m_pos = m_pos;
                drop->m_vel.y = -0.7f;
                drop->m_vel.x = (float)(rand() % 100) * 0.005f - 0.25f;
                drop->m_vel.z = (float)(rand() % 100) * 0.005f - 0.25f;
                drop->m_texture = g_textures.Get("\xb9\xb0\xc6\xa2\xb1\xe2.tga");      // 물튀기.tga
                drop->m_kind = 0;
                drop->m_halfWidth = 16;
                drop->m_halfHeight = 16;
                drop->m_angle = rand() % 360;
                world->m_effects.push_front(drop);
            }
            CParticleEffect* ripple = new CParticleEffect;
            ripple->m_pos = m_pos;
            ripple->m_pos.y += 4.0f;
            ripple->m_texture = g_textures.Get("\xb9\xb0\xc6\xc4\xb5\xbf.tga");        // 물파동.tga
            ripple->m_angle = 0;
            ripple->m_kind = 2;
            world->m_effects.push_front(ripple);
        }
    }
    else if (m_type == 1 && m_tick % 30 == 0)
    {
        CParticleEffect* puff = new CParticleEffect;
        puff->m_pos = m_pos;
        puff->m_kind = 1;
        puff->m_vel.y = -0.15f;
        puff->m_vel.x = (float)(rand() % 100) * 0.001f - 0.05f;
        puff->m_angle = rand() % 360;
        puff->m_vel.z = (float)(rand() % 100) * 0.001f - 0.05f;
        puff->m_texture = g_textures.Get("\xbf\xac\xb1\xe2.tga");                      // 연기.tga
        puff->m_color = 0;
        world->m_effects.push_front(puff);
    }
    m_tick++;
    return true;
}

// ---------------------------------------------------------------------
// CSoundSource

CSoundSource::CSoundSource()                // 00437950 (trial 00438500)
{
}

CSoundSource::~CSoundSource()               // 004379A0 (trial 00438520)
{
}

// trial 00438530 (CFieldEnemy has the same code)
void CSoundSource::Message(CActor* sender, int msg, int a, int b, int c)
{
    CArcturusActor::Message(sender, msg, a, b, c);
}

// ---------------------------------------------------------------------
// CEffectSpr

CEffectSpr::CEffectSpr()                    // trial 004387A0
{
    m_tick = 0;
}

CEffectSpr::~CEffectSpr()                   // trial 004387C0
{
}

// trial 004387D0: float above the owner's head, one frame per five ticks.
bool CEffectSpr::Update()
{
    if (m_kind == 0)
    {
        m_pos = m_owner->m_pos;
        m_action = m_emotion;
        m_pos.y -= 17.0f;
        m_frame = m_tick / 5;
        if (7 < m_frame)
            m_frame = 7;
        if (100 < m_tick)
            return false;
    }
    m_tick++;
    return true;
}
