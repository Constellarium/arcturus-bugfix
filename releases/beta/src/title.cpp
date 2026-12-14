// title.cpp - CTitleFrame and CLogoFrame (0046EBC0 (trial 004662D0)-0046FEE0 (trial 00467950)): the logo
// screens and the title menu of the trial.
//
// Layout of the code (all in this TU):
//   0046EB40 (trial 00466250)  CTitleFrame registrar constructor, 0046EBC0 (trial 004662D0) Create,
//             trial 00466330 IsKindOf, 0046EC40 (trial 00466350) deleting dtor (COMDATs)
//   0046EC80 (trial 00466390)  CTitleFrame::CTitleFrame   0046ECA0 (trial 004663B0) ~CTitleFrame
//   0046ECB0 (trial 004663C0)  Begin   trial 00466430  Run   trial 004667C0  DrawBox
//   0046F0D0 (trial 00466B90)  DrawMenuText   0046F2B0 (trial 00466D70)  HitTest   0046F3F0 (trial 00466EB0)  HandleInput
//   trial 004672A0  static initializer of the CLogoFrame registrar (574318)
//   0046F810 (trial 004672D0)  CLogoFrame registrar constructor, 0046F890 (trial 00467350) Create,
//             trial 004673B0 IsKindOf, 0046F910 (trial 004673D0) deleting dtor (COMDATs)
//   0046F950 (trial 00467410)  CLogoFrame::CLogoFrame   0046F970 (trial 00467430) ~CLogoFrame
//   0046F980 (trial 00467440)  Begin   trial 00467460  Run
//   0046FEB0 (trial 004678D0)  static initializer that only registers the empty function
//             trial 00402CC0 with atexit (an empty static object's destructor)
//   trial 00467900  PlayWave(name): the wave `name` of the current scene, played
//
// Binary evidence for the screen order is in notes/releases/trial1999.md.

#include "Common.h"
#include <math.h>
#include "TitleFrame.h"
#include "Input.h"
#include "window.h"
#include "SceneManager.h"
#include "ResSpr.h"
#include "ResPal.h"
#include "SprMgr.h"
#include "ActRes.h"
#include "TextureMgr.h"
#include "GameData.h"

IMPLEMENT_FACTORY(CTitleFrame)          // static registrar
IMPLEMENT_FACTORY(CLogoFrame)           // static registrar at 00574318

// trial 00467B70: an empty cdecl function (it is also C3dView::Clear's slot),
// called with no argument and then with 2 at the start of the title, and
// once more when the menu is chosen. A debug hook that was left empty.
void __cdecl EmptyHook(...) {}

// 00574380: frames the menu keys were held, for the repeat.
static int s_keyRepeat;

// The three entries of the start menu (table 00491E98).
static const char* const s_menuItems[3] =
{
    "\xc3\xbc\xc7\xe8\xc6\xc7 \xbd\xc3\xc0\xdb",                // 체험판 시작 (start the trial)
    "\xb6\xf3\xb1\xd7\xb4\xcf \xb8\xb6\xc0\xbb\xbf\xa1\xbc\xad \xbd\xc3\xc0\xdb",  // 라그니 마을에서 시작 (start in Ragnie village)
    "\xc0\xa9\xb5\xb5\xbf\xec\xb7\xce \xb3\xaa\xb0\xa8"          // 윈도우로 나감 (exit to Windows)
};

// ---------------------------------------------------------------------
// CLogoFrame


CLogoFrame::~CLogoFrame()
{
}



// ---------------------------------------------------------------------
// CTitleFrame

CTitleFrame::CTitleFrame()
{
    m_frameCount = 0;
}

CTitleFrame::~CTitleFrame()
{
}

void CTitleFrame::Begin()
{
    C3dFrame::Begin();
    RestartFrameTimer();
    EmptyHook();
    EmptyHook(2);

    m_menuColumns = 8;
    m_menuRows = 3;
    m_menuX = m_rc->m_centerX - 80;
    m_menuY = m_rc->m_centerY + 60;         // Beta: + 0x3C (0046ECEA); the trial + 80
    m_itemCount = 3;
    m_selection = 0;
    m_scrollZone = -1;
    m_scroll = 0;
    m_unused84 = 0;
    m_unused88 = 0;
}

