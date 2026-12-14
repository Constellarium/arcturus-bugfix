// Session.h - CSession, the game-data object.
//
// The class name comes from the game's own error strings
// ("CSession::GetPartyId(int playerId)- Invalid playerId"). There is one
// instance, the global g_session. Only the parts that the reconstructed
// files use are listed.

#ifndef ARC_SESSION_H
#define ARC_SESSION_H

class CBattleActor;
class CActor;
class CArcturusActor;

// A character record C(id), 0x804 bytes, 32 of them.
struct CCharRecord
{
    // set and read the relative battle speed.
    void UpdateSpeedGap();
    int  GetSpeedGap();

    // the equipped weapon's item id.
    int GetWeapon() { return m_weapon; }

    // Inline COMDATs: the shield and the two accessory slots.
    int GetShield() { return m_shield; }            // 0055DD60
    int GetAccessory1() { return m_accessory1; }    // 0053BEA0
    int GetAccessory2() { return m_accessory2; }    // 0053BEC0
    // The equipment preview (battle_ui.cpp) shows these as BP, ATK, SPD
    // and CRI. Definition order follows the original's emission order:
    // GetAttack, GetDefense, GetMagicPower, GetSpeed, GetCritical, then GetBody.
    int GetMaxBp() { return m_maxMp; }              // 00549010
    int GetAttack() { return m_attack; }            // 00575A00
    int GetDefense() { return m_defense; }          // 00575A20
    int GetMagicPower() { return m_magicPower; }    // 00575A40
    int GetSpeed() { return m_speed; }              // 00575A60
    int GetCritical() { return m_critical; }        // 00575A80

    // the experience and
    // the five base stats.
    int GetExp() { return m_exp; }
    int GetBase1() { return m_str; }  // suggested rename: GetStr, but changed optimized builds
    int GetBase2() { return m_vit; }  // suggested rename: GetVit, but changed optimized builds
    int GetBase3() { return m_int; }  // suggested rename: GetInt, but changed optimized builds
    int GetBase4() { return m_agi; }  // suggested rename: GetAgi, but changed optimized builds
    int GetBase5() { return m_base5; }  // suggested rename: GetLuck, but changed optimized builds
    // the slot at
    // +0x7F8 (a ruby necklace is tested here, so probably the neck).
    int GetNeck() { return m_neck; }
    // the body armour.
    int GetBody() { return m_body; }
    // the two equipment slots at
    // +0x7F0 and +0x7F4 (the equipment preview lists them first and
    // fourth; which body part they are is not confirmed).
    int GetEquip7F0() { return m_equip7F0; }  // suggested rename: GetHead, but changed optimized builds
    int GetEquip7F4() { return m_equip7F4; }  // suggested rename: GetFeet, but changed optimized builds
    // set the experience, at most 999999, and
    // work out the level again.
    void SetExp(int exp)
    {
        m_exp = exp;
        if (m_exp > 999999)
            m_exp = 999999;
        UpdateLevel();
    }
    // equip a weapon and recompute the stats.
    void SetWeapon(int id)
    {
        m_weapon = id;
        UpdateStats();
    }

    // the name as a C string.
    const char* GetName() { return m_name.c_str(); }
    // work out the level from the experience points.
    void UpdateLevel();
    // the equipment slots by slot
    // index: 0 head, 1 weapon, 2 body, 3 feet,
    // 4 accessory 1, 5 shield, 6 and 7 accessory 2.
    int* WeaponSlot() { return &m_weapon; }         // 005DA5F0
    int* BodySlot() { return &m_body; }             // 005DA610
    int* ShieldSlot() { return &m_shield; }         // 005DA630
    int* HeadSlot() { return &m_equip7F0; }             // 005DA650
    int* FeetSlot() { return &m_equip7F4; }             // 005DA670
    int* NeckSlot() { return &m_neck; }             // 005DA690
    int* Accessory1Slot() { return &m_accessory1; } // 005DA6B0
    int* Accessory2Slot() { return &m_accessory2; } // 005DA6D0
    // the five base stats by index,
    // as pointers (the save loader).
    int* Base1Ptr() { return &m_str; }                // 005DA9F0; suggested rename: StrPtr, but changed optimized builds
    int* Base2Ptr() { return &m_vit; }                // 005DAA10; suggested rename: VitPtr, but changed optimized builds
    int* Base3Ptr() { return &m_int; }                // 005DAA30; suggested rename: IntPtr, but changed optimized builds
    int* Base4Ptr() { return &m_agi; }                // 005DAA50; suggested rename: AgiPtr, but changed optimized builds
    int* Base5Ptr() { return &m_base5; }              // 005DAA70; suggested rename: LuckPtr, but changed optimized builds
    // copy character `src`'s progress (level, experience,
    // stats, skills, status) onto this one; the copied gear goes to the
    // inventory.
    void CopyFrom(CCharRecord* src);
    // recompute the derived stats (attack, defence, speed and
    // the like) from the base stats, the equipment and the item bonuses.
    void UpdateStats();
    // the battle reset: clears the battle object,
    // the modifiers and STONE, sets the percentages to 100, then
    // UpdateStats.
    void ResetBattle();

