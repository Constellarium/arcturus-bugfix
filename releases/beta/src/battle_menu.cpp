// battle_menu.cpp - the battle's command menu, target choice and notice
// box: the part of CArcturusFrame (0044EF00 (trial 0044A000) - 004509C0 (trial 0044DAE0)) that RunBattle
// (battle_frame.cpp) calls.
//
// Beta (from the Beta bytes): the globals g_menuTable / g_battleDesk, BuildTargets
// 00450000 and OnCommand 00450B40. The Beta's command menu is the widget tree of
// CCaption.cpp / CMenu.cpp, opened by Message code 2 (arcturus_frame.cpp) and run by the
// Beta battle runner 00450C50 (9366 bytes, not written).
//
// build fix: everything else below is the trial's menu code (the trial's three-window
// menu over the pages BuildCommandMenus made, menus.cpp), which the trial-era RunBattle in
// battle_frame.cpp still calls; it goes when 00450C50 is written. Its mode numbers
// (m_menuMode):
//   0  nothing is asked, the battle runs
//   1  the main menu          13  the same for a member with a full special gauge
//   6  the main menu again (12 for the special)
//   3  the choices of tab 0 (5, 7, 8, 9 the other pages that open beside it)
//   2  choose the foe to attack      4  choose the foe for a choice
//   0x0F  choose a place on the ground, 0x11 a place to run to for an ally
//   0x10  choose the member a choice is for     0x12, 0x14  foes for the later choices
//   0x13  a place for a choice
// The battle in this build is a demo: some entries only show a notice.

#include "Common.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "BattleActors.h"
#include "GameData.h"
#include "Ground.h"
#include "Input.h"
#include "PickList.h"
#include "ResPal.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "UI.h"
#include "CMenu.h"
#include "MenuTable.h"
#include "RC.h"
#include "window.h"
#include <math.h>

// The Beta's battle menus: the menu table (0057FA80, static constructor 0044FF30, destroyed
// at exit by 0044FF70) and the widget desktop (0057FA50, 0044FF90 / 0044FFB0).
CMenuTable g_menuTable;
CCaptionDeskTop g_battleDesk;
// The ground pick list (Beta 0057FA40, static constructor 0044FFD0, destroyed by 0044FFF0):
// the third static object of this unit in the Beta (the trial's sat in its ground unit).
CGroundPick g_groundPicks;

// build fix: the trial's menu pages (trial 00570DD0), not in the Beta; see menus.cpp.
CMenuPageList g_menuPages;

