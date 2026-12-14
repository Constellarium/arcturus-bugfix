// field_frame.cpp - CArcturusFrame::RunField (trial 0045C670, 7272 bytes): one
// frame of the field state (FRAME_FIELD), and the globals it keeps.
//
// The field is played with the mouse. Every frame RunField: ends a message
// that waited for a click; runs the world (actors, models, zones, the
// message window, the camera); turns the camera while the right button is
// held; draws the scene, the message frames and the warp fade; tests what is
// under the cursor (that sets m_cursor, which the party leader reads); draws
// the choose menu of the script when it is open and reads its answer; draws
// the cursor; and saves a screenshot on F9.

#include "Common.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "ArcturusActors.h"
#include "FieldScript.h"
#include "GameData.h"
#include "Input.h"
#include "PickList.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "TextRes.h"
#include "Tokenize.h"
#include "UI.h"
#include "RC.h"
#include "window.h"
#include "SceneManager.h"        // build fix: g_sceneManager
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int g_playerScreenX = 320;              // 00491CAC
int g_playerScreenY = 240;              // 00491CB0
static int g_fieldTick;                 // 00571298 frames of the field, counted and not read
static int g_menuRequest;               // 0057129C set when the party is clicked: the menu opens next frame
static int g_fieldShot = 0;             // 00491CA0 number of the last F9 screenshot

