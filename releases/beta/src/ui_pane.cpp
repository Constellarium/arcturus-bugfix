// ui_pane.cpp - the pages of the menu's tabs (0x45ADF0-0x45D8E0, Korean Beta).
//
// Written from the Beta bytes. The item and equipment pages list the items of
// g_itemList (CItemList::Build) in two columns with a scroll bar; the status page draws
// the member's numbers; the other pages are empty in the Beta.

#include "Common.h"
#include "UI.h"
#include "GameData.h"
#include "Input.h"
#include "RC.h"
#include "SprMgr.h"
#include <math.h>

// ---- the item page ----

// 0045ADF0: the scroll bar, and the six radio buttons of the kinds of item: recovery,
// attack, valuables, catalysts, others and all. The first one is on.
UIItemPane::UIItemPane()
{
    m_scroll = new UIScrollBar;
    m_scroll->SetBounds(0x26A, 0x8A, 0xC);
    AddChild(m_scroll);
    const char* labels[6] = {
        "\xc8\xb8\xba\xb9",                         // "회복" recovery
        "\xb0\xf8\xb0\xdd",                         // "공격" attack
        "\xb1\xcd\xc1\xdf\xc7\xb0",                 // "귀중품" valuables
        "\xc3\xcb\xb8\xc5",                         // "촉매" catalysts
        "\xb1\xe2\xc5\xb8",                         // "기타" others
        "\xb8\xf0\xb5\xce\xba\xb8\xb1\xe2",         // "모두보기" show all
    };
    for (int i = 0; i < 6; i++)
    {
        UIRadioBtn* button = new UIRadioBtn;
        button->Setup(i * 0x45 + 0xAD, 0x18C, labels[i], i);
        AddChild(button);
        if (i == 0)
            button->m_state = 1;
    }
    m_filter = 0;
}

// 0045B140: list the items of the kind picked, from the top.
void UIItemPane::Refresh()
{
    g_itemList.Build(m_filter);
    m_top = 0;
    m_scroll->m_count = g_itemList.m_count / 2;
}

// 0045B170 (the trial's item tab of UITab::DrawBack, trial 00469790, on the page): the
// sheet, then the list in two columns: the name (red under the mouse, or the entry the
// pop-up is open for), the number and the picture; then the children.
void UIItemPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\item_desk.bmp");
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
    int n = 0;
    char count[0x18];
    char file[80];
    for (int y = 0x77; y < 0x17B; y += 0xD, n++)
    {
        if (n + m_top * 2 >= g_itemList.m_count)
            continue;
        if (n % 2 == 0)
        {
            if (n + m_top * 2 == hit)
                rc->DrawText(0xCE, y, (std::string("&r") + g_itemList.m_names[n + m_top * 2]).c_str(), 0);
            else
                rc->DrawTextInverse(0xCE, y, g_itemList.m_names[n + m_top * 2].c_str(), 0);
            _itoa(g_itemList.m_qty[n + m_top * 2], count, 10);
            rc->DrawTextInverse(0x154, y, count, 0);
            sprintf(file, "Item\\%s", g_items[g_itemList.m_index[n + m_top * 2]].m_picture);
            DrawBitmap(rc, 0xAA, y - 2, file);
        }
        else
        {
            if (n + m_top * 2 == hit)
                rc->DrawText(0x1A0, y - 0xD, (std::string("&r") + g_itemList.m_names[n + m_top * 2]).c_str(), 0);
            else
                rc->DrawTextInverse(0x1A0, y - 0xD, g_itemList.m_names[n + m_top * 2].c_str(), 0);
            _itoa(g_itemList.m_qty[n + m_top * 2], count, 10);
            rc->DrawTextInverse(0x226, y - 0xD, count, 0);
            sprintf(file, "Item\\%s", g_items[g_itemList.m_index[n + m_top * 2]].m_picture);
            DrawBitmap(rc, 0x17C, y - 0xF, file);
        }
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawBack(rc);
}

