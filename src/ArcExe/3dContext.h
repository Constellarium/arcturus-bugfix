// 3dContext.h - C3dContext and CArcturusContext, the world of a 3D map.
//
// Only what the reconstructed files use is declared; the gaps are
// padding with the offset in the name.

#ifndef ARC_3DCONTEXT_H
#define ARC_3DCONTEXT_H

#include <list>
#include "Context.h"
#include "QuadTree.h"
#include "Math3d.h"

class CArcturusActor;

class C3dGround;
class C3dAttr;
class CActor;
class C3dActor;
class C2dActor;
class CBattleActor;
class CBattleObject;
class CBattleRecall;
class CArcturus3dActor;
class CBattleMagic;
class CBattleItem;
class CBattleBullet;
class CBattleSkill;
class CBattleIllusion;
class CBattleEnemy;
class CBattlePlayer;
class CPlayer;
class CTriggerZone;
class C3dWorldRes;
class CTextRes;
struct MonsterTypeInfo;
struct CArcturusScriptTables;
class CMacroActor;
class CMacroRes;
class CArcturusView;
struct CArcturusScriptTables;

// Stand-in element type of C3dContext::m_actors, the same kind of
// labelled placeholder as CRC::SUnk32Placeholder. China keeps a list
// _Buynode (97 bytes) inside ccontext's own part of the program.
// A copy can only survive there if ccontext was the first file to make
// that list type, so the original gave one of the two context lists an
// element type that no earlier file puts in a std::list. With both as
// list<CActor*> (as before the stand-in) c3dcontext makes list<CActor*> first and
// ccontext only makes duplicates. Only "a 4-byte pointer to a type no
// earlier file lists" is evidenced; the real name is not known, so this
// class is declared and never defined. CArcturusActor* is ruled out:
// fieldactors makes push_front<list<CArcturusActor*>> before
// arcturus_context, yet retail keeps arcturus_context's own push_front
// for this list. Why this list and not CContext::m_objects: the linked
// exe cannot tell them apart (both give the same image when CContext::Add
// also takes the stand-in). But everything put in
// this list is a CArcturusActor-derived 2D actor and every reader treats
// the elements as C2dActor or CArcturusActor, while CContext only uses
// the plain CActor interface and gets its actors as CActor* from
// CNameMap::CreateActor (with m_objects, Add itself would have to take
// the unknown type: a cast inside Add changes ccontext's code). The casts
// in the users of this list (to the actor class each place needs) emit
// no code.
class CUnkActorPlaceholder;

class C3dContext : public CContext
{
    DECLARE_FACTORY(C3dContext) // registrar constructor 0040E400

public:
    C3dContext();               // 0040CD8D
    virtual ~C3dContext();      // 0040CE0C

    virtual void Load();
    // Slot 4: delete every actor and model, then the base.
    virtual void Clear();

    // Slot 5: the per-frame update, called by C3dFrame::Run.
    // The base CContext has no slot 5; C3dContext adds it.
    virtual void Update();

    // World queries used by actor movement. All
    // positions are map coordinates, y growing downwards.
    // can an actor stand at p? 0 free, 1 below the height map
    // (a step too high), 2 inside a 3D model's box, 3 a blocked cell.
    int   TestPoint(CVector p);
    // 1 if p is inside the ground or a 3D model.
    int   IsSolid(CVector p);
    // push *p out of the 3D model it is in (result 2 above).
    void  PushOutOfModel(CVector* p);
    // slide *p half a unit towards the edge of its blocked
    // cell, along the shorter way (result 3 above).
    void  SlideOutOfCell(CVector* p);
    // the ground height under *pos, counting the tops of 3D
    // models up to 1 unit above the feet.
    float GetGroundHeight(const CVector* pos);
    // BUG-FIELD-004: ground for placing an actor, counting model tops up to a jump above the terrain.
    float GetPlacementHeight(const CVector* pos);
    // BUG-BATTLE-046: ground height near a reference elevation (finds bridge decks without snapping up onto tall props).
    float GetGroundHeightNear(float x, float z, float refY);
    // delete one actor and take it off the actor list.
    void  RemoveActor(CActor* actor);

