// ui_tab.cpp - the menu's tab widget (0x469280-0x46C290): the five tabs of a
// page (Item, Equip, Status, Magic, Skill; Items, Monsters, Events, Maps, Scraps
// on the diary side) and what the first three show: the list of the party's
// items, a character's equipment and a character's status. Also the list of
// items it uses (CItemList, 0x4658A0-0x465BA0).

#include "Common.h"
#include "UI.h"
#include "GameData.h"
#include "Input.h"
#include "ResSpr.h"
#include "ActRes.h"
#include "SprMgr.h"
#include "RC.h"
#include "Frame3d.h"
#include "window.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

UITab* g_tab;                                   // 00574418
CItemList g_itemList;                           // 005713F8

#define DEG_TO_RAD 0.017453289f   // 00483490; a literal (see BUILD.md)

// (the scene's bitmaps are looked up in place: dynamic_cast<CBitmapRes*>(GetRes(...)) at every use, as retail)
// ---- CItemList ----

// Does an item of `kind` belong to the tab `filter` (0 recovery, 1 attack, 2
// valuables, 3 catalysts, 4 others, 5 everything but the lowest kinds; any other
// number takes all)?
// (retail has this switch written in both loops of CItemList::Build, each case
// jumping to the count: an inline function at /Ob1)
inline bool KindMatches(int filter, int kind)
{
    switch (filter)
    {
    case 0:  return kind == 7 || kind == 8;
    case 1:  return kind == 9 || kind == 12;
    case 2:  return kind == 14;
    case 3:  return kind == 15;
    case 4:  return kind == 10 || kind == 11 || kind == 13;
    case 5:  return kind >= 7;
    }
    return true;
}

// 004658A0: list the items of one tab that the party has (count not 0).
void CItemList::Build(int filter)
{
    Clear();
    m_count = 0;
    int i;
    for (i = 0; i < g_itemCount; i++)
    {
        if (KindMatches(filter, g_items[i].m_kind) && g_gameData.m_itemCounts[i] != 0)
            m_count++;
    }
    m_names = new std::string[m_count];
    m_index = new int[m_count];
    m_qty = new int[m_count];
    int n = 0;
    for (i = 0; i < g_itemCount; i++)
    {
        if (g_gameData.m_itemCounts[i] != 0 && KindMatches(filter, g_items[i].m_kind))
        {
            m_names[n] = g_items[i].m_name;
            m_index[n] = i;
            m_qty[n] = g_gameData.m_itemCounts[i];
            n++;
        }
    }
}

// 00465BA0: forget the list.
void CItemList::Clear()
{
    if (m_names != 0)
    {
        delete[] m_names;
        m_names = 0;
    }
    if (m_qty != 0)
    {
        delete[] m_qty;
        m_qty = 0;
    }
    if (m_index != 0)
    {
        delete[] m_index;
        m_index = 0;
    }
}

// ---- the tab icons ----

// 00469280: a tab of the row at the top: its picture, which sinks a pixel when it
// is not the one shown, and its label.
void UIPartyIcon::DrawTab(int slot, CRC* rc)
{
    float scale = Scale();
    int y = (g_tab->m_sub != slot) + 0x21;
    rc->DrawActFrame(slot * 0x4C + 0xBE, y,
                     g_sprMgr.GetAct(std::string("system\\tabIcon.act")),
                     g_sprMgr.GetSprite(std::string("system\\tabIcon.spr")),
                     m_id, 0, scale, 0, 0xFFFFFFFF);
    const char* label;
    switch (m_id)
    {
    case 0:  label = "Item";  break;
    case 1:  label = "Equip";  break;
    case 2:  label = "Status";  break;
    case 3:  label = "Magic";  break;
    case 4:  label = "Skill";  break;
    case 5:  label = "Items";  break;
    case 6:  label = "Monsters";  break;
    case 7:  label = "Events";  break;
    case 8:  label = "Maps";  break;
    case 9:  label = "Scraps";  break;
    default: return;
    }
    DrawSmallText(rc, slot * 0x4C + 0xAF, y, label, 0);
}

// ---- UITab ----

// 00469440: the ten tab icons (ids 0-4 for the menu, 5-9 for the diary). m_scroll and the
// list's numbers are not set until Rebuild.
UITab::UITab()
{
    g_tab = this;
    m_page = 0;
    m_sub = 0;
    m_selected = 0;
    m_hover = 0;
    int i;
    for (i = 0; i < 5; i++)
        m_menuTabs.push_back(new UIPartyIcon(i));
    for (i = 0; i < 5; i++)
        m_diaryTabs.push_back(new UIPartyIcon(i + 5));
}

