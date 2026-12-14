// menus.cpp - the monster table and the command menu pages.
//
//   CMenuTable::Build 00461E40, CMenuItem::Set 00463180, the CMenuItem constructor
//   004632F0, CMenuTable::SetRow 00463430 (the Beta's battle command menus)
//   LoadMonsters     00464D40 (trial 0045C110)   ("arcturus.mon", read at start-up)
//   FindMonster      00464EE0 (trial 0045C2B0)
//   BuildCommandMenus trial 0045A190  (the trial's pages; build fix, not in the Beta)
//   the list/string template copies the compiler made for them are library code.

#include "Common.h"
#include "GameData.h"
#include "FileStream.h"
#include "UI.h"
#include "window.h"
#include <string.h>

CMonsterInfo* g_monsters;               // 00571294
int g_monsterCount;                     // 00571290

// ---------------------------------------------------------------------
// The Beta's command menus (MenuTable.h), written from the Beta bytes.

// 00461E40: the nine menus. 0 and 8 are the main menu (8 without magic), 6 the main
// menu of a member whose magic is a skill (Message code 2 picks 0 / 6 / 8 and renames
// the first row), 1 and 3-5 the magic pages behind a tab bar, 7 the skills, 2 / 4 / 5
// placeholders ("Nothing").
void CMenuTable::Build()
{
    {
        CMenuDef def;
        def.m_id = 0;
        def.m_tab[0] = -1;
        def.m_tab[1] = -1;
        def.m_tab[2] = -1;
        def.m_tab[3] = -1;
        def.m_tab[4] = -1;
        def.m_flag = 1;
        def.m_rows.resize(7);
        def.m_rows[0].Set("\xb0\xf8\xb0\xdd(A)", 'A', 0, 0, -1);   // 공격(A)
        def.m_rows[1].Set("\xb9\xe6\xbe\xee(D)", 'D', 1, 1, -1);   // 방어(D)
        def.m_rows[2].Set("\xb8\xb6\xb9\xfd(T)", 'T', 2, 6, 1);   // 마법(T)
        def.m_rows[3].Set("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3, 6, -1);   // 아이템(I)
        def.m_rows[4].Set("\xc0\xcc\xb5\xbf(M)", 'M', 4, 2, -1);   // 이동(M)
        def.m_rows[5].Set("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5, 5, -1);   // 자동공격(U)
        def.m_rows[6].Set("\xb5\xb5\xc1\xd6(F)", 'F', 6, 4, -1);   // 도주(F)
        m_menus.push_back(def);
    }

    {
        CMenuDef def;
        def.m_id = 1;
        def.m_tab[0] = 0;
        def.m_tab[1] = 1;
        def.m_tab[2] = 3;
        def.m_tab[3] = -1;
        def.m_tab[4] = -1;
        def.m_flag = 1;
        def.m_rows.resize(4);
        def.m_rows[0].Set("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "1(1)", '1', 0, 10, -1);   // 마법시연1(1)
        def.m_rows[1].Set("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "2(2)", '2', 1, 11, -1);   // 마법시연2(2)
        def.m_rows[2].Set("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "3(3)", '3', 2, 12, -1);   // 마법시연3(3)
        def.m_rows[3].Set("\xb8\xb6\xb9\xfd\xc1\xf8(4)", '4', 3, 7, -1);   // 마법진(4)
        m_menus.push_back(def);
    }

    {
        CMenuDef def;
        def.m_id = 2;
        def.m_tab[0] = -1;
        def.m_tab[1] = -1;
        def.m_tab[2] = -1;
        def.m_tab[3] = -1;
        def.m_tab[4] = -1;
        def.m_flag = 1;
        def.m_rows.resize(1);
        def.m_rows[0].Set("Nothing", '1', 0, 6, -1);
        m_menus.push_back(def);
    }

    {
        CMenuDef def;
        def.m_id = 3;
        def.m_tab[0] = 1;
        def.m_tab[1] = 1;
        def.m_tab[2] = 3;
        def.m_tab[3] = 4;
        def.m_tab[4] = 5;
        def.m_flag = 1;
        def.m_rows.resize(3);
        def.m_rows[0].Set("\xc8\xb8\xba\xb9(1)", '1', 0, 8, -1);   // 회복(1)
        def.m_rows[1].Set("\xc5\xda\xb7\xb9\xc6\xf7\xc6\xae(2)", '2', 1, 13, -1);   // 텔레포트(2)
        def.m_rows[2].Set("\xbf\xf6\xc5\xcd\xba\xbc(3)", '3', 2, 9, -1);   // 워터볼(3)
        m_menus.push_back(def);
    }

    {
        CMenuDef def;
        def.m_id = 4;
        def.m_tab[0] = 2;
        def.m_tab[1] = 1;
        def.m_tab[2] = 3;
        def.m_tab[3] = 4;
        def.m_tab[4] = 5;
        def.m_flag = 1;
        def.m_rows.resize(1);
        def.m_rows[0].Set("Nothing", '1', 0, 6, -1);
        m_menus.push_back(def);
    }

    {
        CMenuDef def;
        def.m_id = 5;
        def.m_tab[0] = 3;
        def.m_tab[1] = 1;
        def.m_tab[2] = 3;
        def.m_tab[3] = 4;
        def.m_tab[4] = 5;
        def.m_flag = 1;
        def.m_rows.resize(1);
        def.m_rows[0].Set("Nothing", '1', 0, 6, -1);
        m_menus.push_back(def);
    }

    {
        CMenuDef def;
        def.m_id = 6;
        def.m_tab[0] = -1;
        def.m_tab[1] = -1;
        def.m_tab[2] = -1;
        def.m_tab[3] = -1;
        def.m_tab[4] = -1;
        def.m_flag = 1;
        def.m_rows.resize(7);
        def.m_rows[0].Set("\xb0\xf8\xb0\xdd(A)", 'A', 0, 0, -1);   // 공격(A)
        def.m_rows[1].Set("\xb9\xe6\xbe\xee(D)", 'D', 1, 1, -1);   // 방어(D)
        def.m_rows[2].Set("\xb1\xe2\xbc\xfa(T)", 'T', 2, 6, 7);   // 기술(T)
        def.m_rows[3].Set("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3, 6, -1);   // 아이템(I)
        def.m_rows[4].Set("\xc0\xcc\xb5\xbf(M)", 'M', 4, 2, -1);   // 이동(M)
        def.m_rows[5].Set("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5, 5, -1);   // 자동공격(U)
        def.m_rows[6].Set("\xb5\xb5\xc1\xd6(F)", 'F', 6, 4, -1);   // 도주(F)
        m_menus.push_back(def);
    }

    {
        CMenuDef def;
        def.m_id = 7;
        def.m_tab[0] = -1;
        def.m_tab[1] = -1;
        def.m_tab[2] = -1;
        def.m_tab[3] = -1;
        def.m_tab[4] = -1;
        def.m_flag = 1;
        def.m_rows.resize(1);
        def.m_rows[0].Set("\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2(1)", '1', 0, 14, -1);   // 흙뿌리기(1)
        m_menus.push_back(def);
    }

    CMenuDef def;
    def.m_id = 8;
    def.m_tab[0] = -1;
    def.m_tab[1] = -1;
    def.m_tab[2] = -1;
    def.m_tab[3] = -1;
    def.m_tab[4] = -1;
    def.m_flag = 1;
    def.m_rows.resize(6);
    def.m_rows[0].Set("\xb0\xf8\xb0\xdd(A)", 'A', 0, 0, -1);   // 공격(A)
    def.m_rows[1].Set("\xb9\xe6\xbe\xee(D)", 'D', 1, 1, -1);   // 방어(D)
    def.m_rows[2].Set("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 2, 6, -1);   // 아이템(I)
    def.m_rows[3].Set("\xc0\xcc\xb5\xbf(M)", 'M', 3, 2, -1);   // 이동(M)
    def.m_rows[4].Set("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 4, 5, -1);   // 자동공격(U)
    def.m_rows[5].Set("\xb5\xb5\xc1\xd6(F)", 'F', 5, 4, -1);   // 도주(F)
    m_menus.insert(m_menus.end(), 1, def);
}

// 00463180
void CMenuItem::Set(std::string text, char key, int index, int kind, int submenu)
{
    m_text = text;
    m_key = key;
    m_index = index;
    m_kind = kind;
    m_submenu = submenu;
}

CMenuItem::CMenuItem(std::string text, char key, int index, int kind, int submenu)  // 004632F0 (trial 0045BED0)
    : m_text(text), m_key(key), m_index(index), m_kind(kind), m_submenu(submenu)
{
}

// 00463430
void CMenuTable::SetRow(int id, std::string text, char key, int index, int kind, int submenu)
{
    int count = m_menus.size();
    int m;
    for (m = 0; m < count; m++)
        if (m_menus[m].m_id == id)
            break;
    count = m_menus[m].m_rows.size();
    int r;
    for (r = 0; r < count; r++)
        if (m_menus[m].m_rows[r].m_index == index)
            break;
    m_menus[m].m_rows.erase(m_menus[m].m_rows.begin() + r);
    CMenuItem item = CMenuItem(text, key, index, kind, submenu);
    m_menus[m].m_rows.push_back(item);
}

// The index of the monster called `name` in the table.
int FindMonster(const char* name)       // 00464EE0 (trial 0045C2B0)
{
    for (int i = 0; i < g_monsterCount; i++)
    {
        if (strcmp(g_monsters[i].m_name, name) == 0)
            return i;
    }
    ErrorBox("Monster Not Found");
    ErrorBox(name);
    return -1;
}

// "arcturus.mon": the tag "AMON", the version bytes 1 and 1, the number of
// monsters and then the table itself (0xA4 bytes each).
int LoadMonsters(const char* file)      // 00464D40 (trial 0045C110)
{
    if (g_monsters != 0)
    {
        ErrorBox("Monster Table Already loaded");
        operator delete(g_monsters);
    }
    CFileStream stream;
    stream.Open(file, 0);
    char sig[5] = "AMON";
    char tag[5];
    stream.Read(tag, 4);
    tag[4] = 0;
    if (strcmp(tag, sig) != 0)
    {
        ErrorBox("Monster :: Invalid Format");
        return 0;
    }
    char major;
    char minor;
    stream.Read(&major, 1);
    stream.Read(&minor, 1);
    if (major != 1 || minor != 1)
    {
        ErrorBox("Unsupported Version");
        return 0;
    }
    stream.Read(&g_monsterCount, 4);
    g_monsters = (CMonsterInfo*)operator new(g_monsterCount * sizeof(CMonsterInfo));
    stream.Read(g_monsters, g_monsterCount * sizeof(CMonsterInfo));
    stream.Close();
    return 1;
}

// ---------------------------------------------------------------------
// build fix: the trial's command menu pages (trial 0045A190). Not in the Beta (its menus
// are g_menuTable above); the trial-era battle menu code in battle_menu.cpp still draws
// from them until the Beta battle runner (00450C50) is written. Each page is a list of
// entries (text, the key that picks it, its number on the page); the pages are numbered
// 0 to 11 and chosen by the frame's m_menuMode.

void CMenuPageList::BuildCommandMenus()                 // trial 0045A190
{
    CMenuPage* page;
    CMenuItem* item[7];             // one page's entries (0045A246..: consecutive slots, pushed after)

    page = new CMenuPage;
    page->m_id = 0;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xb0\xf8\xb0\xdd(A)", 'A', 0);   // 공격(A)
    item[1] = new CMenuItem("\xb9\xe6\xbe\xee(D)", 'D', 1);   // 방어(D)
    item[2] = new CMenuItem("\xb8\xb6\xb9\xfd(T)", 'T', 2);   // 마법(T)
    item[3] = new CMenuItem("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3);   // 아이템(I)
    item[4] = new CMenuItem("\xc0\xcc\xb5\xbf(M)", 'M', 4);   // 이동(M)
    item[5] = new CMenuItem("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5);   // 자동공격(U)
    item[6] = new CMenuItem("\xb5\xb5\xc1\xd6(F)", 'F', 6);   // 도주(F)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    page->m_items.push_back(item[3]);
    page->m_items.push_back(item[4]);
    page->m_items.push_back(item[5]);
    page->m_items.push_back(item[6]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 1;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "1(1)", '1', 0);   // 마법시연1(1)
    item[1] = new CMenuItem("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "2(2)", '2', 1);   // 마법시연2(2)
    item[2] = new CMenuItem("\xb8\xb6\xb9\xfd\xbd\xc3\xbf\xac" "3(3)", '3', 2);   // 마법시연3(3)
    item[3] = new CMenuItem("\xb8\xb6\xb9\xfd\xc1\xf8(4)", '4', 3);   // 마법진(4)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    page->m_items.push_back(item[3]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 2;
    page->m_flag = 1;
    item[0] = new CMenuItem("Nothing", '1', 0);   // Nothing
    page->m_items.push_back(item[0]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 3;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd(A)", 'A', 0);   // 필살공격(A)
    item[1] = new CMenuItem("\xb9\xe6\xbe\xee(D)", 'D', 1);   // 방어(D)
    item[2] = new CMenuItem("\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5\xb8\xb6\xb9\xfd(T)", 'T', 2);   // 엘류어드마법(T)
    item[3] = new CMenuItem("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3);   // 아이템(I)
    item[4] = new CMenuItem("\xc0\xcc\xb5\xbf(M)", 'M', 4);   // 이동(M)
    item[5] = new CMenuItem("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5);   // 자동공격(U)
    item[6] = new CMenuItem("\xb5\xb5\xc1\xd6(F)", 'F', 6);   // 도주(F)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    page->m_items.push_back(item[3]);
    page->m_items.push_back(item[4]);
    page->m_items.push_back(item[5]);
    page->m_items.push_back(item[6]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 4;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xc8\xb8\xba\xb9(1)", '1', 0);   // 회복(1)
    item[1] = new CMenuItem("\xc5\xda\xb7\xb9\xc6\xf7\xc6\xae(2)", '2', 1);   // 텔레포트(2)
    item[2] = new CMenuItem("\xbf\xf6\xc5\xcd\xba\xbc(3)", '3', 2);   // 워터볼(3)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 5;
    page->m_flag = 1;
    item[0] = new CMenuItem("Nothing", '1', 0);   // Nothing
    page->m_items.push_back(item[0]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 6;
    page->m_flag = 1;
    item[0] = new CMenuItem("Nothing", '1', 0);   // Nothing
    page->m_items.push_back(item[0]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 7;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xb0\xf8\xb0\xdd(A)", 'A', 0);   // 공격(A)
    item[1] = new CMenuItem("\xb9\xe6\xbe\xee(D)", 'D', 1);   // 방어(D)
    item[2] = new CMenuItem("\xb1\xe2\xbc\xfa(T)", 'T', 2);   // 기술(T)
    item[3] = new CMenuItem("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3);   // 아이템(I)
    item[4] = new CMenuItem("\xc0\xcc\xb5\xbf(M)", 'M', 4);   // 이동(M)
    item[5] = new CMenuItem("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5);   // 자동공격(U)
    item[6] = new CMenuItem("\xb5\xb5\xc1\xd6(F)", 'F', 6);   // 도주(F)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    page->m_items.push_back(item[3]);
    page->m_items.push_back(item[4]);
    page->m_items.push_back(item[5]);
    page->m_items.push_back(item[6]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 8;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2(1)", '1', 0);   // 흙뿌리기(1)
    page->m_items.push_back(item[0]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 9;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xb0\xf8\xb0\xdd(A)", 'A', 0);   // 공격(A)
    item[1] = new CMenuItem("\xb9\xe6\xbe\xee(D)", 'D', 1);   // 방어(D)
    item[2] = new CMenuItem("\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5\xb8\xb6\xb9\xfd(T)", 'T', 2);   // 엘류어드마법(T)
    item[3] = new CMenuItem("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3);   // 아이템(I)
    item[4] = new CMenuItem("\xc0\xcc\xb5\xbf(M)", 'M', 4);   // 이동(M)
    item[5] = new CMenuItem("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5);   // 자동공격(U)
    item[6] = new CMenuItem("\xb5\xb5\xc1\xd6(F)", 'F', 6);   // 도주(F)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    page->m_items.push_back(item[3]);
    page->m_items.push_back(item[4]);
    page->m_items.push_back(item[5]);
    page->m_items.push_back(item[6]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 10;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd(A)", 'A', 0);   // 필살공격(A)
    item[1] = new CMenuItem("\xb9\xe6\xbe\xee(D)", 'D', 1);   // 방어(D)
    item[2] = new CMenuItem("\xb8\xb6\xb9\xfd(T)", 'T', 2);   // 마법(T)
    item[3] = new CMenuItem("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3);   // 아이템(I)
    item[4] = new CMenuItem("\xc0\xcc\xb5\xbf(M)", 'M', 4);   // 이동(M)
    item[5] = new CMenuItem("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5);   // 자동공격(U)
    item[6] = new CMenuItem("\xb5\xb5\xc1\xd6(F)", 'F', 6);   // 도주(F)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    page->m_items.push_back(item[3]);
    page->m_items.push_back(item[4]);
    page->m_items.push_back(item[5]);
    page->m_items.push_back(item[6]);
    push_back(page);

    page = new CMenuPage;
    page->m_id = 11;
    page->m_flag = 1;
    item[0] = new CMenuItem("\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd(A)", 'A', 0);   // 필살공격(A)
    item[1] = new CMenuItem("\xb9\xe6\xbe\xee(D)", 'D', 1);   // 방어(D)
    item[2] = new CMenuItem("\xb1\xe2\xbc\xfa(T)", 'T', 2);   // 기술(T)
    item[3] = new CMenuItem("\xbe\xc6\xc0\xcc\xc5\xdb(I)", 'I', 3);   // 아이템(I)
    item[4] = new CMenuItem("\xc0\xcc\xb5\xbf(M)", 'M', 4);   // 이동(M)
    item[5] = new CMenuItem("\xc0\xda\xb5\xbf\xb0\xf8\xb0\xdd(U)", 'U', 5);   // 자동공격(U)
    item[6] = new CMenuItem("\xb5\xb5\xc1\xd6(F)", 'F', 6);   // 도주(F)
    page->m_items.push_back(item[0]);
    page->m_items.push_back(item[1]);
    page->m_items.push_back(item[2]);
    page->m_items.push_back(item[3]);
    page->m_items.push_back(item[4]);
    page->m_items.push_back(item[5]);
    page->m_items.push_back(item[6]);
    push_back(page);
}