// Slot 4: 400 frames of title and logos, then the menu. The overlay fades
// in over the first 100 frames and out again at 200 to 300.
void CTitleFrame::Run()
{
    while (m_running && !g_quit)
    {
        m_frameCount++;
        PumpMessage();
        g_pads.Update();
        g_mouse.Poll();
        HandleInput();

        m_rc->Clear(1);

        float fade;
        if (m_frameCount < 100)
            fade = (float)(100 - m_frameCount) * 0.01f;
        else if (m_frameCount >= 200 && m_frameCount < 300)    // retail cmp 200 / jl, cmp 300 / jge
            fade = (float)(300 - m_frameCount) * 0.01f;
        else
            fade = 0.0f;

        // 2D: the title picture.
        if (m_rc->LockBackBuffer())
        {
            CBitmapRes* title = dynamic_cast<CBitmapRes*>(GetRes("title.bmp"));
            m_rc->DrawBitmap(m_rc->m_centerX - 320, m_rc->m_centerY - 240, title);
            m_rc->UnlockBackBuffer();
        }

        // 3D: the fade, the three TGA logos and the menu's frame.
        if (m_rc->BeginScene())
        {
            RECT rect;
            rect.top = m_rc->m_centerY - 240;
            rect.bottom = rect.top + 480;
            rect.left = m_rc->m_centerX - 320;
            rect.right = rect.left + 640;
            // The white overlay's alpha: the fade times -255, shifted into
            // the alpha byte and subtracted from 0x00FFFFFF (written out in
            // both screens; the exe has no helper for it).
            DWORD color = 0xFFFFFF - ((int)(fade * -255.0f) << 24);
            m_rc->FillRectGradient(&rect, color, color);

            if (m_frameCount > 200)
            {
                // the logos move the same rect (retail [esp+0x18] += 0x14)
                rect.top += 20;
                rect.left += 20;
                rect.right = rect.left + 256;
                rect.bottom = rect.top + 256;
                m_rc->DrawFlippedTexture(&rect, g_textures.Get("logo01.tga"), 1.0f);

                rect.left += 256;
                rect.right = rect.left + 256;
                m_rc->DrawFlippedTexture(&rect, g_textures.Get("logo02.tga"), 1.0f);

                rect.left += 250;
                rect.right = rect.left + 256;
                m_rc->DrawFlippedTexture(&rect, g_textures.Get("logo03.tga"), 1.0f);
            }
            if (m_frameCount > 400)
                DrawBox(m_menuX, m_menuY, m_menuColumns, m_menuRows);
            m_rc->EndScene();
        }

        // 2D: the entries and the copyright line.
        if (m_rc->LockBackBuffer())
        {
            if (m_frameCount > 400)
            {
                DrawMenuText();
                CBitmapRes* copyright = dynamic_cast<CBitmapRes*>(GetRes("copyright.bmp"));
                m_rc->DrawBitmap(m_rc->m_centerX - 320, m_rc->m_centerY + 176, copyright);
            }
            m_rc->UnlockBackBuffer();
        }

        // 3D: the mouse cursor.
        if (m_rc->BeginScene())
        {
            if (m_frameCount > 400)
            {
                // one call: retail evaluates the arguments right to left
                // (GetSprite, GetAct, then the getters trial 004507D0, trial 004507C0)
                m_rc->DrawActFrame(g_mouse.GetX(), g_mouse.GetY(),
                                   g_sprMgr.GetAct(std::string("system\\cursors.act")),
                                   g_sprMgr.GetSprite(std::string("system\\cursors.spr")),
                                   2, 0, 1.0f, 0, 0xFFFFFFFF);
            }
            m_rc->EndScene();
        }
        m_rc->Present();
    }
}

// The dialog frame is nine pieces of the "dlgFrame" animation, action 3,
// frames 0-2 the top row (left corner, edge, right corner), 3-5 the middle
// rows and 6-8 the bottom row. Every piece is 20 pixels square and the
// whole is drawn with alpha 0xCC.
void CTitleFrame::DrawBox(int x, int y, int columns, int rows)
{
    const DWORD color = 0xCCFFFFFF;
    CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
    CSprRes* sprites = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));
    int i;

    // Top row.
    m_rc->DrawActFrame(x, y, act, sprites, 3, 0, 1.0f, 0, color);
    for (i = 1; i <= columns; i++)
        m_rc->DrawActFrame(x + i * 20, y, act, sprites, 3, 1, 1.0f, 0, color);
    int right = (columns > 0) ? columns + 1 : 1;
    m_rc->DrawActFrame(x + right * 20, y, act, sprites, 3, 2, 1.0f, 0, color);

    // The rows between the top and the bottom one.
    int lastRow = 1;
    if (rows > 1)
    {
        int row = y;
        for (int n = rows - 1; n > 0; n--)
        {
            row += 20;
            m_rc->DrawActFrame(x, row, act, sprites, 3, 3, 1.0f, 0, color);
            for (i = 1; i <= columns; i++)
                m_rc->DrawActFrame(x + i * 20, row, act, sprites, 3, 4, 1.0f, 0, color);
            m_rc->DrawActFrame(x + right * 20, row, act, sprites, 3, 5, 1.0f, 0, color);
        }
        lastRow = rows;
    }

    // Bottom row.
    int bottom = y + lastRow * 20;
    m_rc->DrawActFrame(x, bottom, act, sprites, 3, 6, 1.0f, 0, color);
    for (i = 1; i <= columns; i++)
        m_rc->DrawActFrame(x + i * 20, bottom, act, sprites, 3, 7, 1.0f, 0, color);
    m_rc->DrawActFrame(x + right * 20, bottom, act, sprites, 3, 8, 1.0f, 0, color);
}