// 0046BCD0
void UITab::SetPage(int page)
{
    m_page = page;
    Rebuild(0);
}

// 0046BCF0: show tab `sub`. All the children go; the item tab of the menu gets its
// list (all the recovery items), a scroll bar when there are more than 20 of them, and
// the six radio buttons that pick the kind of item.
void UITab::Rebuild(int sub)
{
    m_sub = sub;
    DeleteAll();
    if (m_page != 0 || sub != 0)
        return;

    g_itemList.Build(0);
    m_top = 0;
    m_rows = g_itemList.m_count;
    m_scroll = 0;
    if (m_rows > 0x14)
    {
        m_scroll = new UIScrollBar;
        m_scroll->SetBounds(0x26A, 0x8A, 0xC);
        m_scroll->m_count = m_rows / 2;
        AddChild(m_scroll);
    }
    static const struct { int x; const char* label; } kinds[6] = {
        { 0xAD,  "\xc8\xb8\xba\xb9" },                  // 회복 (recovery)
        { 0xF2,  "\xb0\xf8\xb0\xdd" },                  // 공격 (attack)
        { 0x137, "\xb1\xcd\xc1\xdf\xc7\xb0" },          // 귀중품 (valuables)
        { 0x17C, "\xc3\xcb\xb8\xc5" },                  // 촉매 (catalysts)
        { 0x1C1, "\xb1\xe2\xc5\xb8" },                  // 기타 (others)
        { 0x206, "\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2" },  // 모두보기 (see all)
    };
    for (int i = 0; i < 6; i++)
    {
        UIRadioBtn* button = new UIRadioBtn;
        button->Setup(kinds[i].x, 0x18C, std::string(kinds[i].label), i);
        if (i == 0)
            button->m_state = 1;
        AddChild(button);
    }
}

// 0046C290: a child reports. Code 0 (the scroll bar): the first row shown. Code
// 1 (a radio button, `a` its kind): make the list again, with a new scroll bar if
// it is long, and tell all the buttons (code 2) to let go.
void UITab::Notify(UIObject* sender, int code, int a, int b)
{
    if (code == 0)
    {
        m_top = a;
    }
    else if (code == 1)
    {
        g_itemList.Build(a);
        m_top = 0;
        m_rows = g_itemList.m_count;
        if (m_scroll != 0)
        {
            RemoveChild(m_scroll);
            m_scroll = 0;
        }
        if (m_rows > 0x14)
        {
            m_scroll = new UIScrollBar;
            m_scroll->SetBounds(0x26A, 0x8A, 0xC);
            m_scroll->m_count = m_rows / 2;
            AddChild(m_scroll);
        }
        for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
            (*it)->Notify(this, 2, 0, 0);
    }
}

// 00469720: the item under the mouse in the list (two columns of rows 26 pixels
// apart, from the row `m_top`), or -1.
int UITab::ItemAt()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (mx >= 0xAA && mx <= 0x244 && my >= 0x68 && my <= 0x16C)     // (retail: cmp 0xAA / jl ...)
    {
        int index;
        if (mx > 0x17C)                 // the right column (retail: jle to the left one)
            index = ((my - 0x70) / 0x1A + m_top) * 2 + 1;
        else
            index = ((my - 0x70) / 0x1A + m_top) * 2;
        if (index < m_rows)
            return index;
    }
    return -1;
}

// 0046B860: a left press. On the menu side, outside the row of tabs it picks an item
// of the list: the pop-up with "use" (which does nothing), and the children (the buttons
// and the scroll bar) get the press; inside the row it picks a tab (and a page-turning sound when
// that changed it). On the diary side only the tabs.
void UITab::OnLeftDown()
{
    // (retail: the tab search written out, the tab row tested first as
    // my > 0xC && my < 0x23, the page-turning sound when the tab changed)
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_page == 0)
    {
        if (my > 0xC && my < 0x23)
        {
            int before = m_sub;
            unsigned i;
            int right;
            for (i = 0, right = 0xD8; i < m_menuTabs.size(); i++, right += 0x4C)
            {
                if (mx > right - 0x43 && mx < right)
                {
                    if (m_selected != 0)
                        m_selected->m_selected = 0;
                    m_selected = m_menuTabs[i];
                    m_selected->m_selected = 1;
                    m_selected->m_tick = 0;
                    m_selected->m_pulse = 1;
                    Rebuild((int)i);
                    g_desktop->m_goalX = right - 0x2F;
                    g_desktop->m_goalY = 0x1C;
                }
            }
            if (m_sub != before)
            PlaySound("\xc3\xa5\xb0\xa5\xc7\xc7.wav");  // "책갈피.wav" (bookmark)
        }
        else
        {
            int item = ItemAt();
            if (item != -1)
            {
                g_desktop->m_itemCount = 0;
                g_desktop->AddPopupItem("\xbb\xe7\xbf\xeb\xc7\xcf\xb1\xe2", 2, item, g_desktop->m_index);   // "사용하기" (use)
                g_desktop->OpenPopup(mx + 0xF, my + 10, this);
                m_picked = item;
            }
            for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
                (*it)->OnLeftDown();
        }
    }
    else if (my > 0xC && my < 0x23)
    {
        int before = m_sub;
        unsigned i;
        int right;
        for (i = 0, right = 0xD8; i < m_diaryTabs.size(); i++, right += 0x4C)
        {
            if (mx > right - 0x43 && mx < right)
            {
                if (m_selected != 0)
                    m_selected->m_selected = 0;
                m_selected = m_diaryTabs[i];
                m_selected->m_selected = 1;
                m_selected->m_tick = 0;
                m_selected->m_pulse = 1;
                Rebuild((int)i);
                g_desktop->m_goalX = right - 0x2F;
                g_desktop->m_goalY = 0x1C;
            }
        }
        if (m_sub != before)
        PlaySound("\xc3\xa5\xb0\xa5\xc7\xc7.wav");  // "책갈피.wav" (bookmark)
    }
}