// trial 00459FD0
CMenuPage::~CMenuPage()
{
    for (std::list<CMenuItem*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
        delete *it;
}

// trial 0045A0B0
CMenuPageList::~CMenuPageList()
{
    for (iterator it = begin(); it != end(); ++it)
        delete *it;
}

static int g_menuRepeat;                // 00570DB8 frames an arrow key has been held in the menu
static int g_menuKeyReleased[30];       // 00570D40 the hot key of an entry was let go (1) since it was last used

// ---------------------------------------------------------------------
// Mode helpers (trial 0044A670 - trial 0044A790, trial 0044B260 - trial 0044B300)

// trial 0044A710: the modes that show the menu windows.
int IsMenuMode(int mode)
{
    switch (mode)
    {
    case 1: case 3: case 5: case 6: case 7: case 8: case 9:
    case 10: case 11: case 12: case 13: case 14:
        return 1;
    }
    return 0;
}

// trial 0044A750: the modes that choose a foe.
int IsTargetMode(int mode)
{
    switch (mode)
    {
    case 2: case 4: case 0x12: case 0x14:
        return 1;
    }
    return 0;
}

// trial 0044A790: the mode that chooses a member.
bool IsAllyMode(int mode)
{
    return mode == 0x10;
}

// trial 0044A670: the number of the page of the menu list that a mode shows.
static int PageNumber(int mode)
{
    switch (mode)
    {
    case 1:     return 0;
    case 3:     return 1;
    case 5:     return 2;
    case 6:     return 3;
    case 7:     return 4;
    case 8:     return 5;
    case 9:     return 6;
    case 10:    return 7;
    case 0xB:   return 8;
    case 0xC:   return 9;
    case 0xD:   return 10;
    case 0xE:   return 11;
    }
    ErrorBox("There is no Menu List!!");
    return 0;
}

// trial 0044B260: the number of entries of the page of a mode. The search is
// written out here and in the next two (retail has no find helper and
// calls PageNumber on every step); with no such page the list head's value
// is read, as in retail.
int PageRows(int mode)
{
    std::list<CMenuPage*>::iterator it;
    for (it = g_menuPages.begin(); it != g_menuPages.end(); ++it)
    {
        if ((*it)->m_id == PageNumber(mode))
            break;
    }
    return (*it)->m_items.size();
}

// trial 0044B2B0: the page has hot keys.
static int PageHasKeys(int mode)
{
    std::list<CMenuPage*>::iterator it;
    for (it = g_menuPages.begin(); it != g_menuPages.end(); ++it)
    {
        if ((*it)->m_id == PageNumber(mode))
            break;
    }
    return (*it)->m_flag;
}

// trial 0044B300: the hot key of entry `index` of the page of a mode.
static char PageKey(int mode, int index)
{
    std::list<CMenuPage*>::iterator it;
    for (it = g_menuPages.begin(); it != g_menuPages.end(); ++it)
    {
        if ((*it)->m_id == PageNumber(mode))
            break;
    }
    CMenuPage* page = *it;
    std::list<CMenuItem*>::iterator e;
    for (e = page->m_items.begin(); e != page->m_items.end(); ++e)
    {
        if ((*e)->m_index == index)
            break;
    }
    return (*e)->m_key;
}

// trial 0044A590: can the member that the menu belongs to use entry `index` of
// page `page` (a page number, not a mode)? The magic pages need the
// member's points of that kind.
int CArcturusFrame::ItemUsable(int page, int index)
{
    CCharacter* ch = ((CBattlePlayer*)m_menuActor)->m_char;
    switch (page)
    {
    case 0: case 3: case 7: case 9: case 10: case 11:
        if (index == 3)
            return 0;
        if (index < 5)
            return 1;
        if (index < 7)
            return 0;
        return 1;
    case 1:
        if (index == 3)
        {
            if (ch->m_mp[0][0] < 15)
                return 0;
        }
        else if (ch->m_mp[0][0] < 10)
            return 0;
        break;
    case 4:
        if (index == 2)
        {
            if (ch->m_mp[1][0] < 15)
                return 0;
        }
        else if (ch->m_mp[1][0] < 10)
            return 0;
        break;
    case 5: case 6:
        return 0;
    case 8:
        if (index == 0 && ch->m_mp[2][0] < 35)
            return 0;
        break;
    }
    return 1;
}

// ---------------------------------------------------------------------
// The target list

// 00450000 (trial 0044B110), written from the Beta bytes: list the actors that can be
// aimed at into m_targets: mode 0 the foes, mode 1 the party (the ones that are not
// leaving or gone). The aim keeps on the actor it had when that is still in the list.
// Unlike the trial it does not number the actors (CBattleActor::m_index).
void CArcturusFrame::BuildTargets(int mode)
{
    std::list<CActor*>* list;
    std::list<CActor*>::iterator it;
    int n, i;

    if (mode == 0) {
        list = &((CArcturusContext*)m_context)->m_foes;
        n = 0;
        for (it = list->begin(); it != list->end(); ++it) {
            CBattleActor* actor = (CBattleActor*)*it;
            if (actor->m_state != 0x271B && actor->m_state != 0x2734)
                m_targets[n++] = actor;
        }
        m_targetCount = n;
        m_targetCursor = 0;
        if (m_target != NULL) {
            for (i = 0; i < n; i++)
                if (m_target == m_targets[i])
                    m_targetCursor = i;
            if (m_targetCursor == 0)
                m_target = m_targets[0];
        } else {
            m_target = m_targets[0];
        }
    } else if (mode == 1) {
        list = &((CArcturusContext*)m_context)->m_party;
        n = 0;
        for (it = list->begin(); it != list->end(); ++it) {
            CBattleActor* actor = (CBattleActor*)*it;
            if (actor->m_state != 0x271B && actor->m_state != 0x2734)
                m_targets[n++] = actor;
        }
        m_targetCount = n;
        m_targetCursor = 0;
        if (m_battleLeader != NULL) {
            for (i = 0; i < n; i++)
                if (m_battleLeader == m_targets[i])
                    m_targetCursor = i;
        }
    }
}

// ---------------------------------------------------------------------
// Keeping the windows on the screen

// trial 0044A7A0: the windows stay at least 15 pixels from the left and 25 from
// the top and inside the right and bottom edges; the window that is
// open beside the main one is moved the same way, so they stay together.
void CArcturusFrame::ClampMenus()
{
    int right = m_rc->m_width - 0x23;
    int bottom = m_rc->m_height - 0x11;
    int t, lim;

    if (m_subOpen == 0)
    {
        if (m_previewOpen == 0)
        {
            if (m_menuX < 15)
                m_menuX = 15;
            if (m_menuY < 25)
                m_menuY = 25;
            right -= m_menuCols * 20;
            if (right < m_menuX)
                m_menuX = right;
            bottom -= m_menuRows * 20;
            if (bottom < m_menuY)
                m_menuY = bottom;
        }
        else
        {
            t = m_previewX;
            if (t < 15)
            {
                m_previewX = 15;
                m_menuX += 15 - t;
            }
            t = m_previewY;
            if (t < 25)
            {
                m_previewY = 25;
                m_menuY += 25 - t;
            }
            t = m_menuX;
            if (t < 15)
            {
                m_menuX = 15;
                m_previewX += 15 - t;
            }
            t = m_menuY;
            if (t < 25)
            {
                m_menuY = 25;
                m_previewY += 25 - t;
            }
            t = m_previewX;
            lim = right - m_previewCols * 20;
            if (lim < t)
            {
                m_previewX = lim;
                m_menuX += lim - t;
            }
            t = m_previewY;
            lim = bottom - m_previewRows * 20;
            if (lim < t)
            {
                m_previewY = lim;
                m_menuY += lim - t;
            }
            t = m_menuX;
            lim = right - m_menuCols * 20;
            if (lim < t)
            {
                m_menuX = lim;
                m_previewX += lim - t;
            }
            t = m_menuY;
            lim = bottom - m_menuRows * 20;
            if (lim < t)
            {
                m_menuY = lim;
                m_previewY += lim - t;
            }
        }
    }
    else
    {
        t = m_menuX;
        if (t < 15)
        {
            m_menuX = 15;
            m_subX += 15 - t;
        }
        t = m_menuY;
        if (t < 25)
        {
            m_menuY = 25;
            m_subY += 25 - t;
        }
        t = m_subX;
        if (t < 15)
        {
            m_subX = 15;
            m_menuX += 15 - t;
        }
        t = m_subY;
        if (t < 25)
        {
            m_subY = 25;
            m_menuY += 25 - t;
        }
        t = m_menuX;
        lim = right - m_menuCols * 20;
        if (lim < t)
        {
            m_menuX = lim;
            m_subX += lim - t;
        }
        t = m_menuY;
        lim = bottom - m_menuRows * 20;
        if (lim < t)
        {
            m_menuY = lim;
            m_subY += lim - t;
        }
        t = m_subX;
        lim = right - m_subCols * 20;
        if (lim < t)
        {
            m_subX = lim;
            m_menuX += lim - t;
        }
        t = m_subY;
        lim = bottom - m_subRows * 20;
        if (lim < t)
        {
            m_subY = lim;
            m_menuY += lim - t;
        }
    }
}

// ---------------------------------------------------------------------
// Drawing the windows

// trial 0044C880: a window frame of `cols` middle columns and `rows` rows of 20
// pixel pieces, with the title tab (piece 9) over its corner.
void CArcturusFrame::DrawMenuFrame(int x, int y, int cols, int rows)
{
    CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));

    int n = 1;
    m_rc->DrawActFrame(x, y, act, spr, 3, 0, 1.0f, 0, 0xFFFFFFFF);
    if (cols > 0)
    {
        for (int i = 1; i <= cols; i++)
            m_rc->DrawActFrame(x + i * 20, y, act, spr, 3, 1, 1.0f, 0, 0xFFFFFFFF);
        n = cols + 1;
    }
    m_rc->DrawActFrame(x + n * 20, y, act, spr, 3, 2, 1.0f, 0, 0xFFFFFFFF);

    int last = 1;
    if (rows > 1)
    {
        for (int r = 1; r < rows; r++)
        {
            int yy = y + r * 20;
            m_rc->DrawActFrame(x, yy, act, spr, 3, 3, 1.0f, 0, 0xFFFFFFFF);
            for (int i = 1; i <= cols; i++)
                m_rc->DrawActFrame(x + i * 20, yy, act, spr, 3, 4, 1.0f, 0, 0xFFFFFFFF);
            m_rc->DrawActFrame(x + n * 20, yy, act, spr, 3, 5, 1.0f, 0, 0xFFFFFFFF);
        }
        last = rows;
    }
    int by = y + last * 20;
    m_rc->DrawActFrame(x, by, act, spr, 3, 6, 1.0f, 0, 0xFFFFFFFF);
    for (int i = 1; i <= cols; i++)
        m_rc->DrawActFrame(x + i * 20, by, act, spr, 3, 7, 1.0f, 0, 0xFFFFFFFF);
    m_rc->DrawActFrame(x + n * 20, by, act, spr, 3, 8, 1.0f, 0, 0xFFFFFFFF);
    m_rc->DrawActFrame(x, y, act, spr, 3, 9, 1.0f, 0, 0xFFFFFFFF);
}

