// MenuTable.h - the battle command menus: one table of menus, each menu
// a header with a list of rows.
//
// The table is one global, g_menuTable. WinMain builds the nine static
// command menus once at start-up; the battle UI rebuilds the list menus
// (magic, skills, equipment, tactics, items) each time one opens.

#ifndef ARC_MENUTABLE_H
#define ARC_MENUTABLE_H

#pragma warning(disable : 4786)
#include <vector>

// One line of a menu (0x64 bytes). The kind tells the battle UI what to
// do when the line is chosen: 0 attack, 1 defend, 2 move, 3 item,
// 4 flee, 5 tactic, 6 open the submenu, 7 nothing ("none" line),
// 8 equipment, 9 spell, 10 skill.
class CMenuRow
{
public:
    // An empty row (index -1). The kind and the submenu are
    // left as they are.
    CMenuRow();
    // A row with all values.
    CMenuRow(const char* text, char hotkey, int index, int kind,
             int submenu, int disabled);
    // The same values, set on an existing row.
    void Set(const char* text, char hotkey, int index, int kind,
             int submenu, int disabled);

    char m_text[0x50];          // +0x00 label (already translated)
    char m_hotkey;              // +0x50 key letter, ' ' for none
    int  m_index;               // +0x54 position in the menu
    int  m_kind;                // +0x58 action, see above
    int  m_disabled;            // +0x5C 1 = shown but cannot be chosen
    int  m_submenu;             // +0x60 menu id for kind 6, else -1
};

// One menu (0x2C bytes).
class CMenuHeader
{
public:
    CMenuHeader();              // 005A5F10
    ~CMenuHeader();             // 005A5F74

    int  m_flag;                // +0x00 1 for the static command menus
                                //       and tactics, 0 for the lists
    int  m_id;                  // +0x04 menu id, 0-8 static, 9-22 lists
    int  m_tab;                 // +0x08 this menu's tab, -1 = no tab bar
    int  m_tabs[4];             // +0x0C the menu ids of the four tabs
    std::vector<CMenuRow> m_rows;   // +0x1C
};

class CMenuTable
{
public:
    // The constructor is implicit.
    ~CMenuTable();              // 005A5FFF

    void Clear();               // 005A5FDA: destroy every menu
    // Build the nine static command menus.
    void Build();
#if defined(ARC_RELEASE_JEWEL) || defined(ARC_RELEASE_E3)
    // Build's two helpers, used only by the Jewel and E3 builds.
    void BuildMagicMenu(int id);
    void BuildSkillMenu(int id);
#endif
    // Add a row at `index` to menu `menuId`; the rows from
    // `index` on move down by one. No check that the menu exists
    // (bug).
    void InsertRow(int menuId, const char* text, char hotkey, int index,
                   int kind, int submenu);
    // Replace the row at `index` of menu `menuId`. No check
    // that the menu or the row exists (bug).
    void ReplaceRow(int menuId, const char* text, char hotkey, int index,
                    int kind, int submenu);
    // Rebuild list menu `id` (9-22) for party slot `actor`;
    // returns its position in the table, or -1 for an unknown id.
    int  BuildList(int id, int actor);
    int  BuildEquipList(int id, int actor);     // 005A71E2, ids 14-17
    int  BuildItemList(int id, int actor);      // 005A74D0, ids 19-22
    int  BuildMagicList(int id, int actor);     // 005A776A, ids 9-12
    int  BuildSkillList(int id, int actor);     // 005A7A6B, id 13
    int  BuildTacticList(int id, int actor);    // 005A7CAB, id 18

    std::vector<CMenuHeader> m_menus;   // +0x00
};

extern CMenuTable g_menuTable;      // 00E2D478

#endif // ARC_MENUTABLE_H
