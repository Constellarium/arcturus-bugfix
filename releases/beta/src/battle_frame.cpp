// battle_frame.cpp - CArcturusFrame::RunBattle (trial 0044DC60, 10,693 bytes): one
// frame of the battle (FRAME_BATTLE). The world's battle objects do the
// fighting (CArcturusContext::UpdateBattle / TickBattle); the frame ends
// the battle, runs the menu or the target choice, draws the scene and the
// screen's information: the hit counter, the three members' portraits with
// their point bars, the aimed foe or member, the time bar at the top and
// the menu windows.

#include "Common.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "BattleActors.h"
#include "GameData.h"
#include "Input.h"
#include "PickList.h"
#include "ResPal.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "UI.h"
#include "RC.h"
#include "window.h"
#include "SceneManager.h"        // build fix: g_sceneManager
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int g_battleFrame;               // 00570DDC frames of the battle, counted and not read
static int g_battleTick;                // 00570DE0 frames of the battle, for the blinking
static int g_battleShot = 0;            // 004911EC number of the last F9 screenshot

void CArcturusFrame::RunBattle()                // trial 0044DC60
{
    // build fix: the trial's menu pages, built on first use. The trial built them
    // in RunGame; the Beta's RunGame (00461350) does not (its battle menus are g_menuTable).
    static int s_pagesBuilt = 0;
    if (!s_pagesBuilt)
    {
        g_menuPages.BuildCommandMenus();
        s_pagesBuilt = 1;
    }
    CArcturusContext* world = (CArcturusContext*)m_context;
    CArcturusView* view = (CArcturusView*)m_view;

    g_battleFrame++;
    int turning = 0;                    // the right button is turning the camera
    g_mouse.Poll();

    if (IsKeyDown(VK_ESCAPE))
    {
        m_pickDepth = 0;
        g_sceneManager.ChangeScene(std::string("title"));
        world->EndBattle();
        return;
    }
    if (world->m_foes.empty())
    {
        // Every foe is down: back to the field.
        m_pickDepth = 0;
        ChangeState(FRAME_FIELD);
        world->EndBattle();
        m_battleLeader = NULL;
        m_target = NULL;
        return;
    }
    if (world->m_party.empty())
    {
        // The party is down: the game is over.
        m_pickDepth = 0;
        g_sceneManager.ChangeScene(std::string("title"));
        world->EndBattle();
        m_battleLeader = NULL;
        m_target = NULL;
        return;
    }
    if (m_zoomTimer != 0)
        m_zoomTimer--;

    if (m_noticeTimer == 0)
    {
        if (m_menuMode == 0)
            world->UpdateBattle();
        else
            world->TickBattle();

        // The right button alone turns the camera.
        if (g_mouse.GetLeftEdge() == 0 && g_mouse.GetRightEdge() != 0 && view->m_keyLock == 0)
        {
            turning = 1;
            view->m_goal.yaw = view->m_goal.yaw - (float)g_mouse.m_dx;
        }

        switch (m_menuMode)
        {
        case 0:
        {
            // Nothing is asked: the camera looks at the member that acts
            // and the foe, closer when a hit is coming.
            float yaw = view->m_cur.yaw;
            CArcturusActor* foe = (CArcturusActor*)m_targets[m_targetCursor];
            CArcturusActor* leader = (CArcturusActor*)m_battleLeader;
            float offset = 35.0f - leader->Distance2d(foe->m_pos.x, foe->m_pos.z);
            if (offset < 0.0f)
                offset = 0.0f;
            float distance = 350.0f;
            if (m_zoomTimer != 0)
                distance = 190.0f;
            float span = (float)abs((int)(leader->m_pos.x - foe->m_pos.x)) * 4.86f;
            float y = leader->m_pos.y <= foe->m_pos.y ? leader->m_pos.y : foe->m_pos.y;
            if (span < distance)
                span = distance;
            float turn = yaw * 0.017453289f;
            view->UpdateBattleAt((leader->m_pos.x + foe->m_pos.x) * 0.5f + -offset * (float)sin(turn), y,
                                 (leader->m_pos.z + foe->m_pos.z) * 0.5f + offset * (float)cos(turn), span);
            break;
        }
        case 1: case 3: case 5: case 6: case 7: case 8: case 9:
        case 10: case 11: case 12: case 13: case 14:
            RunBattleMenu();
            break;
        case 2:
        {
            int hit = PickTarget();
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
                || (g_mouse.GetLeftEdge() == KEY_PRESSED && hit != 0))
            {
                m_menuMode = 0;
                m_menuActor->Message(NULL, 0x2710, (int)m_targets[m_targetCursor], 0, 0);
                m_target = m_targets[m_targetCursor];
            }
            break;
        }
        case 4:
        {
            int hit = PickTarget();
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
                || (g_mouse.GetLeftEdge() == KEY_PRESSED && hit != 0))
            {
                m_menuMode = 0;
                m_menuActor->Message(NULL, 0x2711, (int)m_targets[m_targetCursor], m_menuScroll + m_menuCursor, 0);
                m_target = m_targets[m_targetCursor];
            }
            break;
        }
        case 0xF:
        {
            float x, z;
            PickAim(&x, &z);
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED || g_mouse.GetLeftEdge() == KEY_PRESSED)
            {
                m_menuMode = 0;
                m_pickDepth = 0;
                m_menuActor->Message(NULL, 0x2720, (int)x, (int)z, 0);
                m_aimDZ = 0;
                m_aimDX = 0;
            }
            break;
        }
        case 0x10:
        {
            int hit = PickTarget();
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
                || (g_mouse.GetLeftEdge() == KEY_PRESSED && hit != 0))
            {
                m_menuMode = 0;
                m_target = NULL;
                m_menuActor->Message(NULL, 0x2721, (int)m_targets[m_targetCursor], m_menuScroll + m_menuCursor, 0);
            }
            break;
        }
        case 0x11:
        {
            float x, z;
            PickAim(&x, &z);
            if ((g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED || g_mouse.GetLeftEdge() == KEY_PRESSED)
                && world->m_attr->GetType(x, z) != 1)
            {
                m_menuMode = 0x10;
                m_pickDepth = 0;
                m_menuActor->Message(NULL, 0x2722, (int)x, (int)z, 0);
                m_aimDZ = 0;
                m_aimDX = 0;
                BuildTargets(1);
            }
            break;
        }
        case 0x12:
        {
            int hit = PickTarget();
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
                || (g_mouse.GetLeftEdge() == KEY_PRESSED && hit != 0))
            {
                m_menuMode = 0;
                m_menuActor->Message(NULL, 0x2724, (int)m_targets[m_targetCursor], m_menuScroll + m_menuCursor, 0);
                m_target = m_targets[m_targetCursor];
            }
            break;
        }
        case 0x13:
        {
            float x, z;
            PickAim(&x, &z);
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED || g_mouse.GetLeftEdge() == KEY_PRESSED)
            {
                m_menuMode = 0;
                m_pickDepth = 0;
                m_menuActor->Message(NULL, 0x272A, (int)x, (int)z, 0);
                m_menuActor->Message(NULL, 0x2711, (int)m_targets[m_targetCursor], m_menuScroll + m_menuCursor, 0);
                m_aimDZ = 0;
                m_aimDX = 0;
            }
            break;
        }
        case 0x14:
        {
            int hit = PickTarget();
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
                || (g_mouse.GetLeftEdge() == KEY_PRESSED && hit != 0))
            {
                m_menuMode = 0;
                m_menuActor->Message(NULL, 0x2721, (int)m_targets[m_targetCursor], m_menuScroll + m_menuCursor, 0);
                m_target = m_targets[m_targetCursor];
            }
            break;
        }
        }
        if (world->m_battle.empty())
            return;
    }
    else
        UpdateNoticeCamera();

    g_battleTick++;
    if (m_flashDelay != 0)
        m_flashDelay--;
    if (m_damageTimer != 0 && m_menuMode == 0)
        m_damageTimer--;
    if (m_damageTimer == 0)
        m_damage = 0;
    if (IsTargetMode(m_menuMode) || IsAllyMode(m_menuMode))
        ((CBattleActor*)m_targets[m_targetCursor])->m_marker = 10;

    if (FrameOnTime())
    {
        CRC* rc = m_rc;
        if (m_menuMode == 0 && m_flashCount != 0 && m_flashDelay == 0)
        {
            // A flash (Message code 7): the whole screen white, or red.
            RECT rect;
            rect.left = 0;
            rect.top = 0;
            rect.right = rc->m_width;
            rect.bottom = rc->m_height;
            if (rc->BeginScene())
            {
                if (m_flashRed == 0)
                    rc->FillRectGradient(&rect, 0xFFFFFFFF, 0xFFFFFFFF);
                else
                    rc->FillRectGradient(&rect, 0xFFFF0000, 0xFFFF0000);
                rc->EndScene();
            }
            m_flashCount--;
        }
        else
        {
            rc->Clear(0);
            int height = rc->m_height;
            if (rc->BeginScene())
            {
                g_pickList.Clear();
                view->DrawBattle(rc);
                rc->Flush();

                // The hit counter, at the top left of the party.
                if (m_damageTimer > 0 && m_damage > 1)
                {
                    CActRes* tact = g_sprMgr.GetAct(std::string("system/battletext.act"));
                    CSprRes* tspr = g_sprMgr.GetSprite(std::string("system/battletext.spr"));
                    int n = m_damage;
                    int hundreds, tens, ones;
                    if (n < 1000)
                    {
                        if (n < 100)
                        {
                            hundreds = 0;
                            if (n < 10)
                                tens = 0;
                            else
                                tens = n / 10;
                        }
                        else
                        {
                            hundreds = n / 100;
                            tens = (n % 100) / 10;
                        }
                        ones = n % 10;
                    }
                    else
                    {
                        tens = 9;
                        hundreds = 9;
                        ones = 9;
                    }
                    if (hundreds != 0)
                        rc->DrawActFrame(0xD, 0xA9, tact, tspr, 1, hundreds, 1.0f, 0, 0xFFFFFFFF);
                    int digits = hundreds != 0 ? 1 : 0;
                    if (tens != 0)
                    {
                        rc->DrawActFrame(digits * 0x13 + 0xD, 0xA9, tact, tspr, 1, tens, 1.0f, 0, 0xFFFFFFFF);
                        digits++;
                    }
                    rc->DrawActFrame(digits * 0x13 + 0xD, 0xA9, tact, tspr, 1, ones, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(digits * 0x13 + 0x4E, 0xA9, tact, tspr, 2, 0, 1.0f, 0, 0xFFFFFFFF);
                }

                CActRes* bact = g_sprMgr.GetAct(std::string("system/battle.act"));
                CSprRes* bspr = g_sprMgr.GetSprite(std::string("system/battle.spr"));

                // The party's portraits and bars, 120 pixels apart.
                for (std::list<CActor*>::iterator it = world->m_party.begin(); it != world->m_party.end(); ++it)
                {
                    CBattlePlayer* member = (CBattlePlayer*)*it;
                    CCharacter* ch = member->m_char;
                    int base = member->m_index * 0x78;
                    int kind;
                    if (member->m_charIndex == 0)
                        kind = 0;
                    else if (member->m_charIndex == 6)
                        kind = 1;
                    else
                        kind = 2;
                    rc->DrawActFrame(base + 0x46, height - 0x14, bact, bspr, kind, 0, 1.0f, 0, 0xFFFFFFFF);

                    // The three kinds of magic points.
                    int right = base + 0x74;
                    for (int k = 0; k < 3; k++)
                    {
                        int frame = 0x16 - (ch->m_mp[k][0] * 0x16) / ch->m_mp[k][1];
                        rc->DrawActFrame(right, height - 0x5C + k * 0x10, bact, bspr, 5, frame, 1.0f, 0, 0xFFFFFFFF);
                        rc->DrawActFrame(right, height - 0x5B + k * 0x10, bact, bspr, 5, frame, 1.0f, 0, 0xFFFFFFFF);
                    }

                    // Skill points: the part of the bar that is gone is covered black,
                    // or the whole bar flashes white.
                    RECT bar;
                    if (member->m_flashBp != 0 && (g_battleTick / 5) % 2 == 0)
                    {
                        bar.left = base + 0x16;
                        bar.top = height - 0x2F;
                        bar.right = right;
                        bar.bottom = height - 0x2C;
                        rc->FillRectGradient(&bar, 0xFFFFFFFF, 0xFFFFFFFF);
                    }
                    else
                    {
                        bar.left = (ch->m_bp * 0x5E) / ch->m_maxBp + 0x17 + base;
                        bar.top = height - 0x2F;
                        bar.right = base + 0x75;
                        bar.bottom = height - 0x2C;
                        rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);
                    }
                    // Hit points, the same.
                    if (member->m_flashHp != 0 && (g_battleTick / 5) % 2 == 0)
                    {
                        bar.left = base + 0x16;
                        bar.top = height - 0x21;
                        bar.right = right;
                        bar.bottom = height - 0x1E;
                        rc->FillRectGradient(&bar, 0xFFFFFFFF, 0xFFFFFFFF);
                    }
                    else
                    {
                        bar.left = (ch->m_hp * 0x5E) / ch->m_maxHp + 0x17 + base;
                        bar.top = height - 0x21;
                        bar.right = base + 0x75;
                        bar.bottom = height - 0x1E;
                        rc->FillRectGradient(&bar, 0xFF000000, 0xFF000000);
                    }
                    DrawNumber(rc, base + 0x56, height - 0x21, ch->m_bp, 1);
                    DrawNumber(rc, base + 0x69, height - 0x21, ch->m_maxBp, 0);
                    DrawNumber(rc, base + 0x56, height - 0x13, ch->m_hp, 1);
                    DrawNumber(rc, base + 0x69, height - 0x13, ch->m_maxHp, 0);
                }

                // The member the menu is for (or that acts): a big portrait and the
                // special gauge at the top left.
                if (m_battleLeader != NULL)
                {
                    CBattlePlayer* who = (CBattlePlayer*)(IsMenuMode(m_menuMode) ? m_menuActor : m_battleLeader);
                    CCharacter* ch = who->m_char;
                    CActRes* pact = g_sprMgr.GetAct(std::string(ch->m_name) + std::string(".act"));
                    CSprRes* pspr = g_sprMgr.GetSprite(std::string(ch->m_name) + std::string(".spr"));
                    rc->DrawActFrame(0x3C, 0x5A, pact, pspr, 0, 0, 1.0f, 0, 0xFFFFFFFF);
                    rc->DrawActFrame(0x17, 0x68, bact, bspr, 0x1A, 0, 1.0f, 0, 0xFFFFFFFF);
                    RECT gauge;
                    gauge.left = 0x19;
                    gauge.top = 0x60;
                    gauge.right = 0x5C;
                    gauge.bottom = 0x65;
                    rc->FillRectGradient(&gauge, 0x88888888, 0x88888888);
                    gauge.left = 0x19;
                    gauge.right = (ch->m_special * 0x44) / 100 + 0x18;
                    if (0x5B < gauge.right)
                        gauge.right = 0x5C;
                    int action, frame;
                    if (ch->m_special == 100)
                    {
                        if ((g_battleTick / 5) % 2 == 0)
                            rc->FillRectGradient(&gauge, 0xAAFF0000, 0xAAFF0000);
                        frame = rand() % 2;
                        action = 0x1C;
                    }
                    else
                    {
                        rc->FillRectGradient(&gauge, 0xAAFF0000, 0xAAFF0000);
                        frame = 0;
                        action = 0x1B;
                    }
                    rc->DrawActFrame(0x17, 0x68, bact, bspr, action, frame, 1.0f, 0, 0xFFFFFFFF);
                }

                // The one that is aimed at: a foe's picture and hit points, or a
                // member's points.
                if (m_target != NULL)
                {
                    if (!IsAllyMode(m_menuMode))
                    {
                        if (IsTargetMode(m_menuMode))
                        {
                            CBattleEnemy* foe = (CBattleEnemy*)m_targets[m_targetCursor];
                            CMonsterInfo* info = &g_monsters[FindMonster(foe->m_name.c_str())];
                            CActRes* fact = g_sprMgr.GetAct(std::string(info->m_actName));
                            CSprRes* fspr = g_sprMgr.GetSprite(std::string(info->m_sprName));
                            rc->DrawActFrame(0x230, 0x55, fact, fspr, 0, 0, 1.0f, 0, 0xFFFFFFFF);
                            DrawNumber(rc, 0x218, 0x81, foe->m_slot->m_hp, 1);
                            DrawSmallText(rc, 0x229, 0x81, "/", 0);
                            DrawNumber(rc, 0x236, 0x81, foe->m_slot->m_maxHp, 0);
                            rc->DrawActFrame(0x214, 0x72, bact, bspr, foe->m_index + 0xF, 0, 1.0f, 0, 0xFFFFFFFF);
                        }
                    }
                    else
                    {
                        CBattlePlayer* ally = (CBattlePlayer*)m_targets[m_targetCursor];
                        CCharacter* ch = ally->m_char;
                        CActRes* aact = g_sprMgr.GetAct(std::string(ch->m_name) + std::string(".act"));
                        CSprRes* aspr = g_sprMgr.GetSprite(std::string(ch->m_name) + std::string(".spr"));
                        rc->DrawActFrame(0x226, 0x5F, aact, aspr, 0, 0, 1.0f, 0, 0xFFFFFFFF);
                        DrawSmallText(rc, 0x203, 0x6D, "B.P.", 0);
                        DrawNumber(rc, 0x21F, 0x6D, ch->m_bp, 1);
                        DrawSmallText(rc, 0x22E, 0x6D, "/", 0);
                        DrawNumber(rc, 0x239, 0x6D, ch->m_maxBp, 0);
                        DrawSmallText(rc, 0x203, 0x7C, "H.P.", 0);
                        DrawNumber(rc, 0x21F, 0x7C, ch->m_hp, 1);
                        DrawSmallText(rc, 0x22E, 0x7C, "/", 0);
                        DrawNumber(rc, 0x239, 0x7C, ch->m_maxHp, 0);
                    }
                }

                // The time bar at the top: the party's markers run to the right
                // from 160, the foes' to the left from 490.
                RECT strip;
                strip.left = 0x97;
                strip.top = 0x36;
                strip.right = 0x120;
                strip.bottom = 0x41;
                rc->FillRectGradient(&strip, 0xAF0000FF, 0xBFFF00FF);
                strip.left = 0x160;
                strip.right = 0x1EB;
                rc->FillRectGradient(&strip, 0xBFFF00FF, 0xAF0000FF);
                rc->DrawActFrame(0x97, 0x40, bact, bspr, 3, 0, 1.0f, 0, 0xFFFFFFFF);
                rc->DrawActFrame(0x1EA, 0x40, bact, bspr, 4, 0, 1.0f, 0, 0xFFFFFFFF);
                rc->DrawActFrame(0x140, 0x40, bact, bspr, 0x19, 0, 1.0f, 0, 0xFFFFFFFF);
                if (m_menuMode == 0)
                    rc->DrawActFrame(0x141, 0x43, bact, bspr, 0x1E, 0, 1.0f, 0, 0xFFFFFFFF);
                else
                    rc->DrawActFrame(0x140, 0x36, bact, bspr, 0x1D, 0, 1.0f, 0, 0xFFFFFFFF);

                for (it = world->m_party.begin(); it != world->m_party.end(); ++it)   // build fix: VC6 keeps the earlier for-variable in scope
                {
                    CBattlePlayer* member = (CBattlePlayer*)*it;
                    int who = member->m_charIndex;
                    if (who < 9 && who >= 0)
                    {
                        float gauge = member->m_gauge;
                        int x;
                        switch (member->m_state)        // the time bar: the marker by state and gauge (in place, retail)
                        {
                        case 10000:
                        case 0x2718:
                            x = (int)(gauge * 110.0f * 0.01f + 160.0f);
                            break;
                        case 0x2713:
                            if (member->m_xE8 == 2)
                                x = (int)(gauge * 110.0f * 0.01f + 160.0f);
                            else
                                x = 0x140;
                            break;
                        case 0x2717: case 0x271B: case 0x2723: case 0x2724: case 0x2725: case 0x2726: case 0x2727: case 0x2728:
                            x = 0xA0;
                            break;
                        default:
                            x = 0x140;
                            break;
                        }
                        if (gauge < 100.0f)
                            rc->DrawActFrame(x, 0x40, bact, bspr, who + 6, 0, 1.0f, 0, 0xFFFFFFFF);
                        else
                            rc->DrawActFrame(0x140, 0x40, bact, bspr, who + 6, 0, 1.0f, 0, 0xFFFFFFFF);
                    }
                }
                for (it = world->m_foes.begin(); it != world->m_foes.end(); ++it)   // build fix: VC6 keeps the earlier for-variable in scope
                {
                    CBattleEnemy* foe = (CBattleEnemy*)*it;
                    int x;
                    switch (foe->m_state)
                    {
                    case 10000:
                    case 0x2718:
                        x = (int)(490.0f - foe->m_gauge * 120.0f * 0.01f);
                        break;
                    case 0x271B: case 0x2734: case 0x2736:
                        x = 0x1EA;
                        break;
                    default:
                        x = 0x173;
                        break;
                    }
                    CActor* aimed = m_targets[m_targetCursor];
                    // (the foe that is aimed at is drawn last, below)
                    if (aimed != foe || !IsTargetMode(m_menuMode))
                    {
                        foe->DrawIcon(rc, x, 0x39, 0);
                        rc->DrawActFrame(x, 0x40, bact, bspr, foe->m_index + 0xF, 0, 1.0f, 0, 0xFFFFFFFF);
                    }
                }
                if (IsTargetMode(m_menuMode))
                {
                    CBattleEnemy* foe = (CBattleEnemy*)m_targets[m_targetCursor];
                    int x;
                    switch (foe->m_state)
                    {
                    case 10000:
                    case 0x2718:
                        x = (int)(490.0f - foe->m_gauge * 120.0f * 0.01f);
                        break;
                    case 0x271B: case 0x2734: case 0x2736:
                        x = 0x1EA;
                        break;
                    default:
                        x = 0x173;
                        break;
                    }
                    foe->DrawIcon(rc, x, 0x39, 1);
                    rc->DrawActFrame(x, 0x40, bact, bspr, foe->m_index + 0xF, 0, 1.0f, 0, 0xFFFFFFFF);
                }
                rc->EndScene();
            }

            // The faces of the party over the portraits (a bitmap, drawn by the
            // software layer).
            if (rc->LockBackBuffer())
            {
                for (std::list<CActor*>::iterator it = world->m_party.begin(); it != world->m_party.end(); ++it)
                {
                    CBattlePlayer* member = (CBattlePlayer*)*it;
                    std::string file = std::string("UserInterface\\") + g_gameData.m_chars[member->m_charIndex].m_name
                                       + std::string("_face.bmp");
                    CBitmapRes* face = dynamic_cast<CBitmapRes*>(GetRes(file));
                    rc->DrawBitmap(member->m_index * 0x78 + 0x19, height - 0x66, face);
                }
                rc->UnlockBackBuffer();
            }

            // The menu windows' frames.
            if (rc->BeginScene())
            {
                switch (m_menuMode)
                {
                case 1:
                case 0xD:
                case 10:
                case 0xE:
                    DrawMenuFrame(m_menuX, m_menuY, m_menuCols, m_menuRows);
                    DrawScrollBar();
                    if (m_menuScroll + m_menuCursor == 2)
                    {
                        // Entry 2 opens a page: an arrow at it and a preview window beside.
                        CActRes* wact = g_sprMgr.GetAct(std::string("system/widget.act"));
                        CSprRes* wspr = g_sprMgr.GetSprite(std::string("system/widget.spr"));
                        rc->DrawActFrame(m_menuX - 0x14 + m_menuCols * 0x14, m_menuY - 2 + m_menuCursor * 0x14,
                                         wact, wspr, 4, 1, 1.0f, 0, 0xFFFFFFFF);
                        m_previewCols = 5;
                        m_previewX = m_menuX + 0x27 + m_menuCols * 0x14;
                        m_previewY = m_menuY + m_menuCursor * 0x14;
                        if (m_menuMode == 1 || m_menuMode == 0xD)
                        {
                            int page = -1;
                            switch (m_tab)
                            {
                            case 0:
                                page = 3;
                                break;
                            case 1:
                                page = 7;
                                break;
                            case 2:
                                page = 8;
                                break;
                            case 3:
                                page = 9;
                                break;
                            }
                            if (page != -1)
                                m_previewRows = PageRows(page);
                        }
                        else
                            m_previewRows = PageRows(0xB);
                        if (6 < m_previewRows)
                            m_previewRows = 6;
                        ClampMenus();
                        DrawMenuFrame(m_previewX, m_previewY, m_previewCols, m_previewRows);
                    }
                    break;
                case 3:
                case 5:
                case 7:
                case 8:
                case 9:
                case 0xB:
                    DrawMenuFrame(m_subX, m_subY, m_subCols, m_subRows);
                    DrawMenuFrame(m_menuX, m_menuY, m_menuCols, m_menuRows);
                    DrawScrollBar();
                    break;
                case 6:
                case 0xC:
                    DrawMenuFrame(m_menuX, m_menuY, m_menuCols, m_menuRows);
                    DrawScrollBar();
                    break;
                }
                rc->EndScene();
            }

            // Their texts.
            if (rc->LockBackBuffer())
            {
                switch (m_menuMode)
                {
                case 1:
                case 0xD:
                case 10:
                case 0xE:
                    DrawMenuTexts();
                    if (m_menuScroll + m_menuCursor == 2)
                    {
                        int page = 0xB;
                        const char* file = NULL;
                        if (m_menuMode == 1 || m_menuMode == 0xD)
                        {
                            switch (m_tab)
                            {
                            case 0:
                                page = 3;
                                file = "UserInterface\\tab00.bmp";
                                break;
                            case 1:
                                page = 7;
                                file = "UserInterface\\tab01.bmp";
                                break;
                            case 2:
                                page = 8;
                                file = "UserInterface\\tab02.bmp";
                                break;
                            case 3:
                                page = 9;
                                file = "UserInterface\\tab03.bmp";
                                break;
                            default:
                                page = -1;
                                break;
                            }
                        }
                        if (page != -1)
                        {
                            DrawPageTexts(m_previewX, m_previewY, m_previewCols, m_previewRows, page);
                            if (file != NULL)
                            {
                                CBitmapRes* tab = dynamic_cast<CBitmapRes*>(GetRes(std::string(file)));
                                rc->DrawBitmap(m_previewX, m_previewY + m_previewRows * 0x14, tab);
                            }
                        }
                    }
                    break;
                case 3:
                case 7:
                case 8:
                case 9:
                {
                    DrawSubTexts();
                    DrawMenuTexts();
                    const char* file = m_menuMode == 3 ? "UserInterface\\tab00.bmp"
                                     : m_menuMode == 7 ? "UserInterface\\tab01.bmp"
                                     : m_menuMode == 8 ? "UserInterface\\tab02.bmp"
                                     :                   "UserInterface\\tab03.bmp";
                    CBitmapRes* tab = dynamic_cast<CBitmapRes*>(GetRes(std::string(file)));
                    rc->DrawBitmap(m_menuX, m_menuY + m_menuRows * 0x14, tab);
                    break;
                }
                case 5:
                case 0xB:
                    DrawSubTexts();
                    DrawMenuTexts();
                    break;
                case 6:
                case 0xC:
                    DrawMenuTexts();
                    break;
                }
                rc->UnlockBackBuffer();
            }

            if (m_noticeTimer != 0)
                DrawNotice();

            // The mouse cursor, and a marker over the aimed actor that blinks.
            if (rc->BeginScene())
            {
                rc->DrawActFrame(g_mouse.m_x, g_mouse.m_y, g_sprMgr.GetAct(std::string("system\\cursors.act")),
                                 g_sprMgr.GetSprite(std::string("system\\cursors.spr")), turning ? 5 : 2, 0,
                                 1.0f, 0, 0xFFFFFFFF);
                if (IsAllyMode(m_menuMode) || IsTargetMode(m_menuMode))
                {
                    CBattleActor* aimed = (CBattleActor*)m_targets[m_targetCursor];
                    if (aimed != NULL)
                    {
                        aimed->m_marker = 10;
                        if ((g_battleTick / 7) % 2 == 0)
                        {
                            for (CPickList::iterator it = g_pickList.begin(); it != g_pickList.end(); ++it)
                            {
                                CPickRect* r = *it;
                                if (r->object == aimed)
                                    rc->DrawActFrame((r->x0 + r->x1) / 2, r->y1,
                                                     g_sprMgr.GetAct(std::string("system/cursors.act")),
                                                     g_sprMgr.GetSprite(std::string("system/cursors.spr")), 0, 0,
                                                     1.0f, 0, 0xFFFFFFFF);
                            }
                        }
                    }
                }
                rc->EndScene();
            }
        }

        if (IsKeyDown(VK_F9))
        {
            char file[20];
            g_battleShot++;
            sprintf(file, "screen%d.bmp", g_battleShot);
            rc->SaveScreenshot(file);
        }
        rc->Present();
    }
    WaitForNextFrame();
}
