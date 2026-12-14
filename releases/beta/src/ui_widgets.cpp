// ui_widgets.cpp - the small widgets of the menu: the close button, the scroll
// bar of the item list and its radio buttons (0x4690B0-0x4691D0, 0x46C0A0-0x46C860).
// All of them draw with "system/closeBtn" or "system/Widget" and read the mouse
// from g_mouse.

#include "Common.h"
#include "UI.h"
#include "Input.h"
#include "ResSpr.h"
#include "ActRes.h"
#include "SprMgr.h"
#include "RC.h"
#include "window.h"

// ---- UICloseSession ----

// trial 004690B0: the button at the top right: frame 1 at rest, 0 under the mouse, 2 held down.
void UICloseSession::DrawSprites(CRC* rc)
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    int frame;
    if (mx < 0x266 || 0x276 < mx || my < 10 || 0x1A < my)
        frame = 1;
    else if (m_pressed == 0)
        frame = 0;
    else
        frame = 2;
    rc->DrawActFrame(0x265, 9, g_sprMgr.GetAct(std::string("system\\closeBtn.act")),
                     g_sprMgr.GetSprite(std::string("system\\closeBtn.spr")),
                     0, frame, 1.0f, 0, 0xFFFFFFFF);
}

// trial 004691D0: pressed on the button: it is held down (and the mouse is its).
void UICloseSession::OnLeftDown()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (0x265 < mx && mx < 0x277 && 9 < my && my < 0x1B)
    {
        m_pressed = 1;
        PlayWave("\xc4\xb5\xbd\xbd.wav");      // "캔슬.wav" (cancel)
        SetCapture();
    }
}

// trial 00469220: let go. Over the button, the menu is to end.
void UICloseSession::OnUp()
{
    m_pressed = 0;
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (mx > 0x265 && mx < 0x277 && my > 9 && my < 0x1B)    // (retail: cmp 0x265 / jle ...)
    {
        ReleaseCapture();
        g_desktop->CloseMenu();
    }
}

// ---- UIScrollBar ----

// 004724C0 (trial 0046C400)
void UIScrollBar::SetBounds(int x, int y, int length)
{
    m_x = x;
    m_y = y;
    m_length = length;
    m_value = 0;
}

// 004726C0 (trial 0046C5F0): where the thumb is, in pixels from the top of the bar.
int UIScrollBar::ThumbOffset()
{
    // Beta (004726C0): multiply, then add (a single expression lets the compiler fold the
    // two 20s into (x + 1) * 20)
    float y = (float)m_value / m_count * m_length * 20.0f;
    return (int)(y + 20.0f);
}

// 004726E0 (trial 0046C610): the row that a height `y` in the shaft stands for.
int UIScrollBar::ValueAt(int y)
{
    return (int)((float)y / (m_length * 20) * m_count);    // float: retail fidiv / fimul
}

// trial 0046C420: the top arrow (action 2), the shaft of cells of 20 pixels (action 1), the
// bottom arrow (action 0) and the thumb (action 3), all frame 0 of "system/widget".
void UIScrollBar::DrawSprites(CRC* rc)
{
    CActRes* act = g_sprMgr.GetAct(std::string("system\\widget.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system\\widget.spr"));
    rc->DrawActFrame(m_x, m_y, act, spr, 2, 0, 1.0f, 0, 0xFFFFFFFF);
    int i;
    for (i = 1; i <= m_length; i++)
        rc->DrawActFrame(m_x, m_y + i * 0x14, act, spr, 1, 0, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(m_x, m_y + i * 0x14, act, spr, 0, 0, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(m_x, ThumbOffset() + m_y, act, spr, 3, 0, 1.0f, 0, 0xFFFFFFFF);
}

// trial 0046C630: a press on the bar: the top arrow moves one row up, above the thumb
// five up, on the thumb it is picked up (SetCapture), below it five down, and the bottom arrow one down. Any
// press, on the bar or not, then tells the parent the value (kept in 0 to count - 1).
void UIScrollBar::OnLeftDown()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    // retail cmp mx,m_x-10 / cmp my,m_y-0x14 (jle): written mx > ..., my > ...
    if (mx > m_x - 10 && mx < m_x + 10 && my > m_y - 0x14 && my < m_y + (m_length + 1) * 0x14)
    {
        if (my < m_y)
            m_value = m_value - 1;
        else if (my < ThumbOffset() + m_y - 0x14)
            m_value = m_value - 5;
        else if (my < ThumbOffset() + m_y)
            SetCapture();
        else if (my < m_y + m_length * 0x14)
            m_value = m_value + 5;
        else if (my > m_y + m_length * 0x14)
            m_value = m_value + 1;
    }
    if (m_value < 0)
        m_value = 0;
    if (m_value > m_count - 1)
        m_value = m_count - 1;
    m_parent->Notify(this, 0, m_value, 0);
}

// trial 0046C700: let go of the thumb.
void UIScrollBar::OnUp()
{
    ReleaseCapture();
}

// 004727E0 (trial 0046C710): while the thumb is held, it follows the mouse.
void UIScrollBar::OnHover()
{
    int my = g_mouse.m_y;       // read before the test (retail), as in OnLeftDown
    if (g_desktop->m_capture == this)
    {
        m_value = ValueAt(my - m_y);
        if (m_value < 0)
            m_value = 0;
        if (m_value > m_count - 1)
            m_value = m_count - 1;
        m_parent->Notify(this, 0, m_value, 0);
    }
}

// ---- UIRadioBtn ----

// (UIRadioBtn::Setup, 0045AF50, is inline in UI.h: retail emits it in the pane unit.)

// trial 0046C7B0: the label, in the inverse colour, right of the box.
void UIRadioBtn::DrawBack(CRC* rc)
{
    rc->DrawTextInverse(m_x + 0x14, m_y, m_label.c_str(), 0);
}

// trial 0046C7E0: the box (action 4 of "system/Widget"): frame 1 when picked.
void UIRadioBtn::DrawSprites(CRC* rc)
{
    rc->DrawActFrame(m_x, m_y, g_sprMgr.GetAct(std::string("system\\Widget.act")),
                     g_sprMgr.GetSprite(std::string("system\\Widget.spr")),
                     4, m_state, 1.0f, 0, 0xFFFFFFFF);
}

// trial 0046C760: a press on the box or the label picks it, and tells the parent (code 1).
void UIRadioBtn::OnLeftDown()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    // retail cmp mx,m_x / cmp my,m_y (jle): written mx > m_x, my > m_y
    if (mx > m_x && mx < m_x + 0x3C && my < m_y + 0x14 && my > m_y)
    {
        m_parent->Notify(this, 1, m_id, 0);
        m_state = 1;
    }
}

// trial 0046C860: the parent tells all its buttons (code 2) that one was picked.
void UIRadioBtn::Notify(UIObject* sender, int code, int a, int b)
{
    switch (code)       // retail sub eax,2 / jne: a one-case switch
    {
    case 2:
        m_state = 0;
        break;
    }
}

// 004724A0 (trial 0046C3B0)
UIScrollBar::UIScrollBar()
{
}
