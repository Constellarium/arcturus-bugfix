// CMenu.cpp - the Korean Beta's menu widgets (00457C80-0045921F). Bodies marked
// "from src/ArcExe battle_ui.cpp; Beta bytes identical" are the later game's (inventory
// evidence named, exact); "adapted from" marks the later body changed to the Beta
// (inventory evidence near); the rest is written from the Beta bytes with the later
// battle_ui.cpp as the guide (names, structure).

#include "Common.h"
#include "CMenu.h"
#include "Input.h"
#include "window.h"
#include "Frame3d.h"
#include "RC.h"
#include "SprMgr.h"
#include "UI.h"

// 00457C80
CMenu::CMenu()
{
    m_rowCount = 0;
    m_opener = 0;
    m_scroll = 0;
    m_cursor = 0;
    m_tabBar = 0;
}

// 00457CB0: adapted from src/ArcExe battle_ui.cpp (inventory evidence: 00457cb0
// ?OnConfirm@BIMenu@@UAEXXZ game:jewel-sp5-o2:battle_ui.obj near): the later body with
// the Beta's sound name and calling convention, not identical bytes. The Beta plays
// "\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav" (마우스클릭.wav, mouse click).
void CMenu::OnConfirm()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav");
    m_parent->DeactivateChildren(this);
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnConfirm();
        it++;
    }
}

// 00457CF0
void CMenu::OnHotkey()
{
    m_parent->DeactivateChildren(this);
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnHotkey();
        it++;
    }
}

// 00457D20: adapted from src/ArcExe battle_ui.cpp (inventory evidence: 00457d20
// ?OnBack@BIMenu@@UAEXXZ game:jewel-sp5-o2:battle_ui.obj near): the later body with
// the Beta's sound name, not identical bytes. The Beta plays
// "\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav" (마우스온.wav, mouse over).
void CMenu::OnBack()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");
    m_parent->DeactivateChildren(this);
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnBack();
        it++;
    }
}

// 00457D60: the next tab of the menu's tab bar (tabs without a menu are skipped); the
// menu is rebuilt under the bar.
void CMenu::OnNext()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");      // 마우스온.wav
    m_parent->DeactivateChildren(this);
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnNext();
        it++;
    }
    if (m_tabBar && m_active) {
        PlayWave("\xb9\xae\xbb\xdf\xb1\xd7\xb4\xf6.wav");    // 문삐그덕.wav
        m_tabBar->m_tab++;
        if (m_tabBar->m_tab > 3)
            m_tabBar->m_tab = 0;
        while (m_tabBar->m_ids[m_tabBar->m_tab] == -1) {
            m_tabBar->m_tab++;
            if (m_tabBar->m_tab > 3)
                m_tabBar->m_tab = 0;
        }
        DeleteAllExcept(m_tabBar);
        BuildMenu(this, m_tabBar->m_ids[m_tabBar->m_tab], m_tabBar);
        RefreshRows();
    }
}

// 00457E30
void CMenu::OnDown()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");      // 마우스온.wav
    m_parent->DeactivateChildren(this);
    m_cursor++;
    if (m_cursor > m_rowCount - 1)
        m_cursor = 0;
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnDown();
        it++;
    }
}

// 00457E80
void CMenu::OnUp()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");      // 마우스온.wav
    m_parent->DeactivateChildren(this);
    m_cursor--;
    if (m_cursor < 0)
        m_cursor = m_rowCount - 1;
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->OnUp();
        it++;
    }
}

// 00457ED0: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 00457ed0
// ?OnClick@BIMenu@@UAEXXZ game:jewel-sp5-o2:battle_ui.obj exact).
void CMenu::OnClick()
{
    m_parent->DeactivateChildren(this);
    int mx = g_mouse.m_x;
    int myx = g_mouse.m_y;
    std::list<CCaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        CCaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx &&
            y <= myx && y + childt->m_height > myx) {
            childt->OnClick();
            break;
        }
        itn++;
    }
    m_active = 1;
}

// 00457F70
void CMenu::OnMouseMove()
{
    m_parent->DeactivateChildren(this);
    int mx = g_mouse.m_x;
    int myx = g_mouse.m_y;
    std::list<CCaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        CCaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx &&
            y <= myx && y + childt->m_height > myx) {
            childt->OnMouseMove();
            break;
        }
        itn++;
    }
    m_active = 1;
}

