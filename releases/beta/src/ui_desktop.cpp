// ui_desktop.cpp - the menu's UIDesktop, its three tabs and their icons
// (0x470080-0x4724A0, Korean Beta).
//
// Rewritten for the Beta. The Beta's desktop holds its three tabs (status,
// diary, tactics) as members, and each tab holds its pages (ui_pane.cpp); the icons are
// one 0x34-byte struct with their own sprite, act and label. The desktop's constructor,
// destructor, SelectTab and draws are written from the Beta bytes; the mouse slots are
// the trial's code with the Beta's fields (labelled per function). UITab's constructor,
// destructor and Select and UITacticsTab's constructor and Select are the later game's
// code (src/ArcExe), the bytes being identical.
//
// The mouse is read from g_mouse, which RunMenu polled; the slots are called from there
// (see ui_text.cpp).

#include "Common.h"
#include "UI.h"
#include "GameData.h"
#include "Input.h"
#include "ResSpr.h"
#include "ActRes.h"
#include "SprMgr.h"
#include "RC.h"
#include "window.h"
#include "Frame3d.h"
#include "ArcturusContext.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

UIDesktop* g_desktop;                           // 00584508
CCharacter* g_curChar;                          // 0058450C
int g_menuFrame;                                // 00584510

#define DEG_TO_RAD 0.017453289f   // 004882E0; a literal (see BUILD.md)

// ---- UIObject: what the widgets share with the later game ----
// 0046FEE0 (UIObject), 0046FF40 (~UIObject), 0046FFD0 (AddChild) and 00470020 (DeleteAll)
// are the later game's code, exactly (src/ArcExe/ui_framework.cpp).

// 00470080 and 00470090: the desktop sends the mouse to one widget first (a scroll bar
// being dragged, a button held down).
void UIObject::SetCapture()
{
    g_desktop->m_capture = this;
}

void UIObject::ReleaseCapture()
{
    g_desktop->m_capture = 0;
}

// ---- UIDesktop ----

// 004700A0: the icons of the party (status tab) and of the diary (diary tab), the first
// member picked, the status tab shown, and the close button.
UIDesktop::UIDesktop()
{
    g_desktop = this;
    SelectTab(0);
    for (int i = 0; i < g_gameData.m_partySize; i++)
    {
        UIPartyIcon* icon = new UIPartyIcon;
        icon->Setup(0x40, i * 0x30 + 0x4A, "system\\PlayerIcon.act", "system\\PlayerIcon.spr",
                    g_gameData.m_partyOrder[i], 0, g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_name);
        m_members.push_back(icon);
    }
    const char* labels[5] = { "Records", "Save", "Load", "Options", "Exit" };
    m_current = m_members[0];
    m_current->m_selected = 1;
    m_index = 0;
    g_curChar = &g_gameData.m_chars[g_gameData.m_partyOrder[0]];
    m_hover = 0;
    for (i = 0; i < 5; i++)
    {
        UIPartyIcon* icon = new UIPartyIcon;
        icon->Setup(0x40, i * 0x30 + 0x4A, "system\\diaryIcon.act", "system\\diaryIcon.spr", i, 0, labels[i]);
        m_pages.push_back(icon);
    }
    m_open = 1;
    m_tab = &m_statusTab;
    AddChild(new UICloseSession);
    m_itemCount = 0;
    m_popup = 0;
    m_popupOwner = 0;
    m_capture = 0;
}

// 00470520: the icons are deleted.
UIDesktop::~UIDesktop()
{
    std::vector<UIPartyIcon*>::iterator it;
    for (it = m_members.begin(); it != m_members.end(); it++)
        delete *it;
    m_members.erase(m_members.begin(), m_members.end());
    for (it = m_pages.begin(); it != m_pages.end(); it++)
        delete *it;
    m_pages.erase(m_pages.begin(), m_pages.end());
}

// 00470760: show tab `n`: 0 status, 1 diary, 2 tactics.
void UIDesktop::SelectTab(int n)
{
    m_tabIndex = n;
    switch (n)
    {
    case 0:
        m_tab = &m_statusTab;
        break;
    case 1:
        m_tab = &m_diaryTab;
        break;
    case 2:
        m_tab = &m_tacticsTab;
        break;
    }
}

