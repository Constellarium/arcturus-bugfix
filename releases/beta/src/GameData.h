// GameData.h - the game's global state (declarations only for now).
// The party, inventory and flags live in one big global at 00571408; its
// functions come with the party/inventory code (trial 00465220 and on).
// Used so far by the field script (variables, money, item counts), the
// context (party) and the battle set-up.

#ifndef TRIAL_GAMEDATA_H
#define TRIAL_GAMEDATA_H

#include "Common.h"

class CActor;

// One character record: the table at 00571420 holds 32 of them, 0xDC bytes
// each (three are set up by CGameData::Reset). Only the parts that the field
// code reads are named; the numbers (levels, stats, equipment as item table
// indices) are padding for now.
struct CCharacter
{
    char m_title[0x14];             // +0x00 the name shown in the game (Korean, "시즈")
    char m_name[0x14];              // +0x14 the name the scripts and FindCharacter use ("sizz", "maria", "elluard"):
                                    //       the actors of the party are called by it ("sizz::Msg")
    int  m_x28;                     // +0x28 0 at the start
    int  m_x2C;                     // +0x2C 1 at the start
    int  m_x30;                     // +0x30 20 at the start
    int  m_hp;                      // +0x34 current hit points
    int  m_maxHp;                   // +0x38 hit points at most
    int  m_bp;                      // +0x3C skill points ("B.P."; 기술포인트)
    int  m_maxBp;                   // +0x40
    int  m_mp[3][2];                // +0x44 magic points ("마법포인트") of three kinds: current, most
    int  m_special;                 // +0x5C the special gauge, 0 to 100; at 100 the special menus open
    int  m_x60[10];                 // +0x60 ten more numbers (stats)
    int  m_equip[8];                // +0x88 item table indices: weapon, armor, shield, hat, shoes and three accessories
    int  m_xA8;                     // +0xA8
    char m_sprName[0x14];           // +0xAC the field sprite ("sizz.spr")
    char m_actName[0x14];           // +0xC0 the animation file ("sizz.act")
    int  m_index;                   // +0xD4 the character's own number (0, 1, 2); the menu's party
                                    //       icon uses it as its id
    char m_padD8[4];                // +0xD8
    // Beta: the record is 0x154 bytes (CGameData::FindCharacter 0046C62B steps by
    // 0x154; trial 0xDC). Where the 0x78 extra bytes sit is not known: padding at the
    // end (layout guess).
    char m_betaPad[0x74];
    CActor* m_actor;                // +0x150 Beta: the character's battle actor (script commands read
                                    //  g_gameData + 0x18 + i * 0x154 + 0x150, i.e. +0x168)
};

// A monster of the table at *00571294 (00571290 entries of 0xA4 bytes), found by name.
struct CMonsterInfo
{
    char m_name[0x1C];              // +0x00 the monster's name
    char m_sprName[0x28];           // +0x1C the battle sprite file
    char m_actName[0x28];           // +0x44 its animation file
    int  m_hp;                      // +0x6C hit points
    char m_pad70[0xA4 - 0x70];
};
extern CMonsterInfo* g_monsters;    // 00571294
extern int g_monsterCount;          // 00571290
// 00464EE0 (trial 0045C2B0): the index of the monster called `name`; "Monster Not Found"
// boxes and -1 when there is none.
int FindMonster(const char* name);
// 00464D40 (trial 0045C110): read the monster table from `file`; 1 when it is a good file.
int LoadMonsters(const char* file);

// One entry of the battle's enemy table (CGameData::m_enemies, Beta 00582CA4); a battle
// enemy points at its entry (CBattleEnemy::m_slot). Beta: 0x104 bytes. Layout from the
// Beta's reads and from CArcturusContext::MakeCloneEnemy 0043B4D0, which copies an entry
// field by field (three strcpy'd strings); names other than the hit points and the
// actor are inferred.
// The part from +0x14 on (kept as a nested struct: the flat struct moves one scheduled
// load in UIDesktop::DrawSprites).
struct CEnemyStats
{
    char m_name[0x14];              // entry +0x14
    int  m_x28;                     // entry +0x28
    int  m_x2C;                     // entry +0x2C
    char m_sprName[0x50];           // entry +0x30 (inferred: a file name)
    char m_actName[0x50];           // entry +0x80 (inferred: a file name)
    int  m_xD0;                     // entry +0xD0
    int  m_xD4;
    int  m_xD8;
    int  m_attack;                  // entry +0xDC what the enemy's hit takes (passed with message 0x2714)
    int  m_xE0;
    int  m_xE4;
    int  m_xE8;
    int  m_speed;                   // entry +0xEC walking speed, x 0.005 .. 0.015 per tick
    int  m_xF0;
    int  m_xF4;
    int  m_xF8;
    int  m_xFC;
    int  m_x100;
};

