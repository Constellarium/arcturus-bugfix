// ArcturusContext.h - CArcturusContext of the trial (1999): the world of a
// field map and of the battle that runs on it. 0x98 bytes, vtable 00483848
// (5 slots: dtor 004394D0, Create 00439450, IsKindOf 004394B0, Load 00439800,
// Clear 0043B5B0). The code is 00439510-0043D010.
//
// On top of C3dContext (ground, attributes, actors, 3D models, focus) it
// keeps eight lists. The later game's version (src/ArcExe/ArcturusContext.h)
// grew out of this one; its method names are used where the trial's code
// is the same.

#ifndef TRIAL_ARCTURUSCONTEXT_H
#define TRIAL_ARCTURUSCONTEXT_H

#include "Frame3d.h"
#include "ArcturusActors.h"

class CBattleActor;
class CMacroActor;
class CMacroRes;
struct CBattleSetup;

class CArcturusContext : public C3dContext
{
    DECLARE_FACTORY(CArcturusContext)   // registrar 004392D0, Create 00439450, IsKindOf 004394B0

public:
    CArcturusContext() {}               // 00439510 (builds the eight lists)
    virtual ~CArcturusContext() {}      // 00439650 (scalar deleting 004394D0)

    virtual void Load();                // slot 3, 00439800
    virtual void Clear();               // slot 4, 0043B5B0

    void SpawnParty();                  // 0043AFC0
    void RebuildFollowers();            // 0043B4B0
    void RemoveParty();                 // 0043B500
    void DeleteEffects();               // 0043B550
    void TickModels();                  // 0043B680
    void TestZones();                   // 0043B6B0
    CActor* FindTalkTarget(C2dActor* actor);        // 0043B6E0
    CArcturus3dActor* FindActionModel(C2dActor* actor);     // 0043B7B0
    CActor* FindMapActor(std::string name);         // 0043B8A0
    CActor* FindModel(std::string name);            // 0043B980
    CTriggerZone* FindZone(std::string name);       // 0043BA60
    float FlatDistanceToFocus(C2dActor* actor);     // 0043BB40
    C2dActor* GetFocus();                           // 0043BB70

    void StartBattle(int kind, CBattleSetup* setup);    // 0043BB80 (`kind` is not read)
    void EndBattle();                               // 0043C230
    void UpdateBattle();                            // 0043CA40
    void TickBattle();                              // 0043CBB0
    CActor* RandomPartyMember();                    // 0043CBE0 (the later game's RandomRecall)
    void StartMacro(CMacroRes* macro);              // 0043CC20
    void EndMacro();                                // 0043CE30
    void UpdateMacro();                             // 0043CF40
    void TickEffects();                             // 0043CF70
    CMacroActor* FindMacroActor(std::string id);    // 0043CFC0

    std::list<CTriggerZone*>    m_zones;        // +0x38 the map's trigger zones (owned)
    std::list<CArcturusActor*>  m_effects;      // +0x44 particle makers (owned)
    std::list<CActor*>          m_battle;       // +0x50 every battle object
    std::list<CActor*>          m_recalls;      // +0x5C temporary battle objects
    std::list<CActor*>          m_party;        // +0x68 the party in the battle
    std::list<CActor*>          m_foes;         // +0x74 the enemies in the battle
    std::list<CActor*>          m_x80;          // +0x80 not used by the code so far
    std::list<CMacroActor*>     m_macroActors;  // +0x8C the cutscene actors (owned)
};

#endif // TRIAL_ARCTURUSCONTEXT_H
