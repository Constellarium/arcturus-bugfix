// ui_text.cpp - small text and number drawing for the status screens and the
// battle (00459270 (trial 00454200)-00459940 (trial 004546F0)), the item table loader (0045A900 (trial 00454C40)) and the
// status menu's frame loop (CArcturusFrame::RunMenu, 0045AB10 (trial 00454E50)).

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

// 00459270 (trial 00454200)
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

// 004594B0 (trial 00454440)
void DrawSmallTextRight(CRC* rc, int x, int y, const char* text, int flag)
{
    int width = 0;
    for (unsigned i = 0; i < strlen(text); i++)     // retail calls strlen every time
    {
        char c = text[i];
        if (c == ' ' || c == '/' || c == '%')
            width += 7;
        else if (c == '.')
            width += 6;             // Beta: 6, and the digits share the +7 of " /%" (0045950A)
        else if (c >= '0' && c <= '9')
            width += 7;
        else if (c >= 'a')
            width += s_letterWidth[c - 'a' + 26] - 2;
        else
            width += s_letterWidth[c - 'A'] - 2;
    }
    DrawSmallText(rc, x - width, y, text, flag);
}

// 00459550 (trial 004544E0): the digits are 6 apart; the set of digits to use is 62 frames on
// in the other colour.
void DrawNumber(CRC* rc, int x, int y, int value, int flag)
{
    CSprRes* font = g_sprMgr.GetSprite(std::string("system/font.spr"));
    char digits[80];
    itoa(value, digits, 10);
    for (unsigned int i = 0; i < strlen(digits); i++, x += 6)
    {
        int index = digits[i] + flag * 62 - '0';
        rc->DrawSpriteIndex(x, y - font->m_frames[index]->m_height, font, index, 0xFFFFFFFF);
    }
}

// 00459650 (trial 004545E0)
void DrawNumberRight(CRC* rc, int x, int y, int value, int flag)
{
    CSprRes* font = g_sprMgr.GetSprite(std::string("system/font.spr"));
    char digits[80];
    itoa(value, digits, 10);
    x -= strlen(digits) * 6;
    for (unsigned int i = 0; i < strlen(digits); i++, x += 6)
    {
        int index = digits[i] + flag * 62 - '0';
        rc->DrawSpriteIndex(x, y - font->m_frames[index]->m_height, font, index, 0xFFFFFFFF);
    }
}

// 00459760: a text of digits and signs in the numbers of "system/system.spr" (frames 0-9,
// the second colour from 10 when `flag` is 1; 0x36 "%" and "!", 0x37 ".", 0x38 "-", 0x39 "/"),
// on the baseline y. Other characters are skipped; a space is 7 pixels wide.
void DrawSysText(CRC* rc, int x, int y, const char* text, int flag)
{
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/system.spr"));
    for (unsigned int i = 0; i < strlen(text); i++)
    {
        char c = text[i];
        if (c == ' ')
            x += 7;
        else if (c == '/')
        {
            rc->DrawSpriteIndex(x, y - spr->m_frames[0x39]->m_height, spr, 0x39, 0xFFFFFFFF);
            x += 8;
        }
        else if (c == '%')
        {
            rc->DrawSpriteIndex(x, y - spr->m_frames[0x36]->m_height, spr, 0x36, 0xFFFFFFFF);
            x += 7;
        }
        else if (c == '-')
        {
            rc->DrawSpriteIndex(x, y - spr->m_frames[0x38]->m_height, spr, 0x38, 0xFFFFFFFF);
            x += 7;
        }
        else if (c == '.')
        {
            rc->DrawSpriteIndex(x, y - spr->m_frames[0x37]->m_height, spr, 0x37, 0xFFFFFFFF);
            x += 7;
        }
        else if (c == '!')
        {
            rc->DrawSpriteIndex(x, y - spr->m_frames[0x36]->m_height, spr, 0x36, 0xFFFFFFFF);
            x += 7;
        }
        else if (c >= '0' && c <= '9')
        {
            rc->DrawSpriteIndex(x, y - spr->m_frames[c - '0']->m_height, spr, c + flag * 10 - '0', 0xFFFFFFFF);
            x += 7;
        }
    }
}

// 004598D0: the same, with (x, y) at its right end (measured 9 pixels for "/" and 8 for
// "%", "." and the digits).
void DrawSysTextRight(CRC* rc, int x, int y, const char* text, int flag)
{
    int width = 0;
    for (unsigned int i = 0; i < strlen(text); i++)
    {
        if (text[i] == ' ')
            ;
        else if (text[i] == '/')
            width += 9;
        else if (text[i] == '%' || text[i] == '.' || (text[i] >= '0' && text[i] <= '9'))
            width += 8;
    }
    DrawSysText(rc, x - width, y, text, flag);
}

// 00459940 (trial 004546F0): six copies of the arrow (frame 7 of the cursor sheet), each 20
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