// trial 0044CFB0: the scroll bar at the right of the main window, when the page
// has more entries than rows: the arrows, the track and the thumb.
void CArcturusFrame::DrawScrollBar()
{
    int count = PageRows(m_menuMode);
    if (count <= m_menuRows)
        return;

    CActRes* act = g_sprMgr.GetAct(std::string("system/widget.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/widget.spr"));
    int x = m_menuX + (m_menuCols + 1) * 20;

    m_rc->DrawActFrame(x, m_menuY + 5, act, spr, 2, m_menuHover == -100 ? 0 : 2, 1.0f, 0, 0xFFFFFFFF);
    m_rc->DrawActFrame(x, m_menuY - 4 + m_menuRows * 20, act, spr, 0, m_menuHover == -99 ? 0 : 2,
                       1.0f, 0, 0xFFFFFFFF);
    int i = 1;
    for (int dy = 20; i <= m_menuRows - 2; i++, dy += 20)
        m_rc->DrawActFrame(x, dy + 5 + m_menuY, act, spr, 1, 0, 1.0f, 0, 0xFFFFFFFF);
    m_rc->DrawActFrame(x, m_menuY - 4 + i * 20, act, spr, 1, 0, 1.0f, 0, 0xFFFFFFFF);

    // The thumb is where the scroll is, along the track.
    PageRows(m_menuMode);
    float at = (float)m_menuScroll / (float)(count - m_menuRows);
    float track = (float)(m_menuRows * 20 - 60);
    int ty = (int)((track + 11.0f) * at + (float)m_menuY + 26.0f);
    m_rc->DrawActFrame(x, ty, act, spr, 3, m_menuHover == -98 ? 0 : 2, 1.0f, 0, 0xFFFFFFFF);
}

// trial 0044AB10: the entries of the main window; the one under the cursor is
// drawn in blue when the member cannot use it and red when it can.
void CArcturusFrame::DrawMenuTexts()
{
    // the searches are written out as in PageKey (no helpers in retail)
    std::list<CMenuPage*>::iterator it;
    for (it = g_menuPages.begin(); it != g_menuPages.end(); ++it)
    {
        if ((*it)->m_id == PageNumber(m_menuMode))
            break;
    }
    CMenuPage* page = *it;
    int count = page->m_items.size();
    // the line's top is i * 20 (retail: an induction variable set up
    // after the loop test, i.e. VC6 strength reduction)
    for (int i = 0; i < m_menuRows; i++)
    {
        if (count <= i)             // retail cmp count,i / jle
            continue;
        std::list<CMenuItem*>::iterator e;
        for (e = page->m_items.begin(); e != page->m_items.end(); ++e)
        {
            if ((*e)->m_index == m_menuScroll + i)
                break;
        }
        std::string text = (*e)->m_text;
        if (m_menuCursor == i)
        {
            // as in DrawSubTexts: a copy gets the colour code ("&r" when
            // usable, tested first in retail; "&b" otherwise)
            std::string red = text;
            if (ItemUsable(PageNumber(m_menuMode), m_menuScroll + i))
                red = "&r" + red;
            else
                red = "&b" + red;
            m_rc->DrawText(m_menuX, m_menuY - 2 + i * 20, red.c_str(), 0);
        }
        else
            m_rc->DrawTextInverse(m_menuX, m_menuY - 2 + i * 20, text.c_str(), 0);
    }
}

// trial 0044ADA0: the entries of the second window (the parked main window):
// the entry that opened it is red.
void CArcturusFrame::DrawSubTexts()
{
    // the searches are written out as in PageKey (no helpers in retail)
    std::list<CMenuPage*>::iterator it;
    for (it = g_menuPages.begin(); it != g_menuPages.end(); ++it)
    {
        if ((*it)->m_id == PageNumber(m_subMode))
            break;
    }
    CMenuPage* page = *it;
    int count = page->m_items.size();
    // the line's top is i * 20 (retail: an induction variable set up
    // after the loop test, i.e. VC6 strength reduction)
    for (int i = 0; i < m_subRows; i++)
    {
        if (count <= i)             // retail cmp count,i / jle
            continue;
        std::list<CMenuItem*>::iterator e;
        for (e = page->m_items.begin(); e != page->m_items.end(); ++e)
        {
            if ((*e)->m_index == m_subScroll + i)
                break;
        }
        std::string text = (*e)->m_text;
        if (m_subCursor == i)
        {
            // retail copies the text, puts "&r" before the copy
            // (operator+(const char*, const string&)) and draws the copy
            std::string red = text;
            red = "&r" + red;
            m_rc->DrawText(m_subX, m_subY - 2 + i * 20, red.c_str(), 0);
        }
        else
            m_rc->DrawTextInverse(m_subX, m_subY - 2 + i * 20, text.c_str(), 0);
    }
}

// trial 0044AFD0: the first `rows` entries of the page of a mode at (x, y).
void CArcturusFrame::DrawPageTexts(int x, int y, int cols, int rows, int mode)
{
    // the searches are written out as in PageKey (no helpers in retail)
    std::list<CMenuPage*>::iterator it;
    for (it = g_menuPages.begin(); it != g_menuPages.end(); ++it)
    {
        if ((*it)->m_id == PageNumber(mode))
            break;
    }
    CMenuPage* page = *it;
    int count = page->m_items.size();
    for (int i = 0; i < rows; i++)    // y - 2 + i * 20: strength-reduced in retail
    {
        if (count > i)              // retail cmp count,i / jle
        {
            std::list<CMenuItem*>::iterator e;
            for (e = page->m_items.begin(); e != page->m_items.end(); ++e)
            {
                if ((*e)->m_index == i)
                    break;
            }
            std::string text = (*e)->m_text;
            m_rc->DrawTextInverse(x, y - 2 + i * 20, text.c_str(), 0);
        }
    }
}

// ---------------------------------------------------------------------
// The notice box (the text of Message code 4 over the battle)

// 00450140 (trial 0044CF20)
void CArcturusFrame::DrawNoticeText()
{
    int width = CRC::TextWidth(m_notice.c_str());
    int n = width / 0x28;
    int x = m_rc->m_width / 2 - (n * 5 + 5) * 4;
    int h = m_rc->m_height;
    m_rc->DrawTextInverse(x, (int)((float)h * (1.0f / 6.0f) - 20.0f), m_notice.c_str(), 0);
}