// 004707B0: the frame, the left bar of the tab shown, the two help lines, the tab and the
// children.
void UIDesktop::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0, 0, "UserInterface\\desktop.bmp");
    switch (m_tabIndex)
    {
    case 0:
        DrawBitmap(rc, 9, 0x25, "UserInterface\\ltab-01.bmp");
        break;
    case 1:
        DrawBitmap(rc, 9, 0x25, "UserInterface\\ltab-02.bmp");
        break;
    case 2:
        DrawBitmap(rc, 9, 0x25, "UserInterface\\ltab-03.bmp");
        break;
    }
    rc->DrawText(0x96, 0x1B7, m_help1.c_str(), 0);
    rc->DrawText(0x96, 0x1C9, m_help2.c_str(), 0);
    m_tab->DrawBack(rc);
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawBack(rc);
}

// 00470870: the icons of the bar, the money and the weight the party carries against what
// it can carry, the tab's and the children's sprites and the pop-up's frame.
void UIDesktop::DrawSprites(CRC* rc)
{
    std::vector<UIPartyIcon*>::iterator it;
    int i;
    char text[0xC];
    g_menuFrame++;
    if (m_tabIndex == 0)
    {
        for (it = m_members.begin(); it != m_members.end(); it++)
            (*it)->Draw(rc);
    }
    else
    {
        for (it = m_pages.begin(); it != m_pages.end(); it++)
            (*it)->Draw(rc);
    }
    int limit = 0;
    int carried = 0;
    for (i = 0; i < 1000; i++)
    {
        if (g_gameData.m_itemCounts[i] > 0)
            carried += g_gameData.m_itemCounts[i] * g_items[i].m_weight;
    }
    for (i = 0; i < g_gameData.m_partySize; i++)
    {
#define EQUIP_WEIGHT(k) g_items[g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_equip[k]].m_weight
        carried += EQUIP_WEIGHT(0) + EQUIP_WEIGHT(1) + EQUIP_WEIGHT(2) + EQUIP_WEIGHT(3)
                 + EQUIP_WEIGHT(4) + EQUIP_WEIGHT(5) + EQUIP_WEIGHT(6) + EQUIP_WEIGHT(7);
#undef EQUIP_WEIGHT
    }
    for (i = 0; i < g_gameData.m_partySize; i++)
        limit += g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x30;
    rc->DrawSpriteIndex(0x1E, 0x1BA, g_sprMgr.GetSprite(std::string("system/system.spr")), 0x3A, 0xFFFFFFFF);
    sprintf(text, "%d ", g_gameData.m_gold);
    DrawSysTextRight(rc, 0x80, 0x1C7, text, 0);
    sprintf(text, "%d/%d", carried, limit);
    DrawSysTextRight(rc, 0x78, 0x1D8, text, 0);
    m_tab->DrawSprites(rc);
    for (std::list<UIObject*>::iterator child = m_children.begin(); child != m_children.end(); child++)
        (*child)->DrawSprites(rc);
    if (m_popup)
        DrawPopupFrame(rc, m_popupX, m_popupY, m_popupCols, m_popupRows);
}

// 00470B20: the lines of the pop-up, the one under the mouse in the other colour ("&r").
void UIDesktop::DrawFront(CRC* rc)
{
    if (m_popup == 0)
        return;
    int hit = PopupHit();
    for (int i = 0; i < m_popupRows; i++)
    {
        if (hit == i)
            rc->DrawText(m_popupX, m_popupY + i * 0x14 - 2, (std::string("&r") + std::string(m_items[i].m_text)).c_str(), 0);
        else
            rc->DrawTextInverse(m_popupX, m_popupY + i * 0x14 - 2, m_items[i].m_text, 0);
    }
}

// 00470D90 (trial 004688E0): the line of the pop-up under the mouse, -1 when the mouse is outside it.
int UIDesktop::PopupHit()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (mx < m_popupX || my < m_popupY
        || mx > m_popupX + (m_popupCols + 1) * 0x14     // retail cmp mx,right / jg
        || my > m_popupY + m_popupRows * 0x14)
        return -1;
    return (my - m_popupY) / 0x14;
}

