// ui_desktop.cpp - the menu's UIDesktop (0x467B40-0x469260): the frame with the
// party icons on its left, the pop-up menu and the capture of the mouse by one
// widget. The tab (ui_tab.cpp) and the other widgets (ui_widgets.cpp) are its
// children.
//
// The mouse is read from g_mouse, which RunMenu polled; the slots are called
// from there (see ui_text.cpp).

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
#include <string.h>

UIDesktop* g_desktop;                           // 0057441C
CCharacter* g_curChar;                          // 00574420
int g_menuFrame;                                // 00574424

#define DEG_TO_RAD 0.017453289f   // 00483490; a literal (see BUILD.md)

// The scene's resource (inline in the original): a bitmap of the menu.
// (the scene's bitmaps are looked up in place: dynamic_cast<CBitmapRes*>(GetRes(...)) at every use, as retail)
// ---- the icons ----

// The size of the icon while it grows and shrinks: 1 + sin(tick * 10 degrees)
// times 0.5 after a pick, 0.2 after a touch, for 18 ticks; then 1 and the pick
// is over. (The same code is in the three draws.)
float UIPartyIcon::Scale()
{
    float scale;
    if (m_tick < 0x12)
    {
        double amount = (m_pulse == 1) ? 0.5 : 0.20000000298023224;     // 00483710, 00483F70
        scale = (float)(sin((double)((m_tick * 10) % 360) * DEG_TO_RAD) * amount + 1.0);
    }
    else
    {
        scale = 1.0f;
        m_pulse = 0;
    }
    m_tick++;
    return scale;
}

// 00467CA0: the portrait of a party member in its place `slot` of the bar, and
// the name beside it.
void UIPartyIcon::Draw(int slot, CRC* rc)
{
    float scale = Scale();
    rc->DrawActFrame(0x40, slot * 0x30 + 0x4A,
                     g_sprMgr.GetAct(std::string("system\\PlayerIcon.act")),
                     g_sprMgr.GetSprite(std::string("system\\PlayerIcon.spr")),
                     m_id, m_selected != 0, scale, 0, 0xFFFFFFFF);
    switch (m_id)
    {
    case 0:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Sizz", 0);  break;
    case 1:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Maria", 0);  break;
    case 2:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Elluard", 0);  break;
    }
}

// 00467DE0: the diary icon of one of the five page buttons, and its label.
void UIPartyIcon::DrawPage(int slot, CRC* rc)
{
    float scale = Scale();
    rc->DrawActFrame(0x40, slot * 0x30 + 0x4A,
                     g_sprMgr.GetAct(std::string("system\\diaryIcon.act")),
                     g_sprMgr.GetSprite(std::string("system\\diaryIcon.spr")),
                     m_id, 0, scale, 0, 0xFFFFFFFF);
    switch (m_id)
    {
    case 0:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Records", 0);  break;
    case 1:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Save", 0);  break;
    case 2:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Load", 0);  break;
    case 3:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Options", 0);  break;
    case 4:  DrawSmallTextRight(rc, 0x77, slot * 0x30 + 0x54, "Exit", 0);  break;
    }
}

// ---- UIObject: what the widgets share with the later game ----
// 00467950 (UIObject), 004679A0 (~UIObject), 00467A30 (AddChild) and 00467AE0
// (DeleteAll) are the later game's code, exactly (src/ArcExe/ui_framework.cpp).

// 00467A80: take a child out of the list, with its own children, and delete
// it. The child is not looked for with a check: it must be there.
void UIObject::RemoveChild(UIObject* child)
{
    std::list<UIObject*>::iterator it = m_children.begin();
    while (it != m_children.end() && *it != child)
        it++;
    (*it)->DeleteAll();
    delete *it;                                 // no store of 0 afterwards, as in DeleteAll
    m_children.erase(it);
}

// 00467B40 and 00467B50: the desktop sends the mouse to one widget first (a
// scroll bar being dragged, a button held down).
void UIObject::SetCapture()
{
    g_desktop->m_capture = this;
}

void UIObject::ReleaseCapture()
{
    g_desktop->m_capture = 0;
}

// ---- UIDesktop ----

// 00467F30
UIDesktop::UIDesktop()
{
    g_desktop = this;
    m_capture = 0;
    m_current = 0;
    m_index = 0;
    m_hover = 0;
    m_goalX = 0x21;
    m_goalY = 0x4C;
    m_cursorX = 0x17;
    m_cursorY = 0x4C;
    m_side = 0;
    m_open = 1;
    m_popup = 0;
    g_curChar = &g_gameData.m_chars[g_gameData.m_partyOrder[0]];
}