    std::string   m_name;           // +0x000 character name ("\xbc\xbf\xb8\xb0" = Celine)
    std::string   m_engName;        // +0x010 English name ("ai", "sizz"; file names, class tests)
    int           m_level;          // +0x020
    // +0x024 the carrying capacity: m_baseCapacity - 1 + level (UpdateLevel).
    // +0x028 the #capacity value from the character file.
    int           m_024;       // +0x024; suggested rename: m_capacity, but changed optimized builds
    int           m_028;   // +0x028; suggested rename: m_baseCapacity, but changed optimized builds
    int           m_hp;             // +0x02C
    int           m_maxHp;          // +0x030
    int           m_mp;             // +0x034; suggested rename: m_bp, but changed optimized builds
    int           m_maxMp;          // +0x038; suggested rename: m_maxBp, but changed optimized builds
    // +0x03C the three skill-point pools, current and maximum.
    int           m_sp1;            // +0x03C
    int           m_maxSp1;         // +0x040
    int           m_sp2;            // +0x044
    int           m_maxSp2;         // +0x048
    int           m_sp3;            // +0x04C
    int           m_maxSp3;         // +0x050
    int           m_gauge;          // +0x054 turn gauge copy, 100 = full (battle-ai.md)
    // +0x058 one flag per spell (a magic user) or per skill (a skill
    // user): non-zero when learned. The same array serves both, so
    // m_usesMagic says which table the index belongs to.
    int           m_learned[200];
    // +0x378 the second 200-int array. The unused spell
    // pickers of battle_formula.cpp read it as a list of spell ids that
    // ends at the first 0.
    int           m_abilityList[200];
    int           m_usesMagic;      // +0x698 1 magic user, 0 skill user
    int           m_status;         // +0x69C status bits (session.md, "Status bits")
    // +0x6A0 read by the auto-counter target test: an idle
    // opponent is only countered when it is non-zero.
    int           m_counterIdle;
    int           m_inBattle;       // +0x6A4 set when the character joins a fight
    // +0x6A8 the battle tactic: 0 manual, 1-4 the presets, 5 custom.
    // +0x6AC the custom tactic word: four behaviour bytes by HP band,
    // byte 3 for 76 % and more ... byte 0 for 25 % and less.
    int           m_tactic;
    int           m_customTactic;
    // +0x6B0 / +0x6C0 the .spr and .act of the character's standing
    // sprite (the results screen draws action 1 of it; the tactics
    // cards show them too).
    std::string   m_sprName;        // +0x6B0
    std::string   m_actName;        // +0x6C0
    // +0x6D0 / +0x6E0 the battle sprite's .spr and .act names, set by
    // the #battlesprname / #battleactname tags of _playerData.scr
    // (NewGame); no reader found yet.
    std::string   m_battleSprName;
    std::string   m_battleActName;
    int           m_charId;         // +0x6F0 a character id: the battle frame
                                    // compares it with the MVP's
    CBattleActor* m_battleObj;      // +0x6F4 NULL outside battle
    // +0x6F8 meaning unknown; cleared when a battle starts. When set,
    // fire (element 3) skill and spell damage on the character is halved.
    int           m_flag6F8;
    // +0x6FC set by skill 0x78, whose text says it guards against stun;
    // read by CBattlePlayer::StateStep case 0x2717.
    int           m_flag6FC;
    // +0x700 speed minus the battle average, clamped to -50..150.
    int           m_speedGap;
    // +0x704..+0x7E0: the five-stat groups are separate fields, not
    // arrays: the copy constructor copies them
    // one by one, where an array would be one rep movsd.
    // +0x704 five base stats that Upitem2 items raise for good (the
    // level recompute reads them).
    int           m_baseStat0;
    int           m_baseStat1;
    int           m_baseStat2;
    int           m_baseStat3;
    int           m_baseStat4;
    // The level formula:
    int           m_stat99_0;      // +0x718 the five stats at level 99
    int           m_stat99_1;
    int           m_stat99_2;
    int           m_stat99_3;
    int           m_stat99_4;
    int           m_statStart0;   // +0x72C the starting values
    int           m_statStart1;
    int           m_statStart2;
    int           m_statStart3;
    int           m_statStart4;
    int           m_growFrom0;    // +0x740 the level growth starts at
    int           m_growFrom1;
    int           m_growFrom2;
    int           m_growFrom3;
    int           m_growFrom4;
    int           m_growEvery0;   // +0x754 levels per growth step
    int           m_growEvery1;
    int           m_growEvery2;
    int           m_growEvery3;
    int           m_growEvery4;
    float         m_growBy0;      // +0x768 growth per step
    float         m_growBy1;
    float         m_growBy2;
    float         m_growBy3;
    float         m_growBy4;
    int           m_exp;            // +0x77C experience points
    // +0x780 the five level-derived base stats, before the
    // equipment.
    int           m_str;            // +0x780
    int           m_vit;            // +0x784
    int           m_int;            // +0x788
    int           m_agi;            // +0x78C
    int           m_base5;           // +0x790; suggested rename: m_luck, but changed optimized builds
    // +0x794 five battle-time modifiers, cleared by ResetBattle.
    int           m_battleMod0;
    int           m_battleMod1;
    int           m_battleMod2;
    int           m_battleMod3;
    int           m_battleMod4;
    int           m_attack;         // +0x7A8 final attack
    int           m_defense;        // +0x7AC final defence (melee and magic)
    int           m_magicPower;     // +0x7B0 probably magic power (spell attack base)
    int           m_speed;          // +0x7B4 final speed
    int           m_critical;       // +0x7B8 shown as CRI by the equipment preview
    // +0x7BC five stat bonuses from Upitem and Downitem items (the stat
    // recompute adds them).
    int           m_itemBonus0;
    int           m_itemBonus1;
    int           m_itemBonus2;
    int           m_itemBonus3;
    int           m_itemBonus4;
    // +0x7D0 five battle percentages, set to 100 when a battle starts
    // and read by the stat recompute. The support spells set
    // [0] attack, [1] defence and [3] speed (battle_formula.cpp).
    int           m_battlePct0;
    int           m_battlePct1;
    int           m_battlePct2;
    int           m_battlePct3;
    int           m_battlePct4;
    int           m_weapon;         // +0x7E4 first of the eight equipment slots
    int           m_body;           // +0x7E8
    int           m_shield;         // +0x7EC
    // _playerData.scr fills the slots from #weapon, #armor, #shield,
    // #helmet (+0x7F0), #shoes (+0x7F4), #acc1 (+0x7F8), #acc2, #acc3.
    int           m_equip7F0;           // +0x7F0; suggested rename: m_head, but changed optimized builds
    int           m_equip7F4;           // +0x7F4; suggested rename: m_feet, but changed optimized builds
    int           m_neck;           // +0x7F8 probably the neck slot (#acc1)
    int           m_accessory1;     // +0x7FC
    int           m_accessory2;     // +0x800
};

