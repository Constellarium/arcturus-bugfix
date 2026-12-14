// CCaption.cpp - CCaption and CCaptionDeskTop, the Korean Beta's battle widget node and
// desktop (00456EF0-00457C7F). Bodies labelled "from src/ArcExe battle_ui.cpp; Beta bytes
// identical" are the later game's (inventory evidence named, exact), with the Jewel path
// (no store into the list entry after a delete); the rest is written from the Beta bytes
// with the later battle_ui.cpp as the guide for names.

#include "Common.h"
#include "CCaption.h"
#include "CMenu.h"
#include "MenuTable.h"
#include "Frame3d.h"
#include "Input.h"
#include "RC.h"

// 00456EF0: only the list (the desktop's constructor clears the pointers).
CCaption::CCaption()
{
}

// 00456F50: only the list (the children are freed by DeleteAll).
CCaption::~CCaption()
{
}

// 00456FB0: this node, then its children from the last added to the first.
void CCaption::DrawTree(CRC* rc)
{
    Draw(rc);
    std::list<CCaption*>::iterator it = m_children.end();
    while (it != m_children.begin()) {
        --it;
        (*it)->DrawTree(rc);
    }
}

// 00456FE0: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 00456fe0
// ?AddChild@BICaption@@QAEXPAV1@@Z game:jewel-sp5-o2:battle_ui.obj exact).
void CCaption::AddChild(CCaption* child)
{
    m_children.push_front(child);
    child->m_parent = this;
}

// 00457040: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 00457040
// ?RemoveChild@BICaption@@QAEXPAV1@@Z game:jewel-sp5-o2:battle_ui.obj exact).
void CCaption::RemoveChild(CCaption* child)
{
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        if (*it == child) {
            (*it)->DeleteAll();
            delete *it;
            m_children.erase(it);
            break;
        }
        it++;
    }
}

// 004570B0: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 004570b0
// ?DeleteAll@BICaption@@QAEXXZ game:jewel-sp5-o2:battle_ui.obj exact).
void CCaption::DeleteAll()
{
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->DeleteAll();
        delete *it;
        it++;
    }
    m_children.erase(m_children.begin(), m_children.end());
}

// 00457120: delete every child but `keep`; the walk starts again after each delete.
void CCaption::DeleteAllExcept(CCaption* keep)
{
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        if (*it != keep) {
            (*it)->DeleteAll();
            delete *it;
            m_children.erase(it);
            it = m_children.begin();
            continue;
        }
        it++;
    }
}

// 00457190: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 00457190
// ?GetAbsPos@BICaption@@QAEXPAH0@Z game:jewel-sp5-o2:battle_ui.obj exact).
void CCaption::GetAbsPos(int* x, int* y)
{
    *x = m_x;
    *y = m_y;
    CCaption* p = m_parent;
    while (p) {
        *x += p->m_x;
        *y += p->m_y;
        p = p->m_parent;
    }
}

