// GameData.h - the game's global state (declarations only for now).
// The party, inventory and flags live in one big global at 00571408; its
// functions come with the party/inventory code (00465220 and on).
// Used so far by the field script (variables, money, item counts), the
// context (party) and the battle set-up.

#ifndef TRIAL_GAMEDATA_H
#define TRIAL_GAMEDATA_H

#include "Common.h"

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
// 0045C2B0: the index of the monster called `name`; "Monster Not Found"
// boxes and -1 when there is none.
int FindMonster(const char* name);
// 0045C110: read the monster table from `file`; 1 when it is a good file.
int LoadMonsters(const char* file);

// One entry of the battle's enemy table, 0x58 bytes (CGameData::m_enemies).
struct CEnemySlot
{
    char m_pad00[0x14];
    int  m_hp;                      // +0x14 current hit points
    int  m_maxHp;                   // +0x18
    char m_pad1C[0x58 - 0x1C];
};
// The game's whole state in one global (00571408): money, the script's
// variables, the three party members' records, the party order and the item
// counts. Everything the new game sets up is in Reset (00465220, not written
// yet); the gaps are tables Reset or the menus fill that are not decoded yet.
class CGameData
{
public:
    // 00465220: set up a new game: the three party members' records, the
    // party order (one member), the empty variable list and item counts.
    void Reset();

    // 00465130: the index of the character whose shown name is `name`
    // (the 32 records are searched in order), or -1.
    int  FindCharacter(std::string name);

    // What the desktop's pop-up lines do ("move up" 0, "move down" 1, "use"
    // 2): empty in the trial. UIDesktop::OnLeftDown 00468A75 calls them on
    // g_gameData with the line's arguments; the linker folded them into
    // the empty 00467B60 (ret 4) and 00465830 (ret 8).
    void MovePartyUp(int row);
    void MovePartyDown(int row);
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
    char m_pad69[0xC0 - 0x69];
};
extern CItemInfo* g_items;          // 005711D0
extern int g_itemCount;             // 005711CC
// 00454DD0: the index of the item called `name`; boxes "Item Not Found" and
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