// A battle enemy record E(k), 200 bytes, 6 of them.
struct CEnemyRecord
{
    // set and read the relative battle speed.
    void UpdateSpeedGap();
    int  GetSpeedGap();
    // only the battle object is cleared.
    CEnemyRecord() : m_battleObj(0) {}
    // written by hand,
    // in this order; +0x60 is not copied.
    CEnemyRecord& operator=(const CEnemyRecord& o)
    {
        m_status = o.m_status;
        m_battleObj = o.m_battleObj;
        m_name = o.m_name;
        m_type = o.m_type;
        m_sprName = o.m_sprName;
        m_actName = o.m_actName;
        m_aiType = o.m_aiType;
        m_hp = o.m_hp;
        m_maxHp = o.m_maxHp;
        m_bp = o.m_bp;
        m_maxBp = o.m_maxBp;
        m_level = o.m_level;
        m_element = o.m_element;
        m_attack = o.m_attack;
        m_stat6C = o.m_stat6C;
        m_magicDef = o.m_magicDef;
        m_magDefRate = o.m_magDefRate;
        m_speed = o.m_speed;
        m_speedGap = o.m_speedGap;
        m_luck = o.m_luck;
        m_reach = o.m_reach;
        m_isMagic[0] = o.m_isMagic[0];
        m_abilityId[0] = o.m_abilityId[0];
        m_isMagic[1] = o.m_isMagic[1];
        m_abilityId[1] = o.m_abilityId[1];
        m_isMagic[2] = o.m_isMagic[2];
        m_abilityId[2] = o.m_abilityId[2];
        m_isMagic[3] = o.m_isMagic[3];
        m_abilityId[3] = o.m_abilityId[3];
        m_isMagic[4] = o.m_isMagic[4];
        m_abilityId[4] = o.m_abilityId[4];
        m_expGain = o.m_expGain;
        m_goldGain = o.m_goldGain;
        m_tactics[0] = o.m_tactics[0];
        m_tactics[1] = o.m_tactics[1];
        m_tactics[2] = o.m_tactics[2];
        m_tactics[3] = o.m_tactics[3];
        return *this;
    }

    int           m_hp;             // +0x00
    int           m_maxHp;          // +0x04
    int           m_bp;             // +0x08 the second pool (BP)
    int           m_maxBp;          // +0x0C
    CBattleActor* m_battleObj;      // +0x10 NULL when the slot is free
    std::string   m_name;           // +0x14 monster name (event flags)
    std::string   m_type;           // +0x24 the monster's record name in
                                    //       the monster table
    std::string   m_sprName;        // +0x34 #sprname (2D monsters)
    std::string   m_actName;        // +0x44 #actname
    int           m_aiType;         // +0x54 #type (2 = defensive, battle-ai.md)
    int           m_level;          // +0x58
    int           m_status;         // +0x5C status bits, as C+0x69C
    int           m_60;             // +0x60 cleared at battle start (StartBattle)
    int           m_element;        // +0x64 element (5 = holy)
    int           m_attack;         // +0x68 physical attack
    int           m_stat6C;        // +0x6C physical defence (PhysDefense); suggested rename: m_defense, but changed optimized builds
                                    //       the defence spell scales it from #phyDef
    int           m_magicDef;       // +0x70 magic defence
    int           m_magDefRate;     // +0x74 #magDefRate
    int           m_speed;          // +0x78
    int           m_luck;           // +0x7C
    int           m_reach;          // +0x80 weapon reach, in tenths of a unit (005DE86B)
    // +0x84 five ability entries: non-zero = the id is a magic, 0 = a skill;
    // then the ability id (-1 = empty).
    int           m_isMagic[5];
    int           m_abilityId[5];   // +0x98
    int           m_expGain;        // +0xAC #expGain
    int           m_goldGain;       // +0xB0 #goldGain
    // +0xB4 the four #tactics numbers (behaviours) by HP band: 76 % and
    // more, 51-75 %, 26-50 %, 25 % and less.
    int           m_tactics[4];
    int           m_speedGap;       // +0xC4 as C+0x700 (005C22A6)
};

// +0x13C8C in CSession: the leader's position at the last snapshot (x
// and z). The constructor zeroes both.
struct CSnapshotPos
{
    CSnapshotPos() { x = 0; z = 0; }
    float x;
    float z;
};

// +0x15194 in CSession: what the battle AI decided for one fighter.
struct CAiDecision
{
    // no target, no skill/spell/item.
    void Reset()
    {
        m_target = NULL;
        m_id = -1;
    }

    int           m_action;         // +0x00 0 attack, 1 guard, 2 move, 3 item,
                                    //       4 escape, 9 magic, 10 skill
    int           m_id;             // +0x04 skill, spell or item id, -1 none
    CBattleActor* m_target;         // +0x08
    float         m_x;              // +0x0C move destination (action 2)
    float         m_z;              // +0x10
};

// A point on the battlefield (x, z), passed to the area item handlers.
// The name comes from the error string of UseItemPartyToArea.
struct posInfo
{
    posInfo(float x, float z) : m_x(x), m_z(z) {}
    float m_x;
    float m_z;
};

class CNameList;  // SkillList.h