// 0045B5E0, written from the Beta bytes: "<name>'s status" right-aligned at 350, the six
// status icons (system/tabicon.spr 1-6; sic: the flags are shifted left, so only the
// first bit is ever tested), the B.P. and H.P. figures with their bars, the three
// magic points; then the children.
void UIItemPane::DrawSprites(CRC* rc)
{
    char text[80];
    RECT bar;
    int x, i, flags;

    flags = g_curChar->m_xA8;
    sprintf(text, "%s\xc0\xc7 \xbb\xf3\xc5\xc2", g_curChar->m_title);   // "%s의 상태"
    rc->DrawTextInverse(0x15E - strlen(text) * 9, 0x35, text, 0);
    for (i = 0, x = 0xA8; x < 0x15C; x += 0x1E, flags <<= 1, i++) {
        if (flags & 1)
            rc->DrawSpriteIndex(x, 0x49, g_sprMgr.GetSprite(std::string("system/tabicon.spr")), i + 1, 0xFFFFFFFF);
    }

    DrawSmallText(rc, 0x168, 0x41, "Barrier Point", 0);
    sprintf(text, "%d/%d", g_curChar->m_bp, g_curChar->m_maxBp);
    DrawSmallTextRight(rc, 0x1F4, 0x41, text, 0);
    rc->DrawSpriteIndex(0x168, 0x42, g_sprMgr.GetSprite(std::string("system/status.spr")), 0, 0xFFFFFFFF);
    bar.top = 0x43;
    bar.bottom = 0x45;
    bar.left = (int)(503.0f - (float)(g_curChar->m_maxBp - g_curChar->m_bp) / g_curChar->m_maxBp * 142.0f);
    bar.right = 0x1F7;
    rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);

    DrawSmallText(rc, 0x168, 0x5B, "Hit Point", 0);
    sprintf(text, "%d/%d", g_curChar->m_hp, g_curChar->m_maxHp);
    DrawSmallTextRight(rc, 0x1F4, 0x5B, text, 0);
    rc->DrawSpriteIndex(0x168, 0x5C, g_sprMgr.GetSprite(std::string("system/status.spr")), 1, 0xFFFFFFFF);
    bar.top = 0x5D;
    bar.bottom = 0x5F;
    bar.left = (int)(503.0f - (float)(g_curChar->m_maxHp - g_curChar->m_hp) / g_curChar->m_maxHp * 142.0f);
    bar.right = 0x1F7;
    rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);

    DrawSmallText(rc, 0x201, 0x41, "I.S.P.", 0);
    sprintf(text, "%d/%d", g_curChar->m_mp[0][0], g_curChar->m_mp[0][1]);
    DrawSmallTextRight(rc, 0x24E, 0x41, text, 0);
    DrawSmallText(rc, 0x1FE, 0x51, "E.S.P.", 0);
    sprintf(text, "%d/%d", g_curChar->m_mp[1][0], g_curChar->m_mp[1][1]);
    DrawSmallTextRight(rc, 0x24E, 0x51, text, 0);
    DrawSmallText(rc, 0x1FE, 0x61, "P.S.P.", 0);
    sprintf(text, "%d/%d", g_curChar->m_mp[2][0], g_curChar->m_mp[2][1]);
    DrawSmallTextRight(rc, 0x24E, 0x61, text, 0);

    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawSprites(rc);
}

// 0045B950: the press goes to the children (the scroll bar and the radio buttons).
void UIItemPane::OnLeftDown()
{
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnLeftDown();
}

// 0045B980: the scroll bar (code 0) moved the list; a radio button (code 1) picked the
// kind of item: list those from the top and tell the children (code 2) to drop their state.
void UIItemPane::Notify(UIObject* sender, int code, int a, int b)
{
    switch (code)
    {
    case 0:
        m_top = a;
        if (a >= g_itemList.m_count)
            m_top = g_itemList.m_count - 1;
        if (m_top < 0)
            m_top = 0;
        break;
    case 1:
        m_filter = a;
        g_itemList.Build(a);
        m_top = 0;
        m_scroll->m_count = g_itemList.m_count / 2;
        for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
            (*it)->Notify(this, 2, 0, 0);
        break;
    }
}

// 0045BA10 (the trial's UITab::ItemAt, trial 00469720, on the page): the list entry under the mouse (two columns of rows 26 pixels high), or -1.
int UIItemPane::ItemAt()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (mx >= 0xAA && mx <= 0x244 && my >= 0x68 && my <= 0x16C)
    {
        int index;
        if (mx > 0x17C)                 // the right column
            index = ((my - 0x70) / 0x1A + m_top) * 2 + 1;
        else
            index = ((my - 0x70) / 0x1A + m_top) * 2;
        if (index < g_itemList.m_count)
            return index;
    }
    return -1;
}

// ---- the equipment page ----

// 0045BA80
UIEquipPane::UIEquipPane()
{
    m_scroll = new UIScrollBar;
    m_scroll->SetBounds(0x26A, 0x8A, 0xC);
    AddChild(m_scroll);
}

// 0045BB10: no slot picked; list the equipment (kind 6), from the top.
void UIEquipPane::Refresh()
{
    m_slot = -1;
    g_itemList.Build(6);
    m_top = 0;
    m_scroll->m_count = g_itemList.m_count / 2;
}