// 004508F0 (trial 0044DAA0), written from the Beta bytes: the notice box, a name plate
// (DrawTitleFrame) one sixth down the screen as wide as the text, then the text.
void CArcturusFrame::DrawNotice()
{
    if (m_rc->BeginScene()) {
        DrawTitleFrame(m_rc,
                       m_rc->m_width / 2 - CRC::TextWidth(m_notice.c_str()) / 40 * 20 - 20,
                       (int)(m_rc->m_height * 0.16666667f),
                       CRC::TextWidth(m_notice.c_str()) / 40, 0, 0xCCFFFFFF);
        m_rc->EndScene();
    }
    if (m_rc->LockBackBuffer()) {
        DrawNoticeText();
        m_rc->UnlockBackBuffer();
    }
}

// 004509C0 (trial 0044DAE0): a notice is up. It counts down and ends at a click or a key;
// the battle is paused (TickBattle only) with the camera on the foe.
void CArcturusFrame::UpdateNoticeCamera()
{
    m_noticeTimer--;
    if (m_noticeTimer < 1)
        m_noticeTimer = 0;
    if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED || g_mouse.GetLeftEdge() == KEY_PRESSED
        || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED || g_mouse.GetRightEdge() == KEY_PRESSED
        || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_HELD || g_mouse.GetRightEdge() == KEY_HELD)
        m_noticeTimer = 0;

    float distance = 350.0f;
    ((CArcturusContext*)m_context)->TickBattle();
    float yaw = ((CArcturusView*)m_view)->m_cur.yaw;
    CArcturusActor* foe = (CArcturusActor*)m_targets[m_targetCursor];
    CArcturusActor* leader = (CArcturusActor*)m_battleLeader;
    float offset = 35.0f - leader->Distance2d(foe->m_pos.x, foe->m_pos.z);
    if (offset < 0.0f)
        offset = 0.0f;
    if (m_zoomTimer != 0)
        distance = 190.0f;
    float span = (float)abs((int)(leader->m_pos.x - foe->m_pos.x)) * 4.86f;
    float y = leader->m_pos.y <= foe->m_pos.y ? leader->m_pos.y : foe->m_pos.y;
    if (span < distance)
        span = distance;
    float turn = yaw * 0.017453289f;
    ((CArcturusView*)m_view)->UpdateBattleAt(
        (leader->m_pos.x + foe->m_pos.x) * 0.5f + -offset * (float)sin(turn), y,
        (leader->m_pos.z + foe->m_pos.z) * 0.5f + offset * (float)cos(turn), span);
}

// 00450B40, written from the Beta bytes: the battle command `a` was picked (Message code
// 9). 0 attack aims at a foe, 1 defend tells the member at once (0x2723), 2 move, 7 and
// 13 pick a spot on the ground, 8 aims at the party; the magic and skill commands aim at
// a foe; 3-5 need nothing more here.
void CArcturusFrame::OnCommand(int a)
{
    m_command = a;
    if (a == 0) {
        m_menuMode = 2;
        BuildTargets(0);
    } else if (a == 1) {
        m_menuMode = 0;
        m_target = NULL;
        m_menuActor->Message(NULL, 0x2723, 0, 0, 0);
    } else if (a == 2) {
        m_menuMode = 4;
        m_pickDepth = 1;
    } else if (a == 3) {
    } else if (a == 4) {
    } else if (a == 5) {
    } else if (a == 10) {
        m_menuMode = 2;
        BuildTargets(0);
    } else if (a == 11) {
        m_menuMode = 2;
        BuildTargets(0);
    } else if (a == 12) {
        m_menuMode = 2;
        BuildTargets(0);
    } else if (a == 7) {
        m_menuMode = 6;
        m_pickDepth = 1;
    } else if (a == 8) {
        m_menuMode = 3;
        BuildTargets(1);
    } else if (a == 13) {
        m_menuMode = 5;
        m_pickDepth = 1;
    } else if (a == 9) {
        m_menuMode = 2;
        BuildTargets(0);
    } else if (a == 14) {
        m_menuMode = 2;
        BuildTargets(0);
    }
}

// ---------------------------------------------------------------------
// Choosing a target

// 00450710 (trial 0044D8E0): choose a foe (or a member): the mouse over one, or up and down.
// The camera looks at the pair of the menu's actor and the chosen one; the
// zoom keys step it back and in. 1 when the mouse is on something.
int CArcturusFrame::PickTarget()
{
    CActor* actor = NULL;
    CActor* model = NULL;
    int hit = g_pickList.HitTest(g_mouse.m_x, g_mouse.m_y, &actor, &model);
    if (hit == 5 && (g_mouse.m_dx != 0 || g_mouse.m_dy != 0))
        m_targetCursor = ((CBattleActor*)actor)->m_index;
    if (g_keyPad->GetButton(BUTTON_UP) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_UP) == KEY_DOUBLE)
        m_targetCursor--;
    if (g_keyPad->GetButton(BUTTON_DOWN) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_DOWN) == KEY_DOUBLE)
        m_targetCursor++;
    if (m_targetCursor < 0)
        m_targetCursor = m_targetCount - 1;
    if (m_targetCount - 1 < m_targetCursor)
        m_targetCursor = 0;

    CArcturusActor* leader = (CArcturusActor*)m_battleLeader;
    CArcturusActor* foe = (CArcturusActor*)m_targets[m_targetCursor];
    float distance = (float)abs((int)(leader->m_pos.x - foe->m_pos.x)) * 4.86f;
    float y = foe->m_pos.y < leader->m_pos.y ? foe->m_pos.y : leader->m_pos.y;
    if (distance < 350.0f - y)
        distance = 350.0f - y;
    if (g_keyPad->GetButton(BUTTON_ZOOM_OUT) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_ZOOM_OUT) == KEY_HELD)
        distance += 150.0f;
    else if (g_keyPad->GetButton(BUTTON_ZOOM_IN) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_ZOOM_IN) == KEY_HELD)
        distance -= 150.0f;

    CArcturusActor* menuActor = (CArcturusActor*)m_menuActor;
    ((CArcturusView*)m_view)->UpdateBattleAt((menuActor->m_pos.x + foe->m_pos.x) * 0.5f, menuActor->m_pos.y,
                                             (menuActor->m_pos.z + foe->m_pos.z) * 0.5f, distance);
    if (actor == NULL && model == NULL)
        return 0;
    return 1;
}