// The equipment skill hooks (skill_session.cpp). An empty class:
// CSession holds one per character at +0x151AC (m_equipSkill[charId]),
// and the equip routine calls OnUnequip / OnEquip on the
// character's entry. The methods only use the global g_session.
class CEquipSkill
{
public:
    // empty; the new-game reset calls it for all 32.
    void Reset();
    // grant the skills that come with item `item`.
    void OnEquip(int charId, int item);
    // take them away again after `item` came off.
    void OnUnequip(int charId, int item);
};

class CSession
{
public:
    // reset the game data for a new game (inventory, play-time
    // base, party). Called once at start-up and by the title menu.
    // Loads _LvlFactorData, _LvlCalcData, _playerData, sysex,
    // _playerSkillMagic, _tactics and _splashweapon.
    void NewGame();
    // refresh party slot `slot` after a load or restart
    // (stats, battle sprite, equipment skills).
    void RefreshPartyMember(int slot);
    // the inventory count of item `id`, clamped to 0-255.
    int  GetItemCount(int id);
    // how many of item `id` the party owns: the inventory
    // count plus the copies the characters have equipped.
    int  GetOwnedCount(int id);
    // set the inventory count of item `id` (marks the
    // inventory changed; a non-zero count also enters the item diary).
    void SetItemCount(int id, int count);
    // The name lookups of the battle event scripts.
    // non-zero if a character has the English name `name`.
    int  IsCharacter(std::string name);
    // the id of the item with key `key`, or -1 (two error
    // boxes).
    int  FindItem(std::string key);
    // the slot of the enemy named `name` that has a battle
    // object, or -1.
    int  FindEnemy(std::string name);
    // non-zero while an enemy is still fighting (its state is
    // neither 0x2718 nor 0x2760).
    int  IsEnemyStanding();
    // take off what party slot `slot` wears in equipment
    // slot `index`.
    void Unequip(int slot, int index);
    // the count of item `id` in the inn storage.
    int  GetStoredCount(int id);
    // move up to `n` of item `id` from the inventory into the
    // inn storage (no upper limit; bug).
    void StoreItem(int id, int n);
    // move up to `n` of item `id` from the inn storage back
    // into the inventory.
    void TakeOutItem(int id, int n);
    // the carrying capacity (the sum of the members' C+0x24).
    int  GetCapacity();
    // the weight carried (each count times the item's m_supplyVolume).
    int  GetCarried();  // suggested rename: GetWeightTotal, but changed optimized builds
    // the captions of a character's three skill-point pools:
    // Fire / Wind / Earth for sizz and sizz2, Fire / Water / Earth for ai,
    // I.S.P / E.S.P / P.S.P for everyone else.
    void GetSpLabels(std::string name, std::string& a, std::string& b,
                     std::string& c);
    // nonzero when the party carries more than it may (0 when
    // the script variable _disablesupplylimit is 1).
    int  IsOverweight();
    // The script gifts.
    // add `count` of item `id` to the inventory.
    void AddItem(int id, int count);
    // put `count` of item `id` in the inventory, without the
    // diary entry AddItem also raises.
    void AddToInventory(int id, int count);
    // add `gold` to the money (no limit check).
    void AddGold(int gold);
    // the battle event commands dropitem and
    // dropgold.
    void DropItem(int id, int count);
    void DropGold(int gold);
    // The party commands of a cutscene.
    // the character id of `name`.
    int  FindCharacter(std::string name);  // suggested rename: GetPlayerId, but changed optimized builds
    // non-zero if the character named `name` is in the party
    // and not knocked out.
    int  IsPartyMemberUp(std::string name);
    // add a character to the party; 0 when it cannot join.
    int  JoinParty(int charId);
    // empty bodies with one argument, no caller
    // found.
    void EmptyHook1(int a);
    void EmptyHook2(int a);
    // two more empty bodies with one argument.
    void EmptyHook3(int a);
    void EmptyHook4(int a);
    // two more empty one-argument bodies.
    void EmptyHook5(int a);
    void EmptyHook6(int a);
    // restore every party member (battle `healall`).
    void HealAll();
    // whether the named character is in the party.
    int  IsInParty(const std::string& name);
    // a random living party fighter, or null.
    CBattleActor* RandomPartyFighter();
    // take a character out of the party.
    void LeavePlayer(int charId);
    // the party slot of a character.
    int  GetPartySlot(int charId);  // suggested rename: GetPartyId, but changed optimized builds
    // make the member in `slot` the leader.
    void SetLeader(int slot);
    // raise diary scrap `index` to at least `level`.
    void SetScrap(int index, int level);
    // raise item diary entry `index` to `level`
    // (event command getdiaryitem).
    void SetDiaryItem(int index, int level);
    // `savestate`, move money and inventory into the stash
    // and zero the carried amounts.
    void SaveState();  // suggested rename: StashInventory, but changed optimized builds
    // `joinstate`, add the stash back, clear it and set
    // G+0x180AC = 1.
    void JoinState();  // suggested rename: RestoreStash, but changed optimized builds
    // debug helpers with no callers: re-run every
    // member's level-up grants as if at level 99, and mark every spell
    // learned for sizz, sizz2 and ai.
    void GrantAllLevels();
    void LearnAllSpells();
    // bind the default keys.
    void SetDefaultKeys();
    // swap party slot `slot` with the slot before /
    // after it (the move menu of UIStatusTab).
    void MoveMemberUp(int slot);
    void MoveMemberDown(int slot);
    // put a summon on the field for the fighter (index,
    // isPlayer). Kinds 0-5 come from skills 0xB0-0xB5, kind 6 from
    // spell 0x3D.
    void SpawnRecall(int index, int isPlayer, int kind);
    // a speed `base` scaled for fighter (index, isPlayer).
    float ScaleSpeed(float base, int index, int isPlayer);
    // a weapon swing of fighter (index, isPlayer) at its
    // target, with the damage scaled by `scale`.
    void Swing(int index, int isPlayer, float scale);
    // the four melee
    // resolvers Swing picks by side: player on enemy, player on player,
    // enemy on enemy, enemy on player.
    void PlayerHitEnemy(int src, int dst);
    void PlayerHitPlayer(int src, int dst);
    void EnemyHitEnemy(int src, int dst);
    void EnemyHitPlayer(int src, int dst);
    // adds n to party slot s's gauge (double with the
    // P-셔츠 body armour), capped at 100.
    void AddGauge(int slot, int n);
    // the attack power of fighter (index, isPlayer), sent back
    // when an after-image takes the swing.
    int  AttackPower(int index, int isPlayer);
    // cast the fighter's spell or skill.
    void CastMagic(int index, int isPlayer);
    void CastSkill(int index, int isPlayer);
    // the per-frame status tick (poison and the like) of
    // fighter (index, isPlayer).
    void ProcessException(int index, int isPlayer);
    // set the event flag "__turn" + name + n (the battle
    // scripts react to it).
    void SetTurnFlag(std::string name, int n);
    // the battle object of fighter (index, isPlayer), or NULL.
    CBattleActor* GetBattleObject(int index, int isPlayer);
    // the battle object of the fighter called `name` (party
    // first, then the enemies), or NULL.
    CBattleActor* FindBattleObject(std::string name);
    // a plain (weapon) hit from one fighter on another. Does
    // nothing when illusion is set.
    void MeleeHit(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                  int kind, CActor* sender, int illusion);
    // an item used by one fighter on another: reads the item's
    // target kind and applies it.
    // Called when a thrown item arrives.
    void UseItem(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                 int item, CActor* sender, int illusion);
    // session_formula.cpp: the rest of the item use. Only the
    // three ...ToArea/Unspecified/Environment names of the party side come
    // from the binary (error strings); the others follow that pattern.
    // the item frame of a fighter's item action: pay the item,
    // throw it (a CBattleItem) and show its name.
    void ThrowItem(int index, int isPlayer);
    void UseItemPartyToParty(int partyId, int targetSlot, int itemId);     // 005E134D
    void UseItemPartyToAllParty(int partyId, int itemId);                // 005E2833
    void UseItemPartyToEnemy(int partyId, int enemyId, int itemId);      // 005E2878
    void UseItemPartyToAllEnemies(int partyId, int itemId);              // 005E3078
    void UseItemPartyToArea(int partyId, int itemId, posInfo& pos);      // 005E30CB
    void UseItemPartyToUnspecified(int partyId, int itemId);             // 005E30E2
    void UseItemPartyToEnvironment(int partyId, int itemId);             // 005E30F9
    void UseItemEnemyToParty(int enemyId, int targetSlot, int itemId);     // 005E3110
    void UseItemEnemyToAllParty(int enemyId, int itemId);                // 005E39E0
    void UseItemEnemyToEnemy(int enemyId, int targetId, int itemId);     // 005E3A25
    void UseItemEnemyToAllEnemies(int enemyId, int itemId);              // 005E40F9
    void UseItemEnemyToArea(int enemyId, int itemId, posInfo& pos);      // 005E414C
    void UseItemEnemyToUnspecified(int enemyId, int itemId);             // 005E4159
    void UseItemEnemyToEnvironment(int enemyId, int itemId);             // 005E4166

