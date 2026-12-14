// ui_text.cpp - small text and number drawing for the status screens and the
// battle (00454200-004546F0), the item table loader (00454C40) and the
// status menu's frame loop (CArcturusFrame::RunMenu, 00454E50).

#include "Common.h"
#include "ArcturusFrame.h"
#include "GameData.h"
#include "FileStream.h"
#include "Input.h"
#include "ResSpr.h"
#include "ActRes.h"
#include "SprMgr.h"
#include "RC.h"
#include "UI.h"
#include "window.h"
#include "SceneManager.h"        // build fix: g_sceneManager
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

CItemInfo* g_items = NULL;          // 005711D0
int g_itemCount = 0;                // 005711CC

static int g_waitAngle;             // 005711C8 how far the wait arrow has turned
static int g_menuTick;              // 005711D4 frames of the menu, counted and not read
static int g_menuShot = 10;         // 004917BC number of the last F9 screenshot of the menu

// The widths of the letters of the small font (00491688): A-Z, then a-z. The
// text is set `width - 2` apart.
static const int s_letterWidth[52] =
{
    10, 9, 9, 10, 9, 9, 10, 10, 6, 9, 10, 9, 13, 11, 10, 9, 9, 10, 9, 10, 11, 11, 14, 10, 10, 9,
    9, 9, 8, 9, 8, 7, 8, 10, 6, 7, 10, 6, 14, 10, 8, 9, 9, 9, 8, 7, 10, 10, 14, 9, 10, 8
};

// (The original indexes this table with the character, so anything that
// is not a letter reads other data; the texts it is used for are letters,
// digits and a few signs only. Retail reads it in place, at each use:
// [c*4 + 0049156C] for c >= 'a', [c*4 + 00491584] otherwise.)

// 00454200
void DrawSmallText(CRC* rc, int x, int y, const char* text, int flag)
{
    CSprRes* font = g_sprMgr.GetSprite(std::string("system/font.spr"));
    int x0 = x;
    for (unsigned i = 0; i < strlen(text); i++)     // retail calls strlen every time
    {
        char c = text[i];
        if (c == ' ')
        {
            x0 += 7;
            continue;
        }
        if (c == '/')
        {
            rc->DrawSpriteIndex(x0 + 1, y - font->m_frames[0x7C]->m_height + 2, font, 0x7C, 0xFFFFFFFF);
            x0 += 9;
        }
        else if (c == '%' || c == '-')
        {
            rc->DrawSpriteIndex(x0, y - font->m_frames[0x7D]->m_height, font, 0x7D, 0xFFFFFFFF);
            x0 += 7;
        }
        else if (c == '.' || c == '!')
        {
            rc->DrawSpriteIndex(x0, y - font->m_frames[0x7E]->m_height, font, 0x7E, 0xFFFFFFFF);
            x0 += 5;
        }
        else if (c >= '0' && c <= '9')
        {
            rc->DrawSpriteIndex(x0, y - font->m_frames[c - '0']->m_height, font, c + flag * 62 - '0', 0xFFFFFFFF);
            x0 += 6;
        }
        else if (c >= 'a')
        {
            // The letters with a tail (p, g, y, q) hang 2 lower.
            int drop = (c == 'p' || c == 'g' || c == 'y' || c == 'q') ? 2 : 0;
            rc->DrawSpriteIndex(x0, y - font->m_frames[c - 0x3D]->m_height + drop, font, c + flag * 62 - 0x3D, 0xFFFFFFFF);
            x0 += s_letterWidth[c - 'a' + 26] - 2;
        }
        else
        {
            rc->DrawSpriteIndex(x0, y - font->m_frames[c - 0x37]->m_height, font, c + flag * 62 - 0x37, 0xFFFFFFFF);
            x0 += s_letterWidth[c - 'A'] - 2;
        }
    }
}

// 00454440
void DrawSmallTextRight(CRC* rc, int x, int y, const char* text, int flag)
{
    int width = 0;
    for (unsigned i = 0; i < strlen(text); i++)     // retail calls strlen every time
    {
        char c = text[i];
        if (c == ' ' || c == '/' || c == '%')
            width += 7;
        else if (c == '.')
            width += 5;
        else if (c >= '0' && c <= '9')
            width += 6;
        else if (c >= 'a')
            width += s_letterWidth[c - 'a' + 26] - 2;
        else
            width += s_letterWidth[c - 'A'] - 2;
    }
    DrawSmallText(rc, x - width, y, text, flag);
}

// 004544E0: the digits are 6 apart; the set of digits to use is 62 frames on
// in the other colour.
void DrawNumber(CRC* rc, int x, int y, int value, int flag)
{
    CSprRes* font = g_sprMgr.GetSprite(std::string("system/font.spr"));
    char digits[80];
    itoa(value, digits, 10);
    int len = (int)strlen(digits);
    for (int i = 0; i < len; i++)
    {
        int index = digits[i] + flag * 62 - '0';
        rc->DrawSpriteIndex(x, y - font->m_frames[index]->m_height, font, index, 0xFFFFFFFF);
        x += 6;
    }
}

