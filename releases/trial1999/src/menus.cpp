// menus.cpp - the monster table and the command menu pages.
//
//   FindMonster      0045C2B0
//   LoadMonsters     0045C110   ("arcturus.mon", read at start-up)
//   BuildCommandMenus 0045A190  (the pages of the battle command menu)
//   the list/string template copies the compiler made for them are library code.

#include "Common.h"
#include "GameData.h"
#include "FileStream.h"
#include "UI.h"
#include "window.h"
#include <string.h>

CMonsterInfo* g_monsters;               // 00571294
int g_monsterCount;                     // 00571290

// The index of the monster called `name` in the table.
int FindMonster(const char* name)       // 0045C2B0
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
int LoadMonsters(const char* file)      // 0045C110
{
    if (g_monsters != 0)
    {
        ErrorBox("Monster Table Already loaded");
        operator delete(g_monsters);
    }
    CFileStream stream;
    stream.Open(file, 0);
    char tag[8];
    stream.Read(tag, 4);
    tag[4] = 0;
    if (strcmp(tag, "AMON") != 0)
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
// The command menu pages. Each page is a list of entries (text, the key
// that picks it, its number on the page); the pages are numbered 0 to 11
// and chosen by the frame's m_menuMode.

CMenuItem::CMenuItem(std::string text, char key, int index)     // 0045BED0
    : m_text(text), m_key(key), m_index(index)
{
}

void CMenuPageList::BuildCommandMenus()                 // 0045A190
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