// The help texts of the status page: where the mouse has to be (x, y, width, height) and
// two lines for the bottom of the desktop. The table is at 00491F60: 25 entries of 0xB0 bytes.
struct UIHelpArea
{
    int  m_x;
    int  m_y;
    int  m_w;
    int  m_h;
    char m_text1[0x50];
    char m_text2[0x50];
};

static const UIHelpArea g_helpAreas[25] = {
    // 현재의 레벨 | 
    { 160, 96, 100, 15,
      "\xc7\xf6\xc0\xe7\xc0\xc7 \xb7\xb9\xba\xa7",
      "" },
    // 현재의 경험치와 다음 레벨로 올라가기 위해 필요한 경험치 | 
    { 160, 115, 100, 15,
      "\xc7\xf6\xc0\xe7\xc0\xc7 \xb0\xe6\xc7\xe8\xc4\xa1\xbf\xcd \xb4\xd9\xc0\xbd \xb7\xb9\xba\xa7\xb7\xce \xbf\xc3\xb6\xf3\xb0\xa1\xb1\xe2 \xc0\xa7\xc7\xd8 \xc7\xca\xbf\xe4\xc7\xd1 \xb0\xe6\xc7\xe8\xc4\xa1",
      "" },
    // 현재배리어량 / 배리어량의 최대치 | 
    { 160, 135, 170, 25,
      "\xc7\xf6\xc0\xe7\xb9\xe8\xb8\xae\xbe\xee\xb7\xae / \xb9\xe8\xb8\xae\xbe\xee\xb7\xae\xc0\xc7 \xc3\xd6\xb4\xeb\xc4\xa1",
      "" },
    // 현재체력량 / 체력의 최대치 | 
    { 160, 170, 170, 25,
      "\xc7\xf6\xc0\xe7\xc3\xbc\xb7\xc2\xb7\xae / \xc3\xbc\xb7\xc2\xc0\xc7 \xc3\xd6\xb4\xeb\xc4\xa1",
      "" },
    // 지적스킬포인트 (I.S.P) 의 현재수치/최대치 | 
    { 340, 125, 100, 20,
      "\xc1\xf6\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (I.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1",
      "" },
    // 감성적스킬포인트 (I.S.P) 의 현재수치/최대치 | 
    { 340, 150, 100, 20,
      "\xb0\xa8\xbc\xba\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (I.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1",
      "" },
    // 육체적스킬포인트 (I.S.P) 의 현재수치/최대치 | 
    { 340, 175, 100, 20,
      "\xc0\xb0\xc3\xbc\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (I.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1",
      "" },
    // 완력 | 
    { 160, 211, 65, 15,
      "\xbf\xcf\xb7\xc2",
      "" },
    // 멧집 | 
    { 160, 228, 65, 15,
      "\xb8\xe4\xc1\xfd",
      "" },
    // 지력 | 
    { 160, 245, 65, 15,
      "\xc1\xf6\xb7\xc2",
      "" },
    // 민첩성 | 
    { 160, 262, 65, 15,
      "\xb9\xce\xc3\xb8\xbc\xba",
      "" },
    // 운 | 
    { 160, 279, 65, 15,
      "\xbf\xee",
      "" },
    // 공격력 | 기본적인 완력에 장착한 아이템에 의해 가감된 수치
    { 325, 211, 65, 12,
      "\xb0\xf8\xb0\xdd\xb7\xc2",
      "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xbf\xcf\xb7\xc2\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },
    // 방어력 | 기본적인 맷집에 장착한 아이템에 의해 가감된 수치
    { 325, 228, 65, 15,
      "\xb9\xe6\xbe\xee\xb7\xc2",
      "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xb8\xcb\xc1\xfd\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },
    // 마력 | 기본적인 지력에 장착한 아이템에 의해 가감된 수치
    { 325, 245, 65, 15,
      "\xb8\xb6\xb7\xc2",
      "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xc1\xf6\xb7\xc2\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },
    // 스피드 | 기본적인 민첩성에 장착한 아이템에 의해 가감된 수치
    { 325, 262, 65, 15,
      "\xbd\xba\xc7\xc7\xb5\xe5",
      "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xb9\xce\xc3\xb8\xbc\xba\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },
    // 크리티컬 확률 | 기본적인 운에 장착한 아이템에 의해 가감된 수치
    { 325, 279, 65, 15,
      "\xc5\xa9\xb8\xae\xc6\xbc\xc4\xc3 \xc8\xae\xb7\xfc",
      "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xbf\xee\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },
    // 머리부분에 장착하는 헬멧류의 아이템 | 주로 방어력에 영향을 끼친다
    { 160, 315, 115, 22,
      "\xb8\xd3\xb8\xae\xba\xce\xba\xd0\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xcf\xb4\xc2 \xc7\xef\xb8\xe4\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xc1\xd6\xb7\xce \xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },
    // 손에 장착하는 무기류의 아이템 | 주로 공격력에 영향을 끼친다
    { 160, 343, 115, 22,
      "\xbc\xd5\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xcf\xb4\xc2 \xb9\xab\xb1\xe2\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xc1\xd6\xb7\xce \xb0\xf8\xb0\xdd\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },
    // 입고 있는 갑옷류의 아이템 | 주로 방어력에 영향을 끼친다
    { 160, 371, 115, 22,
      "\xc0\xd4\xb0\xed \xc0\xd6\xb4\xc2 \xb0\xa9\xbf\xca\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xc1\xd6\xb7\xce \xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },
    // 신고 있는 신발류의 아이템 | 주로 스피드에 영향을 끼친다
    { 160, 399, 115, 22,
      "\xbd\xc5\xb0\xed \xc0\xd6\xb4\xc2 \xbd\xc5\xb9\xdf\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xc1\xd6\xb7\xce \xbd\xba\xc7\xc7\xb5\xe5\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },
    // 목에 거는 악세사리류의 아이템 | 다양한 효과가 있다
    { 325, 315, 115, 22,
      "\xb8\xf1\xbf\xa1 \xb0\xc5\xb4\xc2 \xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9" },
    // 손에 쥐고 있는 방패류의 아이템 | 주로방어력에 영향을 끼친다
    { 325, 343, 115, 22,
      "\xbc\xd5\xbf\xa1 \xc1\xe3\xb0\xed \xc0\xd6\xb4\xc2 \xb9\xe6\xc6\xd0\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xc1\xd6\xb7\xce\xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },
    // 악세사리류의 아이템 | 다양한 효과가 있다
    { 325, 371, 115, 22,
      "\xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9" },
    // 악세사리류의 아이템 | 다양한 효과가 있다
    { 325, 399, 115, 22,
      "\xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb",
      "\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9" },
};

// 0046BA50: the mouse moved. The tab icon under it grows a little; on the menu
// side the children are told when it is below the row of tabs; and on the status
// page the text of the area it is over goes to the desktop's help lines (empty
// when it is over none).
void UITab::OnHover()
{
    // (retail: the tab search written out, m_page == 0 first, the tab row
    // tested as my > 0xC && my < 0x23)
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_page == 0)
    {
        if (my > 0xC && my < 0x23)
        {
            // the tab icon under the mouse grows a little (a touch, not a pick)
            unsigned i;
            int right;
            for (i = 0, right = 0xD8; i < m_menuTabs.size(); i++, right += 0x4C)
            {
                if (mx > right - 0x43 && mx < right && m_menuTabs[i] != m_hover)
                {
                    m_hover = m_menuTabs[i];
                    m_hover->m_tick = 0;
                    m_hover->m_pulse = 0;
                }
            }
        }
        else
        {
            for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
                (*it)->OnHover();
        }
        switch (m_sub)                  // (retail: sub 2 / jne, a one-case switch)
        {
        case 2:
        {
            unsigned i;                 // (retail compares with jb)
            for (i = 0; i < 25; i++)
            {
                const UIHelpArea& area = g_helpAreas[i];
                if (mx > area.m_x && mx < area.m_x + area.m_w && my > area.m_y && my < area.m_y + area.m_h)
                {
                    g_desktop->m_help1 = area.m_text1;
                    g_desktop->m_help2 = area.m_text2;
                    break;
                }
            }
            if (i == 25)
            {
                g_desktop->m_help1 = "";
                g_desktop->m_help2 = "";
            }
            break;
        }
        }
    }
    else if (my > 0xC && my < 0x23)
    {
        unsigned i;
        int right;
        for (i = 0, right = 0xD8; i < m_diaryTabs.size(); i++, right += 0x4C)
        {
            if (mx > right - 0x43 && mx < right && m_diaryTabs[i] != m_hover)
            {
                m_hover = m_diaryTabs[i];
                m_hover->m_tick = 0;
                m_hover->m_pulse = 0;
            }
        }
    }
}

// ---- the pages ----

// 00469790: the sheet of the tab under the sprites: what the picture holds and the texts.
void UITab::DrawBack(CRC* rc)
{
    // (retail: the m_page == 0 switch first; every case draws its own tab
    // picture by name)
    if (m_page == 0)
    {
        int n;
        char file[0x80];
        switch (m_sub)
        {
        case 0:
        {
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\item_desk.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab1-5.bmp"))));
            // The list: two columns, the item, its number and its picture.
            int hit;
            if (g_desktop->m_popup != 0)
            {
                if (g_desktop->m_popupOwner == this)
                    hit = m_picked;
                else
                    hit = -1;
            }
            else
                hit = ItemAt();
            int y = 0x77;
            for (n = 0; y < 0x17B; y += 0xD, n++)
            {
                int row = n + m_top * 2;
                if (row >= m_rows)
                    continue;
                char count[0x10];
                if (n % 2 == 0)                 // (retail: signed % 2)
                {
                    if (row == hit)
                        rc->DrawText(0xCE, y, (std::string("&r") + g_itemList.m_names[row]).c_str(), 0);
                    else
                        rc->DrawTextInverse(0xCE, y, g_itemList.m_names[row].c_str(), 0);
                    _itoa(g_itemList.m_qty[row], count, 10);
                    rc->DrawTextInverse(0x154, y, count, 0);
                    sprintf(file, "Item\\%s", g_items[g_itemList.m_index[row]].m_picture);
                    rc->DrawBitmap(0xAA, y - 2, (CBitmapRes*)g_scene->GetRes(std::string(file)));
                }
                else
                {
                    if (row == hit)
                        rc->DrawText(0x1A0, y - 0xD, (std::string("&r") + g_itemList.m_names[row]).c_str(), 0);
                    else
                        rc->DrawTextInverse(0x1A0, y - 0xD, g_itemList.m_names[row].c_str(), 0);
                    _itoa(g_itemList.m_qty[row], count, 10);
                    rc->DrawTextInverse(0x226, y - 0xD, count, 0);
                    sprintf(file, "Item\\%s", g_items[g_itemList.m_index[row]].m_picture);
                    rc->DrawBitmap(0x17C, y - 0xF, (CBitmapRes*)g_scene->GetRes(std::string(file)));
                }
            }
            break;
        }
        case 1:
            // The equipment: the character's picture (named after it), the eight items'
            // pictures in two columns and their names beside them.
            sprintf(file, "UserInterface\\%s_eq.bmp", g_curChar->m_name);
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string(file))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab2-5.bmp"))));
            // (retail has the eight pictures and names written out one by one)
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[3]].m_picture);
            rc->DrawBitmap(0x104, 0x31, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[0]].m_picture);
            rc->DrawBitmap(0x104, 0x4D, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[1]].m_picture);
            rc->DrawBitmap(0x104, 0x69, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[4]].m_picture);
            rc->DrawBitmap(0x104, 0x85, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[5]].m_picture);
            rc->DrawBitmap(0x156, 0x31, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[2]].m_picture);
            rc->DrawBitmap(0x156, 0x4D, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[6]].m_picture);
            rc->DrawBitmap(0x156, 0x69, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[7]].m_picture);
            rc->DrawBitmap(0x156, 0x85, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            rc->DrawTextInverse(0xAC, 0x33, g_items[g_curChar->m_equip[3]].m_name, 0);
            rc->DrawTextInverse(0xAC, 0x4F, g_items[g_curChar->m_equip[0]].m_name, 0);
            rc->DrawTextInverse(0xAC, 0x6B, g_items[g_curChar->m_equip[1]].m_name, 0);
            rc->DrawTextInverse(0xAC, 0x87, g_items[g_curChar->m_equip[4]].m_name, 0);
            rc->DrawTextInverse(0x171, 0x33, g_items[g_curChar->m_equip[5]].m_name, 0);
            rc->DrawTextInverse(0x171, 0x4F, g_items[g_curChar->m_equip[2]].m_name, 0);
            rc->DrawTextInverse(0x171, 0x6B, g_items[g_curChar->m_equip[6]].m_name, 0);
            rc->DrawTextInverse(0x171, 0x87, g_items[g_curChar->m_equip[7]].m_name, 0);
            break;
        case 2:
            // The status: the same, lower, under the numbers that DrawSprites draws.
            sprintf(file, "UserInterface\\%s_desk.bmp", g_curChar->m_name);
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string(file))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab3-5.bmp"))));
            // (retail has the eight pictures and names written out one by one)
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[3]].m_picture);
            rc->DrawBitmap(0xF8, 0x13A, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[0]].m_picture);
            rc->DrawBitmap(0xF8, 0x156, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[1]].m_picture);
            rc->DrawBitmap(0xF8, 0x172, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[4]].m_picture);
            rc->DrawBitmap(0xF8, 0x18E, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[5]].m_picture);
            rc->DrawBitmap(0x14A, 0x13A, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[2]].m_picture);
            rc->DrawBitmap(0x14A, 0x156, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[6]].m_picture);
            rc->DrawBitmap(0x14A, 0x172, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[7]].m_picture);
            rc->DrawBitmap(0x14A, 0x18E, (CBitmapRes*)g_scene->GetRes(std::string(file)));
            rc->DrawTextInverse(0xA0, 0x13C, g_items[g_curChar->m_equip[3]].m_name, 0);
            rc->DrawTextInverse(0xA0, 0x158, g_items[g_curChar->m_equip[0]].m_name, 0);
            rc->DrawTextInverse(0xA0, 0x174, g_items[g_curChar->m_equip[1]].m_name, 0);
            rc->DrawTextInverse(0xA0, 0x190, g_items[g_curChar->m_equip[4]].m_name, 0);
            rc->DrawTextInverse(0x165, 0x13C, g_items[g_curChar->m_equip[5]].m_name, 0);
            rc->DrawTextInverse(0x165, 0x158, g_items[g_curChar->m_equip[2]].m_name, 0);
            rc->DrawTextInverse(0x165, 0x174, g_items[g_curChar->m_equip[6]].m_name, 0);
            rc->DrawTextInverse(0x165, 0x190, g_items[g_curChar->m_equip[7]].m_name, 0);
            break;
        case 3:
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\non-inside.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab4-5.bmp"))));
            break;
        case 4:
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\non-inside.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab5-5.bmp"))));
            break;
        }
    }
    else
    {
        switch (m_sub)
        {
        case 0:
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\non-inside.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab1-5.bmp"))));
            break;
        case 1:
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\non-inside.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab2-5.bmp"))));
            break;
        case 2:
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\non-inside.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab3-5.bmp"))));
            break;
        case 3:
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\non-inside.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab4-5.bmp"))));
            break;
        case 4:
            rc->DrawBitmap(0x9A, 0x26, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\non-inside.bmp"))));
            rc->DrawBitmap(0x9A, 4, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab5-5.bmp"))));
            break;
        }
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawBack(rc);
}

// 0046AC40 and 0046ACD0: the highest of the five stats (+0x74 on) or of the five
// derived numbers (+0x60 on) in the party.
static int PartyMax(int first)
{
    int best = 0;
    for (int i = 0; i < g_gameData.m_partySize; i++)
    {
        const CCharacter& c = g_gameData.m_chars[g_gameData.m_partyOrder[i]];
        for (int k = first; k < first + 5; k++)
        {
            if (best < c.m_x60[k])
                best = c.m_x60[k];
        }
    }
    return best;
}

// 0046AD60: the tab's sprites: on the status tab of the menu the status page, then the
// tab icons (the menu's or the diary's), then the children.
void UITab::DrawSprites(CRC* rc)
{
    if (m_page == 0)
    {
        switch (m_sub)                  // (retail: sub 2 / jne; the status page written out here)
        {
        case 2:
        {
            char text[0x100];
            RECT bar;

            DrawSmallText(rc, 0xA0, 0x6C, "Level", 0);
            DrawNumber(rc, 0xD0, 0x6C, g_curChar->m_x2C, 0);
            DrawSmallText(rc, 0xA0, 0x7E, "Exp", 0);
            sprintf(text, "%d/%d", g_curChar->m_x28, 99999);
            DrawSmallText(rc, 0xD0, 0x7E, text, 0);

            // Barrier points
            DrawSmallText(rc, 0xA0, 0x90, "Barrier Point", 0);
            sprintf(text, "%d/%d", g_curChar->m_bp, g_curChar->m_maxBp);
            DrawSmallTextRight(rc, 0x140, 0x90, text, 0);
            rc->DrawSpriteIndex(0xBA, 0x96, g_sprMgr.GetSprite(std::string("system/status.spr")), 0, 0xFFFFFFFF);
            bar.top = 0x97;
            bar.bottom = 0x99;
            bar.left = (int)(329.0f - (double)(g_curChar->m_maxBp - g_curChar->m_bp) / g_curChar->m_maxBp * 142.0f);
            bar.right = 0x149;
            rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);

            // Hit points
            DrawSmallText(rc, 0xA0, 0xB4, "Hit Point", 0);
            sprintf(text, "%d/%d", g_curChar->m_hp, g_curChar->m_maxHp);
            DrawSmallTextRight(rc, 0x140, 0xB4, text, 0);
            rc->DrawSpriteIndex(0xBA, 0xBA, g_sprMgr.GetSprite(std::string("system/status.spr")), 1, 0xFFFFFFFF);
            bar.top = 0xBB;
            bar.bottom = 0xBD;
            bar.left = (int)(329.0f - (double)(g_curChar->m_maxHp - g_curChar->m_hp) / g_curChar->m_maxHp * 142.0f);
            bar.right = 0x149;
            rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);

            // The three kinds of magic points: a name, a picture, the numbers, and a flask of
            // 22 frames of "system/battle" (action 5) that empties.
            // The three kinds of magic points: a name, a picture, the numbers, and a flask of
            // 22 frames of "system/battle" (action 5) that empties (written out three times, as retail).
            DrawSmallText(rc, 0x154, 0x90, "I.S.P.", 0);
            rc->DrawSpriteIndex(0x178, 0x7A, g_sprMgr.GetSprite(std::string("system/status.spr")), 2, 0xFFFFFFFF);
            sprintf(text, "%d/%d", g_curChar->m_mp[0][0], g_curChar->m_mp[0][1]);
            DrawSmallTextRight(rc, 0x1AE, 0x90, text, 0);
            rc->DrawActFrame(0x185, 0x8B, g_sprMgr.GetAct(std::string("system/battle.act")),
                             g_sprMgr.GetSprite(std::string("system/battle.spr")), 5,
                             (int)((double)(g_curChar->m_mp[0][1] - g_curChar->m_mp[0][0]) / g_curChar->m_mp[0][1] * 22.0f), 1.0f, 0, 0xFFFFFFFF);
            DrawSmallText(rc, 0x154, 0xA8, "E.S.P.", 0);
            rc->DrawSpriteIndex(0x178, 0x92, g_sprMgr.GetSprite(std::string("system/status.spr")), 3, 0xFFFFFFFF);
            sprintf(text, "%d/%d", g_curChar->m_mp[1][0], g_curChar->m_mp[1][1]);
            DrawSmallTextRight(rc, 0x1AE, 0xA8, text, 0);
            rc->DrawActFrame(0x185, 0xA3, g_sprMgr.GetAct(std::string("system/battle.act")),
                             g_sprMgr.GetSprite(std::string("system/battle.spr")), 5,
                             (int)((double)(g_curChar->m_mp[1][1] - g_curChar->m_mp[1][0]) / g_curChar->m_mp[1][1] * 22.0f), 1.0f, 0, 0xFFFFFFFF);
            DrawSmallText(rc, 0x154, 0xC0, "P.S.P.", 0);
            rc->DrawSpriteIndex(0x178, 0xAA, g_sprMgr.GetSprite(std::string("system/status.spr")), 4, 0xFFFFFFFF);
            sprintf(text, "%d/%d", g_curChar->m_mp[2][0], g_curChar->m_mp[2][1]);
            DrawSmallTextRight(rc, 0x1AE, 0xC0, text, 0);
            rc->DrawActFrame(0x185, 0xBB, g_sprMgr.GetAct(std::string("system/battle.act")),
                             g_sprMgr.GetSprite(std::string("system/battle.spr")), 5,
                             (int)((double)(g_curChar->m_mp[2][1] - g_curChar->m_mp[2][0]) / g_curChar->m_mp[2][1] * 22.0f), 1.0f, 0, 0xFFFFFFFF);

            // The five stats (the left column) and the five numbers they give (the right).
            DrawSmallText(rc, 0xA0, 0xDD, "STR", 0);
            DrawNumberRight(rc, 0xE0, 0xDD, g_curChar->m_x60[5], 0);
            DrawSmallText(rc, 0xA0, 0xEF, "VIT", 0);
            DrawNumberRight(rc, 0xE0, 0xEF, g_curChar->m_x60[6], 0);
            DrawSmallText(rc, 0xA0, 0x101, "INT", 0);
            DrawNumberRight(rc, 0xE0, 0x101, g_curChar->m_x60[7], 0);
            DrawSmallText(rc, 0xA0, 0x113, "AGI", 0);
            DrawNumberRight(rc, 0xE0, 0x113, g_curChar->m_x60[8], 0);
            DrawSmallText(rc, 0xA0, 0x125, "LUK", 0);
            DrawNumberRight(rc, 0xE0, 0x125, g_curChar->m_x60[9], 0);
            DrawSmallText(rc, 0x170, 0xDD, "ATK", 0);
            DrawNumberRight(rc, 0x1B0, 0xDD, g_curChar->m_x60[0], 0);
            DrawSmallText(rc, 0x170, 0xEF, "DEF", 0);
            DrawNumberRight(rc, 0x1B0, 0xEF, g_curChar->m_x60[1], 0);
            DrawSmallText(rc, 0x170, 0x101, "MAG", 0);
            DrawNumberRight(rc, 0x1B0, 0x101, g_curChar->m_x60[2], 0);
            DrawSmallText(rc, 0x170, 0x113, "SPD", 0);
            DrawNumberRight(rc, 0x1B0, 0x113, g_curChar->m_x60[3], 0);
            DrawSmallText(rc, 0x170, 0x125, "CRI", 0);
            DrawNumberRight(rc, 0x1B0, 0x125, g_curChar->m_x60[4], 0);

            // The two charts share a scale: the highest number of the party (the
            // windows.h max macro: retail calls each PartyMax twice).
            float scale = (float)max(PartyMax(5), PartyMax(0));
            // A pentagon of five spokes, 44 pixels at most, round (297, 253): the five
            // numbers as fractions of the scale, drawn as five triangles with the centre.
            {
                float spoke[5];
                CTlVertex tri[3];
                int i;
                for (i = 0; i < 3; i++)
                {
                    tri[i].z = 1.0f;
                    tri[i].rhw = 1.0f;
                    tri[i].color = 0xFFD8E0E8;
                    tri[i].u = 0.0f;
                    tri[i].v = 0.0f;
                }
                tri[0].x = 297.0f;
                tri[0].y = 253.0f;
                for (i = 0; i < 5; i++)
                    spoke[i] = (float)g_curChar->m_x60[i] / scale;
                for (i = 0; i < 5; i++)
                {
                    float next = (i < 4) ? 44.0f * spoke[i + 1] : spoke[0] * 44.0f;
                    float turn = ((float)i * 72.0f - 90.0f) * DEG_TO_RAD;
                    tri[1].x = (float)(cos(turn) * (44.0f * spoke[i]) + 297.0f);
                    tri[1].y = (float)(sin(turn) * (44.0f * spoke[i]) + 253.0f);
                    turn = ((float)(i + 1) * 72.0f - 90.0f) * DEG_TO_RAD;
                    tri[2].x = (float)(next * cos(turn) + 297.0f);
                    tri[2].y = (float)(next * sin(turn) + 253.0f);
                    rc->DrawTriangle(tri);
                }
            }
            {
                float spoke[5];
                CTlVertex tri[3];
                int i;
                for (i = 0; i < 3; i++)
                {
                    tri[i].z = 1.0f;
                    tri[i].rhw = 1.0f;
                    tri[i].color = 0xFFB0B8D8;
                    tri[i].u = 0.0f;
                    tri[i].v = 0.0f;
                }
                tri[0].x = 297.0f;
                tri[0].y = 253.0f;
                for (i = 0; i < 5; i++)
                    spoke[i] = (float)(g_curChar->m_x60 + 5)[i] / scale;
                for (i = 0; i < 5; i++)
                {
                    float next = (i < 4) ? 44.0f * spoke[i + 1] : spoke[0] * 44.0f;
                    float turn = ((float)i * 72.0f - 90.0f) * DEG_TO_RAD;
                    tri[1].x = (float)(cos(turn) * (44.0f * spoke[i]) + 297.0f);
                    tri[1].y = (float)(sin(turn) * (44.0f * spoke[i]) + 253.0f);
                    turn = ((float)(i + 1) * 72.0f - 90.0f) * DEG_TO_RAD;
                    tri[2].x = (float)(next * cos(turn) + 297.0f);
                    tri[2].y = (float)(next * sin(turn) + 253.0f);
                    rc->DrawTriangle(tri);
                }
            }
            break;
        }
        }
        for (unsigned i = 0; i < m_menuTabs.size(); i++)
            m_menuTabs[i]->DrawTab((int)i, rc);
    }
    else
    {
        for (unsigned i = 0; i < m_diaryTabs.size(); i++)
            m_diaryTabs[i]->DrawTab((int)i, rc);
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawSprites(rc);
}