// 00458010
void CMenu::OnHover()
{
    if (m_active == 0) {
        m_active = 1;
        m_parent->DeactivateChildren(this);
    }
    int mx = g_mouse.m_x;
    int myx = g_mouse.m_y;
    std::list<CCaption*>::iterator itn = m_children.begin();
    while (itn != m_children.end()) {
        CCaption* childt = *itn;
        int x, y;
        childt->GetAbsPos(&x, &y);
        if (x <= mx && x + childt->m_width > mx &&
            y <= myx && y + childt->m_height > myx) {
            childt->OnHover();
            break;
        }
        itn++;
    }
}

// 004580B0: the window frame under the title bar.
void CMenu::Draw(CRC* rc)
{
    CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));
    int cols = (m_width - 29) / 20;
    int rows = (m_height - 40) / 20;
    int x, y;
    GetAbsPos(&x, &y);
    y += 20;
    if (rc->BeginScene()) {
        DrawPopupFrame(rc, x, y, cols, rows);
        rc->EndScene();
    }
}

// 00458270: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 00458270
// ?RefreshRows@BIMenu@@QAEXXZ game:jewel-sp5-o2:battle_ui.obj exact).
void CMenu::RefreshRows()
{
    std::list<CCaption*>::iterator it2 = m_children.begin();
    while (it2 != m_children.end()) {
        CCaption* child = *it2;
        child->Notify(NULL, 1, 0, 0, 0);
        it2++;
    }
}

// 004582A0
CMenuList::CMenuList()
{
    m_highlight = 0;
    m_open = 0;
    m_kind = -1;
}

// 004582E0: the row's key is down: it becomes the cursor and runs its command or opens
// its submenu (the keys switch the desktop out of mouse mode).
void CMenuList::OnHotkey()
{
    if (HIBYTE(GetAsyncKeyState(m_hotkey))) {
        m_active = 1;
        m_highlight = 1;
        CMenu* menu = (CMenu*)m_parent;
        CCaption* desk = m_parent;
        while (desk->m_parent)
            desk = desk->m_parent;
        ((CCaptionDeskTop*)desk)->m_mouseMode = 0;
        if (m_kind != 6 && m_kind != -1) {
            g_scene->Message(NULL, 9, m_kind, 0, 0);
        } else if (m_kind == 6 && m_submenu != -1 && m_open == NULL) {
            CMenu* sub = new CMenu;
            sub->m_opener = this;
            m_open = sub;
            BuildMenu(sub, m_submenu, NULL);
            desk->AddChild(sub);
            m_open->m_parent->DeactivateChildren(m_open);
            m_open->RefreshRows();
            m_open->m_active = 1;
        }
        m_parent->DeactivateChildren(this);
        menu->m_cursor = m_index;
        if (menu->m_rowCount - 7 > 0) {
            int d = menu->m_cursor - menu->m_scroll;
            if (d < 0)
                menu->m_scroll += d;
            else if (d > 6)
                menu->m_scroll = menu->m_scroll + d - 6;
            menu->NotifyAll(NULL, 0, 0, 0, 0);
        }
    }
}

// 00458420: confirm runs the row's command (frame message 9).
void CMenuList::OnConfirm()
{
    if (m_active && m_kind != 6 && m_kind != -1)
        g_scene->Message(NULL, 9, m_kind, 0, 0);
}

// 00458450: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 00458450
// ?OnBack@BIMenuList@@UAEXXZ game:jewel-sp5-o2:battle_ui.obj exact).
void CMenuList::OnBack()
{
    CMenu* menu = (CMenu*)m_parent;
    if (menu->m_opener)
    {
        CCaption* back = menu->m_opener->m_parent;
        back->m_parent->DeactivateChildren(back);
        back->m_active = 1;
        menu->DeactivateChildren(NULL);
    }
}

// 00458480: a row that has an open submenu hands the focus to it.
void CMenuList::OnNext()
{
    if (m_kind == 6 && m_submenu != -1 && m_open) {
        m_open->m_parent->DeactivateChildren(m_open);
        m_open->RefreshRows();
        m_open->m_active = 1;
    }
}