// 00467B80. The icons of the party are deleted; the page buttons are not.
UIDesktop::~UIDesktop()
{
    for (std::vector<UIPartyIcon*>::iterator it = m_members.begin(); it != m_members.end(); it++)
        delete *it;
    m_members.clear();
}

// 004688E0: the line of the pop-up under the mouse, -1 when the mouse is outside it.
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

// 00468F80: add a line to the pop-up that is being made.
void UIDesktop::AddPopupItem(const char* text, int id, int arg1, int arg2)
{
    m_items[m_itemCount].m_id = id;
    strcpy(m_items[m_itemCount].m_text, text);
    m_items[m_itemCount].m_arg1 = arg1;
    m_items[m_itemCount].m_arg2 = arg2;
    m_itemCount++;
}

// 00469020: show the pop-up with the lines added, its corner at (x, y). It is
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
    m_popupRows = m_itemCount;
    m_popupCols = (widest + 0x13) / 0x14;
    m_popupX = x;
    m_popupY = y;
    m_popupOwner = owner;
}

// 00468000: close the menu (retail has it out of line, after the
// constructor; its only caller, UICloseSession::OnUp, ends in a jump to it).
void UIDesktop::CloseMenu()
{
    m_open = 0;
}

// 00468010: the frame, the left bar, the children, the two help lines and the gold.
void UIDesktop::DrawBack(CRC* rc)
{
    rc->DrawBitmap(0, 0, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\desktop.bmp"))));
    if (m_side == 0)                    // (retail: a call in each arm)
        rc->DrawBitmap(9, 0x25, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\ltab-01.bmp"))));
    else
        rc->DrawBitmap(9, 0x25, dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\ltab-02.bmp"))));
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawBack(rc);
    rc->DrawText(0x96, 0x1B7, m_help1.c_str(), 0);
    rc->DrawText(0x96, 0x1C9, m_help2.c_str(), 0);
    char text[80];
    sprintf(text, "%d \xb1\xe6\xb5\xe5", g_gameData.m_gold);       // "%d 길드" (guilds, the money)
    rc->DrawText(0x28, 0x1B7, text, 0);
}

// 00468170: the icons of the bar, the children's sprites and the pop-up's frame.
void UIDesktop::DrawSprites(CRC* rc)
{
    g_menuFrame++;
    if (m_side == 0)
    {
        for (unsigned i = 0; i < m_members.size(); i++)
            m_members[i]->Draw((int)i, rc);
    }
    else
    {
        for (unsigned i = 0; i < m_pages.size(); i++)
            m_pages[i]->DrawPage((int)i, rc);
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawSprites(rc);

    // The marker follows the picked icon a fifth of the way a frame (nothing draws it).
    m_cursorX = (m_goalX - m_cursorX) / 5 + m_cursorX;
    m_cursorY = (m_goalY - m_cursorY) / 5 + m_cursorY;

    if (m_popup == 0)
        return;

    // The pop-up's frame of "system/dlgFrame": nine cells of 20 pixels (frames 0-2 the top
    // row, 3-5 the rows between, 6-8 the bottom row), one more over the corner (frame 9).
    CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));
    int x = m_popupX;
    int y = m_popupY;
    rc->DrawActFrame(x, y, act, spr, 3, 0, 1.0f, 0, 0xFFFFFFFF);
    int col;
    for (col = 1; col <= m_popupCols; col++)
        rc->DrawActFrame(x + col * 0x14, y, act, spr, 3, 1, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(x + col * 0x14, y, act, spr, 3, 2, 1.0f, 0, 0xFFFFFFFF);
    int row = 1;
    for (int below = 0x14; row < m_popupRows; below += 0x14)
    {
        rc->DrawActFrame(x, y + below, act, spr, 3, 3, 1.0f, 0, 0xFFFFFFFF);
        for (col = 1; col <= m_popupCols; col++)
            rc->DrawActFrame(x + col * 0x14, y + below, act, spr, 3, 4, 1.0f, 0, 0xFFFFFFFF);
        rc->DrawActFrame(x + col * 0x14, y + below, act, spr, 3, 5, 1.0f, 0, 0xFFFFFFFF);
        row++;
    }
    int bottom = row * 0x14;
    rc->DrawActFrame(x, y + bottom, act, spr, 3, 6, 1.0f, 0, 0xFFFFFFFF);
    for (col = 1; col <= m_popupCols; col++)
        rc->DrawActFrame(x + col * 0x14, y + bottom, act, spr, 3, 7, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(x + col * 0x14, y + bottom, act, spr, 3, 8, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(x, y, act, spr, 3, 9, 1.0f, 0, 0xFFFFFFFF);
}

// 00468670: the lines of the pop-up, the one under the mouse in the other colour ("&r").
void UIDesktop::DrawFront(CRC* rc)
{
    int hit = PopupHit();
    if (m_popup == 0)
        return;
    for (int i = 0; i < m_popupRows; i++)
    {
        int y = m_popupY - 2 + i * 0x14;
        if (hit == i)
        {
            std::string text = std::string("&r") + std::string(m_items[i].m_text);
            rc->DrawText(m_popupX, y, text.c_str(), 0);
        }
        else
            rc->DrawTextInverse(m_popupX, y, m_items[i].m_text, 0);
    }
}

// 00468950: the mouse moved. Not while the pop-up is open. The icon it is over
// grows a little.
void UIDesktop::OnHover()
{
    // the icon search is written out for each side, as in OnUp
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
        return;
    if (m_capture != 0)
        m_capture->OnHover();
    if (m_side == 0)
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
                    m_hover->m_tick = 0;
                    m_hover->m_pulse = 0;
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
                m_hover->m_tick = 0;
                m_hover->m_pulse = 0;
            }
        }
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnHover();
}

// 00468A50: a left press. The pop-up takes it, whichever line it is: the lines
// the menus add ("move up" 0, "move down" 1, "use" 2) call nothing in this build
// and the pop-up goes away. Without it the capture gets it first; a press
// on the left strip changes the side (party or pages); a press on an icon picks it.
void UIDesktop::OnLeftDown()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
    {
        // the line under the mouse is passed on to the game data (the
        // calls are empty in this build); outside the pop-up it just closes
        int hit = PopupHit();
        if (hit == -1)
        {
            m_popup = 0;
            return;
        }
        switch (m_items[hit].m_id)
        {
        case 0:
            g_gameData.MovePartyUp(m_items[hit].m_arg1);
            break;
        case 1:
            g_gameData.MovePartyDown(m_items[hit].m_arg1);
            break;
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
        if (my > 0x28 && my < 0x7B && m_side != 0)
        {
            m_side = 0;
            m_tab->SetPage(0);
        }
        else if (my > 0x7B && my < 0xCC && m_side != 1)
        {
            m_side = 1;
            m_tab->SetPage(1);
        }
    }
    // the icon search written out for each side (as in OnUp)
    unsigned i;
    int top;
    if (m_side == 0)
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
                    m_current->m_tick = 0;
                    m_current->m_pulse = 1;
                    m_goalY = top - 8;
                    m_goalX = 0x21;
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
                m_index = i;
                m_current->m_selected = 1;
                m_current->m_tick = 0;
                m_current->m_pulse = 1;
                m_goalX = 0x21;
                m_goalY = top - 8;
            }
        }
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnLeftDown();
}

// 00468D60: a right press. On a member of the party it opens the pop-up "move up" /
// "move down" (which does nothing); on a page button it only takes the icon as the current one.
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
    if (m_side == 0)
    {
        if (mx > 13 && mx < 0x77)
        {
            // the icon search written out (as in OnUp); the last icon
            // under the mouse wins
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
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnRightDown();
}

// 00468C90: a release. Not while the pop-up is open; the capture and the children
// are told, and the icon under the mouse becomes the current one.
void UIDesktop::OnUp()
{
    // the icon search is written out for each side (retail has no helper,
    // and the matching icon is taken without leaving the loop)
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
        return;
    if (m_capture != 0)
        m_capture->OnUp();
    if (m_side == 0)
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
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnUp();
}

// 00468EB0: slot 7, the same as a release (it passes slot 7 on); nothing calls it.
void UIDesktop::Slot7()
{
    // the icon search is written out for each side (retail has no helper,
    // and the matching icon is taken without leaving the loop)
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (m_popup != 0)
        return;
    if (m_capture != 0)
        m_capture->Slot7();
    if (m_side == 0)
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
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->Slot7();
}