// 00470E00 (adapted from the trial's 00468950, m_side -> m_tabIndex): the mouse moved. Not
// while the pop-up is open. The icon it is over grows a little.
void UIDesktop::OnHover()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
        return;
    if (m_capture != 0)
        m_capture->OnHover();
    if (m_tabIndex == 0)
    {
        if (mx > 13 && mx < 0x77)
        {
            unsigned i;
            int top;
            for (i = 0, top = 0x54; i < m_members.size(); i++, top += 0x30)
            {
                if (my > top - 0x29 && my < top && m_members[i] != m_hover)
                {
                    m_hover = m_members[i];
                    m_hover->Pulse(0);
                }
            }
        }
    }
    else if (mx > 13 && mx < 0x77)
    {
        unsigned i;
        int top;
        for (i = 0, top = 0x54; i < m_pages.size(); i++, top += 0x30)
        {
            if (my > top - 0x29 && my < top && m_pages[i] != m_hover)
            {
                m_hover = m_pages[i];
                m_hover->Pulse(0);
            }
        }
    }
    m_tab->OnHover();
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnHover();
}

// 00470F10: a left press. The pop-up takes it: "move up" / "move down" take the party off
// the map, change the order, put it back and make the icons again; "use" uses the item.
// Without it the capture gets it first; a press on the left strip picks the tab (party,
// diary, tactics); a press on an icon picks it; then the tab and the children.
void UIDesktop::OnLeftDown()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
    {
        int hit = PopupHit();
        if (hit == -1)
        {
            m_popup = 0;
            return;
        }
        switch (m_items[hit].m_id)
        {
        case 0:
            if (m_items[hit].m_arg1 <= 0)
                break;
            ((CArcturusContext*)g_scene->Get3dContext())->RemoveParty();
            g_gameData.MovePartyUp(m_items[hit].m_arg1);
        respawn:
            // the party back on the map, and its icons again
            ((CArcturusContext*)g_scene->Get3dContext())->SpawnParty();
            {
                std::vector<UIPartyIcon*>::iterator it;
                for (it = m_members.begin(); it != m_members.end(); it++)
                    delete *it;
                m_members.erase(m_members.begin(), m_members.end());
                for (int i = 0; i < g_gameData.m_partySize; i++)
                {
                    UIPartyIcon* icon = new UIPartyIcon;
                    icon->Setup(0x40, i * 0x30 + 0x4A, "system\\PlayerIcon.act", "system\\PlayerIcon.spr",
                                g_gameData.m_partyOrder[i], 0, g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_name);
                    m_members.push_back(icon);
                }
            }
            break;
        case 1:
            if (m_items[hit].m_arg1 >= g_gameData.m_partySize - 1)
                break;
            ((CArcturusContext*)g_scene->Get3dContext())->RemoveParty();
            g_gameData.MovePartyDown(m_items[hit].m_arg1);
            goto respawn;
        case 2:
            g_gameData.UseItem(m_items[hit].m_arg1, m_items[hit].m_arg2);
            break;
        }
        m_popup = 0;
        return;
    }
    if (m_capture != 0)
        m_capture->OnLeftDown();
    if (mx < 0x16)
    {
        if (my > 0x28 && my < 0x7B && m_tabIndex != 0)
            SelectTab(0);
        else if (my > 0x7B && my < 0xCC && m_tabIndex != 1)
            SelectTab(1);
        else if (my > 0xCC && my < 0x11F && m_tabIndex != 2)
            SelectTab(2);
    }
    unsigned i;
    int top;
    if (m_tabIndex == 0)
    {
        if (mx > 0x16 && mx < 0x77)
        {
            for (i = 0, top = 0x54; i < m_members.size(); i++, top += 0x30)
            {
                if (my > top - 0x29 && my < top)
                {
                    if (m_current != 0)
                        m_current->m_selected = 0;
                    m_current = m_members[i];
                    m_index = i;
                    m_current->m_selected = 1;
                    m_current->Pulse(1);
                    g_curChar = &g_gameData.m_chars[g_gameData.m_partyOrder[m_index]];
                }
            }
        }
    }
    else if (mx > 0x16 && mx < 0x77)
    {
        for (i = 0, top = 0x54; i < m_pages.size(); i++, top += 0x30)
        {
            if (my > top - 0x29 && my < top)
            {
                if (m_current != 0)
                    m_current->m_selected = 0;
                m_current = m_pages[i];
                m_current->m_selected = 1;
                m_index = i;
                m_current->Pulse(1);
            }
        }
    }
    m_tab->OnLeftDown();
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnLeftDown();
}