// 004584C0: the menu's cursor moved: the row under it lights up and opens its submenu.
void CMenuList::OnUp()
{
    CMenu* menu = (CMenu*)m_parent;
    if (menu->m_cursor == m_index) {
        m_active = 1;
        m_highlight = 1;
        if (m_kind == 6 && m_submenu != -1 && m_open == NULL) {
            CCaption* desk = m_parent;
            while (desk->m_parent)
                desk = desk->m_parent;
            CMenu* sub = new CMenu;
            sub->m_opener = this;
            m_open = sub;
            BuildMenu(sub, m_submenu, NULL);
            desk->AddChild(sub);
        }
        m_parent->DeactivateChildren(this);
    } else {
        m_active = 0;
        m_highlight = 0;
    }
}

// 004585A0
void CMenuList::OnDown()
{
    CMenuList::OnUp();
}

// 004585B0: a click on a row runs its command (scene message 9).
void CMenuList::OnClick()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav");  // 마우스클릭.wav
    if (m_kind != 6 && m_kind != -1)
        g_scene->Message(NULL, 9, m_kind, 0, 0);
    m_active = 1;
}

// 004585F0: the mouse is on the row.
void CMenuList::OnHover()
{
    CMenu* menu = (CMenu*)m_parent;
    if (m_active == 0) {
        PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");      // 마우스온.wav
        menu->m_cursor = m_index;
        m_highlight = 1;
        m_active = 1;
        m_parent->DeactivateChildren(this);
    }
    if (m_kind == 6 && m_submenu != -1 && m_open == NULL) {
        CCaption* desk = m_parent;
        while (desk->m_parent)
            desk = desk->m_parent;
        CMenu* sub = new CMenu;
        sub->m_opener = this;
        m_open = sub;
        BuildMenu(sub, m_submenu, NULL);
        desk->AddChild(sub);
    }
}

// 004586C0: the mouse is on the row: it becomes the menu's cursor.
void CMenuList::OnMouseMove()
{
    if (m_active == 0)
        PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xbf\xc2.wav");      // 마우스온.wav
    ((CMenu*)m_parent)->m_cursor = m_index;
    m_active = 1;
    m_highlight = 1;
    m_parent->DeactivateChildren(this);
}

// 00458700: off, and a submenu it opened is taken off the desktop.
void CMenuList::Deactivate()
{
    m_active = 0;
    m_highlight = 0;
    if (m_kind == 6 && m_submenu != -1 && m_open) {
        m_open->DeactivateChildren(NULL);
        CCaption* desk = m_parent;
        while (desk->m_parent)
            desk = desk->m_parent;
        desk->RemoveChild(m_open);
        m_open = 0;
    }
}

// 00458760: the label, red ("&r") when lit, dark otherwise; rows scrolled out are not drawn.
void CMenuList::Draw(CRC* rc)
{
    CMenu* menu = (CMenu*)m_parent;
    int row = m_index - menu->m_scroll;
    if (row < 7 && row >= 0) {
        int x, y;
        GetAbsPos(&x, &y);
        if (rc->LockBackBuffer()) {
            std::string text;
            if (m_highlight) {
                text = "&r" + m_text;
                rc->DrawText(x, y, text.c_str(), 0);
            } else {
                text = m_text;
                rc->DrawTextInverse(x, y, text.c_str(), 0);
            }
            rc->UnlockBackBuffer();
        }
    }
}

// 004588E0: code 0 places the row (rows scrolled out move to the right edge), code 1
// puts the cursor back on the first row.
void CMenuList::Notify(CCaption* sender, int code, int a, int b, int c)
{
    CMenu* menu = (CMenu*)m_parent;
    switch (code) {
    case 0:
        m_y = (m_index - menu->m_scroll + 1) * 20;
        if (m_index - menu->m_scroll < 7 && m_index - menu->m_scroll >= 0)
            m_x = 0;
        else
            m_x = menu->m_width;
        break;
    case 1:
        menu->m_cursor = 0;
        if (m_index == 0) {
            m_active = 1;
            m_highlight = 1;
        } else {
            m_active = 0;
            m_highlight = 0;
        }
        break;
    }
}

// 00458950
CMenuScrollBar::CMenuScrollBar()
{
    m_upState = 2;
    m_downState = 2;
    m_thumbState = 2;
}

// 00458970: the up arrow scrolls the menu (seven rows are shown).
void CMenuScrollBar::OnUp()
{
    CMenu* menu = (CMenu*)m_parent;
    int d = menu->m_cursor - menu->m_scroll;
    if (d < 0) {
        menu->m_scroll--;
        if (menu->m_scroll < 0)
            menu->m_scroll = menu->m_rowCount - 7;
    } else if (d > 6) {
        menu->m_scroll = menu->m_rowCount - 7;
    }
    menu->NotifyAll(NULL, 0, 0, 0, 0);
}