void CArcturusFrame::RunField()                 // trial 0045C670
{
    // Where the mouse was at the end of the last frame.
    int mouseY = g_mouse.m_y;
    int mouseX = g_mouse.m_x;
    g_fieldTick++;
    int turning = 0;                    // the camera is being turned with the right button
    int clickedItem = 0;                // the mouse is over a choose entry

    if (g_menuRequest != 0)
    {
        g_menuRequest = 0;
        ChangeState(FRAME_MENU);
        return;
    }
    if (IsKeyDown(VK_ESCAPE))
        g_sceneManager.ChangeScene(std::string("title"));
    if (IsKeyDown(VK_F2))
    {
        ChangeState(FRAME_MENU);
        return;
    }

    // A message that waits for a click (MSG_WAIT): a click goes on.
    if (m_msgState == MSG_WAIT)
    {
        if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
            || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED
            || g_mouse.GetLeftEdge() == KEY_PRESSED || g_mouse.GetRightEdge() == KEY_PRESSED)
        {
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED)
                g_keyPad->Consume(BUTTON_ACTION0);
            if (g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED)
                g_keyPad->Consume(BUTTON_ACTION1);
            if (m_msgInfo.empty())
            {
                // A message that was cut at the end of the box: type on.
                m_msgState = MSG_TYPE;
                m_msgTick = 0;
                m_curLine--;
            }
            else
            {
                // The info box ("msg", "getitem") is closed; whoever waited
                // for the text is told it is over.
                m_msgState = MSG_IDLE;
                m_msgTick = 0;
                m_msgInfo.erase();
                if (m_listener1)
                    m_listener1->Message(0, 0xD, 0, 0, 0);
                if (m_listener2)
                    m_listener2->Message(0, 0xD, 0, 0, 0);
                if (m_msgScript)
                    m_msgScript->Run();
                ((C3dContext*)m_context)->m_focus->Message(0, 0xD, 0, 0, 0);   // build fix: m_focus is C3dContext's
            }
            m_gotItem = -1;
        }
    }

    CArcturusContext* world = GetWorld();
    CArcturusView* view = (CArcturusView*)m_view;

    // The world runs while the screen is not fading to another place.
    if (m_choiceCount == 0 && (m_warpKind == 0 || m_warpKind == 3))
    {
        world->UpdateActors();
        world->TickEffects();
        world->TickModels();
        world->TestZones();
        UpdateMessage();
        UpdateNotice();
        UpdateHeader();
        view->Update();
    }
    if (m_warpKind == 1 || m_warpKind == 2)
        view->Update();

    // The right button alone turns the camera by the mouse movement.
    if (g_mouse.GetLeftEdge() == 0 && g_mouse.GetRightEdge() != 0 && view->m_keyLock == 0)
    {
        turning = 1;
        view->m_goal.yaw = view->m_goal.yaw - (float)g_mouse.m_dx;
    }

    if (FrameOnTime())
    {
        CRC* rc = m_rc;
        g_mouse.Poll();
        if (m_overlay == 0)
            rc->Clear(1);
        else
        {
            rc->Clear(0);
            if (rc->LockBackBuffer())
            {
                rc->DrawBitmap(0, 0, m_overlay);
                rc->UnlockBackBuffer();
            }
        }
        CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
        CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));

        if (rc->BeginScene())
        {
            g_pickList.Clear();
            view->Draw(rc);
            UpdateWarp();
            // the message window, the notice and the info box (written out here as retail)
            {
            int boxTop = rc->m_height - 0x78;

            // The message window: five lines of text in a frame 600 wide.
            if (m_msgState > 0 && ((m_msgState != 5 && m_msgState != 4) || m_curLine != 0))
            {
                int left = rc->m_centerX - 300;
                int y = boxTop + 0x14;
                DWORD color = 0xCCFFFFFF;
                {
                    rc->DrawActFrame(left, y, act, spr, m_msgFast, 0, 1.0f, 0, color);
                    for (int i = 0; i < 14; i++)
                        rc->DrawActFrame(left + 40 + i * 40, y, act, spr, m_msgFast, 1, 1.0f, 0, color);
                    rc->DrawActFrame(left + 40 + 14 * 40, y, act, spr, m_msgFast, 2, 1.0f, 0, color);
                }
                for (int row = 2; row < 5; row++)
                {
                    {
                        rc->DrawActFrame(left, (int)(row * 20.0f + (float)y), act, spr, m_msgFast, 3, 1.0f, 0, color);
                        for (int i = 0; i < 14; i++)
                            rc->DrawActFrame(left + 40 + i * 40, (int)(row * 20.0f + (float)y), act, spr, m_msgFast, 4, 1.0f, 0, color);
                        rc->DrawActFrame(left + 40 + 14 * 40, (int)(row * 20.0f + (float)y), act, spr, m_msgFast, 5, 1.0f, 0, color);
                    }
                }
                {
                    rc->DrawActFrame(left, (int)(5 * 20.0f + (float)y), act, spr, m_msgFast, 6, 1.0f, 0, color);
                    for (int i = 0; i < 14; i++)
                        rc->DrawActFrame(left + 40 + i * 40, (int)(5 * 20.0f + (float)y), act, spr, m_msgFast, 7, 1.0f, 0, color);
                    rc->DrawActFrame(left + 40 + 14 * 40, (int)(5 * 20.0f + (float)y), act, spr, m_msgFast, 8, 1.0f, 0, color);
                }
            }

            // The notice ("getgold", "header"), a box as wide as its text.
            if (m_noticeTimer != 0)
            {
                int mids = CRC::TextWidth(m_notice.c_str()) / 40;
                int left = rc->m_width / 2 - (mids + 1) * 20;
                int y = m_noticeLong * 100 + 0x35;
                {
                    rc->DrawActFrame(left, y, act, spr, 0, 0, 1.0f, 0, 0xFFFFFFFF);
                    for (int i = 0; i < mids; i++)
                        rc->DrawActFrame(left + 40 + i * 40, y, act, spr, 0, 1, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(left + 40 + mids * 40, y, act, spr, 0, 2, 1.0f, 0, 0xFFFFFFFF);
                }
                {
                    rc->DrawActFrame(left, (int)((float)y + 16.5f), act, spr, 0, 6, 1.0f, 0, 0xFFFFFFFF);
                    for (int i = 0; i < mids; i++)
                        rc->DrawActFrame(left + 40 + i * 40, (int)((float)y + 16.5f), act, spr, 0, 7, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(left + 40 + mids * 40, (int)((float)y + 16.5f), act, spr, 0, 8, 1.0f, 0, 0xFFFFFFFF);
                }
            }

            // The info box ("msg", "getitem").
            if (!m_msgInfo.empty())
            {
                int mids = CRC::TextWidth(m_msgInfo.c_str()) / 40;
                int left = rc->m_width / 2 - (mids + 1) * 20;
                {
                    rc->DrawActFrame(left, 0x99, act, spr, 0, 0, 1.0f, 0, 0xFFFFFFFF);
                    for (int i = 0; i < mids; i++)
                        rc->DrawActFrame(left + 40 + i * 40, 0x99, act, spr, 0, 1, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(left + 40 + mids * 40, 0x99, act, spr, 0, 2, 1.0f, 0, 0xFFFFFFFF);
                }
                {
                    rc->DrawActFrame(left, 0xA9, act, spr, 0, 6, 1.0f, 0, 0xFFFFFFFF);
                    for (int i = 0; i < mids; i++)
                        rc->DrawActFrame(left + 40 + i * 40, 0xA9, act, spr, 0, 7, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(left + 40 + mids * 40, 0xA9, act, spr, 0, 8, 1.0f, 0, 0xFFFFFFFF);
                }
            }
            }

            if (turning)
                m_cursor = 5;
            else
            {
                // What is under the cursor, and how far it is from the leader.
                CActor* hitActor;
                CActor* hitModel;
                int hit = g_pickList.HitTest(mouseX, mouseY, &hitActor, &hitModel);
                float dist = (float)sqrt((double)((g_playerScreenX - mouseX) * (g_playerScreenX - mouseX)
                                                  + (mouseY - g_playerScreenY) * (mouseY - g_playerScreenY)));
                switch (hit)
                {
                case 0:
                    if (dist <= 200.0f)
                        m_cursor = 0;
                    else
                        m_cursor = 3;
                    break;
                case 1:
                    // The party: a click opens the menu.
                    if (g_mouse.GetLeftEdge() == 0)
                        m_cursor = 4;
                    else if (g_mouse.GetLeftEdge() == 1 && m_msgState == 0 && m_choiceCount == 0)
                        g_menuRequest = 1;
                    break;
                case 2:
                    if (150.0f <= dist)
                        m_cursor = 0;
                    else
                    {
                        m_cursor = 1;
                        m_pickActor = hitActor;
                    }
                    break;
                case 3:
                    if (150.0f <= dist)
                        m_cursor = 0;
                    else
                    {
                        m_cursor = 2;
                        m_pickModel = hitModel;
                    }
                    break;
                }
            }
            rc->EndScene();
        }

        if (m_choiceCount == 0)
            {
            if (m_choiceCount == 0)
            {
                if (m_noticeTimer != 0 && rc->LockBackBuffer())
                {
                    rc->DrawTextInverse((rc->m_width - CRC::TextWidth(m_notice.c_str())) / 2,
                                        m_noticeLong * 100 + 0x21, m_notice.c_str(), 0);
                    rc->UnlockBackBuffer();
                }
                if (m_choiceCount == 0)
                {
                    if (!m_msgInfo.empty() && rc->LockBackBuffer())
                    {
                        int width = CRC::TextWidth(m_msgInfo.c_str());
                        if (m_gotItem == -1)
                            rc->DrawTextInverse((rc->m_width - width) / 2, 0x85, m_msgInfo.c_str(), 0);
                        else
                        {
                            rc->DrawTextInverse((rc->m_width - width) / 2 + 15, 0x85, m_msgInfo.c_str(), 0);
                            char name[80];
                            sprintf(name, "Item\\%s", g_items[m_gotItem].m_picture);
                            CBitmapRes* picture = dynamic_cast<CBitmapRes*>(GetRes(std::string(name)));
                            rc->DrawBitmap((rc->m_width - width) / 2 - 10, 0x85, picture);
                        }
                        rc->UnlockBackBuffer();
                    }
                }
            }

            // The message text and the speaker's picture.
            if (m_msgState > 1 && m_msgState != 4 && rc->LockBackBuffer())
            {
                if (!m_speaker.empty())
                {
                    CBitmapRes* face = dynamic_cast<CBitmapRes*>(GetRes(m_speaker));
                    rc->DrawBitmap(rc->m_width - 0x140, rc->m_height - 0x1E0, face);
                }
                int boxTop = rc->m_height - 0x78;
                if (m_msgState == 3 || m_msgState == 6)
                {
                    // Scrolling one line up (m_msgTick counts the pixels / 2).
                    for (int i = 0; i < 5; i++)
                        rc->DrawTextInverse(rc->m_centerX - 0x122, boxTop + 3 + (i * 10 - m_msgTick) * 2,
                                            m_line[i].c_str(), 1);
                }
                else
                {
                    for (int i = 0; i <= m_curLine; i++)
                        rc->DrawTextInverse(rc->m_centerX - 0x122, boxTop + 3 + i * 20, m_line[i].c_str(), 1);
                }
                rc->UnlockBackBuffer();
            }
            }
        else
        {
            // The choose menu: a frame at the right of the screen as wide as
            // its longest entry and a line (20 pixels) for each entry.
            if (rc->BeginScene())
            {
                int maxWidth = 0;
                for (int i = 0; i < m_choiceCount; i++)
                {
                    if (maxWidth < CRC::TextWidth(m_choices[i].c_str()))
                        maxWidth = CRC::TextWidth(m_choices[i].c_str());
                }
                int mids = maxWidth / 40;
                {
                    rc->DrawActFrame(0x14A, 0x10E, act, spr, m_msgFast, 0, 1.0f, 0, 0xFFFFFFFF);
                    for (int i = 0; i < mids; i++)
                        rc->DrawActFrame(0x14A + 40 + i * 40, 0x10E, act, spr, m_msgFast, 1, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(0x14A + 40 + mids * 40, 0x10E, act, spr, m_msgFast, 2, 1.0f, 0, 0xFFFFFFFF);
                }
                int row = 2;
                for (; row < m_choiceCount; row++)
                {
                    rc->DrawActFrame(0x14A, (int)(row * 20.0f + 270.0f), act, spr, m_msgFast, 3, 1.0f, 0, 0xFFFFFFFF);
                    for (int i = 0; i < mids; i++)
                        rc->DrawActFrame(0x14A + 40 + i * 40, (int)(row * 20.0f + 270.0f), act, spr, m_msgFast, 4, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(0x14A + 40 + mids * 40, (int)(row * 20.0f + 270.0f), act, spr, m_msgFast, 5, 1.0f, 0, 0xFFFFFFFF);
                }
                {
                    rc->DrawActFrame(0x14A, (int)(row * 20.0f + 270.0f), act, spr, m_msgFast, 6, 1.0f, 0, 0xFFFFFFFF);
                    for (int i = 0; i < mids; i++)
                        rc->DrawActFrame(0x14A + 40 + i * 40, (int)(row * 20.0f + 270.0f), act, spr, m_msgFast, 7, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(0x14A + 40 + mids * 40, (int)(row * 20.0f + 270.0f), act, spr, m_msgFast, 8, 1.0f, 0, 0xFFFFFFFF);
                }
                rc->EndScene();
            }
            if (rc->LockBackBuffer())
            {
                for (int i = 0; i < m_choiceCount; i++)
                {
                    if (i == m_choiceCursor)
                        rc->DrawText(0x14A + 5, 0xFD + i * 20, (std::string("&r") + m_choices[i]).c_str(), 0);
                    else
                        rc->DrawTextInverse(0x14A + 5, 0xFD + i * 20, m_choices[i].c_str(), 0);
                }
                rc->UnlockBackBuffer();
            }
            if (rc->BeginScene())
            {
                rc->DrawActFrame(mouseX, mouseY, g_sprMgr.GetAct(std::string("system\\cursors.act")),
                                 g_sprMgr.GetSprite(std::string("system\\cursors.spr")), 0, 0, 1.0f, 0,
                                 0xFFFFFFFF);
                rc->EndScene();
            }
            // Over an entry: it is the one that is picked.
            int maxWidth = 0;
            for (int i = 0; i < m_choiceCount; i++)
            {
                if (maxWidth < CRC::TextWidth(m_choices[i].c_str()))
                    maxWidth = CRC::TextWidth(m_choices[i].c_str());
            }
            int left = 0x14A;
            int top = 0xFA;
            int right = maxWidth + 0x154;
            int bottom = m_choiceCount * 20 + 0x102;
            if (left < mouseX && mouseX < right && top + 5 < mouseY && mouseY < bottom - 5)
            {
                clickedItem = 1;
                m_choiceCursor = (mouseY - top - 5) / 20;
            }
            else
                clickedItem = 0;
        }

        // The wait arrow, and the cursor.
        if (rc->BeginScene())
        {
            if (m_msgState == MSG_WAIT || m_msgState == MSG_DONE)
                DrawWaitCursor(rc, rc->m_width - 0x28, rc->m_height - 0x1E);
            if (m_msgState != 0)
                m_cursor = 6;
            else if (m_choiceCount != 0)
                m_cursor = 7;
            if (m_choiceCount == 0 && m_warpKind == 0)
            {
                int kind = m_cursor;
                int angle = 0;
                int action;
                if (kind == 0 || kind == 3)
                {
                    // Pointing away from the leader.
                    angle = (int)(atan2((double)(mouseX - g_playerScreenX),
                                        (double)(g_playerScreenY - mouseY)) * 57.29579f);
                    action = kind;
                }
                else if (kind == 6)
                    action = 1;
                else if (kind == 7)
                    action = 2;
                else
                    action = kind;
                rc->DrawActFrame(mouseX, mouseY, g_sprMgr.GetAct(std::string("system\\cursors.act")),
                                 g_sprMgr.GetSprite(std::string("system\\cursors.spr")), action, 0, 1.0f,
                                 angle, 0xFFFFFFFF);
            }
            rc->EndScene();
        }

        if (IsKeyDown(VK_F9))
        {
            char file[80];
            g_fieldShot++;
            sprintf(file, "screen%d.bmp", g_fieldShot);
            rc->SaveScreenshot(file);
        }
        rc->Present();
    }

    // The choose menu is answered with the keys or a click.
    if (m_choiceCount != 0)
    {
        int count = m_choiceCount;
        if (g_keyPad->GetButton(BUTTON_UP) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_UP) == KEY_DOUBLE)
        {
            int at = count;
            if (m_choiceCursor > 0)
                at = m_choiceCursor;
            m_choiceCursor = at - 1;
        }
        if (g_keyPad->GetButton(BUTTON_DOWN) == KEY_PRESSED || g_keyPad->GetButton(BUTTON_DOWN) == KEY_DOUBLE)
        {
            if (m_choiceCursor < count - 1)
                m_choiceCursor++;
            else
                m_choiceCursor = 0;
        }
        if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
            || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED
            || (g_mouse.GetLeftEdge() == KEY_PRESSED && clickedItem != 0))
        {
            // Find the "case" line of the chosen entry after the "choose" and
            // go on from there.
            m_choiceCount = 0;
            CTokenizer tok;
            CTextRes* script = dynamic_cast<CTextRes*>(GetByType("scr"));
            for (int line = m_choiceLine % 10000;
                 !script->m_lines.empty() && line < (int)script->m_lines.size(); line++)
            {
                tok.Tokenize(script->GetLine(line));
                tok.ToLowerAll();
                if (tok[0].compare("case") == 0 && atoi(tok[1].c_str()) - 1 == m_choiceCursor)
                {
                    std::string owner = m_choiceOwner;
                    RunScript(line + (m_choiceLine / 10000) * 2500, owner);
                    break;
                }
            }
        }
    }
    WaitForNextFrame();
}