// 0045BB40 (the trial's equipment case of UITab::DrawBack, trial 00469790, on the page): the
// member's sheet, the eight items it wears in two columns (the picture, the name, and the
// "ok" mark on those of the kind of the entry picked in the list), then the list of the
// party's equipment like the item page's, and the children.
void UIEquipPane::DrawBack(CRC* rc)
{
    int equip[8] = {
        g_curChar->m_equip[3], g_curChar->m_equip[0], g_curChar->m_equip[1], g_curChar->m_equip[4],
        g_curChar->m_equip[5], g_curChar->m_equip[2], g_curChar->m_equip[6], g_curChar->m_equip[7],
    };
    char file[80];
    sprintf(file, "UserInterface\\%s_eq.bmp", g_curChar->m_name);
    DrawBitmap(rc, 0x9A, 0x26, file);
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab2-5.bmp");
    int x = 0x104;
    int* p = equip;
    for (int tx = 0xAC; tx < 0x236; tx += 0xC5, x += 0x52)
    {
        for (int y = 0x31; y < 0xA1; y += 0x1C, p++)
        {
            sprintf(file, "Item\\%s", g_items[*p].m_picture);
            DrawBitmap(rc, x, y, file);
            rc->DrawTextInverse(tx, y + 2, g_items[*p].m_name, 0);
            if (m_slot != -1 && g_items[*p].m_kind == g_items[g_itemList.m_index[m_slot]].m_kind)
                rc->DrawSpriteIndex(x, y, g_sprMgr.GetSprite(std::string("system\\ok_shop.spr")), 0, 0xFFFFFFFF);
        }
    }
    int hit;
    if (g_desktop->m_popup != 0)
    {
        if (g_desktop->m_popupOwner == this)
            hit = m_slot;
        else
            hit = -1;
    }
    else
        hit = HitSlot();
    int n = 0;
    char count[0x18];
    for (int y = 0xA9; y < 0x1AD; y += 0xD, n++)
    {
        if (n + m_top * 2 >= g_itemList.m_count)
            continue;
        if (n % 2 == 0)
        {
            if (n + m_top * 2 == hit)
                rc->DrawText(0xCE, y, (std::string("&r") + g_itemList.m_names[n + m_top * 2]).c_str(), 0);
            else
                rc->DrawTextInverse(0xCE, y, g_itemList.m_names[n + m_top * 2].c_str(), 0);
            _itoa(g_itemList.m_qty[n + m_top * 2], count, 10);
            rc->DrawTextInverse(0x154, y, count, 0);
            sprintf(file, "Item\\%s", g_items[g_itemList.m_index[n + m_top * 2]].m_picture);
            DrawBitmap(rc, 0xAA, y - 2, file);
        }
        else
        {
            if (n + m_top * 2 == hit)
                rc->DrawText(0x1A0, y - 0xD, (std::string("&r") + g_itemList.m_names[n + m_top * 2]).c_str(), 0);
            else
                rc->DrawTextInverse(0x1A0, y - 0xD, g_itemList.m_names[n + m_top * 2].c_str(), 0);
            _itoa(g_itemList.m_qty[n + m_top * 2], count, 10);
            rc->DrawTextInverse(0x226, y - 0xD, count, 0);
            sprintf(file, "Item\\%s", g_items[g_itemList.m_index[n + m_top * 2]].m_picture);
            DrawBitmap(rc, 0x17C, y - 0xF, file);
        }
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawBack(rc);
}

// 0045C180: the member's max B.P. and five numbers with what it wears now, and with the
// entry picked in the list worn instead of the item of the same kind; the new number goes
// with a mark ('.' lower, '!' higher). Then the children (sic: their DrawBack, slot 1).
void UIEquipPane::DrawSprites(CRC* rc)
{
    int equip[8] = {
        g_curChar->m_equip[0], g_curChar->m_equip[1], g_curChar->m_equip[2], g_curChar->m_equip[3],
        g_curChar->m_equip[4], g_curChar->m_equip[5], g_curChar->m_equip[6], g_curChar->m_equip[7],
    };
    const char* names[6] = { "BP", "ATK", "DEF", "MAG", "SPD", "CRI" };
    int base[6] = {
        g_curChar->m_maxBp, g_curChar->m_x60[0], g_curChar->m_x60[1], g_curChar->m_x60[2],
        g_curChar->m_x60[3], g_curChar->m_x60[4],
    };
    int after[6];
    int now[6];
    memset(after, 0, sizeof(after));
    memset(now, 0, sizeof(now));
    int i, j;
    for (i = 0; i < 6; i++)
    {
        now[i] = base[i];
        for (j = 0; j < 8; j++)
            now[i] += g_items[equip[j]].m_bonus[i];
    }
    for (i = 0; i < 6; i++)
    {
        after[i] = base[i];
        for (j = 0; j < 8; j++)
        {
            if (m_slot != -1 && g_items[equip[j]].m_kind == g_items[g_itemList.m_index[m_slot]].m_kind)
                after[i] += g_items[g_itemList.m_index[m_slot]].m_bonus[i];
            else
                after[i] += g_items[equip[j]].m_bonus[i];
        }
    }
    i = 0;
    for (int y = 0x42; y < 0xA8; y += 0x11, i++)
    {
        DrawSmallText(rc, 0x1EB, y, names[i], 0);
        DrawNumberRight(rc, 0x225, y, now[i], 1);
        DrawNumberRight(rc, 0x24F, y, after[i], 0);
        if (after[i] < now[i])
            DrawSysText(rc, 0x22A, y, ".", 0);
        else if (after[i] > now[i])
            DrawSysText(rc, 0x22A, y, "!", 0);
    }
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->DrawBack(rc);
}

// 0045C3E0: the list entry under the mouse on the equipment page (its list starts lower
// than the item page's), or -1.
int UIEquipPane::HitSlot()
{
    int mx = g_mouse.m_x;
    int my = g_mouse.m_y;
    if (mx >= 0xAA && mx <= 0x244 && my >= 0x9A && my <= 0x19E)
    {
        int index;
        if (mx > 0x17C)                 // the right column
            index = ((my - 0xA2) / 0x1A + m_top) * 2 + 1;
        else
            index = ((my - 0xA2) / 0x1A + m_top) * 2;
        if (index < g_itemList.m_count)
            return index;
    }
    return -1;
}

// 0045C460: the scroll bar (code 0) moved the list.
void UIEquipPane::Notify(UIObject* sender, int code, int a, int b)
{
    if (code == 0)
    {
        m_top = a;
        if (a >= g_itemList.m_count)
            m_top = g_itemList.m_count - 1;
        if (m_top < 0)
            m_top = 0;
    }
}

// 0045C490: pick the slot under the mouse; the press goes on to the children.
void UIEquipPane::OnLeftDown()
{
    m_slot = HitSlot();
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnLeftDown();
}

// 0045C4C0 (also UIItemPane::OnHover: one body): the mouse goes to the children.
void UIEquipPane::OnHover()
{
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnHover();
}

void UIItemPane::OnHover()
{
    for (std::list<UIObject*>::iterator it = m_children.begin(); it != m_children.end(); it++)
        (*it)->OnHover();
}

// ---- the status page ----

// 0045C8F0 and 0045C980 (the trial's 0046AC40 and 0046ACD0): the highest of the five stats
// (+0x74 on) or of the five numbers before them (+0x60 on) in the party, the scale of the
// status page's bars. Names inferred.
float PartyMaxStat()
{
    int best = 0;
    for (int i = 0; i < g_gameData.m_partySize; i++)
    {
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[5] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[5];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[6] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[6];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[7] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[7];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[8] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[8];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[9] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[9];
    }
    return (float)best;
}

float PartyMaxNumber()
{
    int best = 0;
    for (int i = 0; i < g_gameData.m_partySize; i++)
    {
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[0] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[0];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[1] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[1];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[2] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[2];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[3] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[3];
        if (g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[4] > best)
            best = g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_x60[4];
    }
    return (float)best;
}

// 0045C4F0
UIStatusPane::UIStatusPane()
{
}

// 0045C520 (the trial's status case of UITab::DrawBack, trial 00469790, on the page): the
// member's sheet (named after it), the tab's sheet, the pictures of the eight items it wears
// in two columns and their names beside them.
void UIStatusPane::DrawBack(CRC* rc)
{
    char file[80];
    sprintf(file, "UserInterface\\%s_desk.bmp", g_curChar->m_name);
    DrawBitmap(rc, 0x9A, 0x26, file);
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab3-5.bmp");
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[3]].m_picture);
    DrawBitmap(rc, 0xF8, 0x13A, file);
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[0]].m_picture);
    DrawBitmap(rc, 0xF8, 0x156, file);
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[1]].m_picture);
    DrawBitmap(rc, 0xF8, 0x172, file);
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[4]].m_picture);
    DrawBitmap(rc, 0xF8, 0x18E, file);
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[5]].m_picture);
    DrawBitmap(rc, 0x14A, 0x13A, file);
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[2]].m_picture);
    DrawBitmap(rc, 0x14A, 0x156, file);
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[6]].m_picture);
    DrawBitmap(rc, 0x14A, 0x172, file);
    sprintf(file, "Item\\%s", g_items[g_curChar->m_equip[7]].m_picture);
    DrawBitmap(rc, 0x14A, 0x18E, file);
    rc->DrawTextInverse(0xA0, 0x13C, g_items[g_curChar->m_equip[3]].m_name, 0);
    rc->DrawTextInverse(0xA0, 0x158, g_items[g_curChar->m_equip[0]].m_name, 0);
    rc->DrawTextInverse(0xA0, 0x174, g_items[g_curChar->m_equip[1]].m_name, 0);
    rc->DrawTextInverse(0xA0, 0x190, g_items[g_curChar->m_equip[4]].m_name, 0);
    rc->DrawTextInverse(0x165, 0x13C, g_items[g_curChar->m_equip[5]].m_name, 0);
    rc->DrawTextInverse(0x165, 0x158, g_items[g_curChar->m_equip[2]].m_name, 0);
    rc->DrawTextInverse(0x165, 0x174, g_items[g_curChar->m_equip[6]].m_name, 0);
    rc->DrawTextInverse(0x165, 0x190, g_items[g_curChar->m_equip[7]].m_name, 0);
}

