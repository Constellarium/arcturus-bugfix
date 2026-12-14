// ParticleEffect.h - CParticleEffect, one textured field particle
// (factory name `particleeffect`).

#ifndef ARC_PARTICLEEFFECT_H
#define ARC_PARTICLEEFFECT_H

#include "ArcturusActor.h"

class CParticleEffect : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CParticleEffect)  // registrar 00E02D58
public:
    CParticleEffect();              // 0046C617
    virtual ~CParticleEffect();     // 0046C723

    virtual bool Update();                      // slot 4, 0046C77A
    virtual void Draw(CRC* rc, CMatrix* view);  // slot 6, 0046D732

    int         m_128;              // +0x128 kind: 3 snow (forces alpha 0xFF),
                                    // 10 yngi.tga, 11 the core000%d.tga frames
    int         m_type;             // +0x12C motion type, 0 .. 12
    int         m_width;            // +0x130 quad half size, 32 by default
    int         m_height;           // +0x134
    int         m_angle;            // +0x138 whole degrees
    float       m_scale;            // +0x13C size factor, 1.0 by default
    CVector     m_centre;           // +0x140 orbit centre (types 8 and 11)
    float       m_orbitA;           // +0x14C orbit angles in degrees
    float       m_orbitB;           // +0x150
    float       m_radius;           // +0x154 orbit radius, 1.0 by default
    DWORD       m_colour;           // +0x158 ARGB, 0xFFFFFFFF by default
    std::string m_texture;          // +0x15C the .tga name
    CArcturusActor* m_owner;        // +0x16C the CParticleMaker (or other actor) that spawned it;
                                    // not read here, copied to spawned particles
};

#endif // ARC_PARTICLEEFFECT_H