// 00471340 (the trial's 00468C90 with the tab told too): a release. Not while the pop-up is
// open; the capture, the tab and the children are told, and the icon under the mouse
// becomes the current one.
void UIDesktop::OnUp()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
        return;
    if (m_capture != 0)
        m_capture->OnUp();
    if (m_tabIndex == 0)
    {
        if (mx > 13 && mx < 0x77)
        {
            unsigned i;
            int top;
            for (i = 0, top = 0x54; i < m_members.size(); i++, top += 0x30)
            {
                if (my > top - 0x29 && my < top)
                    m_current = m_members[i];
            }
        }
    }
    else if (mx > 13 && mx < 0x77)
    {
        unsigned i;
        int top;
        for (i = 0, top = 0x54; i < m_pages.size(); i++, top += 0x30)
        {
            if (my > top - 0x29 && my < top)
                m_current = m_pages[i];
        }
    }
    m_tab->OnUp();
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnUp();
}

// 00471420 (the trial's 00468D60 with the tab told too): a right press. On a member of the
// party it opens the pop-up "move up" / "move down"; on a diary icon it only takes the icon
// as the current one.
void UIDesktop::OnRightDown()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
    {
        if (PopupHit() == -1)
            m_popup = 0;
        return;
    }
    if (m_capture != 0)
        m_capture->OnRightDown();
    if (m_tabIndex == 0)
    {
        if (mx > 13 && mx < 0x77)
        {
            // the last icon under the mouse wins
            int slot = -1;
            unsigned i;
            int top;
            for (i = 0, top = 0x54; i < m_members.size(); i++, top += 0x30)
            {
                if (my > top - 0x29 && my < top)
                {
                    m_current = m_members[i];
                    slot = i;
                    m_index = i;
                }
            }
            if (slot != -1)
            {
                m_itemCount = 0;
                AddPopupItem("\xc0\xa7\xb7\xce \xbf\xc3\xb8\xae\xb1\xe2", 0, slot, 0);   // "위로 올리기" (move up)
                AddPopupItem("\xbe\xc6\xb7\xa1\xb7\xce \xb3\xbb\xb8\xae\xb1\xe2", 1, slot, 0);   // "아래로 내리기" (move down)
                OpenPopup(mx + 0xF, my + 10, this);
            }
        }
    }
    else if (mx > 13 && mx < 0x77)
    {
        unsigned i;
        int top;
        for (i = 0, top = 0x54; i < m_pages.size(); i++, top += 0x30)
        {
            if (my > top - 0x29 && my < top)
                m_current = m_pages[i];
        }
    }
    m_tab->OnRightDown();
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnRightDown();
}

// 00471590 (the trial's 00468EB0 with the tab told too): slot 7, the same as a release.
void UIDesktop::Slot7()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
        return;
    if (m_capture != 0)
        m_capture->Slot7();
    if (m_tabIndex == 0)
    {
        if (mx > 13 && mx < 0x77)
        {
            unsigned i;
            int top;
            for (i = 0, top = 0x54; i < m_members.size(); i++, top += 0x30)
            {
                if (my > top - 0x29 && my < top)
                    m_current = m_members[i];
            }
        }
    }
    else if (mx > 13 && mx < 0x77)
    {
        unsigned i;
        int top;
        for (i = 0, top = 0x54; i < m_pages.size(); i++, top += 0x30)
        {
            if (my > top - 0x29 && my < top)
                m_current = m_pages[i];
        }
    }
    m_tab->Slot7();
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->Slot7();
}

// 00471670 (trial 00468F80): add a line to the pop-up that is being made.
void UIDesktop::AddPopupItem(const char* text, int id, int arg1, int arg2)
{
    m_items[m_itemCount].m_id = id;
    strcpy(m_items[m_itemCount].m_text, text);
    m_items[m_itemCount].m_arg1 = arg1;
    m_items[m_itemCount].m_arg2 = arg2;
    m_itemCount++;
}