// The centre and radius of the status page's radar charts (Beta .rdata 00489254, 00489258,
// 0048925C: read from memory, so variables, not literals). Names as the later game's.
static const float kStatusCx = 297.0f;
static const float kStatusCy = 253.0f;
static const float kStatusRadius = 44.0f;

// 0045CA10, written from the Beta bytes (the later game's UIStatusPane::DrawSprites as the
// guide for its structure): level, experience (out of 99999), the B.P. and H.P. figures
// with their bars, the three magic points with their gauges (system/battle.act action 5,
// the frame by how much is spent), the ten numbers, and two radar charts of five
// triangles: the five numbers at +0x60 and the five stats at +0x74, scaled by the
// party's highest.
void UIStatusPane::DrawSprites(CRC* rc)
{
    char text[256];
    RECT bar;
    CTlVertex v[3];
    float scale;
    float r[5];
    float r1, r2;
    int k;

    DrawSmallText(rc, 0xA0, 0x6C, "Level", 0);
    DrawNumber(rc, 0xD0, 0x6C, g_curChar->m_x2C, 0);
    DrawSmallText(rc, 0xA0, 0x7E, "Exp", 0);
    sprintf(text, "%d/%d", g_curChar->m_x28, 99999);
    DrawSmallText(rc, 0xD0, 0x7E, text, 0);

    DrawSmallText(rc, 0xA0, 0x90, "Barrier Point", 0);
    sprintf(text, "%d/%d", g_curChar->m_bp, g_curChar->m_maxBp);
    DrawSmallTextRight(rc, 0x140, 0x90, text, 0);
    rc->DrawSpriteIndex(0xBA, 0x96, g_sprMgr.GetSprite(std::string("system/status.spr")), 0, 0xFFFFFFFF);
    bar.top = 0x97;
    bar.bottom = 0x99;
    bar.left = (int)(329.0f - (float)(g_curChar->m_maxBp - g_curChar->m_bp) / g_curChar->m_maxBp * 142.0f);
    bar.right = 0x149;
    rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);

    DrawSmallText(rc, 0xA0, 0xB4, "Hit Point", 0);
    sprintf(text, "%d/%d", g_curChar->m_hp, g_curChar->m_maxHp);
    DrawSmallTextRight(rc, 0x140, 0xB4, text, 0);
    rc->DrawSpriteIndex(0xBA, 0xBA, g_sprMgr.GetSprite(std::string("system/status.spr")), 1, 0xFFFFFFFF);
    bar.top = 0xBB;
    bar.bottom = 0xBD;
    bar.left = (int)(329.0f - (float)(g_curChar->m_maxHp - g_curChar->m_hp) / g_curChar->m_maxHp * 142.0f);
    bar.right = 0x149;
    rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);

    DrawSmallText(rc, 0x154, 0x90, "I.S.P.", 0);
    rc->DrawSpriteIndex(0x178, 0x7A, g_sprMgr.GetSprite(std::string("system/status.spr")), 2, 0xFFFFFFFF);
    sprintf(text, "%d/%d", g_curChar->m_mp[0][0], g_curChar->m_mp[0][1]);
    DrawSmallTextRight(rc, 0x1AE, 0x90, text, 0);
    rc->DrawActFrame(0x185, 0x8B, g_sprMgr.GetAct(std::string("system/battle.act")),
                     g_sprMgr.GetSprite(std::string("system/battle.spr")), 5,
                     (int)((float)(g_curChar->m_mp[0][1] - g_curChar->m_mp[0][0]) / g_curChar->m_mp[0][1] * 22.0f),
                     1.0f, 0, 0xFFFFFFFF);

    DrawSmallText(rc, 0x154, 0xA8, "E.S.P.", 0);
    rc->DrawSpriteIndex(0x178, 0x92, g_sprMgr.GetSprite(std::string("system/status.spr")), 3, 0xFFFFFFFF);
    sprintf(text, "%d/%d", g_curChar->m_mp[1][0], g_curChar->m_mp[1][1]);
    DrawSmallTextRight(rc, 0x1AE, 0xA8, text, 0);
    rc->DrawActFrame(0x185, 0xA3, g_sprMgr.GetAct(std::string("system/battle.act")),
                     g_sprMgr.GetSprite(std::string("system/battle.spr")), 5,
                     (int)((float)(g_curChar->m_mp[1][1] - g_curChar->m_mp[1][0]) / g_curChar->m_mp[1][1] * 22.0f),
                     1.0f, 0, 0xFFFFFFFF);

    DrawSmallText(rc, 0x154, 0xC0, "P.S.P.", 0);
    rc->DrawSpriteIndex(0x178, 0xAA, g_sprMgr.GetSprite(std::string("system/status.spr")), 4, 0xFFFFFFFF);
    sprintf(text, "%d/%d", g_curChar->m_mp[2][0], g_curChar->m_mp[2][1]);
    DrawSmallTextRight(rc, 0x1AE, 0xC0, text, 0);
    rc->DrawActFrame(0x185, 0xBB, g_sprMgr.GetAct(std::string("system/battle.act")),
                     g_sprMgr.GetSprite(std::string("system/battle.spr")), 5,
                     (int)((float)(g_curChar->m_mp[2][1] - g_curChar->m_mp[2][0]) / g_curChar->m_mp[2][1] * 22.0f),
                     1.0f, 0, 0xFFFFFFFF);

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

    v[0].z = 1.0f;
    v[0].rhw = 1.0f;
    v[0].u = 0;
    v[0].v = 0;
    v[1].z = 1.0f;
    v[1].rhw = 1.0f;
    v[1].u = 0;
    v[1].v = 0;
    v[2].z = 1.0f;
    v[2].rhw = 1.0f;
    v[2].u = 0;
    v[2].v = 0;
    v[0].x = kStatusCx;
    v[0].y = kStatusCy;
    scale = __max(PartyMaxStat(), PartyMaxNumber());
    r[0] = g_curChar->m_x60[0] / scale;
    r[1] = g_curChar->m_x60[1] / scale;
    r[2] = g_curChar->m_x60[2] / scale;
    r[3] = g_curChar->m_x60[3] / scale;
    r[4] = g_curChar->m_x60[4] / scale;
    v[0].color = 0xFFD8E0E8;
    v[1].color = 0xFFD8E0E8;
    v[2].color = 0xFFD8E0E8;
    for (k = 0; k < 5; k++) {
        r1 = kStatusRadius * r[k];
        if (k < 4)
            r2 = kStatusRadius * r[k + 1];
        else
            r2 = r[0] * kStatusRadius;
        v[1].x = (float)(cos((k * 72.0f - 90.0f) * 0.017453289f) * r1 + kStatusCx);
        v[1].y = (float)(sin((k * 72.0f - 90.0f) * 0.017453289f) * r1 + kStatusCy);
        v[2].x = (float)(cos(((k + 1) * 72.0f - 90.0f) * 0.017453289f) * r2 + kStatusCx);
        v[2].y = (float)(sin(((k + 1) * 72.0f - 90.0f) * 0.017453289f) * r2 + kStatusCy);
        rc->DrawTriangle(v);
    }
    r[0] = g_curChar->m_x60[5] / scale;
    r[1] = g_curChar->m_x60[6] / scale;
    r[2] = g_curChar->m_x60[7] / scale;
    r[3] = g_curChar->m_x60[8] / scale;
    r[4] = g_curChar->m_x60[9] / scale;
    v[0].color = 0xFFB0B8D8;
    v[1].color = 0xFFB0B8D8;
    v[2].color = 0xFFB0B8D8;
    for (k = 0; k < 5; k++) {
        r1 = kStatusRadius * r[k];
        if (k < 4)
            r2 = kStatusRadius * r[k + 1];
        else
            r2 = r[0] * kStatusRadius;
        v[1].x = (float)(cos((k * 72.0f - 90.0f) * 0.017453289f) * r1 + kStatusCx);
        v[1].y = (float)(sin((k * 72.0f - 90.0f) * 0.017453289f) * r1 + kStatusCy);
        v[2].x = (float)(cos(((k + 1) * 72.0f - 90.0f) * 0.017453289f) * r2 + kStatusCx);
        v[2].y = (float)(sin(((k + 1) * 72.0f - 90.0f) * 0.017453289f) * r2 + kStatusCy);
        rc->DrawTriangle(v);
    }
}