// 00459AB0, written from the Beta bytes (placeholder name): a dialog frame of
// "system/dlgFrame" action `action` around `cols` cells of 40 pixels and `rows` lines of 20:
// frames 0-2 the top row, 3-5 the rows between (from the third line: sic), 6-8 the bottom
// row. The message box (00442EC0) draws itself with it.
void DrawDialogFrame(CRC* rc, int x, int y, int cols, int rows, int action, DWORD color)
{
    CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));
    rc->DrawActFrame(x, y, act, spr, action, 0, 1.0f, 0, color);
    int col;
    for (col = 1; col <= cols; col++)
        rc->DrawActFrame(x + col * 40, y, act, spr, action, 1, 1.0f, 0, color);
    rc->DrawActFrame(x + col * 40, y, act, spr, action, 2, 1.0f, 0, color);
    int row;
    int ry;
    for (row = 2; row < rows; row++) {
        ry = (int)(row * 20.0f + y);
        rc->DrawActFrame(x, ry, act, spr, action, 3, 1.0f, 0, color);
        for (col = 1; col <= cols; col++)
            rc->DrawActFrame(x + col * 40, ry, act, spr, action, 4, 1.0f, 0, color);
        rc->DrawActFrame(x + col * 40, ry, act, spr, action, 5, 1.0f, 0, color);
    }
    ry = (int)(row * 20.0f + y);
    rc->DrawActFrame(x, ry, act, spr, action, 6, 1.0f, 0, color);
    for (col = 1; col <= cols; col++)
        rc->DrawActFrame(x + col * 40, ry, act, spr, action, 7, 1.0f, 0, color);
    rc->DrawActFrame(x + col * 40, ry, act, spr, action, 8, 1.0f, 0, color);
}

// 00459E30, written from the Beta bytes (placeholder name): the name plate over a dialog
// frame: two rows of `cols` cells of action `action` + 4, at y - 12 (frames 0-2) and
// y + 28 (frames 3-5). The message box and 004508F0 draw it.
void DrawTitleFrame(CRC* rc, int x, int y, int cols, int action, DWORD color)
{
    CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));
    action += 4;
    rc->DrawActFrame(x, y - 12, act, spr, action, 0, 1.0f, 0, color);
    int col;
    for (col = 1; col <= cols; col++)
        rc->DrawActFrame(x + col * 40, y - 12, act, spr, action, 1, 1.0f, 0, color);
    rc->DrawActFrame(x + col * 40, y - 12, act, spr, action, 2, 1.0f, 0, color);
    rc->DrawActFrame(x, y + 28, act, spr, action, 3, 1.0f, 0, color);
    for (col = 1; col <= cols; col++)
        rc->DrawActFrame(x + col * 40, y + 28, act, spr, action, 4, 1.0f, 0, color);
    rc->DrawActFrame(x + col * 40, y + 28, act, spr, action, 5, 1.0f, 0, color);
}

// 0045A0E0 (the trial drew it inline in UIDesktop::DrawSprites, trial 00468170): the frame of
// "system/dlgFrame" around a pop-up of `cols` cells and `rows` lines of 20 pixels: frames 0-2
// the top row, 3-5 the rows between, 6-8 the bottom row, and 9 over the corner.
void DrawPopupFrame(CRC* rc, int x, int y, int cols, int rows)
{
    CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
    CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));
    rc->DrawActFrame(x, y, act, spr, 3, 0, 1.0f, 0, 0xFFFFFFFF);
    int col;
    for (col = 1; col <= cols; col++)
        rc->DrawActFrame(x + col * 0x14, y, act, spr, 3, 1, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(x + col * 0x14, y, act, spr, 3, 2, 1.0f, 0, 0xFFFFFFFF);
    int row = 1;
    for (int below = 0x14; row < rows; below += 0x14)
    {
        rc->DrawActFrame(x, y + below, act, spr, 3, 3, 1.0f, 0, 0xFFFFFFFF);
        for (col = 1; col <= cols; col++)
            rc->DrawActFrame(x + col * 0x14, y + below, act, spr, 3, 4, 1.0f, 0, 0xFFFFFFFF);
        rc->DrawActFrame(x + col * 0x14, y + below, act, spr, 3, 5, 1.0f, 0, 0xFFFFFFFF);
        row++;
    }
    int bottom = row * 0x14;
    rc->DrawActFrame(x, y + bottom, act, spr, 3, 6, 1.0f, 0, 0xFFFFFFFF);
    for (col = 1; col <= cols; col++)
        rc->DrawActFrame(x + col * 0x14, y + bottom, act, spr, 3, 7, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(x + col * 0x14, y + bottom, act, spr, 3, 8, 1.0f, 0, 0xFFFFFFFF);
    rc->DrawActFrame(x, y, act, spr, 3, 9, 1.0f, 0, 0xFFFFFFFF);
}

// 0045A4A0: draw the scene's bitmap `name` at (x, y).
void DrawBitmap(CRC* rc, int x, int y, const char* name)
{
    CBitmapRes* bitmap = dynamic_cast<CBitmapRes*>(g_scene->GetRes(std::string(name)));
    if (bitmap == 0)
    {
        char text[80];
        // (sic) retail formats into the literal (two arguments to sprintf) and shows the
        // local buffer, which is never written
        sprintf("DrawBitmap : bitmap %s not found", name);
        ErrorBox(text);
        return;
    }
    rc->DrawBitmap(x, y, bitmap);
}

// 0045A900 (trial 00454C40): the item file is "AITM", the bytes 1 and 1 (version), the number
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
    char sig[5] = "AITM";
    char magic[5];
    stream.Read(magic, 4);
    magic[4] = 0;
    if (strcmp(magic, sig) != 0)
    {
        ErrorBox("Item :: Invalid Format");
        return 0;
    }
    char major;
    char minor;
    stream.Read(&major, 1);
    stream.Read(&minor, 1);
    if (major != 1 || minor != 1)
    {
        ErrorBox("Unsupported Version");
        return 0;
    }
    stream.Read(&g_itemCount, 4);
    g_items = (CItemInfo*)new char[g_itemCount * 0xC0];
    stream.Read(g_items, g_itemCount * 0xC0);
    stream.Close();
    return 1;
}

// 0045AB10 (trial 00454E50): one frame of the status menu. Escape goes back to the title, F1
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