// 004589C0: the down arrow.
void CMenuScrollBar::OnDown()
{
    CMenu* menu = (CMenu*)m_parent;
    int d = menu->m_cursor - menu->m_scroll;
    if (d > 6) {
        menu->m_scroll++;
        if (menu->m_scroll > menu->m_rowCount - 7)
            menu->m_scroll = 0;
    } else if (d < 0) {
        menu->m_scroll = 0;
    }
    menu->NotifyAll(NULL, 0, 0, 0, 0);
}

// 00458A00
void CMenuScrollBar::Deactivate()
{
    m_active = 0;
    m_upState = 2;
    m_downState = 2;
    m_thumbState = 2;
}

// 00458A20: which part is under the mouse (the arrows are 23 pixels).
void CMenuScrollBar::OnHover()
{
    int x, y;
    int my = g_mouse.m_y;
    GetAbsPos(&x, &y);
    if (my < y + 23) {
        m_upState = 0;
        m_downState = 2;
        m_thumbState = 2;
    } else if (my > y - 23 + m_height) {
        m_upState = 2;
        m_downState = 0;
        m_thumbState = 2;
    } else {
        m_upState = 2;
        m_downState = 2;
        m_thumbState = 0;
    }
    if (m_active == 0)
        m_active = 1;
}

// 00458AA0: the thumb follows the mouse.
void CMenuScrollBar::OnDrag()
{
    int my = g_mouse.m_y;
    CMenu* menu = (CMenu*)m_parent;
    int x, y;
    GetAbsPos(&x, &y);
    int step = (m_height - 46) / (menu->m_rowCount - 6);
    menu->m_scroll = (my - y - 23) / step;
    if (menu->m_scroll < 0)
        menu->m_scroll = 0;
    if (menu->m_scroll > menu->m_rowCount - 7)
        menu->m_scroll = menu->m_rowCount - 7;
    menu->NotifyAll(NULL, 0, 0, 0, 0);
    m_active = 1;
}

// 00458B20
void CMenuScrollBar::OnMouseMove()
{
    m_active = 1;
}

// 00458B30: the arrows scroll by one row, the bar takes the capture and jumps there.
void CMenuScrollBar::OnClick()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav");  // 마우스클릭.wav
    CMenu* menu = (CMenu*)m_parent;
    int x, y;
    int my = g_mouse.m_y;
    GetAbsPos(&x, &y);
    if (my < y + 23) {
        m_upState = 1;
        m_downState = 2;
        m_thumbState = 2;
        menu->m_scroll--;
        if (menu->m_scroll < 0)
            menu->m_scroll = 0;
    } else if (my > y - 23 + m_height) {
        m_upState = 2;
        m_downState = 1;
        m_thumbState = 2;
        menu->m_scroll++;
        if (menu->m_scroll > menu->m_rowCount - 7)
            menu->m_scroll = menu->m_rowCount - 7;
    } else {
        m_upState = 2;
        m_downState = 2;
        m_thumbState = 1;
        SetCapture(this);
        menu->m_scroll = (my - y - 23) / ((m_height - 46) / (menu->m_rowCount - 6));
    }
    menu->NotifyAll(NULL, 0, 0, 0, 0);
    m_active = 1;
}

// 00458C10: the arrows, the track and the thumb (system/widget.act frames 2, 0, 1, 3)
// when the menu has more rows than it shows.
void CMenuScrollBar::Draw(CRC* rc)
{
    if (rc->BeginScene()) {
        CMenu* menu = (CMenu*)m_parent;
        if ((menu->m_height - 40) / 20 < menu->m_rowCount) {
            CSprRes* spr;
            int n;
            CActRes* act;
            int y;
            int i;
            int x;
            float pos;
            int range;
            act = g_sprMgr.GetAct(std::string("system/widget.act"));
            spr = g_sprMgr.GetSprite(std::string("system/widget.spr"));
            GetAbsPos(&x, &y);
            x += 7;
            rc->DrawActFrame(x, y + 25, act, spr, 2, m_upState, 1.0f, 0, 0xFFFFFFFF);
            rc->DrawActFrame(x, m_height + y - 5, act, spr, 0, m_downState, 1.0f, 0, 0xFFFFFFFF);
            n = (menu->m_height - 40) / 20 - 2;
            for (i = 1; i <= n; i++)
                rc->DrawActFrame(x, i * 20 + y + 25, act, spr, 1, 0, 1.0f, 0, 0xFFFFFFFF);
            rc->DrawActFrame(x, y + i * 20 + 16, act, spr, 1, 0, 1.0f, 0, 0xFFFFFFFF);
            range = menu->m_rowCount - (menu->m_height - 40) / 20;
            pos = (float)menu->m_scroll / range;
            rc->DrawActFrame(x, (int)(pos * (((menu->m_height - 40) / 20 - 3) * 20 + 11.0f) + y + 46.0f),
                             act, spr, 3, m_thumbState, 1.0f, 0, 0xFFFFFFFF);
        }
        rc->EndScene();
    }
}

