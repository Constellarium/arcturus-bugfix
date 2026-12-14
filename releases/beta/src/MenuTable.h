// MenuTable.h - the Korean Beta's battle command menus (g_menuTable, 0057FA80): a vector
// of menu definitions that BuildMenu (CCaption.cpp) turns into widgets. Built once at
// start-up by CMenuTable::Build (00461E40); Message code 2 changes the first row of
// menu 0 or 6 (SetRow 00463430). The trial's list of pages (CMenuPage) is gone in the
// Beta. Class, method and member names are placeholders.

#ifndef BETA_MENUTABLE_H
#define BETA_MENUTABLE_H

#include "Common.h"
#include <vector>

// One row of a menu, 0x20 bytes.
struct CMenuItem
{
    // The rows the table is resized with (00461E40: "" , key 0, index -1).
    CMenuItem() : m_text(""), m_key(0), m_index(-1) {}
    // 004632F0 (trial 0045BED0)
    CMenuItem(std::string text, char key, int index, int kind = 0, int submenu = 0);
    // 00463180
    void Set(std::string text, char key, int index, int kind, int submenu);

    std::string m_text;             // +0x00 the label with its key in brackets
    char        m_key;              // +0x10 the key that picks it (CMenuList::OnHotkey)
    int         m_index;            // +0x14 its number in the menu
    int         m_kind;             // +0x18 the command (Message code 9), 6 opens a submenu, -1 none
    int         m_submenu;          // +0x1C the menu kind 6 opens, -1 none
};

// One menu, 0x2C bytes.
struct CMenuDef
{
    std::vector<CMenuItem> m_rows;  // +0x00
    int         m_flag;             // +0x10 1 for every menu
    int         m_id;               // +0x14 the menu's number (SetRow looks it up)
    int         m_tab[5];           // +0x18 the tab bar: the tab shown, then the menu of each
                                    //  of the four tabs; -1 for none (no tab bar when [0] is -1)
};

class CMenuTable
{
public:
    void Build();                   // 00461E40 the nine menus
    // 00463430: replace the row `index` of menu `id` (it is appended at the end).
    void SetRow(int id, std::string text, char key, int index, int kind, int submenu);

    std::vector<CMenuDef> m_menus;  // +0x00 (BuildMenu indexes it with the menu number)
};

extern CMenuTable g_menuTable;      // 0057FA80 (battle_menu.cpp)

#endif // BETA_MENUTABLE_H