// 004501D0 (trial 0044D3A0): choose a place on the ground. The mouse picks the cell under
// it; the keys move the pick by cells (up to 20 away), in the direction the
// camera looks. The world position goes to *x, *z. The camera stays on the
// menu's actor.
void CArcturusFrame::PickAim(float* x, float* z)
{
    *z = 0.0f;
    *x = 0.0f;
    if (g_mouse.m_dx != 0 || g_mouse.m_dy != 0)
    {
        m_aimDZ = 0;
        m_aimDX = 0;
        // the cell under the mouse (written out here as retail)
        C3dGroundPickInfo* pick = g_groundPicks.Pick((float)g_mouse.m_x, (float)g_mouse.m_y);
        if (pick != NULL)
        {
            int cellX = pick->m_cellX;
            int cellZ = pick->m_cellZ;
            m_pickX = cellX;
            m_pickY = cellZ;
            C3dGround* ground = (C3dGround*)GetByType(std::string("gnd"));
            int unit = ground->m_unit;
            *x = (float)((cellX - ground->m_width / 2) * unit + unit / 2);
            *z = (float)((cellZ - ground->m_height / 2) * unit + unit / 2);
        }
    }
    else
    {
        int dir = -1;
        if (g_keyPad->GetButton(BUTTON_LEFT) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_LEFT) == KEY_DOUBLE)
            dir = 2;
        else if (g_keyPad->GetButton(BUTTON_RIGHT) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_RIGHT) == KEY_DOUBLE)
            dir = 6;
        else if (g_keyPad->GetButton(BUTTON_UP) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_UP) == KEY_DOUBLE)
            dir = 4;
        else if (g_keyPad->GetButton(BUTTON_DOWN) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_DOWN) == KEY_DOUBLE)
            dir = 0;
        if (dir >= 0)
        {
            // Turn the direction by the camera's eighth of the circle.
            float yaw = ((CArcturusView*)m_view)->m_cur.yaw;
            if (yaw < 22.5 && yaw > 337.5)
            {
                // facing 0: no turn (retail keeps this test; it can never be true)
            }
            else if (yaw < 67.5 && yaw > 22.5)
                dir -= 1;
            else if (yaw < 112.5 && yaw > 67.5)
                dir -= 2;
            else if (yaw < 157.5 && yaw > 112.5)
                dir -= 3;
            else if (yaw < 202.5 && yaw > 157.5)
                dir -= 4;
            else if (yaw < 247.5 && yaw > 202.5)
                dir -= 5;
            else if (yaw < 292.5 && yaw > 247.5)
                dir -= 6;
            else if (yaw < 337.5 && yaw > 292.5)
                dir -= 7;
            if (dir < 0)
                dir += 8;

            switch (dir)
            {
            case 0:
                m_aimDZ--;
                break;
            case 1:
                m_aimDX--;
                m_aimDZ--;
                break;
            case 2:
                m_aimDX--;
                break;
            case 3:
                m_aimDX--;
                m_aimDZ++;
                break;
            case 4:
                m_aimDZ++;
                break;
            case 5:
                m_aimDZ++;
                m_aimDX++;
                break;
            case 6:
                m_aimDX++;
                break;
            case 7:
                m_aimDX++;
                m_aimDZ--;
                break;
            }
        }
        if (m_aimDX > 20)
            m_aimDX = 20;
        if (m_aimDX < -20)
            m_aimDX = -20;
        if (m_aimDZ > 20)
            m_aimDZ = 20;
        if (m_aimDZ < -20)
            m_aimDZ = -20;
        // the cell under the mouse (written out here as retail)
        C3dGroundPickInfo* pick = g_groundPicks.Pick((float)g_mouse.m_x, (float)g_mouse.m_y);
        if (pick != NULL)
        {
            int cellX = pick->m_cellX + m_aimDX;
            int cellZ = pick->m_cellZ + m_aimDZ;
            m_pickX = cellX;
            m_pickY = cellZ;
            C3dGround* ground = (C3dGround*)GetByType(std::string("gnd"));
            int unit = ground->m_unit;
            *x = (float)((cellX - ground->m_width / 2) * unit + unit / 2);
            *z = (float)((cellZ - ground->m_height / 2) * unit + unit / 2);
        }
    }

    float distance = 400.0f;
    if (g_keyPad->GetButton(BUTTON_ZOOM_OUT) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_ZOOM_OUT) == KEY_HELD)
        distance = 550.0f;
    else if (g_keyPad->GetButton(BUTTON_ZOOM_IN) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_ZOOM_IN) == KEY_HELD)
        distance = 250.0f;
    CArcturusActor* menuActor = (CArcturusActor*)m_menuActor;
    ((CArcturusView*)m_view)->UpdateBattleAt(menuActor->m_pos.x, menuActor->m_pos.y, menuActor->m_pos.z,
                                             distance - menuActor->m_pos.y);
}

// ---------------------------------------------------------------------
// The mouse on the menu

// trial 0044C660: what the mouse is on in the main window: -100 the up arrow,
// -99 the down arrow, -98 the scroll bar, -97 the title bar, 100 to 103 a
// tab button under the window, otherwise the row (0 up), -1 for nothing.
int CArcturusFrame::HitMenu()
{
    int cols = m_menuCols;
    int x = m_menuX;
    int y = m_menuY;
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;

    if (x + cols * 20 < mx && mx < x + (cols * 5 + 10) * 4)
    {
        if (my < y + 5 && y - 20 < my)
            return -100;
        int bottom = y + m_menuRows * 20;
        if (bottom - 0x19 < my && my < bottom)
            return -99;
        if (y < my && my < bottom - 0x14)
            return -0x62;
    }
    if (x < mx)
    {
        if (mx < x + (cols * 5 + 5) * 4 && y - 20 < my && my < y)
            return -0x61;
        if (x < mx)
        {
            if (mx < x + 100)
            {
                int bottom = y + m_menuRows * 20;
                if (my < bottom + 0x13 && bottom - 1 < my)
                    return (mx - x) / 0x19 + 100;
            }
        }
    }
    if (x <= mx && y <= my && mx <= x + (cols * 5 + 5) * 4 && my <= y - 1 + m_menuRows * 20)
        return (my - y) / 0x14;
    return -1;
}

// trial 0044C7C0: 1 when the mouse is in the second window.
int CArcturusFrame::HitSub()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    // retail cmp mx,right / cmp my,bottom (jg): written mx > ..., my > ...
    if (mx < m_subX || my < m_subY || mx > m_subX + (m_subCols + 1) * 20 || my > m_subY + m_subRows * 20)
        return -1;
    return 1;
}

// trial 0044C820: 1 when the mouse is in the preview window.
int CArcturusFrame::HitPreview()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    // retail cmp mx,right / cmp my,bottom (jg): written mx > ..., my > ...
    if (mx < m_previewX || my < m_previewY || mx > m_previewX + (m_previewCols + 1) * 20
        || my > m_previewY + m_previewRows * 20)
        return -1;
    return 1;
}

