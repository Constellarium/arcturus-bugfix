// WorldRes.h - C3dWorldRes, the loaded .rsw world file (1999 trial).
//
// The trial's file is a smaller version of the later game's (src/ArcExe/
// WorldRes.h): five kinds of object instead of seven, minor versions 0 to
// 6. The record layouts of types 1 to 4 are the same as the later game's.
// Code 0041C2D0-0041D300.

#ifndef TRIAL_WORLDRES_H
#define TRIAL_WORLDRES_H

#include "Res.h"
#include "Math3d.h"

// Type 1, a 3D model (0xF8).
struct CRswModel
{
    char    m_name[40];         // +0x00 script label prefix
    char    m_file[80];         // +0x28 the .rsm file
    char    m_node[80];         // +0x78 the root node to show
    CVector m_pos;              // +0xC8
    CVector m_rot;              // +0xD4 degrees
    CVector m_scale;            // +0xE0
    int     m_animType;         // +0xEC
    int     m_blockType;        // +0xF0
    float   m_animSpeed;        // +0xF4 1.0 when outside (0, 100]
};

// Type 2, a placed actor or a trigger zone (0xD0), read as it is.
// Type 2: a villager (type 0) or a trigger zone (type 2) placed on the map.
// 0xD0 bytes, read from the file as they are.
struct CRswActor
{
    char    m_name[0x28];       // +0x00 script label prefix
    char    m_pad28[0x28];      // +0x28
    char    m_spr[0x50];        // +0x50 sprite file (villager)
    int     m_type;             // +0xA0 0 villager, 2 trigger zone
    int     m_faceTalker;       // +0xA4
    float   m_sizeX;            // +0xA8 leash width (villager), half width (zone)
    float   m_AC;               // +0xAC
    float   m_sizeZ;            // +0xB0 leash depth, half depth
    float   m_B4;               // +0xB4
    CVector m_pos;              // +0xB8
    char    m_padC4[0xC];       // +0xC4
};

// Type 3: a field enemy. 0xC4 bytes.
struct CRswEnemy
{
    char    m_name[0x28];       // +0x00
    char    m_pad28[0x28];      // +0x28
    char    m_spr[0x50];        // +0x50
    int     m_A0;               // +0xA0
    float   m_A4, m_A8, m_AC, m_B0; // +0xA4 four numbers the actor keeps as integers
    CVector m_pos;              // +0xB4
    int     m_C0;               // +0xC0
};

// Type 4: a particle maker. 0x60 bytes.
struct CRswEmitter
{
    char    m_name[0x28];       // +0x00
    char    m_pad28[0x28];      // +0x28
    CVector m_pos;              // +0x50
    int     m_type;             // +0x5C
};

// Type 5: a sound source. 0xB0 bytes.
struct CRswSound
{
    char    m_name[0x28];       // +0x00
    char    m_pad28[0x28];      // +0x28
    char    m_file[0x50];       // +0x50 the sound file
    CVector m_pos;              // +0xA0
    float   m_volume;           // +0xAC
};

class C3dWorldRes : public CRes
{
public:
    C3dWorldRes();                          // 0041C5C0 (only builds the lists and strings), out of line: Create calls it
    virtual ~C3dWorldRes() { Unload(); }    // 0041C6E0
    virtual bool Load(const char* name);    // 0041CA60
    void Unload();                          // 0041C8A0 delete every record

    // File: "GRSW", a major version byte (1) and a minor byte (0..6), then
    //   a 0x28 byte name that is skipped, the .gnd name (0x28 bytes), from
    //   minor 4 the .gat name (0x28), the script name (0x28), from minor 3
    //   a float (the water level), from minor 5 the light angles (two ints),
    //   the light colour and the ambient colour (three floats each), from
    //   minor 6 the four view bounds, then the object count and the
    //   objects: a type dword and a record of that type.
    // With older versions the missing values take defaults: light angles
    // 45 and 45, colours (1,1,1) and (0.3,0.3,0.3), bounds -500, 500, -500, 500.
    std::list<CRswModel*>   m_models;       // +0x04 type 1 (the size is at +0x0C)
    std::list<CRswActor*>   m_actors;       // +0x10 type 2
    std::list<CRswEnemy*>   m_enemies;      // +0x1C type 3
    std::list<CRswEmitter*> m_emitters;     // +0x28 type 4
    std::list<CRswSound*>   m_sounds;       // +0x34 type 5
    std::string m_gnd;                      // +0x40 the ground file
    std::string m_gat;                      // +0x50 the attribute file (minor 4 and later)
    std::string m_scr;                      // +0x60 the script
    float       m_waterLevel;               // +0x70
    int         m_lightLong;                // +0x74 light direction, degrees
    int         m_lightLat;                 // +0x78
    CVector     m_lightDir;                 // +0x7C
    CVector     m_diffuse;                  // +0x88
    CVector     m_ambient;                  // +0x94
    int         m_minX;                     // +0xA0 view bounds
    int         m_maxX;                     // +0xA4
    int         m_minZ;                     // +0xA8
    int         m_maxZ;                     // +0xAC

    DECLARE_RESOURCE(C3dWorldRes)
};

#endif // TRIAL_WORLDRES_H
