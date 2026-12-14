// gamedata.cpp - lookups in the game's state (00454DD0, 00465130) and the new game's Reset (00465220).

#include "Common.h"
#include "GameData.h"
#include "window.h"
#include <string.h>

// build fix: the globals GameData.h declares were defined nowhere.
CGameData g_gameData;                   // 00571408
int   g_partyChanged;                   // 005713E8
float g_startX;                         // 005702D0
float g_startY;                         // 005702CC
float g_startZ;                         // 005702C8
float g_startYaw;                       // 005702D4
int   g_cdTrack;                        // 0048F2E0

// 00467B70: the empty function several vtable slots and call sites use.
void __cdecl EmptyVirtual(...)          // build fix: was only declared (window.h)
{
}

int FindItem(const char* name)
{
    for (int i = 0; i < g_itemCount; i++)
    {
        if (strcmp(g_items[i].m_name, name) == 0)
            return i;
    }
    ErrorBox("Item Not Found");
    ErrorBox(name);
    return -1;
}

int CGameData::FindCharacter(std::string name)
{
    for (int i = 0; i < 32; i++)
    {
        if (name == m_chars[i].m_name)
            return i;
    }
    return -1;
}

// 00465220
void CGameData::Reset()                 // build fix: this header line was missing
{
    m_gold = 0;
    m_x04 = 0;

    // character 0
    {
        CCharacter& c = m_chars[0];
        strcpy(c.m_title, "\xbd\xc3\xc1\xee");   // 시즈 (build fix: the ");" was inside this comment)
        strcpy(c.m_sprName, "sizz.spr");
        strcpy(c.m_actName, "sizz.act");
        strcpy(c.m_name, "sizz");
        c.m_x28 = 0;
        c.m_x2C = 1;
        c.m_x30 = 20;
        c.m_hp = 20;
        c.m_maxHp = 20;
        c.m_bp = 20;
        c.m_maxBp = 20;
        c.m_mp[0][0] = 25;
        c.m_mp[0][1] = 25;
        c.m_mp[1][0] = 25;
        c.m_mp[1][1] = 25;
        c.m_mp[2][0] = 25;
        c.m_mp[2][1] = 25;
        c.m_special = 0;
        c.m_x60[0] = 30;
        c.m_x60[1] = 22;
        c.m_x60[2] = 32;
        c.m_x60[3] = 30;
        c.m_x60[4] = 35;
        c.m_x60[5] = 20;
        c.m_x60[6] = 15;
        c.m_x60[7] = 30;
        c.m_x60[8] = 28;
        c.m_x60[9] = 35;
        c.m_equip[0] = FindItem("(\xb9\xab\xb1\xe2\xbe\xf8\xc0\xbd)");   // weapon (무기없음)
        c.m_equip[1] = FindItem("\xc4\xda\xc6\xb0\xbc\xc5\xc3\xf7");   // armor 코튼셔츠
        c.m_equip[2] = FindItem("(\xb9\xe6\xc6\xd0\xbe\xf8\xc0\xbd)");   // shield (방패없음)
        c.m_equip[3] = FindItem("(\xb8\xf0\xc0\xda\xbe\xf8\xc0\xbd)");   // hat (모자없음)
        c.m_equip[4] = FindItem("\xc5\xac\xb7\xce\xbd\xba\xbd\xb4\xc1\xee");   // shoes 클로스슈즈
        c.m_equip[5] = FindItem("\xb0\xf5\xc0\xce\xc7\xfc\xb9\xe8\xb3\xb6");   // accessory 1 곰인형배낭
        c.m_equip[6] = FindItem("(\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae" "2\xbe\xf8\xc0\xbd)");   // accessory 2 (악세서리2없음)
        c.m_equip[7] = FindItem("(\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae" "2\xbe\xf8\xc0\xbd)");   // accessory 3 (악세서리2없음)
        c.m_index = 0;
    }
    EmptyVirtual();

    // character 1
    {
        CCharacter& c = m_chars[1];
        strcpy(c.m_title, "\xb8\xb6\xb8\xae\xbe\xc6");   // 마리아 (build fix: the ");" was inside this comment)
        strcpy(c.m_sprName, "maria.spr");
        strcpy(c.m_actName, "maria.act");
        strcpy(c.m_name, "maria");
        c.m_x28 = 0;
        c.m_x2C = 1;
        c.m_x30 = 20;
        c.m_hp = 25;
        c.m_maxHp = 25;
        c.m_bp = 15;
        c.m_maxBp = 15;
        c.m_mp[0][0] = 100;
        c.m_mp[0][1] = 100;
        c.m_mp[1][0] = 100;
        c.m_mp[1][1] = 100;
        c.m_mp[2][0] = 100;
        c.m_mp[2][1] = 100;
        c.m_special = 0;
        c.m_x60[0] = 50;
        c.m_x60[1] = 32;
        c.m_x60[2] = 15;
        c.m_x60[3] = 37;
        c.m_x60[4] = 35;
        c.m_x60[5] = 35;
        c.m_x60[6] = 25;
        c.m_x60[7] = 15;
        c.m_x60[8] = 30;
        c.m_x60[9] = 15;
        c.m_equip[0] = FindItem("\xb8\xf1\xb0\xcb");   // weapon 목검
        c.m_equip[1] = FindItem("\xbf\xf8\xc7\xc7\xbd\xba");   // armor 원피스
        c.m_equip[2] = FindItem("(\xb9\xe6\xc6\xd0\xbe\xf8\xc0\xbd)");   // shield (방패없음)
        c.m_equip[3] = FindItem("\xba\xbb\xb3\xdd");   // hat 본넷
        c.m_equip[4] = FindItem("\xc5\xac\xb7\xce\xbd\xba\xba\xce\xc3\xf7");   // shoes 클로스부츠
        c.m_equip[5] = FindItem("(\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae\xbe\xf8\xc0\xbd)");   // accessory 1 (악세서리없음)
        c.m_equip[6] = FindItem("\xbe\xc6\xc0\xcc\xbe\xf0\xb8\xb5");   // accessory 2 아이언링
        c.m_equip[7] = FindItem("(\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae" "2\xbe\xf8\xc0\xbd)");   // accessory 3 (악세서리2없음)
        c.m_index = 1;
    }
    EmptyVirtual();

    // character 2
    {
        CCharacter& c = m_chars[2];
        strcpy(c.m_title, "\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5");   // 엘류어드 (build fix: the ");" was inside this comment)
        strcpy(c.m_sprName, "maria.spr");
        strcpy(c.m_actName, "maria.act");
        strcpy(c.m_name, "elluard");
        c.m_x28 = 0;
        c.m_x2C = 1;
        c.m_x30 = 20;
        c.m_hp = 25;
        c.m_maxHp = 25;
        c.m_bp = 15;
        c.m_maxBp = 15;
        c.m_mp[0][0] = 25;
        c.m_mp[0][1] = 25;
        c.m_mp[1][0] = 25;
        c.m_mp[1][1] = 25;
        c.m_mp[2][0] = 25;
        c.m_mp[2][1] = 25;
        c.m_special = 0;
        c.m_x60[0] = 50;
        c.m_x60[1] = 32;
        c.m_x60[2] = 15;
        c.m_x60[3] = 37;
        c.m_x60[4] = 35;
        c.m_x60[5] = 35;
        c.m_x60[6] = 25;
        c.m_x60[7] = 15;
        c.m_x60[8] = 30;
        c.m_x60[9] = 15;
        c.m_equip[0] = FindItem("\xb8\xf1\xb0\xcb");   // weapon 목검
        c.m_equip[1] = FindItem("\xbf\xf8\xc7\xc7\xbd\xba");   // armor 원피스
        c.m_equip[2] = FindItem("(\xb9\xe6\xc6\xd0\xbe\xf8\xc0\xbd)");   // shield (방패없음)
        c.m_equip[3] = FindItem("\xba\xbb\xb3\xdd");   // hat 본넷
        c.m_equip[4] = FindItem("\xc5\xac\xb7\xce\xbd\xba\xba\xce\xc3\xf7");   // shoes 클로스부츠
        c.m_equip[5] = FindItem("(\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae\xbe\xf8\xc0\xbd)");   // accessory 1 (악세서리없음)
        c.m_equip[6] = FindItem("\xbe\xc6\xc0\xcc\xbe\xf0\xb8\xb5");   // accessory 2 아이언링
        c.m_equip[7] = FindItem("(\xbe\xc7\xbc\xbc\xbc\xad\xb8\xae" "2\xbe\xf8\xc0\xbd)");   // accessory 3 (악세서리2없음)
        c.m_index = 2;
    }
    EmptyVirtual();

    m_partyOrder[0] = 0;
    m_partyOrder[1] = 1;
    m_partyOrder[2] = 2;
    m_partySize = 1;
    m_vars.clear();
    for (int i = 0; i < 1000; i++)
        m_itemCounts[i] = 0;
    for (i = 0; i < 100; i++)   // build fix: VC6 keeps the earlier for-variable in scope
        m_x2D68[i] = 0;
}

// Empty in the trial (folded into 00467B60 / 00465830 by the linker).
void CGameData::MovePartyUp(int row)
{
}

void CGameData::MovePartyDown(int row)
{
}

void CGameData::UseItem(int row, int arg)
{
}