// 004545E0
void DrawNumberRight(CRC* rc, int x, int y, int value, int flag)
{
    CSprRes* font = g_sprMgr.GetSprite(std::string("system/font.spr"));
    char digits[80];
    itoa(value, digits, 10);
    int x0 = x - (int)strlen(digits) * 6;
    int len = (int)strlen(digits);
    for (int i = 0; i < len; i++)
    {
        int index = digits[i] + flag * 62 - '0';
        rc->DrawSpriteIndex(x0, y - font->m_frames[index]->m_height, font, index, 0xFFFFFFFF);
        x0 += 6;
    }
}

// 004546F0: six copies of the arrow (frame 7 of the cursor sheet), each 20
// degrees on from the one before and a little darker.
void DrawWaitCursor(CRC* rc, int x, int y)
{
    g_waitAngle += 4;
    if (360 < g_waitAngle)
        g_waitAngle -= 360;
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/cursors.spr"));
    CSprRgbaFrame* arrow = spr->m_frames[7];
    static const DWORD colors[6] =
        { 0xFFFFFFFF, 0xFFFFEEEE, 0xFFFFDDDD, 0xFFFFCCCC, 0xFFFFBBBB, 0xFFEEAAAA };
    for (int i = 0; i < 6; i++)
        rc->DrawSprite(x, y, arrow, 1.0f, g_waitAngle + i * 20, colors[i]);
}

// 00454C40: the item file is "AITM", the bytes 1 and 1 (version), the number
// of items and the items, 0xC0 bytes each.
int LoadItems(const char* file)
{
    if (g_items != NULL)
    {
        ErrorBox("Already loaded");
        delete[] (char*)g_items;
    }
    CFileStream stream;
    stream.Open(file, 0);
    char magic[8];
    stream.Read(magic, 4);
    magic[4] = 0;
    const char* error;
    if (strcmp(magic, "AITM") == 0)
    {
        char version0, version1;
        stream.Read(&version0, 1);
        stream.Read(&version1, 1);
        if (version0 == 1 && version1 == 1)
        {
            stream.Read(&g_itemCount, 4);
            g_items = (CItemInfo*)new char[g_itemCount * 0xC0];
            stream.Read(g_items, g_itemCount * 0xC0);
            stream.Close();
            EmptyVirtual();
            return 1;
        }
        error = "Unsupported Version";
    }
    else
    {
        error = "Item :: Invalid Format";
    }
    ErrorBox(error);
    EmptyVirtual();
    return 0;
}

// 00454E50: one frame of the status menu. Escape goes back to the title, F1
// back to the field. The UIDesktop (m_ui) takes the mouse (slot 4 a left
// press, 5 a right press, 6 a release of either), is told once a frame (slot 8) and draws
// in three passes (slot 1 and 2 on the locked back buffer, slot 3 with the
// sprites); the menu ends when it clears its +0x5C.
void CArcturusFrame::RunMenu()
{
    g_menuTick++;
    g_mouse.Poll();
    if (IsKeyDown(VK_ESCAPE))
        g_sceneManager.ChangeScene(std::string("title"));
    if (IsKeyDown(VK_F1))
    {
        RestartFrameTimer();
        ChangeState(FRAME_FIELD);
        return;
    }
    m_ui->OnHover();
    if (g_mouse.GetLeftEdge() == KEY_PRESSED)
        m_ui->OnLeftDown();
    else if (g_mouse.GetLeftEdge() == KEY_RELEASED)
        m_ui->OnUp();
    if (g_mouse.GetRightEdge() == KEY_PRESSED)
        m_ui->OnRightDown();
    else if (g_mouse.GetRightEdge() == KEY_RELEASED)
        m_ui->OnUp();

    if (FrameOnTime())
    {
        CRC* rc = m_rc;
        rc->Clear(1);
        if (rc->LockBackBuffer())
        {
            m_ui->DrawBack(rc);
            rc->UnlockBackBuffer();
        }
        if (rc->BeginScene())
        {
            m_ui->DrawSprites(rc);
            rc->EndScene();
        }
        if (rc->LockBackBuffer())
        {
            m_ui->DrawFront(rc);
            rc->UnlockBackBuffer();
        }
        if (rc->BeginScene())
        {
            rc->DrawActFrame(g_mouse.m_x, g_mouse.m_y,
                             g_sprMgr.GetAct(std::string("system\\cursors.act")),
                             g_sprMgr.GetSprite(std::string("system\\cursors.spr")), 0, 0, 1.0f, 0,
                             0xFFFFFFFF);
            rc->EndScene();
        }
        if (IsKeyDown(VK_F9))
        {
            char file[80];
            g_menuShot++;
            sprintf(file, "screen%d.bmp", g_menuShot);
            rc->SaveScreenshot(file);
        }
        rc->Present();
        if (m_ui->m_open == 0)
        {
            RestartFrameTimer();
            ChangeState(FRAME_FIELD);
        }
    }
    WaitForNextFrame();
}