// 004571D0: the rows of menu `id` (at most 50), the menu's size and place (beside the
// row that opened it, or centred), its tab bar, a scroll bar when not all rows fit
// (seven are shown) and the title bar that drags it.
void CCaption::BuildMenu(CMenu* menu, int id, CMenuTab* tabBar)
{
    CMenuList* rows[50];
    int i;

    menu->m_rowCount = 0;
    menu->m_scroll = 0;
    int maxWidth = 0;
    int count = g_menuTable.m_menus[id].m_rows.size();
    for (i = 0; i < count; i++) {
        rows[i] = new CMenuList;
        rows[i]->m_text = g_menuTable.m_menus[id].m_rows[i].m_text;
        rows[i]->m_submenu = g_menuTable.m_menus[id].m_rows[i].m_submenu;
        rows[i]->m_kind = g_menuTable.m_menus[id].m_rows[i].m_kind;
        rows[i]->m_hotkey = g_menuTable.m_menus[id].m_rows[i].m_key;
        rows[i]->m_index = g_menuTable.m_menus[id].m_rows[i].m_index;
        int w = CRC::TextWidth(rows[i]->m_text.c_str());
        if (w > maxWidth)
            maxWidth = w;
        rows[i]->m_parent = menu;
        rows[i]->m_x = 0;
        rows[i]->m_y = (menu->m_rowCount + 1) * 20;
        rows[i]->m_height = 20;
        rows[i]->Layout();
        menu->m_rowCount++;
        menu->AddChild(rows[i]);
    }

    menu->m_height = (menu->m_rowCount + 2) * 20 < 180 ? (menu->m_rowCount + 2) * 20 : 180;
    if (maxWidth <= 100)
        maxWidth = 100;
    menu->m_width = maxWidth - maxWidth % 20;
    for (i = 0; i < count; i++)
        rows[i]->m_width = menu->m_width;
    menu->m_width += 30;

    if (tabBar) {
        int x, y;
        menu->GetAbsPos(&x, &y);
        if (x + menu->m_width > g_scene->m_rc->m_width - 5)
            menu->m_x -= menu->m_opener->m_parent->m_width + menu->m_width;
        if (y + menu->m_height > g_scene->m_rc->m_height)
            menu->m_y += g_scene->m_rc->m_height - menu->m_height - y;
        menu->m_tabBar = tabBar;
        tabBar->m_x = 0;
        tabBar->m_y = menu->m_height - 20;
    } else {
        if (menu->m_opener) {
            int x, y, rx, ry;
            menu->m_opener->m_parent->GetAbsPos(&x, &y);
            menu->m_opener->GetAbsPos(&rx, &ry);
            menu->m_x = menu->m_opener->m_parent->m_width + x;
            menu->m_y = ry - 20;
            menu->GetAbsPos(&x, &y);
            if (x + menu->m_width > g_scene->m_rc->m_width - 5)
                menu->m_x -= menu->m_opener->m_parent->m_width + menu->m_width;
            if (y + menu->m_height > g_scene->m_rc->m_height)
                menu->m_y += g_scene->m_rc->m_height - menu->m_height - y;
        } else {
            C3dFrame* frame = g_scene;
            menu->m_x = frame->m_rc->m_width / 2 - 100;
            menu->m_y = frame->m_rc->m_height / 2 - 45;
        }
        if (g_menuTable.m_menus[id].m_tab[0] != -1) {
            CMenuTab* tab = new CMenuTab;
            tab->m_x = 0;
            tab->m_parent = this;
            tab->m_width = 100;
            tab->m_y = menu->m_height - 20;
            tab->m_height = 20;
            tab->m_tab = g_menuTable.m_menus[id].m_tab[0];
            tab->m_ids[0] = g_menuTable.m_menus[id].m_tab[1];
            tab->m_ids[1] = g_menuTable.m_menus[id].m_tab[2];
            tab->m_ids[2] = g_menuTable.m_menus[id].m_tab[3];
            tab->m_ids[3] = g_menuTable.m_menus[id].m_tab[4];
            menu->AddChild(tab);
            menu->m_tabBar = tab;
        } else {
            menu->m_tabBar = 0;
        }
    }

    if ((menu->m_height - 40) / 20 < menu->m_rowCount) {
        CMenuScrollBar* bar = new CMenuScrollBar;
        bar->m_y = 0;
        bar->m_width = 20;
        bar->m_x = menu->m_width - 20;
        bar->m_height = menu->m_height - 20;
        menu->AddChild(bar);
    }
    CMenuScroller* title = new CMenuScroller;
    title->m_x = 0;
    title->m_y = 0;
    title->m_width = menu->m_width - 20;
    title->m_height = 20;
    menu->AddChild(title);
    menu->NotifyAll(NULL, 0, 0, 0, 0);
}

// 004576D0: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 004576d0
// ?NotifyAll@BICaption@@QAEXPAV1@HHHH@Z game:jewel-sp5-o2:battle_ui.obj exact).
void CCaption::NotifyAll(CCaption* sender, int code, int a, int b, int c)
{
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->Notify(sender, code, a, b, c);
        (*it)->NotifyAll(sender, code, a, b, c);
        it++;
    }
}

// 00457730: the root takes the capture (the later game's, without its second
// null test).
void CCaption::SetCapture(CCaption* node)
{
    if (m_parent) {
        CCaption* root = m_parent;
        while (root->m_parent)
            root = root->m_parent;
        root->m_capture = node;
    } else {
        m_capture = node;
    }
}

// 00457760: from src/ArcExe battle_ui.cpp; Beta bytes identical (evidence: 00457760
// ?DeactivateChildren@BICaption@@QAEXPAV1@@Z game:jewel-sp5-o2:battle_ui.obj exact).
void CCaption::DeactivateChildren(CCaption* except)
{
    std::list<CCaption*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        if (*it != except)
            (*it)->Deactivate();
        it++;
    }
}

