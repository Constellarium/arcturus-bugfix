// ui_pane_small.cpp - the in-game menu (game state 1).
//
// The menu key enters state 1. EnterMenu saves the four strips of the
// back buffer around the 640 x 480 menu area (the field picture), then
// builds a UIDesktop with the menu (UIItemMode) in it. UpdateMenu puts
// the strips back every frame, so the frozen field stays visible around
// the menu, and runs until the menu's close button clears
// UIDesktop::m_open. The field is not updated or redrawn meanwhile.

#include "Common.h"
#include "App.h"
#include "Input.h"
#include "Controller.h"
#include "RC.h"
#include "ResMgr.h"
#include "ArcturusFrame.h"
#include "UI.h"

void CArcturusFrame::UpdateMenu()
{
    int mouseX;
    int mouseY;

    mouseX = g_mouse.GetX();
    mouseY = g_mouse.GetY();

    // F1 or F5 closes the menu at once.
    if (IsKeyDown(VK_F1) || IsKeyDown(VK_F5))
    {
        m_rc->FreeBuckets();
        ResetFrameTimer();
        ChangeState(0);
        return;
        // Unreachable: emits nothing but moves the /Od register turn
        // for the next statement, as in the original.
        m_desktop->OnHover();
    }

    m_desktop->OnHover();
    if (g_mouse.GetLeftButton() == KEY_PRESSED)
        m_desktop->OnLeftDown();
    else if (g_mouse.GetLeftButton() == KEY_RELEASED)
        m_desktop->OnLeftUp();
    if (g_mouse.GetRightButton() == KEY_PRESSED)
        m_desktop->OnRightDown();
    else if (g_mouse.GetRightButton() == KEY_RELEASED)
        m_desktop->OnRightUp();
    if (g_mouse.GetWheel())
        m_desktop->OnWheel();

    // Put back the field picture around the menu area: above, below,
    // left and right of it.
    if (m_rc->Lock())
    {
        m_rc->RestoreRect(0, 0, 0, m_rc->m_width, g_uiTop);
        m_rc->RestoreRect(1, 0, g_uiTop + 480, m_rc->m_width, m_rc->m_height);
        m_rc->RestoreRect(2, 0, g_uiTop, g_uiLeft, g_uiTop + 480);
        m_rc->RestoreRect(3, g_uiLeft + 640, g_uiTop, m_rc->m_width, g_uiTop + 480);
        m_rc->Unlock();
    }

    if (m_rc->Lock())
    {
        m_desktop->Draw2d(m_rc);
        m_rc->Unlock();
    }
    // BUG-UI-006: clear the depth buffer before the field menu's 3D pass so stale field depth cannot mask menu sprites.
    m_rc->Clear(0);
    if (m_rc->BeginScene())
    {
        m_desktop->Draw3d(m_rc);
        m_rc->EndScene();
    }

    // An open popup or message box is drawn again on top. The tactics
    // menu is left out of the first 3D pass and gets its own after the
    // 2D pass.
    if (m_desktop->m_menu.IsOpen() || m_desktop->m_playerMenu.IsOpen()
        || m_desktop->m_tacticsMenu.IsOpen() || m_desktop->m_message.IsShown())
    {
        if (m_rc->BeginScene())
        {
            m_desktop->m_menu.Draw3d(m_rc);
            m_desktop->m_playerMenu.Draw3d(m_rc);
            m_desktop->m_message.Draw3d(m_rc);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
        {
            m_desktop->m_menu.Draw2d(m_rc);
            m_desktop->m_playerMenu.Draw2d(m_rc);
            m_desktop->m_tacticsMenu.Draw2d(m_rc);
            m_desktop->m_message.Draw2d(m_rc);
            m_rc->Unlock();
        }
        if (m_desktop->m_tacticsMenu.IsOpen() && m_rc->BeginScene())
        {
            m_desktop->m_tacticsMenu.Draw3d(m_rc);
            m_rc->EndScene();
        }
    }

    // Fades, then the mouse cursor (action 2 of system\cursors.act).
    if (m_rc->BeginScene())
    {
        DrawTimeAttack();
        m_rc->DrawAct(mouseX, mouseY,
                      (CActRes*)GetResMgr()->Get("system\\cursors.act"),
                      (CSprRes*)GetResMgr()->Get("system\\cursors.spr"),
                      2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
        m_rc->EndScene();
    }

    CheckScreenshot();
    m_rc->Present();

    if (m_desktop->m_open == 0)
    {
        ResetFrameTimer();
        ChangeState(0);
    }
}

void CArcturusFrame::EnterMenu()
{
    UIObject* menu;

    // Centre the 640 x 480 layout on the screen.
    g_uiLeft = m_rc->m_halfWidth - 320;
    g_uiTop = m_rc->m_halfHeight - 240;

    // Keep the field picture around the menu area (UpdateMenu puts it
    // back every frame).
    if (m_rc->Lock())
    {
        m_rc->SaveRect(0, 0, 0, m_rc->m_width, g_uiTop);
        m_rc->SaveRect(1, 0, g_uiTop + 480, m_rc->m_width, m_rc->m_height);
        m_rc->SaveRect(2, 0, g_uiTop, g_uiLeft, g_uiTop + 480);
        m_rc->SaveRect(3, g_uiLeft + 640, g_uiTop, m_rc->m_width, g_uiTop + 480);
        m_rc->Unlock();
    }

    m_uiB44 = 0;
    m_uiB48 = 0;
    m_uiB4C = 0;
    m_uiB50 = 0;

    if (m_desktop)
    {
        delete m_desktop;
        m_desktop = 0;
    }
    m_desktop = new UIDesktop;

    menu = new UIItemMode;
    m_desktop->AddChild(menu);
    m_desktop->Notify(m_desktop, 0xC, 0, 0);
}