// trial 0044BC70: with the mouse moved over the preview of entry 2 the second
// window opens (the main window moves beside it); moved over the second
// window it closes again.
void CArcturusFrame::ClickMenu()
{
    switch (m_menuMode)
    {
    case 1:
    case 0xD:
        if (HitPreview() != -1 && (g_mouse.m_dx != 0 || g_mouse.m_dy != 0))
        {
            if (m_menuCursor + m_menuScroll == 2)
            {
                m_subMode = m_menuMode;
                switch (m_tab)
                {
                case 0:
                    m_menuMode = 3;
                    break;
                case 1:
                    m_menuMode = 7;
                    break;
                case 2:
                    m_menuMode = 8;
                    break;
                case 3:
                    m_menuMode = 9;
                    break;
                }
                m_subScroll = m_menuScroll;
                m_subCursor = m_menuCursor;
                m_subCols = m_menuCols;
                m_subX = m_menuX;
                m_subY = m_menuY;
                m_menuCursor = 0;
                m_menuX += 0x27 + m_menuCols * 0x14;
                m_menuScroll = 0;
                m_menuHover = -1;
                m_subRows = m_menuRows;
                m_menuY += m_subCursor * 0x14;
                m_menuCols = 5;
                m_menuRows = PageRows(m_menuMode);
                if (6 < m_menuRows)
                    m_menuRows = 6;
                m_subOpen = 1;
                ClampMenus();
                return;
            }
        }
        break;
    case 3:
    case 5:
    case 7:
    case 8:
    case 9:
    case 0xB:
        if (HitSub() != -1 && m_subOpen != 0 && HitSub() != -1 && g_mouse.m_dx != 0)
        {
            m_menuMode = m_subMode;
            m_menuCursor = m_subCursor;
            m_menuScroll = m_subScroll;
            m_menuX = m_subX;
            m_menuY = m_subY;
            m_menuCols = m_subCols;
            m_menuRows = m_subRows;
            m_subOpen = 0;
        }
        break;
    case 10:
    case 0xE:
        if (HitPreview() != -1 && (g_mouse.m_dx != 0 || g_mouse.m_dy != 0))
        {
            if (m_menuCursor + m_menuScroll == 2)
            {
                m_subScroll = m_menuScroll;
                m_subCursor = m_menuCursor;
                m_subCols = m_menuCols;
                m_subX = m_menuX;
                m_subMode = m_menuMode;
                m_menuCursor = 0;
                m_menuScroll = 0;
                m_menuX += 0x27 + m_menuCols * 0x14;
                m_menuMode = 0xB;
                m_menuHover = -1;
                m_subY = m_menuY;
                m_subRows = m_menuRows;
                m_menuY += m_subCursor * 0x14;
                m_menuCols = 5;
                m_menuRows = PageRows(0xB);
                if (6 < m_menuRows)
                    m_menuRows = 6;
                m_subOpen = 1;
                ClampMenus();
                return;
            }
        }
        break;
    }
}

// ---------------------------------------------------------------------
// Choosing an entry

// The notices of the entries that cannot be used (Message code 4).
static const char* const NOTICE_DEMO_USE = "\xb5\xa5\xb8\xf0\xc6\xc7\xbf\xa1\xbc\xad\xb4\xc2 \xbb\xe7\xbf\xeb\xc7\xd2 \xbc\xf6 \xbe\xf8\xc0\xbd";     // 데모판에서는 사용할 수 없음 (cannot be used in the demo)
static const char* const NOTICE_DEMO_FLEE = "\xb5\xa5\xb8\xf0\xc6\xc7\xbf\xa1\xbc\xad\xb4\xc2 \xb5\xb5\xc1\xd6\xc7\xd2 \xbc\xf6 \xbe\xf8\xc0\xbd";     // 데모판에서는 도주할 수 없음 (cannot flee in the demo)
static const char* const NOTICE_NO_MP = "\xb8\xb6\xb9\xfd\xc6\xf7\xc0\xce\xc6\xae \xba\xce\xc1\xb7";     // 마법포인트 부족 (not enough magic points)
static const char* const NOTICE_NO_MAGIC = "\xbb\xe7\xbf\xeb\xc7\xd2 \xb8\xb6\xb9\xfd\xc0\xcc \xbe\xf8\xc0\xbd";     // 사용할 마법이 없음 (no magic to use)
static const char* const NOTICE_NO_BP = "\xb1\xe2\xbc\xfa\xc6\xf7\xc0\xce\xc6\xae \xba\xce\xc1\xb7";     // 기술포인트 부족 (not enough skill points)