// The highlighted entry is red ("&r" in the text) and drawn the normal
// way; the others use the other text routine.
void CTitleFrame::DrawMenuText()
{
    for (int i = 0; i < m_menuRows; i++)
    {
        if (m_itemCount <= i)           // 00466BCB: cmp [ebx+0x78], eax (member first)
            continue;

        std::string text(s_menuItems[i]);
        if (m_selection == i)
        {
            text = "&r" + text;
            m_rc->DrawText(m_menuX, m_menuY - 2 + i * 20, text.c_str(), 0);
        }
        else
        {
            m_rc->DrawTextInverse(m_menuX, m_menuY - 2 + i * 20, text.c_str(), 0);
        }
    }
}

int CTitleFrame::HitTest()
{
    int x = g_mouse.m_x;
    int y = g_mouse.m_y;

    // The scroll bar to the right of the list.
    if (x > m_menuX + m_menuColumns * 20 && x < m_menuX + (m_menuColumns + 2) * 20)
    {
        if (y < m_menuY + 5 && y > m_menuY - 20)
            return -100;
        int bottom = m_menuY + m_menuRows * 20;
        if (y > bottom - 25 && y < bottom)
            return -99;
        if (y > m_menuY && y < bottom - 20)
            return -98;
    }
    // The strip above the list.
    if (x > m_menuX && x < m_menuX + (m_menuColumns + 1) * 20 &&
        y > m_menuY - 20 && y < m_menuY)
        return -97;
    // The strip below the list, in cells of 25 pixels.
    if (x > m_menuX && x < m_menuX + 100)
    {
        int bottom = m_menuY + m_menuRows * 20;
        if (y < bottom + 19 && y > bottom - 1)
            return (x - m_menuX) / 25 + 100;
    }
    // The list itself.
    if (x >= m_menuX && y >= m_menuY &&
        x <= m_menuX + (m_menuColumns + 1) * 20 &&
        y <= m_menuY - 1 + m_menuRows * 20)
        return (y - m_menuY) / 20;
    return -1;
}

// Moving the mouse over an entry highlights it. Up and down move the
// highlight, wrapping at both ends; held, they repeat every 5 frames after
// 17. The first action button or a click chooses the entry.
void CTitleFrame::HandleInput()
{
    int hit = HitTest();

    if (hit != -1 && (g_mouse.m_dx != 0 || g_mouse.m_dy != 0) &&
        hit >= 0 && hit <= m_itemCount - 1)
        m_selection = hit;

    int up = g_keyPad->m_button[BUTTON_UP];
    int down = g_keyPad->m_button[BUTTON_DOWN];
    if (up == KEY_PRESSED || down == KEY_PRESSED || g_mouse.m_edge[0] == KEY_PRESSED)
        s_keyRepeat = 0;

    up = g_keyPad->m_button[BUTTON_UP];
    if (up == KEY_PRESSED || up == KEY_DOUBLE || up == KEY_HELD)
    {
        s_keyRepeat++;
        if ((g_keyPad->m_button[BUTTON_UP] != KEY_HELD ||
             (s_keyRepeat % 5 == 0 && s_keyRepeat > 17)))
        {
            m_selection--;
            if (m_selection < 0)
            {
                m_selection = 0;
                m_scroll--;
                if (m_scroll < 0)
                {
                    m_scroll = m_itemCount - m_menuRows;
                    m_selection = m_menuRows - 1;
                }
            }
        }
    }

    down = g_keyPad->m_button[BUTTON_DOWN];
    if (down == KEY_PRESSED || down == KEY_DOUBLE || down == KEY_HELD)
    {
        s_keyRepeat++;
        if ((g_keyPad->m_button[BUTTON_DOWN] != KEY_HELD ||
             (s_keyRepeat % 5 == 0 && s_keyRepeat > 17)))
        {
            m_selection++;
            if (m_selection > m_menuRows - 1)
            {
                m_selection = m_menuRows - 1;
                m_scroll++;
                if (m_scroll > m_itemCount - m_menuRows)
                {
                    m_scroll = 0;
                    m_selection = 0;
                }
            }
        }
    }

    // Choosing: the first action button, or a click on an entry.
    if (g_keyPad->m_button[BUTTON_ACTION0] != KEY_PRESSED)
    {
        if (hit == -1 || g_mouse.m_edge[0] != KEY_PRESSED)
            return;
    }

    if (m_scrollZone != -1 && hit != -1)
    {
        // A click on the scroll arrows (the zone is never set, so this
        // is dead code in the trial).
        if (m_itemCount < m_menuRows)
            return;
        if (m_scrollZone == -100)
        {
            m_scroll--;
            if (m_scroll < 0)
            {
                m_scroll = 0;
                m_selection = 0;
            }
        }
        else if (m_scrollZone == -99)
        {
            int limit = m_itemCount - m_menuRows;
            m_scroll++;
            if (m_scroll > limit)
            {
                m_scroll = limit;
                m_selection = m_menuRows - 1;
            }
        }
        return;
    }

    g_gameData.Reset();
    EmptyHook();
    int choice = m_scroll + m_selection;
    if (choice == 0)
    {
        g_startX = 0.0f;
        g_startZ = 75.0f;
        g_sceneManager.ChangeScene(std::string("tranquilee_night"));
    }
    else if (choice == 1)
    {
        g_startX = 0.0f;
        g_startZ = 75.0f;
        g_sceneManager.ChangeScene(std::string("ragnie"));
    }
    else if (choice == 2)
    {
        g_sceneManager.Quit();
    }
}