// 00458F10
CMenuTab::CMenuTab()
{
    m_tab = -1;
    m_ids[0] = -1;
    m_ids[1] = -1;
    m_ids[2] = -1;
    m_ids[3] = -1;
}

// 00458F40: the tab under the mouse (25 pixels each); one without a menu is not taken.
void CMenuTab::OnClick()
{
    PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav");  // 마우스클릭.wav
    int old = m_tab;
    int mx = g_mouse.m_x;
    int x, y;
    GetAbsPos(&x, &y);
    if (mx < x + 25)
        m_tab = 0;
    else if (mx < x + 50)
        m_tab = 1;
    else
        m_tab = (mx >= x + 75) + 2;
    if (m_ids[m_tab] == -1) {
        m_tab = old;
        return;
    }
    m_parent->DeleteAllExcept(this);
    CMenu* menu = (CMenu*)m_parent;
    BuildMenu(menu, m_ids[m_tab], this);
    menu->RefreshRows();
    m_active = 1;
}

// 00458FF0: the tab bar picture of the tab shown.
void CMenuTab::Draw(CRC* rc)
{
    if (m_tab != -1) {
        int x, y;
        GetAbsPos(&x, &y);
        if (rc->LockBackBuffer()) {
            CBitmapRes* bitmap;
            if (m_tab == 0)
                bitmap = dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab00.bmp")));
            else if (m_tab == 1)
                bitmap = dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab01.bmp")));
            else if (m_tab == 2)
                bitmap = dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab02.bmp")));
            else if (m_tab == 3)
                bitmap = dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string("UserInterface\\tab03.bmp")));
            rc->DrawBitmap(x, y, bitmap);
            rc->UnlockBackBuffer();
        }
    }
}

// 00459110
CMenuScroller::CMenuScroller()
{
    m_dragX = 0;
    m_dragY = 0;
}

// 00459130 (the Beta keeps one copy for CMenu, CMenuTab and CMenuScroller)
void CMenu::Deactivate()
{
    m_active = 0;
}

// 00459130 (one body for CMenu, CMenuTab and CMenuScroller)
void CMenuTab::Deactivate()
{
    m_active = 0;
}

void CMenuScroller::Deactivate()
{
    m_active = 0;
}

// 00459140: start dragging the menu by its title bar.
void CMenuScroller::OnClick()
{
    int x, y;
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    CMenu* menu = (CMenu*)m_parent;     // retail keeps it in edi across the calls
    menu->GetAbsPos(&x, &y);
    m_dragX = x - mx;
    m_dragY = y - my;
    SetCapture(this);
    m_active = 1;
    menu->DeactivateChildren(this);
    menu->RefreshRows();
}

// 004591B0: the menu follows the mouse, kept on the screen.
void CMenuScroller::OnDrag()
{
    int my;
    C3dFrame* frame;
    int mx;
    int y;
    int x;
    mx = g_mouse.m_x;
    my = g_mouse.m_y;
    x = mx + m_dragX;
    y = my + m_dragY;
    frame = g_scene;
    if (x < 15)
        x = 15;
    if (y < 5)
        y = 5;
    if (x > frame->m_rc->m_width - m_parent->m_width - 5)
        x = frame->m_rc->m_width - m_parent->m_width - 5;
    if (y > frame->m_rc->m_height - m_parent->m_height)
        y = frame->m_rc->m_height - m_parent->m_height;
    m_parent->m_x = x;
    m_parent->m_y = y;
}