    // size the root to the ground and sort every model into
    // the quadtree. Free the root's children again.
    void  BuildQuadTree();
    void  FreeQuadTree();

    C3dGround*          m_ground;       // +0x10 (.gnd)
    C3dAttr*            m_attr;         // +0x14 (.gat)
    std::list<CUnkActorPlaceholder*> m_actors; // +0x18 2D actors on the map (stand-in type, see above)
    std::list<C3dActor*> m_models;       // +0x24 3D models (.rsw); was list<CActor*>
    C2dActor*           m_focus;        // +0x30 the player
    // +0x34: the water level, from the .rsw (+0x94). The flood spell
    // 0xF of CBattleMagic lowers and raises it (battle_magic.cpp).
    float               m_34;   // +0x34; suggested rename: m_waterLevel, but changed optimized builds
    C3dQuadNode         m_quadRoot;     // +0x38 root of the scene quadtree
};

class CArcturusContext : public C3dContext
{
    DECLARE_FACTORY(CArcturusContext)   // registrar constructor 00484130

public:
    CArcturusContext();                 // 0047C3ED
    virtual ~CArcturusContext();        // 0047C536

    virtual void Load();                // 3: 0047D1C8, the map named by "world"
    virtual void Clear();               // 4: 00480429
    virtual void Update();              // 5: 00483A3D

    // create a summon, set it up and add it to the
    // battle lists.
    CBattleRecall* MakeRecall(CBattleActor* src, CBattleActor* dst, int kind);
    // create a spell object (CBattleMagic) of `user` aimed at
    // `target` and add it to the battle lists.
    CBattleMagic*  CreateMagic(CBattleActor* user, CBattleActor* target, int spell);
    // give `actor` its illusion double (a CBattleIllusion, made
    // once and kept at actor+0x1C0). The result is
    // not used by the spell code.
    CBattleIllusion* AddIllusion(CBattleActor* actor);
    // the same for a thrown item (CBattleItem).
    CBattleItem*   CreateItem(CBattleActor* user, CBattleActor* target, int item);
    // the same for the shot of a ranged weapon (CBattleBullet).
    CBattleBullet* CreateBullet(CBattleActor* src, CBattleActor* dst, int kind);
    // the same for a battle skill (CBattleSkill).
    CBattleSkill*  CreateSkill(CBattleActor* user, CBattleActor* target, int skill);

    // The field frame's per-frame passes.
    C2dActor* GetFocus();               // 0048114D: m_focus
    // the x/z distance from `actor` to the focus actor.
    float FlatDistanceToFocus(C2dActor* actor);
    // the 3D distance from `actor` to the focus actor.
    float DistanceToFocus(C2dActor* actor);
    void UpdateAfterimages();           // 00483D62: the effect list
    void TickModels();                  // 0048092C: slot 4 of every model
    // delete every effect and empty the effect list.
    void DeleteEffects();
    // take the party actors off the map (saves the leader's
    // position in the spawn globals), and put
    // the party back from those globals. Used around a party reorder
    // (UIStatusTab; bug).
    void RemoveParty();
    void SpawnParty();
    // the same as RemoveParty but the leader stays on the
    // map (only the followers are removed); the party list is emptied.
    void RebuildFollowers();
    // bring an enemy (name, monster type) or a
    // party member into the running battle (battle `intrudeenemy` and
    // `intrudeplayer`). MakeEnemy is the name in the function's own
    // error text.
    CBattleActor* MakeEnemy(std::string name, std::string typeName);
    CBattleActor* IntrudePlayer(std::string name);
    // a copy of enemy `src` (the name in its error text).
    CBattleActor* MakeCloneEnemy(CBattleEnemy* src);
    // fill E(k) from monster record `info` and link it to
    // `actor`.
    void SetupEnemy(CBattleEnemy* actor, MonsterTypeInfo* info, int k);
    // SetupEnemy, then name E(k) from the set and place enemy
    // k on a free cell near its start point (set position k + 4).
    // BUG-BATTLE-046: find a walkable, model-free battle spot near refY.
    bool FindBattleSpot(float* px, float* pz, float* py, float refX, float refY, float refZ, bool checkHeight);
    void PlaceEnemy(CBattleEnemy* actor, MonsterTypeInfo* info, CArcturusScriptTables* set, int k, float refX, float refY, float refZ);
    void TestZones();                   // 00480991: the trigger zones
    // The leader's interaction tests. The
    // first other actor near the point 8 units in front of `actor`.
    // The first model with an ::Action label whose box holds
    // the point 7 units in front.
    // The same test at the actor's own position (no callers).
    CActor* FindActorAt(C2dActor* actor);
    CActor* FindTalkTarget(C2dActor* actor);
    CArcturus3dActor* FindActionModel(C2dActor* actor);