    // Helpers used by the item code.
    // take n of item `id` from the inventory (never below 0).
    void RemoveItem(int id, int n);
    // set the event flags "__itemuse" + a + b and
    // "__itemattack" + a + b.
    void SetItemUseFlag(std::string a, std::string b);
    void SetItemAttackFlag(std::string a, std::string b);
    // set "__equipuse" + a + b to 1 and
    // "__equiprelease" + a + b to 0, or the reverse.
    void SetEquipUseFlag(std::string a, std::string b);
    void SetEquipReleaseFlag(std::string a, std::string b);
    // the level of fighter (index, isPlayer).
    int  GetLevel(int index, int isPlayer);
    // the defence element of fighter (index, isPlayer).
    int  DefenseElement(int index, int isPlayer);
    // The base damage from attack, defence and the two levels.
    int  BaseDamage(int attack, int atkLevel, int defence, int defLevel,
                    int atkIsPlayer, int defIsPlayer);
    // the hit effect (0xCA-0xCD) of a weapon hit on `actor`,
    // by the weapon's stat 7 for a party member.
    void HitEffect(int index, int isPlayer, CArcturusActor* actor);
    // damage * the element table percentage / 100.
    int  ElementDamage(int damage, int atkElement, int defElement);
    // the height (y) of fighter (index, isPlayer).
    float GetHeight(int index, int isPlayer);
    // +20 % from 10 units above the target, -20 % from 10 below.
    int  HeightBonus(int damage, float srcHeight, float dstHeight);
    // +10 % from 10 units above the target, -10 % from 10
    // below (the skill version of HeightBonus).
    int  HeightSpread(int damage, float srcHeight, float dstHeight);  // suggested rename: HeightBonusSkill, but changed optimized builds
    // the scarab revival, called by the dead state (0x272B) of
    // a party fighter at frame 600.
    void ScarabRevive(int index, int isPlayer);
    // does a weapon hit land? 0 a miss, 1 a hit, 2 a critical.
    int  HitTest(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer);
    // the damage of a weapon hit.
    int  MeleeDamage(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer);
    // the physical defence of a fighter.
    int  PhysDefense(int index, int isPlayer);
    // the speed (a float) and the attack element
    // of a fighter.
    float BattleSpeed(int index, int isPlayer);
    int  AttackElement(int index, int isPlayer);
    // set (on = 1) or clear one status bit of a
    // character or of an enemy record.
    void SetStatus(CCharRecord* c, int bit, int on);
    // set the event flag "__condition" + name + status name
    // for each status bit set in `status` (from status `only` on and
    // just the first one when `only` is not 0), or "__condition" + name
    // + "NOTHING" when none is set.
    void SetConditionFlags(const std::string& name, int status, int only);
    // does character c / enemy record e have any
    // of the status bits in `mask`?
    int  HasCharStatus(CCharRecord* c, int mask);
    int  HasEnemyStatus(CEnemyRecord* e, int mask);
    // show the status words of character c (with
    // its name and status bits).
    void ShowCharStatus(CCharRecord* c, int only);
    // the same for enemy record e (name +0x14, status +0x5C).
    void ShowEnemyStatus(CEnemyRecord* e, int only);
    // set entry `index` of m_diary1247C /
    // m_diary1287C to 1.
    void MarkDiary1247C(int index);
    void MarkDiary1287C(int index);
    // set monster diary entry `index` (G+0x1147C) to `value`
    // (event command getdiarymonster; battles set 2).
    void SetDiaryMonster(int index, int value);
    // build the battle sprite paths of character `id`
    // (C+0x6D0/+0x6E0).
    void BuildBattleSprite(int id);
    // swap party slot `slot` with the last slot.
    void SwapToLast(int slot);
    // move character `id` from the party to the bench
    // (bug); move it back into the party.
    void WaitPlayer(int id);
    void GetupPlayer(int id);
    // 1 if fewer than 4 living members would wear the scarab
    // accessory with n fighters.
    int  CheckScarab(int n);
    void SetEnemyStatus(CEnemyRecord* e, int bit, int on);