// trial 0044B370: the entry under the cursor was chosen (a key or a click).
// What each entry of the main menu does is looked up by the entry's number
// (the number of the page at that place in the page list, which is the same).
void CArcturusFrame::ConfirmMenu()
{
    int mode = m_menuMode;

    // A tab button: show the page of that tab.
    if ((mode == 3 || (6 < mode && mode < 10)) && m_hoverTab != -1)
    {
        switch (m_hoverTab)
        {
        case 100:
            m_menuMode = 3;
            m_tab = 0;
            break;
        case 0x65:
            m_menuMode = 7;
            m_tab = 1;
            break;
        case 0x66:
            m_menuMode = 8;
            m_tab = 2;
            break;
        case 0x67:
            m_menuMode = 9;
            m_tab = 3;
            break;
        }
        m_menuCursor = 0;
        m_menuTick = 0;
        m_menuHover = -1;
        m_menuScroll = 0;
        m_menuCols = 5;
        m_menuRows = PageRows(m_menuMode);
        if (m_menuRows >= 7)
            m_menuRows = 6;
        return;
    }

    int edge = g_mouse.GetLeftEdge();
    switch (mode)
    {
    case 1:
    case 0xD:
        if (m_menuScroll + m_menuCursor != 2)
            edge = g_keyPad->GetButton(BUTTON_RIGHT);
        break;
    case 6:
    case 0xC:
        edge = g_keyPad->GetButton(BUTTON_RIGHT);
        break;
    case 10:
    case 0xE:
        if (m_menuScroll + m_menuCursor != 2)
            edge = g_keyPad->GetButton(BUTTON_RIGHT);
        break;
    default:
        edge = g_keyPad->GetButton(BUTTON_RIGHT);
        break;
    }
    if (edge == KEY_PRESSED)
        return;

    int cursor = m_menuCursor;
    int scroll = m_menuScroll;
    int item = cursor + scroll;
    std::list<CMenuPage*>::iterator at = g_menuPages.begin();
    for (int n = item; n > 0; n--)
        ++at;

    switch (mode)
    {
    case 1:
    case 0xD:
        switch ((*at)->m_id)
        {
        case 0:
            m_menuMode = 2;
            BuildTargets(0);
            return;
        case 1:
            m_menuMode = 0;
            m_target = NULL;
            m_menuActor->Message(NULL, 0x2726, 0, 0, 0);
            return;
        case 2:
            m_subMode = mode;
            switch (m_tab)
            {
            case 0:
                m_menuMode = 3;
                break;
            case 1:
                m_menuMode = 7;
                break;
            case 2:
                m_menuMode = 8;
                break;
            case 3:
                m_menuMode = 9;
                break;
            }
            m_subCols = m_menuCols;
            m_subX = m_menuX;
            m_subCursor = cursor;
            m_subScroll = scroll;
            m_menuX += 0x27 + m_menuCols * 0x14;
            m_subY = m_menuY;
            m_menuCursor = 0;
            m_menuTick = 0;
            m_menuHover = -1;
            m_menuScroll = 0;
            m_subRows = m_menuRows;
            m_menuY += m_subCursor * 0x14;
            m_menuCols = 5;
            m_menuRows = PageRows(m_menuMode);
            if (6 < m_menuRows)
                m_menuRows = 6;
            m_subOpen = 1;
            ClampMenus();
            return;
        case 3:
        case 5:
            Message(NULL, 4, (int)NOTICE_DEMO_USE, 0, 0);
            return;
        case 4:
            m_menuMode = 0xF;
            m_pickDepth = 1;
            return;
        case 6:
            Message(NULL, 4, (int)NOTICE_DEMO_FLEE, 0, 0);
            return;
        }
        break;
    default:
        ErrorBox("This Mode is not Menu Mode");
        break;
    case 3:
        if (ItemUsable(PageNumber(mode), item) == 0)
        {
            Message(NULL, 4, (int)NOTICE_NO_MP, 0, 0);
            return;
        }
        if (m_menuCursor + m_menuScroll == 3)
        {
            m_menuMode = 0x13;
            m_pickDepth = 1;
            return;
        }
        m_menuMode = 4;
        BuildTargets(0);
        return;
    case 5:
        break;
    case 6:
    case 0xC:
        switch (item)
        {
        case 0:
            m_menuMode = 2;
            BuildTargets(0);
            return;
        case 1:
            m_menuMode = 0;
            m_target = NULL;
            m_menuActor->Message(NULL, 0x2726, 0, 0, 0);
            return;
        case 3:
        case 5:
            Message(NULL, 4, (int)NOTICE_DEMO_USE, 0, 0);
            return;
        case 4:
            m_menuMode = 0xF;
            m_pickDepth = 1;
            return;
        case 6:
            Message(NULL, 4, (int)NOTICE_DEMO_FLEE, 0, 0);
            return;
        }
        break;
    case 7:
        if (ItemUsable(PageNumber(mode), item) == 0)
        {
            Message(NULL, 4, (int)NOTICE_NO_MP, 0, 0);
            return;
        }
        if (m_menuCursor + m_menuScroll == 1)
        {
            m_menuMode = 0x11;
            m_pickDepth = 1;
            BuildTargets(1);
            return;
        }
        if (m_menuCursor + m_menuScroll == 2)
        {
            m_menuMode = 0x14;
            BuildTargets(0);
            return;
        }
        m_menuMode = 0x10;
        BuildTargets(1);
        return;
    case 8:
    case 9:
        Message(NULL, 4, (int)NOTICE_NO_MAGIC, 0, 0);
        return;
    case 10:
    case 0xE:
        switch (item)
        {
        case 0:
            m_menuMode = 2;
            BuildTargets(0);
            return;
        case 1:
            m_menuMode = 0;
            m_target = NULL;
            m_menuActor->Message(NULL, 0x2726, 0, 0, 0);
            return;
        case 2:
            m_subMode = mode;
            m_subX = m_menuX;
            m_subCols = m_menuCols;
            m_subCursor = cursor;
            m_subScroll = scroll;
            m_menuX += 0x27 + m_menuCols * 0x14;
            m_menuMode = 0xB;
            m_menuCursor = 0;
            m_menuTick = 0;
            m_menuHover = -1;
            m_menuScroll = 0;
            m_subY = m_menuY;
            m_subRows = m_menuRows;
            m_menuY += m_subCursor * 0x14;
            m_menuCols = 5;
            m_menuRows = PageRows(0xB);
            if (6 < m_menuRows)
                m_menuRows = 6;
            m_subOpen = 1;
            ClampMenus();
            return;
        case 3:
        case 5:
            Message(NULL, 4, (int)NOTICE_DEMO_USE, 0, 0);
            return;
        case 4:
            m_menuMode = 0xF;
            m_pickDepth = 1;
            return;
        case 6:
            Message(NULL, 4, (int)NOTICE_DEMO_FLEE, 0, 0);
            return;
        }
        break;
    case 0xB:
        if (item == 0)
        {
            if (ItemUsable(PageNumber(mode), 0) == 0)
            {
                Message(NULL, 4, (int)NOTICE_NO_BP, 0, 0);
                return;
            }
            m_menuMode = 0x12;
            BuildTargets(0);
            return;
        }
        break;
    }
}