    // The cutscene (state 6) helpers. The macro actor of the channel id `id`.
    CMacroActor* FindMacroActor(std::string id);
    // the map actor (particle maker and the like) named `name`.
    CActor* FindMapActor(std::string name);
    // the 3D model (door and the like) named `name`, or 0.
    CActor* FindModel(std::string name);
    // the field enemy (list +0x124) named `name`; shows
    // "<name> Field Enemy Not Found" and returns 0 when there is none.
    CArcturusActor* FindFieldEnemy(std::string name);
    // the trigger zone (list +0x100) named `name`, or 0.
    CTriggerZone* FindZone(std::string name);
    // the end of the cutscene; macro actors with write-back
    // copy their position and direction to the map actor.
    void EndMacro();
    // send message `code` to every party fighter (+0x13C)
    // and every enemy fighter (+0x154).
    void Broadcast(int code);
    // the cutscene's per-frame update of the actor lists.
    void UpdateMacro();

    float               m_saved34; // +0xD8 the map's own water level; suggested rename: m_savedWaterLevel, but changed optimized builds
    std::string         m_mapName;      // +0xDC
    C3dWorldRes*        m_world;        // +0xEC the .rsw
    CTextRes*           m_script;       // +0xF0 the .scr
    std::list<CMacroActor*> m_macroActors; // +0xF4 cutscene actors
    std::list<CTriggerZone*> m_triggers; // +0x100 the trigger zones
    std::list<CArcturusActor*> m_effects; // +0x10C particles, afterimages
    std::list<CPlayer*> m_party;        // +0x118 the leader and the followers
    std::list<CArcturusActor*> m_enemies; // +0x124 field enemies
    std::list<CBattleObject*> m_battle; // +0x130 every battle object
    std::list<CBattlePlayer*> m_party13C;   // +0x13C the party's fighters
    std::list<CBattlePlayer*> m_party148;   // +0x148 the same fighters
    std::list<CBattleEnemy*>  m_foes;       // +0x154 the enemy fighters
    std::list<CBattleRecall*> m_recalls;    // +0x160 summons
    // the battle set-up (state 2). `tables` is the frame's script tables (+0xF4).
    void StartBattle(int kind, CArcturusScriptTables* tables, float x, float z);
    // end the fight (also called before the
    // results or game over).
    void EndBattle();
    // one tick of every battle object: spawn the afterimages,
    // run slot 4, and reap the objects that return false .
    void UpdateBattle();
    // step the sprite frame of every battle object.
    void AnimateBattle();
    // slot 10 of every battle object (the animation tick of the
    // menu and targeting phases).
    void TickBattle();
    // slot 10 of every effect (+0x10C).
    void TickEffects();
    // a random summon of the list +0x160, or 0 when there is
    // none.
    CBattleRecall* RandomRecall();
    // Make the macro actors of a cutscene, one per channel.
    void StartMacro(CMacroRes* macro);
    // the game frame's view (the follow target is saved in
    // m_10C during a cutscene).
    CArcturusView* GetView();
};

#endif // ARC_3DCONTEXT_H