    // a spell hit from one fighter on another (the magic
    // damage). Does nothing when illusion is set.
    void MagicHit(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                  int spell, CActor* sender, int illusion);
    // a skill hit from one fighter on another (the skill
    // damage). The same arguments as MagicHit.
    void SkillHit(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                  int skill, CActor* sender, int illusion);
    // battle_formula.cpp: the spell side of the battle.
    // the heal and cure spells (and casting from the diary).
    void SupportMagic(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                      int spell);
    // what a spell does to its target.
    void MagicEffect(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                     int spell, CActor* sender);
    // the damage of an attack spell.
    int  MagicDamage(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                     int spell);
    // fourteen empty methods (four or three int
    // arguments) with no callers; see battle_formula.cpp.
    void Empty5E8512(int a, int b, int c, int d);
    void Empty5E851F(int a, int b, int c, int d);
    void Empty5E852C(int a, int b, int c);
    void Empty5E8539(int a, int b, int c);
    void Empty5E8546(int a, int b, int c, int d);
    void Empty5E8553(int a, int b, int c);
    void Empty5E8560(int a, int b, int c);
    void Empty5E856D(int a, int b, int c, int d);
    void Empty5E857A(int a, int b, int c, int d);
    void Empty5E8587(int a, int b, int c);
    void Empty5E8594(int a, int b, int c);
    void Empty5E85A1(int a, int b, int c, int d);
    void Empty5E85AE(int a, int b, int c);
    void Empty5E85BB(int a, int b, int c);
    // may character `charId` (not a party slot) learn `spell`?
    int  CanLearnMagic(int charId, int spell);
    // the event commands addmagic and the reverse.
    void AddMagic(int charId, std::string name);
    void ForgetMagic(int charId, std::string name);
    // teach or forget a skill by name (skill users
    // only).
    void LearnSkill(int charId, std::string name);
    void ForgetSkill(int charId, std::string name);
    // non-zero if an item with key `key` is in any of the
    // character's equipment slots.
    int  HasEquipped(int charId, const char* key);
    // the level-up grants of character `c`;
    // the ids of some of the skills and spells it teaches are added to
    // `learned`. `all` grants as if at level 99.
    void LevelSkills(CCharRecord* c, CNameList* learned, bool all);
    // magic defence and magic attack of a fighter.
    int  MagicDefense(int index, int isPlayer);
    int  MagicAttack(int index, int isPlayer, int spell);
    // -1 either way. No callers.
    int  NoMagic(int index, int isPlayer);
    // the strongest / weakest spell the fighter
    // can cast, or -1. No callers.
    int  StrongestMagic(int index, int isPlayer);
    int  WeakestMagic(int index, int isPlayer);
    // does the fighter have spell `spell`?
    int  HasMagic(int index, int isPlayer, int spell);
    // has character `charId` learned `spell` (0 when `check`
    // is 0)?
    int  KnowsMagic(int charId, int check, int spell);
    // set the event flag "__death" + name.
    void SetDeathFlag(std::string name);
    // set the event flag "__magicattack" + a + b.
    void SetMagicAttackFlag(std::string a, std::string b);
    // set the event flag "__skillattack" + a + b.
    void SetSkillAttackFlag(std::string a, std::string b);
    // recompute the battle speed figures of every fighter.
    void UpdateBattleSpeeds();
    // nonzero for the special bosses among the enemies
    int  IsBoss(int enemyIndex);
    // the damage of an attack skill.
    int  SkillDamage(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                     int skill);
    // skill_fx.cpp: the skill side of the battle.
    // the cure skills 0x71-0x7B.
    void SupportSkill(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                      int skill);
    // what a skill does to its target.
    void SkillEffect(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                     int skill, CActor* sender);
    // empty, no callers.
    void Empty5EFED7(int a, int b, int c, int d);
    void Empty5EFEE4(int a, int b, int c, int d);
    void Empty5EFEF1(int a, int b, int c);
    void Empty5EFEFE(int a, int b, int c);
    void Empty5EFF0B(int a, int b, int c, int d);
    void Empty5EFF18(int a, int b, int c);
    void Empty5EFF25(int a, int b, int c);
    void Empty5EFF32(int a, int b, int c, int d);
    void Empty5EFF3F(int a, int b, int c, int d);
    void Empty5EFF4C(int a, int b, int c);
    void Empty5EFF59(int a, int b, int c);
    void Empty5EFF66(int a, int b, int c, int d);
    void Empty5EFF73(int a, int b, int c);
    void Empty5EFF80(int a, int b, int c);
    void Empty5F0222(int a, int b);
    void Empty5F022F(int a, int b);
    void Empty5F023C(int a, int b);
    void Empty5F0249(int a, int b);
    // the strongest / weakest skill the fighter can
    // use, or -1. No callers.
    int  StrongestSkill(int index, int isPlayer);
    int  WeakestSkill(int index, int isPlayer);
    // the skill attack of a fighter.
    int  SkillAttack(int index, int isPlayer, int skill);
    // skill damage without the level and defence steps.
    int  SkillDamageFlat(int srcIndex, int srcIsPlayer, int dstIndex, int dstIsPlayer,
                         int skill);
    // does the fighter have skill `skill`?
    int  HasSkill(int index, int isPlayer, int skill);
    // has character `charId` learned `skill` (0 when `check`
    // is 0)?
    int  KnowsSkill(int charId, int check, int skill);