// trial 0044BFA0: one frame of the command menu: the mouse and keys move the
// cursor, scroll, drag the window by its title bar, open and close the
// second window, and choose. The camera stays on the menu's actor.
void CArcturusFrame::RunBattleMenu()
{
    switch (m_menuMode)
    {
    case 1:
    case 10:
    case 0xD:
    case 0xE:
        if (1 < m_menuCursor && m_menuCursor < 4)
            m_previewOpen = 1;
        break;
    default:
        m_previewOpen = 0;
        break;
    case 6:
    case 0xC:
        break;
    }

    // Backing out of the second window: the left key, or the right
    // button over it.
    if (m_subOpen != 0)
    {
        int over = HitSub();
        if (g_keyPad->GetButton(BUTTON_LEFT) == KEY_PRESSED || (over != -1 && g_mouse.GetLeftEdge() == KEY_PRESSED))
        {
            PlayWave("\xc4\xb5\xbd\xbd.wav");      // 캔슬.wav (cancel)
            m_menuMode = m_subMode;
            m_menuCursor = m_subCursor;
            m_menuScroll = m_subScroll;
            m_menuX = m_subX;
            m_menuY = m_subY;
            m_menuCols = m_subCols;
            m_menuRows = m_subRows;
            m_subOpen = 0;
            return;
        }
    }

    int hit = HitMenu();
    m_hoverTab = -1;
    if ((m_menuHover != -0x62 && m_menuHover != -0x61) || g_mouse.GetLeftEdge() == KEY_RELEASED)
        m_menuHover = -1;

    if (m_menuHover == -0x62)
    {
        // The thumb is dragged.
        int rows = m_menuRows;
        int dy = g_mouse.m_y - m_menuY;
        int track = rows * 20 - 20;
        m_menuScroll = ((PageRows(m_menuMode) - rows) * dy) / track;
        if (dy < 0)
            m_menuScroll = 0;
        if (track < dy)
            m_menuScroll = PageRows(m_menuMode) - m_menuRows;
    }
    else if (m_menuHover == -0x61)
    {
        // The title bar is dragged: every window moves.
        if (g_mouse.m_dx != 0 || g_mouse.m_dy != 0)
        {
            int dx = (g_mouse.m_x - m_dragDX) - m_menuX;
            int dy = (g_mouse.m_y - m_dragDY) - m_menuY;
            m_menuX += dx;
            m_menuY += dy;
            m_subX += dx;
            m_subY += dy;
            m_previewX += dx;
            m_previewY += dy;
            ClampMenus();
        }
    }
    else
    {
        if (hit == -100 || hit == -99)
            m_menuHover = hit;
        else if (hit == -0x62 || hit == -0x61)
        {
            if (g_mouse.GetLeftEdge() == KEY_PRESSED)
            {
                m_menuHover = hit;
                m_dragDX = g_mouse.m_x - m_menuX;
                m_dragDY = g_mouse.m_y - m_menuY;
            }
        }
        else if (hit < 100 || 0x67 < hit)
        {
            if (hit != -1 && (g_mouse.m_dx != 0 || g_mouse.m_dy != 0))
            {
                int count = PageRows(m_menuMode);
                if (count < m_menuRows && count <= hit)
                    m_menuCursor = count - 1;
                else
                    m_menuCursor = hit;
            }
        }
        else
            m_hoverTab = hit;

        if (g_keyPad->GetButton(BUTTON_UP) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_DOWN) == KEY_PRESSED
            || g_mouse.GetLeftEdge() == KEY_PRESSED)
            g_menuRepeat = 0;

        // The right key picks the next tab.
        if (g_keyPad->GetButton(BUTTON_RIGHT) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_RIGHT) == KEY_DOUBLE)
        {
            m_hoverTab = m_tab + 0x65;
            if (0x67 < m_tab + 0x65)
                m_hoverTab = 100;
        }

        // Up and down move the cursor; held, they repeat after 18 frames.
        int up = g_keyPad->GetButton(BUTTON_UP);
        if (up == KEY_PRESSED || up == KEY_DOUBLE || up == KEY_HELD)
        {
            g_menuRepeat++;
            if (g_keyPad->GetButton(BUTTON_UP) != KEY_HELD || (g_menuRepeat % 5 == 0 && 0x11 < g_menuRepeat))
            {
                int old = m_menuCursor;
                m_menuCursor = old - 1;
                if (old - 1 < 0)
                {
                    int s = m_menuScroll;
                    m_menuCursor = 0;
                    m_menuScroll = s - 1;
                    if (s - 1 < 0)
                    {
                        int rows = m_menuRows;
                        m_menuScroll = PageRows(m_menuMode) - rows;
                        m_menuCursor = rows - 1;
                    }
                }
            }
        }
        int down = g_keyPad->GetButton(BUTTON_DOWN);
        if (down == KEY_PRESSED || down == KEY_DOUBLE || down == KEY_HELD)
        {
            g_menuRepeat++;
            if (g_keyPad->GetButton(BUTTON_DOWN) != KEY_HELD || (g_menuRepeat % 5 == 0 && 0x11 < g_menuRepeat))
            {
                int old = m_menuCursor;
                m_menuCursor = old + 1;
                if (m_menuRows - 1 < old + 1)
                {
                    m_menuCursor = m_menuRows - 1;
                    m_menuScroll++;
                    if (PageRows(m_menuMode) - m_menuRows < m_menuScroll)
                    {
                        m_menuScroll = 0;
                        m_menuCursor = 0;
                    }
                }
            }
        }

        // The hot key of an entry picks it (when the key has gone up since).
        bool hotKey = false;
        if (PageHasKeys(m_menuMode) != 0)
        {
            if (m_menuTick == 0)
                g_menuRepeat = 0;
            int n = PageRows(m_menuMode);
            for (int i = 0; i < n; i++)
            {
                if (!IsKeyDown((int)PageKey(m_menuMode, i)))
                    g_menuKeyReleased[i] = 1;
                else if (g_menuKeyReleased[i] == 1)
                {
                    g_menuKeyReleased[i] = 0;
                    m_menuScroll = 0;
                    m_menuCursor = i;
                    hotKey = true;
                }
            }
        }

        if (g_keyPad->GetButton(BUTTON_RIGHT) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
            || g_keyPad->GetButton(BUTTON_RIGHT) == KEY_DOUBLE || hotKey
            || (hit != -1 && g_mouse.GetLeftEdge() == KEY_PRESSED))
        {
            if (m_menuHover == -1 || hit == -1)
            {
                PlayWave("\xb8\xb6\xbf\xec\xbd\xba\xc5\xac\xb8\xaf.wav");      // 마우스클릭.wav (mouse click)
                ConfirmMenu();
            }
            else if (m_menuRows <= PageRows(m_menuMode))
            {
                // The arrows of the scroll bar.
                if (m_menuHover == -100)
                {
                    m_menuScroll--;
                    if (m_menuScroll < 0)
                    {
                        m_menuScroll = 0;
                        m_menuCursor = 0;
                    }
                }
                else if (m_menuHover == -99)
                {
                    m_menuScroll++;
                    int rows = m_menuRows;
                    if (PageRows(m_menuMode) - rows < m_menuScroll)
                    {
                        m_menuScroll = PageRows(m_menuMode) - rows;
                        m_menuCursor = rows - 1;
                    }
                }
            }
        }
        else
            ClickMenu();
    }

    CArcturusActor* menuActor = (CArcturusActor*)m_menuActor;
    ((CArcturusView*)m_view)->UpdateBattleAt(menuActor->m_pos.x, menuActor->m_pos.y, menuActor->m_pos.z, 250.0f);
    m_menuTick++;
}

// build fix: the trial's battle menu ints, static members of CArcturusFrame in this build
// (the Beta frame holds its banner and caption members where they sat; see
// ArcturusFrame.h). They go with the trial menu code above.
int CArcturusFrame::m_menuHover;
int CArcturusFrame::m_subMode;
int CArcturusFrame::m_subCursor;
int CArcturusFrame::m_subScroll;
int CArcturusFrame::m_menuScroll;
int CArcturusFrame::m_subX;
int CArcturusFrame::m_subY;
int CArcturusFrame::m_subCols;
int CArcturusFrame::m_subRows;
int CArcturusFrame::m_previewX;
int CArcturusFrame::m_previewY;
int CArcturusFrame::m_previewCols;
int CArcturusFrame::m_previewRows;
int CArcturusFrame::m_dragDX;
int CArcturusFrame::m_dragDY;
int CArcturusFrame::m_subOpen;
int CArcturusFrame::m_previewOpen;
int CArcturusFrame::m_hoverTab;
int CArcturusFrame::m_tab;
int CArcturusFrame::m_menuTick;
int CArcturusFrame::m_menuCursor;
int CArcturusFrame::m_menuX;
int CArcturusFrame::m_menuY;
int CArcturusFrame::m_menuCols;
int CArcturusFrame::m_menuRows;
