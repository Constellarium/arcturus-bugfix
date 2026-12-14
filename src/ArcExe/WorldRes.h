// WorldRes.h - C3dWorldRes, the loaded .rsw world file, and its object
// records.

#ifndef ARC_WORLDRES_H
#define ARC_WORLDRES_H

#include <list>
#include "Res.h"
#include "Math3d.h"

// Type 1, a 3D model.
struct CRswModel
{
    char    m_name[40];         // +0x00 script label prefix
    char    m_file[80];         // +0x28 the .rsm file
    char    m_node[80];         // +0x78 the root node to show
    CVector m_pos;              // +0xC8
    CVector m_rot;              // +0xD4 degrees
    CVector m_scale;            // +0xE0
    int     m_animType;         // +0xEC 1: start the animation at once
    int     m_blockType;        // +0xF0 copied to C3dActor +0x50
    float   m_animSpeed;        // +0xF4
};

// The type 1 record as it is stored in the file; Load copies it into a
// CRswModel.
struct CRswModelRecord
{
    char    m_file[80];         // +0x00
    char    m_node[80];         // +0x50
    CVector m_pos;              // +0xA0
    CVector m_rot;              // +0xAC
    CVector m_scale;            // +0xB8
};

// Type 2, a placed actor (0) or a trigger zone (2).
struct CRswActor
{
    char    m_name[80];         // +0x00 script label prefix
    char    m_spr[80];          // +0x50 the .spr file (actors)
    int     m_type;             // +0xA0 0 actor, 2 trigger zone
    int     m_kind;             // +0xA4 villager sprite layout
    float   m_sizeX;            // +0xA8 leash / zone half size in x
    float   m_AC;               // +0xAC
    float   m_sizeZ;            // +0xB0 leash / zone half size in z
    float   m_B4;               // +0xB4
    CVector m_pos;              // +0xB8
    CVector m_C4;               // +0xC4 not traced; a CVector, as the
                                // inline constructor shows
};

// Type 3, a field enemy.
struct CRswEnemy
{
    char    m_name[80];         // +0x00 script label prefix
    char    m_spr[80];          // +0x50 the .spr file
    int     m_A0;               // +0xA0 not read by the loader
    float   m_speed;            // +0xA4 also the first of the four values below
    float   m_A8;               // +0xA8
    float   m_AC;               // +0xAC
    float   m_B0;               // +0xB0
    CVector m_pos;              // +0xB4
    BYTE    m_padC0[0xC4 - 0xC0];
};

// Type 4, a particle maker.
struct CRswEmitter
{
    char    m_name[80];         // +0x00 script label prefix
    CVector m_pos;              // +0x50
    int     m_type;             // +0x5C emitter type
};

// Type 5, a sound source.
struct CRswSound
{
    char    m_name[80];         // +0x00 script label prefix
    char    m_file[80];         // +0x50 the .wav file
    CVector m_pos;              // +0xA0
    int     m_volume;           // +0xAC
    int     m_radius;           // +0xB0
};

// Types 6 and 7, a 3D field enemy or a 3D field model.
struct CRswObject
{
    char    m_name[80];         // +0x00 script label prefix
    char    m_file[80];         // +0x50 the animated model file
    CVector m_pos;              // +0xA0
    CVector m_rot;              // +0xAC
    float   m_anim[4];          // +0xB8 enemies: idle and walk frame ranges
    int     m_C8;               // +0xC8
};

// Registered for "rsw" in ".\\".
class C3dWorldRes : public CRes
{
    DECLARE_RESOURCE(C3dWorldRes)

public:
    C3dWorldRes();                          // 00418D59
    virtual ~C3dWorldRes();                 // 00418E92

    virtual bool Load(const char* name);
    virtual void Unload();

    std::list<CRswModel*>   m_models;       // +0x10 type 1
    std::list<CRswActor*>   m_actors;       // +0x1C type 2
    std::list<CRswEnemy*>   m_enemies;      // +0x28 type 3
    std::list<CRswEmitter*> m_emitters;     // +0x34 type 4
    std::list<CRswSound*>   m_sounds;       // +0x40 type 5
    std::list<CRswObject*>  m_3dEnemies;    // +0x4C type 6
    std::list<CRswObject*>  m_3dModels;     // +0x58 type 7
    std::string m_gnd;                      // +0x64
    std::string m_gat;                      // +0x74
    std::string m_scr;                      // +0x84
    float       m_waterLevel;               // +0x94 copied to the context +0x34
    int         m_lightLong;                // +0x98 light direction, degrees
    int         m_lightLat;                 // +0x9C
    CVector     m_lightDir;                 // +0xA0
    CVector     m_diffuse;                  // +0xAC
    CVector     m_ambient;                  // +0xB8
    int         m_minZ;                     // +0xC4 view bounds
    int         m_maxZ;                     // +0xC8
    int         m_minX;                     // +0xCC
    int         m_maxX;                     // +0xD0
};

#endif // ARC_WORLDRES_H