    // Used by RunDecision.
    CBattleActor* PartyBattleObj(int slot);                 // 005D20B8
    void PayMagicCost(int slot, int magic);                 // 005CF471
    void PaySkillCost(int slot, int skill);                 // 005D049E

    // battle_ai.cpp: the battle AI. `index` is an
    // enemy record, or a party slot when isPlayer is set.
    void AiDecide(int index, int isPlayer);                 // 005DAD10
    void AiSetAbilityAction(int k, int slot);               // 005DB21D
    void AiPickAbilityTarget(int index, int isPlayer);      // 005DB266
    void AiTryAbility(int k, int tries);                    // 005DB527
    void AiTryAbilityOfKind(int k, int kind, int mode);     // 005DB5B7
    void AiChooseSupport(int k, int isPlayer);              // 005DB944
    void AiChooseAttack(int index, int isPlayer);           // 005DBFDA
    CBattleActor* RandomEnemyFighter();                     // 005DCD17
    CBattleActor* RandomOtherEnemy(int index, int isPlayer);         // 005DD059
    CBattleActor* RandomOtherPartyFighter(int index, int isPlayer);  // 005DD2B3
    CBattleActor* ReadiestEnemy(float range, int index, int isPlayer);        // 005DD54F
    CBattleActor* ReadiestPartyFighter(float range, int index, int isPlayer); // 005DD733
    CBattleActor* NearestEnemy(int index, int isPlayer);             // 005DD91B
    CBattleActor* NearestPartyFighter(int index, int isPlayer);      // 005DDAC9
    CBattleActor* StrongestEnemy();                         // 005DDC79
    CBattleActor* StrongestPartyFighter();                  // 005DDD60
    CBattleActor* WeakestEnemy();                           // 005DDE3B
    CBattleActor* MostDrainedPartyFighter();               // 005DDF39
    CBattleActor* WeakestPartyFighter();                    // 005DE0C0
    CBattleActor* FastestEnemy();                           // 005DE1BC
    CBattleActor* FastestPartyFighter();                    // 005DE2A3
    CBattleActor* HealthiestEnemy();                       // 005DE37E
    CBattleActor* HealthiestPartyFighter();                 // 005DE47C
    int  IsTargeted(int index, int isPlayer);               // 005DE578
    CBattleActor* PartyCounterTarget(int slot);             // 005DE6AB
    CBattleActor* EnemyCounterTarget(int k);                // 005DE7A6
    float AttackReach(int index, int isPlayer);             // 005DE86B
    int  IsSplashWeapon(int item);                          // 005DE8F9
    void ShootBullet(int index, int isPlayer);              // 005DE94B
    CBattleActor* UndeadPartyFighter();                     // 005DEA01
    CBattleActor* HealTarget(int isPlayer);                 // 005DEACB
    CBattleActor* UnaffectedPartyFighter();                 // 005DED18
    CBattleActor* UnaffectedEnemy();                        // 005DEDDE
    CBattleActor* CentralPartyFighter();                    // 005DEEB0
    int  IsOutsideArena(int k);                             // 005DF02B
    CBattleActor* WeakestDefensePartyFighter();             // 005DF11D
    CBattleActor* LowestStatEnemy();                        // 005DF210
    void AiUseFood(int slot, int isPlayer);                 // 005DF301
    void AiAttack(int index, int isPlayer);                 // 005DF43B behaviour 0
    void AiAttackReady(int index, int isPlayer);            // 005DF8C7 behaviour 1
    void AiDefend(int index, int isPlayer);                 // 005DFCA4 behaviour 2
    void AiByAverageLevel(int index, int isPlayer);         // 005DFE5D behaviour 3
    void AiFlee(int index, int isPlayer);                   // 005E03FC behaviour 4
    void AiPanic(int index, int isPlayer);                  // 005E0605 behaviour 5
    void AiEmil(int index, int isPlayer);                   // 005E0B0B behaviour 6
    void AiBoss(int index, int isPlayer);                   // 005E0C20 behaviour 7

    // nonzero if character `charId` (not a party slot) may
    // equip item `item`.
    int  CanEquip(int charId, int item);
    // put `item` into the equipment slot its type selects on
    // the record `c` and recompute its stats. The battle
    // equipment preview calls it on a scratch copy of the record.
    void EquipByType(int partySlot, int item, CCharRecord* c);
    // nonzero if party slot `slot` can pay for spell `spell`;
    // otherwise *why says what is missing.
    int  CanCast(int slot, int spell, int* why);
    // the cost percentage of skill (or, with isMagic, spell)
    // `index` for character `charId`.
    int  CostPercent(int charId, int index, int isMagic);
    // nonzero if party slot `slot` has the points for skill
    // `skill`.
    int  CanUseSkill(int slot, int skill);
    // nonzero if party slot `slot` has a weapon equipped
    int  HasWeapon(int slot);
    // the partner of a cooperative spell for `member`
    CBattleActor* FindPartner(CBattleActor* member);
    // equip item `item` on party slot `slot`; zero if it cannot
    // be equipped.
    int  Equip(int slot, int item);
    // the flee roll, nonzero when the party gets away
    int  TryEscape();