// 00471710 (trial 00469020): show the pop-up with the lines added, its corner at (x, y). It is
// as wide as its widest line, in cells of 20 pixels.
void UIDesktop::OpenPopup(int x, int y, UIObject* owner)
{
    int widest = 0;
    for (int i = 0; i < m_itemCount; i++)
    {
        int width = CRC::TextWidth(m_items[i].m_text) - 0x14;
        if (width > widest)     // retail cmp width,widest / jle
            widest = width;
    }
    m_popup = 1;
    m_popupCols = (widest + 0x13) / 0x14;
    m_popupRows = m_itemCount;
    m_popupX = x;
    m_popupY = y;
    m_popupOwner = owner;
}

// (trial 00468000): close the menu; UICloseSession::OnUp calls it.
void UIDesktop::CloseMenu()
{
    m_open = 0;
}

// ---- UITab ----

// 004717A0: from src/ArcExe ui_framework.cpp; Beta bytes identical (evidence: 004717a0
// ??0UITab@@QAE@XZ game:jewel-sp5-o2:ui_framework.obj exact).
UITab::UITab()
{
    m_curTab = NULL;
    m_hoverTab = NULL;
}

// 00471800: from src/ArcExe ui_framework.cpp; Beta bytes identical (evidence: 00471800
// ??1UITab@@UAE@XZ game:jewel-sp5-o2:ui_framework.obj exact).
UITab::~UITab()
{
}

// 00471830: the page, then the sheet of the tab shown.
void UITab::DrawBack(CRC* rc)
{
    m_page->DrawBack(rc);
    switch (m_sel)
    {
    case 0:
        DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab1-5.bmp");
        break;
    case 1:
        DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab2-5.bmp");
        break;
    case 2:
        DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab3-5.bmp");
        break;
    case 3:
        DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab4-5.bmp");
        break;
    case 4:
        DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab5-5.bmp");
        break;
    }
}

// 004718A0: the page's sprites, then the tab icons.
void UITab::DrawSprites(CRC* rc)
{
    m_page->DrawSprites(rc);
    for (std::vector<UIPartyIcon*>::iterator it = m_tabs.begin(); it != m_tabs.end(); it++)
        (*it)->DrawTab(rc);
}

// 004718E0: a click on a tab icon picks that tab and shows its page; the click goes on to
// the page.
void UITab::OnLeftDown()
{
    int i;
    int x = g_mouse.m_x;
    int y = g_mouse.m_y;
    if (y > 0xC && y < 0x23)
    {
        for (i = 0; i < m_tabs.size(); i++)
        {
            if (x > i * 0x4C + 0x95 && x < i * 0x4C + 0xD8)
            {
                if (m_curTab)
                    m_curTab->m_selected = 0;
                m_curTab = m_tabs[i];
                m_curTab->m_selected = 1;
                m_curTab->Pulse(1);
                Select(i);
                m_page->Refresh();
            }
        }
    }
    m_page->OnLeftDown();
}

// 00471980: the tab icon under the mouse pulses once when the mouse reaches it.
void UITab::OnHover()
{
    int i;
    int x = g_mouse.m_x;
    int y = g_mouse.m_y;
    if (y > 0xC && y < 0x23)
    {
        for (i = 0; i < m_tabs.size(); i++)
        {
            if (x > i * 0x4C + 0x95 && x < i * 0x4C + 0xD8)
            {
                if (m_tabs[i] != m_hoverTab)
                {
                    m_hoverTab = m_tabs[i];
                    m_hoverTab->Pulse(0);
                }
            }
        }
    }
    m_page->OnHover();
}

// ---- the three tabs ----

// 004719F0: the five pages, page 0 shown, and the five tab icons.
UIStatusTab::UIStatusTab()
{
    Select(0);
    m_page->Refresh();
    const char* labels[5] = { "Item", "Equip", "Status", "Magic", "Skill" };
    int i = 0;
    for (int x = 0xBC; x < 0x238; x += 0x4C)
    {
        UIPartyIcon* icon = new UITabIcon;
        icon->Setup(x, 0x20, "system\\tabIcon.act", "system\\tabIcon.spr", i, 0, labels[i]);
        m_tabs.push_back(icon);
        i++;
    }
}