// 00457790
CCaptionDeskTop::CCaptionDeskTop()
{
    m_parent = NULL;
    m_capture = NULL;
    m_active = 0;
}

// 004577B0
CCaptionDeskTop::~CCaptionDeskTop()
{
    DeleteAll();
}

// 00457800: the whole screen, with one empty menu.
void CCaptionDeskTop::Layout()
{
    m_x = 0;
    m_y = 0;
    m_width = 640;
    m_height = 480;
    m_active = 0;
    m_mouseMode = 0;
    CMenu* menu = new CMenu;
    menu->m_x = 20;
    menu->m_y = 20;
    menu->m_width = 120;
    menu->m_height = 140;
    AddChild(menu);
    menu->Layout();
}

// 004578A0
void CCaptionDeskTop::OpenMenu(int id)
{
    DeleteAll();
    m_active = 0;
    m_mouseMode = 0;
    CMenu* menu = new CMenu;
    C3dFrame* frame = g_scene;
    menu->m_x = frame->m_rc->m_width / 2 - 100;
    menu->m_y = frame->m_rc->m_height / 2 - 45;
    AddChild(menu);
    BuildMenu(menu, id, NULL);
    menu->m_active = 1;
    menu->RefreshRows();
}

// 00457960: one frame of input. A widget that has the capture (a drag) gets it alone;
// else the keys go to the active child (buttons 4 confirm, 1 back, 2 next tab, 0 up,
// 3 down, otherwise the hot keys), and in mouse mode the click / move / hover to the
// child under the cursor.
void CCaptionDeskTop::Pump()
{
    if (m_capture) {
        if (g_mouse.GetLeftEdge() == 0) {
            m_capture->Deactivate();
            m_capture = NULL;
        } else {
            m_capture->OnDrag();
        }
        return;
    }

    if (g_mouse.m_dx)
        m_mouseMode = 1;

    if (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(4) == 4) {
        m_mouseMode = 0;
        std::list<CCaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnConfirm();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(1) == 1 || g_keyPad->GetButton(1) == 4) {
        m_mouseMode = 0;
        std::list<CCaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnBack();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(2) == 1 || g_keyPad->GetButton(2) == 4) {
        m_mouseMode = 0;
        std::list<CCaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnNext();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(0) == 1 || g_keyPad->GetButton(0) == 4) {
        m_mouseMode = 0;
        std::list<CCaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnUp();
                break;
            }
            itn++;
        }
    } else if (g_keyPad->GetButton(3) == 1 || g_keyPad->GetButton(3) == 4) {
        m_mouseMode = 0;
        std::list<CCaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnDown();
                break;
            }
            itn++;
        }
    } else {
        std::list<CCaption*>::iterator itn = m_children.begin();
        while (itn != m_children.end()) {
            if ((*itn)->m_active) {
                (*itn)->OnHotkey();
                break;
            }
            itn++;
        }
    }

    if (m_mouseMode) {
        int mx = g_mouse.m_x;
        int my = g_mouse.m_y;
        if (g_mouse.GetLeftEdge() == 1 || g_mouse.GetLeftEdge() == 4) {
            std::list<CCaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                CCaption* childt = *itn;
                int x, y;
                childt->GetAbsPos(&x, &y);
                if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                    childt->OnClick();
                    break;
                }
                itn++;
            }
        } else if (g_mouse.m_dx == 0) {
            if (g_mouse.GetLeftEdge() == 0) {
                std::list<CCaption*>::iterator itn = m_children.begin();
                while (itn != m_children.end()) {
                    CCaption* childt = *itn;
                    int x, y;
                    childt->GetAbsPos(&x, &y);
                    if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                        childt->OnHover();
                        break;
                    }
                    itn++;
                }
            }
        } else {
            std::list<CCaption*>::iterator itn = m_children.begin();
            while (itn != m_children.end()) {
                CCaption* childt = *itn;
                int x, y;
                childt->GetAbsPos(&x, &y);
                if (x <= mx && x + childt->m_width > mx && y <= my && y + childt->m_height > my) {
                    childt->OnMouseMove();
                    break;
                }
                itn++;
            }
        }
    }
}