    // go back to the place of the last snapshot: clear the
    // time attack, set the arrival point from the snapshot and change
    // to the snapshot's map.
    void GoToSnapshot();
    // the play-time clock in "seconds", built from
    // GetSystemTime.
    int  GetClock();

    // builds the members; the body is empty. The destructor
    // is the implicit one.
    CSession();

    // write the whole session to a .sav file.
    bool SaveGame(const char* path);
    // read a .sav file; false if it is not a valid save.
    bool LoadGame(const char* path);

    // +0x000 the experience table: 99 ints, the experience needed for
    // each level step.
    int          m_expTable[99];
    // +0x18C max HP by level (index level - 1).
    int          m_maxHpTable[99];
    // +0x318 the field frame object. CArcturusFrame::Begin sets it and
    // nothing reads it.
    class CArcturusFrame* m_frame;
    int          m_playBase;        // +0x31C GetClock() when the play time was 0
    int          m_money;           // +0x320
    int          m_stashMoney;      // +0x324 money put away by savestate
    int          m_playTime;        // +0x328 seconds played
    std::map<std::string, int> m_vars;  // +0x32C script variables
    // +0x33C the battle-local variables of the battle event scripts and
    // +0x34C the battle event flags ("__death" + name and so on), both
    // erased when a scene ends.
    std::map<std::string, int> m_battleVars;
    std::map<std::string, int> m_eventFlags;
    CCharRecord  m_chars[32];       // +0x35C
    int          m_party[6];        // +0x103DC party slot -> character id
    // The bench: members out of the party (WaitPlayer adds one,
    // GetupPlayer takes one back).
    int          m_bench[32];       // +0x103F4 character ids

    // An int: the follower tick reads all four bytes; the
    // save index copies the low byte into a char.
    int          m_partySize;       // +0x10474
    int          m_benchSize;       // +0x10478

    // The diary levels, one per entry; 0 means not seen yet
    int          m_itemDiary[1024];    // +0x1047C by item id
    int          m_monsterDiary[1024]; // +0x1147C by monster index
    // +0x1247C / +0x1287C two more 256-entry tables, unknown use. NewGame
    // clears 1024 entries of each, which runs on into m_scrapDiary
    // (cleared anyway).
    int          m_diary1247C[256];
    int          m_diary1287C[256];
    int          m_scrapDiary[1024];   // +0x12C7C by scrap entry
    std::string  m_snapshotMap;     // +0x13C7C map of the last snapshot
    CSnapshotPos m_snapshotPos;     // +0x13C8C the leader's position
    int          m_snapshotYaw;     // +0x13C94 the camera yaw, whole degrees
    int          m_lastSaveSlot;    // +0x13C98 slot saved or loaded last, -1 if none

    CEnemyRecord m_enemies[6];      // +0x13C9C
    int          m_enemyCount;      // +0x1414C (00E41A24) enemies in the battle
    int          m_battlePartyCount; // +0x14150 (00E41A28) fighters in the battle party
    // The battle speeds of the live fighters.
    int          m_avgSpeed;        // +0x14154
    int          m_maxSpeed;        // +0x14158
    int          m_minSpeed;        // +0x1415C
    // +0x14160 the level-gap table: 25 numbers from _LvlFactorData.scr.
    // Percent points added for a gap of 1..25.
    int          m_levelFactor[25];

    // +0x141C4 the 32-byte option block, saved raw.
    // The option page (UIOptionPane) reads and writes it.
    int          m_cdVolume;        // +0x141C4 raw CD-audio mixer volume (new game)
    int          m_volume;          // +0x141C8 wave-out volume, the option slider
    int          m_font;            // +0x141CC font number (font\arcjapan%d.dat)
    int          m_skin;            // +0x141D0 UI skin (desktop%d.bmp)
    BYTE         m_pad141D4[0x141DC - 0x141D4];
    int          m_frameSkip;       // +0x141DC 0 auto, 1-4 the radios 60 / 30 / 20 / 15
    int          m_keyScheme;       // +0x141E0 control scheme 1-6 (control-schemes.md)
    // +0x141E4 the four preset tactic words (party tactics 1-4, the same
    // packing as CCharRecord::m_customTactic), set by NewGame.
    int          m_tacticPreset[4];
    // +0x141F4 the splash weapons from the #splashweapon list, one item
    // id per entry, ended by 0.
    int          m_splashWeapons[1000];
    CAiDecision  m_decision;        // +0x15194
    int          m_hitResult;     // +0x151A8 the last HitTest result (TU 89)
    CEquipSkill  m_equipSkill[32];  // +0x151AC by character id (TU 52)
    int          m_storage[1000];   // +0x151CC the item warehouse, count by item id
    int          m_inventory[1000]; // +0x1616C carried count by item id
    int          m_stash[1000];     // +0x1710C savestate stash, count by item id
    // +0x180AC set when the inventory changes: the weight check
    // then recomputes +0x180B0, its cached "over the weight limit".
    int          m_invChanged;
    int          m_overWeight;      // +0x180B0
};

extern CSession g_session;          // 00E2D8D8

// the placeholder item of each equipment slot (by slot index,
// as CCharRecord's slot getters); any item id up to 6 counts as empty.
extern const int g_emptyEquip[8];

// the nine status names ("__condition" event keys); built
// and destroyed in the session unit.
extern std::string g_statusNames[9];

#endif // ARC_SESSION_H
