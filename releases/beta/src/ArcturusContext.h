// ArcturusContext.h - CArcturusContext (seeded from the trial, 1999): the world of a
// field map and of the battle that runs on it. Beta 0x144 bytes (the base grew
// 0xA0, so the lists below sit 0xA0 later than the offsets in the comments); trial 0x98 bytes, vtable 00483848
// (5 slots: dtor 00438040 (trial 004394D0), Create 00437FC0 (trial 00439450), IsKindOf trial 004394B0, Load trial 00439800,
// Clear trial 0043B5B0). The code is 0043B150 (trial 00439510)-0043D010.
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
class CBattleEnemy;

class CArcturusContext : public C3dContext
{
    DECLARE_FACTORY(CArcturusContext)   // registrar trial 004392D0, Create 00437FC0 (trial 00439450), IsKindOf trial 004394B0

public:
    CArcturusContext() {}               // 0043B150 (trial 00439510) (builds the eight lists)
    virtual ~CArcturusContext() {}      // 0043B2F0 (trial 00439650) (scalar deleting 00438040 (trial 004394D0))

    virtual void Load();                // slot 3, trial 00439800
    virtual void Clear();               // slot 4, trial 0043B5B0

    void SpawnParty();                  // trial 0043AFC0
    void RebuildFollowers();            // trial 0043B4B0
    void RemoveParty();                 // trial 0043B500
    void DeleteEffects();               // 0043E510 (trial 0043B550)
    void TickModels();                  // 0043E690 (trial 0043B680)
    void TestZones();                   // 0043E6C0 (trial 0043B6B0)
    CActor* FindTalkTarget(C2dActor* actor);        // 0043E6F0 (trial 0043B6E0)
    CArcturus3dActor* FindActionModel(C2dActor* actor);     // 0043E7C0 (trial 0043B7B0)
    CActor* FindMapActor(std::string name);         // trial 0043B8A0
    CActor* FindModel(std::string name);            // 0043E9F0 (trial 0043B980)
    CTriggerZone* FindZone(std::string name);       // 0043EAD0 (trial 0043BA60)
    float FlatDistanceToFocus(C2dActor* actor);     // 0043EBB0 (trial 0043BB40)
    C2dActor* GetFocus();                           // 0043EBE0 (trial 0043BB70)

    // 0043B4D0 (Beta only): a copy of `src` in a free enemy-table entry, added to the
    // battle; 0 when six enemies are up or the table is full (the slime splits with it).
    CBattleEnemy* MakeCloneEnemy(CBattleEnemy* src);
    void StartBattle(int kind, CBattleSetup* setup);    // trial 0043BB80 (`kind` is not read)
    void EndBattle();                               // trial 0043C230
    void UpdateBattle();                            // 0043FA80 (trial 0043CA40)
    void TickBattle();                              // 0043FC00 (trial 0043CBB0)
    CActor* RandomPartyMember();                    // 0043FC30 (trial 0043CBE0) (the later game's RandomRecall)
    void StartMacro(CMacroRes* macro);              // trial 0043CC20
    void EndMacro();                                // 00440000 (trial 0043CE30)
    void UpdateMacro();                             // 00440120 (trial 0043CF40)
    void TickEffects();                             // 00440150 (trial 0043CF70)
    CMacroActor* FindMacroActor(std::string id);    // 004401B0 (trial 0043CFC0)

    std::list<CTriggerZone*>    m_zones;        // +0x38 the map's trigger zones (owned)
    std::list<CArcturusActor*>  m_effects;      // +0x44 particle makers (owned)
    std::list<CActor*>          m_battle;       // +0x50 every battle object
    std::list<CActor*>          m_recalls;      // +0x5C temporary battle objects
    std::list<CActor*>          m_party;        // +0x68 the party in the battle
    std::list<CActor*>          m_foes;         // +0x74 the enemies in the battle
    std::list<CActor*>          m_x80;          // +0x80 not used by the code so far
    std::list<CMacroActor*>     m_macroActors;  // +0x8C the cutscene actors (owned)
    std::list<CActor*>          m_x138;         // +0x138 (Beta: 0xC bytes more than the trial after the
                                                //  base's 0xA0; a list by its size, placement a guess)
};

#endif // TRIAL_ARCTURUSCONTEXT_H