// trial 00467900: play the wave `name` of the running scene from its start.
#if 0   // trial only (trial 00467900): the Beta has one PlayWave (00434770, arcturus_actor.cpp)
void PlaySound(const char* name)
{
    CWave* wave = dynamic_cast<CWave*>(g_scene->GetRes(std::string(name)));
    wave->Play(0);                                  // build fix: the Beta CWave plays through FMOD (Play(0) as 00434770 calls it)
}
#endif

CLogoFrame::CLogoFrame()
{
}

void CLogoFrame::Begin()
{
    C3dFrame::Begin();
    m_frameCount = 0;
    RestartFrameTimer();
}

// Slot 4: 450 frames. Each logo takes 150: it fades in over 50 frames,
// stays for 50 and fades out over 50. A key, a button or a click skips
// to the title.
void CLogoFrame::Run()
{
    float fade;

    while (m_running && !g_quit)
    {
        m_frameCount++;
        PumpMessage();
        g_pads.Update();
        g_mouse.Poll();

        m_rc->Clear(1);
        fade = 1.0f;

        if (m_rc->LockBackBuffer())
        {
            CBitmapRes* bitmap;
            if (m_frameCount < 150)
            {
                bitmap = dynamic_cast<CBitmapRes*>(GetRes("wizard.bmp"));
                if (m_frameCount < 50)
                    fade = (float)m_frameCount * 0.02f;
                if (m_frameCount > 100)
                    fade = (float)(150 - m_frameCount) * 0.02f;
            }
            else if (m_frameCount < 300)
            {
                bitmap = dynamic_cast<CBitmapRes*>(GetRes("sonnori.bmp"));
                if (m_frameCount < 200)
                    fade = (float)(m_frameCount - 150) * 0.02f;
                if (m_frameCount > 250)
                    fade = (float)(300 - m_frameCount) * 0.02f;
            }
            else
            {
                bitmap = dynamic_cast<CBitmapRes*>(GetRes("gravity.bmp"));
                if (m_frameCount < 350)
                    fade = (float)(m_frameCount - 300) * 0.02f;
                if (m_frameCount > 400)
                    fade = (float)(450 - m_frameCount) * 0.02f;
            }

            // The fade is how much white is laid over the picture.
            fade = 1.0f - fade;
            if (fade < 0.0f)
                fade = 0.0f;
            else if (fade > 1.0f)
                fade = 1.0f;

            if (g_keyPad->m_button[BUTTON_ACTION0] == KEY_PRESSED ||
                g_keyPad->m_button[BUTTON_ACTION1] == KEY_PRESSED ||
                g_mouse.m_edge[0] == KEY_PRESSED)
            {
                fade = 1.0f;
                g_sceneManager.ChangeScene(std::string("title"));
            }
            if (m_frameCount > 450)
            {
                fade = 1.0f;
                g_sceneManager.ChangeScene(std::string("title"));
            }

            m_rc->DrawBitmap(m_rc->m_centerX - 320, m_rc->m_centerY - 240, bitmap);
            m_rc->UnlockBackBuffer();
        }

        if (m_rc->BeginScene())
        {
            RECT rect;
            rect.top = m_rc->m_centerY - 240;
            rect.bottom = rect.top + 480;
            rect.left = m_rc->m_centerX - 320;
            rect.right = rect.left + 640;
            // The white overlay's alpha: the fade times -255, shifted into
            // the alpha byte and subtracted from 0x00FFFFFF (written out in
            // both screens; the exe has no helper for it).
            DWORD color = 0xFFFFFF - ((int)(fade * -255.0f) << 24);
            m_rc->FillRectGradient(&rect, color, color);
            m_rc->EndScene();
        }
        m_rc->Present();
    }
}