struct CEnemySlot
{
    int  m_hp;                      // +0x00 current hit points
    int  m_maxHp;                   // +0x04
    int  m_x08;                     // +0x08
    int  m_x0C;                     // +0x0C
    CActor* m_actor;                // +0x10 the battle actor (cleared when it is gone)
    CEnemyStats m_stats;            // +0x14
};
// The game's whole state in one global (00571408): money, the script's
// variables, the three party members' records, the party order and the item
// counts. Everything the new game sets up is in Reset (trial 00465220, not written
// yet); the gaps are tables Reset or the menus fill that are not decoded yet.
class CGameData
{
public:
    // trial 00465220: set up a new game: the three party members' records, the
    // party order (one member), the empty variable list and item counts.
    void Reset();

    // 0046C5C0 (trial 00465130): the index of the character whose shown name is `name`
    // (the 32 records are searched in order), or -1.
    int  FindCharacter(std::string name);

    // What the desktop's pop-up lines do ("move up" 0, "move down" 1, "use"
    // 2): empty in the trial. UIDesktop::OnLeftDown 00468A75 calls them on
    // g_gameData with the line's arguments; the linker folded them into
    // the empty trial 00467B60 (ret 4) and trial 00465830 (ret 8).
    void MovePartyUp(int row);      // 0046DF80 (Beta: a body; empty in the trial)
    void MovePartyDown(int row);    // 0046DFB0
    // Beta battle hooks (placeholder names; written from the Beta bytes): what the
    // battle does to the party's and the enemies' actors, by the action kind.
    void HitEnemy(int character, int enemy, int kind);      // 0046DC60
    void CharacterEffect(int character, int target, int kind);  // 0046DCE0
    void CharacterPose(int character, int unused, int kind);    // 0046DD60
    void CharacterSummon(int character, int kind, int unused);  // 0046DDC0
    void EnemyEffect(int unused, int enemy, int kind);      // 0046DE60
    // Beta session methods (names from the error texts, "CSession::JoinPlayer", ...):
    void JoinPlayer(int character);         // 0046DE90
    void LeavePlayer(int character);        // 0046DED0
    void MakeLeader(int row);               // 0046DF50 (placeholder name: swaps row and the first)
    void AddGold(int amount);               // 0046DFE0
    void AddItem(int item, int count);      // 0046DFF0
    void DropItem(int item, int count);     // 0046E010
    void DropGold(int amount);              // 0046E040
    void UseItem(int row, int arg);

    int  m_gold;                    // +0x0000 00571408 "#gold"
    int  m_x04;                     // +0x0004
    // 00571410: the variables that "set" / "inc" / "dec" / "add" / "sub" of the
    // field and battle scripts write, by name. A variable that was never
    // set reads 0. Reset empties it.
    std::map<std::string, int> m_vars;      // +0x0008
    CCharacter m_chars[32];         // +0x0018 00571420 (32 * 0xDC ends exactly at m_partyOrder)
    int  m_partyOrder[6];           // +0x1B98 00572FA0 character index of each party place
    int  m_partySize;               // +0x1BB0 00572FB8
    CEnemySlot m_enemies[6];        // +0x1BB4 00572FBC the battle's enemy table
    char m_pad1DC4[4];              // +0x1DC4
    int  m_itemCounts[1000];        // +0x1DC8 005731D0 how many of each item the party owns, by item index
    int  m_x2D68[100];              // +0x2D68 00574170 cleared by Reset
};

extern CGameData g_gameData;        // 00571408

// The item table: 005711CC entries of 0xC0 bytes at *005711D0 (the name is
// the first member; the rest is the item's data, not decoded yet).
struct CItemInfo
{
    char m_name[1];                 // +0x00 the item's name, a string that starts here (its room is not known)
    char m_pad01[0x14 - 1];
    int  m_kind;                    // +0x14 what kind of item: 7-8 recovery, 9 and 12 attack, 14 valuables,
                                    //       15 catalysts, 10, 11 and 13 others (the item list's tabs)
    char m_pad18[0x68 - 0x18];
    char m_picture[1];              // +0x68 the name of the picture "Item\<name>" the message shows after "getitem"
    char m_pad69[0x94 - 0x69];
    int  m_weight;                  // +0x94 Beta: what one of it weighs (UIDesktop::DrawSprites 00470870 adds
                                    //  count * weight of the items carried and of the members' equipment)
    int  m_x98;                     // +0x98
    int  m_bonus[6];                // +0x9C Beta: what wearing it adds to the max B.P. and the five
                                    //  numbers at +0x60 (UIEquipPane::DrawSprites 0045C180)
    char m_padB4[0xC0 - 0xB4];
};
extern CItemInfo* g_items;          // 005711D0
extern int g_itemCount;             // 005711CC
// 0045AA90 (trial 00454DD0): the index of the item called `name`; boxes "Item Not Found" and
// the name, and returns -1, when there is none.
int FindItem(const char* name);

// 005713E8: set to 1 by "joinparty"; the field menu tests and clears it.
extern int g_partyChanged;


// Where the player appears on the next map (placeholder names; three
// separate floats, x at the highest address).
extern float g_startX;              // 005702D0
extern float g_startY;              // 005702CC
extern float g_startZ;              // 005702C8
extern float g_startYaw;            // 005702D4 the camera yaw on the next map

// The CD track the map asks for ("playcd"); the code that would start it is
// empty in this build (EmptyVirtual).
extern int g_cdTrack;               // 0048F2E0

#endif // TRIAL_GAMEDATA_H