// 00471CE0
void UIStatusTab::Select(int n)
{
    switch (n)
    {
    case 0:
        m_page = &m_item;
        break;
    case 1:
        m_page = &m_equip;
        break;
    case 2:
        m_page = &m_status;
        break;
    case 3:
        m_page = &m_magic;
        break;
    case 4:
        m_page = &m_skill;
        break;
    }
    m_sel = n;
}

// 00471D50
UIDiaryTab::UIDiaryTab()
{
    Select(0);
    m_page->Refresh();
    int i = 0;
    const char* labels[5] = { "Item", "Map", "Monster", "Scrap", "Diary" };
    for (int x = 0xBC; x < 0x238; x += 0x4C)
    {
        UIPartyIcon* icon = new UITabIcon;
        icon->Setup(x, 0x20, "system\\tabIcon.act", "system\\tabIcon.spr", i + 5, 0, labels[i]);
        m_tabs.push_back(icon);
        i++;
    }
}

// 00472040
void UIDiaryTab::Select(int n)
{
    switch (n)
    {
    case 0:
        m_page = &m_itemDiary;
        break;
    case 1:
        m_page = &m_map;
        break;
    case 2:
        m_page = &m_monster;
        break;
    case 3:
        m_page = &m_scrap;
        break;
    case 4:
        m_page = &m_diary;
        break;
    }
    m_sel = n;
}

// 004720B0: from src/ArcExe ui_pane_world.cpp; Beta bytes identical (evidence: 004720b0
// ??0UITacticsTab@@QAE@XZ game:jewel-sp5-o2:ui_pane_world.obj exact).
UITacticsTab::UITacticsTab()
{
    Select(0);
}

// 00472130: from src/ArcExe ui_pane_world.cpp; Beta bytes identical (evidence: 00472130
// ?Select@UITacticsTab@@UAEXH@Z game:jewel-sp5-o2:ui_pane_world.obj exact).
void UITacticsTab::Select(int n)
{
    m_page = &m_pane;
}

// ---- the icons ----

// 00472140
UIPartyIcon::UIPartyIcon()
{
    m_tick = 0x12;
    m_selected = 0;
    m_pulse = 0;
}

// 00472170
void UIPartyIcon::Setup(int x, int y, const char* act, const char* spr, int action, int frame, const char* label)
{
    m_x = x;
    m_y = y;
    m_spr = g_sprMgr.GetSprite(spr);
    m_act = g_sprMgr.GetAct(act);
    m_action = action;
    m_frame = frame;
    m_label = label;
}

// 004722B0: the icon at its size of the moment, a check mark over a picked one, and the
// label right of it.
void UIPartyIcon::Draw(CRC* rc)
{
    float scale;
    if (m_tick > 0x11)
    {
        scale = 1.0f;
        m_pulse = 0;
    }
    else if (m_pulse == 1)
        scale = (float)(sin((m_tick * 10 % 360) * DEG_TO_RAD) * 0.5 + 1.0);
    else
        scale = (float)(sin((m_tick * 10 % 360) * DEG_TO_RAD) * 0.20000000298023224 + 1.0);
    m_tick++;
    if (m_selected)
        rc->DrawSpriteIndex(m_x - 0x23, m_y - 0x14, g_sprMgr.GetSprite(std::string("system\\ok_shop.spr")), 0, 0xFFFFFFFF);
    rc->DrawActFrame(m_x, m_y, m_act, m_spr, m_action, m_frame, scale, 0, 0xFFFFFFFF);
    DrawSmallTextRight(rc, m_x + 0x37, m_y + 10, m_label.c_str(), 0);
}

// 004723D0: a tab icon and its label.
void UIPartyIcon::DrawTab(CRC* rc)
{
    float scale;
    if (m_tick > 0x11)
    {
        scale = 1.0f;
        m_pulse = 0;
    }
    else if (m_pulse == 1)
        scale = (float)(sin((m_tick * 10 % 360) * DEG_TO_RAD) * 0.5 + 1.0);
    else
        scale = (float)(sin((m_tick * 10 % 360) * DEG_TO_RAD) * 0.20000000298023224 + 1.0);
    m_tick++;
    rc->DrawActFrame(m_x, m_y, m_act, m_spr, m_action, m_frame, scale, 0, 0xFFFFFFFF);
    DrawSmallTextRight(rc, m_x + 0x14, m_y, m_label.c_str(), 0);
}