// The status page's help areas (Beta .data 00497EB8, 25 x 0xB0 bytes): the rectangle
// (x, y, width, height) and the two lines OnHover shows at the bottom of the menu.
// Struct and table names are placeholders.
struct UIHelpArea
{
    int  x, y, w, h;                // +0x00
    char text[80];                  // +0x10
    char note[80];                  // +0x60

    // inferred inline
    bool Contains(int px, int py)
    {
        return px > x && px < x + w && py > y && py < y + h;
    }
};

static UIHelpArea s_statusHelp[25] =
{
    { 160, 96, 100, 15, "\xc7\xf6\xc0\xe7\xc0\xc7 \xb7\xb9\xba\xa7", "" },  // "현재의 레벨"
    { 160, 115, 100, 15, "\xc7\xf6\xc0\xe7\xc0\xc7 \xb0\xe6\xc7\xe8\xc4\xa1\xbf\xcd \xb4\xd9\xc0\xbd \xb7\xb9\xba\xa7\xb7\xce \xbf\xc3\xb6\xf3\xb0\xa1\xb1\xe2 \xc0\xa7\xc7\xd8 \xc7\xca\xbf\xe4\xc7\xd1 \xb0\xe6\xc7\xe8\xc4\xa1", "" },  // "현재의 경험치와 다음 레벨로 올라가기 위해 필요한 경험치"
    { 160, 135, 170, 25, "\xc7\xf6\xc0\xe7\xb9\xe8\xb8\xae\xbe\xee\xb7\xae / \xb9\xe8\xb8\xae\xbe\xee\xb7\xae\xc0\xc7 \xc3\xd6\xb4\xeb\xc4\xa1", "" },  // "현재배리어량 / 배리어량의 최대치"
    { 160, 170, 170, 25, "\xc7\xf6\xc0\xe7\xc3\xbc\xb7\xc2\xb7\xae / \xc3\xbc\xb7\xc2\xc0\xc7 \xc3\xd6\xb4\xeb\xc4\xa1", "" },  // "현재체력량 / 체력의 최대치"
    { 340, 125, 100, 20, "\xc1\xf6\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (I.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "" },  // "지적스킬포인트 (I.S.P) 의 현재수치/최대치"
    { 340, 150, 100, 20, "\xb0\xa8\xbc\xba\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (I.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "" },  // "감성적스킬포인트 (I.S.P) 의 현재수치/최대치"
    { 340, 175, 100, 20, "\xc0\xb0\xc3\xbc\xc0\xfb\xbd\xba\xc5\xb3\xc6\xf7\xc0\xce\xc6\xae (I.S.P) \xc0\xc7 \xc7\xf6\xc0\xe7\xbc\xf6\xc4\xa1/\xc3\xd6\xb4\xeb\xc4\xa1", "" },  // "육체적스킬포인트 (I.S.P) 의 현재수치/최대치"
    { 160, 211, 65, 15, "\xbf\xcf\xb7\xc2", "" },  // "완력"
    { 160, 228, 65, 15, "\xb8\xe4\xc1\xfd", "" },  // "멧집"
    { 160, 245, 65, 15, "\xc1\xf6\xb7\xc2", "" },  // "지력"
    { 160, 262, 65, 15, "\xb9\xce\xc3\xb8\xbc\xba", "" },  // "민첩성"
    { 160, 279, 65, 15, "\xbf\xee", "" },  // "운"
    { 325, 211, 65, 12, "\xb0\xf8\xb0\xdd\xb7\xc2", "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xbf\xcf\xb7\xc2\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },  // "공격력" / "기본적인 완력에 장착한 아이템에 의해 가감된 수치"
    { 325, 228, 65, 15, "\xb9\xe6\xbe\xee\xb7\xc2", "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xb8\xcb\xc1\xfd\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },  // "방어력" / "기본적인 맷집에 장착한 아이템에 의해 가감된 수치"
    { 325, 245, 65, 15, "\xb8\xb6\xb7\xc2", "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xc1\xf6\xb7\xc2\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },  // "마력" / "기본적인 지력에 장착한 아이템에 의해 가감된 수치"
    { 325, 262, 65, 15, "\xbd\xba\xc7\xc7\xb5\xe5", "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xb9\xce\xc3\xb8\xbc\xba\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },  // "스피드" / "기본적인 민첩성에 장착한 아이템에 의해 가감된 수치"
    { 325, 279, 65, 15, "\xc5\xa9\xb8\xae\xc6\xbc\xc4\xc3 \xc8\xae\xb7\xfc", "\xb1\xe2\xba\xbb\xc0\xfb\xc0\xce \xbf\xee\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xd1 \xbe\xc6\xc0\xcc\xc5\xdb\xbf\xa1 \xc0\xc7\xc7\xd8 \xb0\xa1\xb0\xa8\xb5\xc8 \xbc\xf6\xc4\xa1" },  // "크리티컬 확률" / "기본적인 운에 장착한 아이템에 의해 가감된 수치"
    { 160, 315, 115, 22, "\xb8\xd3\xb8\xae\xba\xce\xba\xd0\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xcf\xb4\xc2 \xc7\xef\xb8\xe4\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xc1\xd6\xb7\xce \xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },  // "머리부분에 장착하는 헬멧류의 아이템" / "주로 방어력에 영향을 끼친다"
    { 160, 343, 115, 22, "\xbc\xd5\xbf\xa1 \xc0\xe5\xc2\xf8\xc7\xcf\xb4\xc2 \xb9\xab\xb1\xe2\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xc1\xd6\xb7\xce \xb0\xf8\xb0\xdd\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },  // "손에 장착하는 무기류의 아이템" / "주로 공격력에 영향을 끼친다"
    { 160, 371, 115, 22, "\xc0\xd4\xb0\xed \xc0\xd6\xb4\xc2 \xb0\xa9\xbf\xca\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xc1\xd6\xb7\xce \xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },  // "입고 있는 갑옷류의 아이템" / "주로 방어력에 영향을 끼친다"
    { 160, 399, 115, 22, "\xbd\xc5\xb0\xed \xc0\xd6\xb4\xc2 \xbd\xc5\xb9\xdf\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xc1\xd6\xb7\xce \xbd\xba\xc7\xc7\xb5\xe5\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },  // "신고 있는 신발류의 아이템" / "주로 스피드에 영향을 끼친다"
    { 325, 315, 115, 22, "\xb8\xf1\xbf\xa1 \xb0\xc5\xb4\xc2 \xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9" },  // "목에 거는 악세사리류의 아이템" / "다양한 효과가 있다"
    { 325, 343, 115, 22, "\xbc\xd5\xbf\xa1 \xc1\xe3\xb0\xed \xc0\xd6\xb4\xc2 \xb9\xe6\xc6\xd0\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xc1\xd6\xb7\xce\xb9\xe6\xbe\xee\xb7\xc2\xbf\xa1 \xbf\xb5\xc7\xe2\xc0\xbb \xb3\xa2\xc4\xa3\xb4\xd9" },  // "손에 쥐고 있는 방패류의 아이템" / "주로방어력에 영향을 끼친다"
    { 325, 371, 115, 22, "\xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9" },  // "악세사리류의 아이템" / "다양한 효과가 있다"
    { 325, 399, 115, 22, "\xbe\xc7\xbc\xbc\xbb\xe7\xb8\xae\xb7\xf9\xc0\xc7 \xbe\xc6\xc0\xcc\xc5\xdb", "\xb4\xd9\xbe\xe7\xc7\xd1 \xc8\xbf\xb0\xfa\xb0\xa1 \xc0\xd6\xb4\xd9" },  // "악세사리류의 아이템" / "다양한 효과가 있다"
};

// 0045D4C0: the help lines for the part of the page under the mouse (written from the
// Beta bytes; 18 diffs: only the loop exit's block order differs - retail stores i and
// jumps to the test after `jb`, this build inverts it. Parked after 3 spellings: pointer walk,
// int Contains, no area local).
void UIStatusPane::OnHover()
{
    unsigned int i;
    for (i = 0; i < 25; i++)
    {
        UIHelpArea* area = &s_statusHelp[i];
        if (area->Contains(g_mouse.m_x, g_mouse.m_y))
        {
            g_desktop->SetHelp(area->text, area->note);
            break;
        }
    }
    if (i == 25)
    {
        g_desktop->SetHelp("", "");
    }
}

// ---- the empty pages: the tab's sheet and an empty page ----

// 0045D6D0
UIMagicPane::UIMagicPane()
{
}

// 0045D6F0
void UIMagicPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab4-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}

// 0045D720
UISkillPane::UISkillPane()
{
}

// 0045D890 (one body with the diary and tactics pages)
void UISkillPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab5-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}

// 0045D740
UIItemDiaryPane::UIItemDiaryPane()
{
}

// 0045D760
void UIItemDiaryPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab1-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}

// 0045D790
UIMapPane::UIMapPane()
{
}

// 0045D7D0
void UIMapPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab2-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}

// 0045D800
UIMonsterPane::UIMonsterPane()
{
}

// 0045D820
void UIMonsterPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab3-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}

// 0045D850
UIScrapPane::UIScrapPane()
{
}

// 0045D6F0 (one body with the magic page)
void UIScrapPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab4-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}

// 0045D870
UIDiaryPane::UIDiaryPane()
{
}

// 0045D890
void UIDiaryPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab5-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}

// 0045D8C0
UITacticsPane::UITacticsPane()
{
}

// 0045D890 (one body with the skill and diary pages)
void UITacticsPane::DrawBack(CRC* rc)
{
    DrawBitmap(rc, 0x9A, 4, "UserInterface\\tab5-5.bmp");
    DrawBitmap(rc, 0x9A, 0x26, "UserInterface\\non-inside.bmp");
}
