// macro_frame.cpp - the cut scene player of CArcturusFrame (state
// FRAME_MACRO): SeekMacro (0045E230 (trial 00456880)) and RunMacro (trial 00456A30, 11813 bytes).
//
// A cut scene (CMacroRes) was turned into m_schedule by ChangeState: every
// command of every channel under the key frame * 12 + step. RunMacro walks
// that map one command at a time. Each pass of its loop is one frame; the
// command that is due when m_macroTick reaches its key is run and the
// iterator moves on, the tick only goes up while no command is due.
// `who` is the cut scene actor of the command's channel (CMacroActor); the
// commands that act on it do not test for a missing one, as in the field
// script.
//
// The later game (src/ArcExe/macro_frame.cpp) kept this layout and added
// many commands; the trial has the short list below.

#include "Common.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "ArcturusActors.h"
#include "Actor2d.h"
#include "BattleActors.h"
#include "FieldScript.h"
#include "GameData.h"
#include "Input.h"
#include "MacroRes.h"
#include "ResPal.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "TextureMgr.h"
#include "Tokenize.h"
#include "UI.h"
#include "RC.h"
#include "window.h"
#include "SceneManager.h"        // build fix: g_sceneManager
#include <stdlib.h>
#include <stdio.h>

static int g_skipCount;                 // 00571288 frames played, counted for the fast forward
static int g_macroShot = 0;             // 00491804 number of the last F9 screenshot

// ---------------------------------------------------------------------
// SeekMacro: go to `tick`. The player only runs forward, so a tick before
// the present one starts the whole scene again (ChangeState) and runs it
// up to there without drawing (RunMacro does that while m_gotoTick is
// ahead of m_macroTick).

void CArcturusFrame::SeekMacro(int tick)        // 0045E230 (trial 00456880)
{
    if (tick < 0)
        tick = 0;
    m_gotoTick = tick;
    if (tick < m_macroTick)
    {
        // retail reads m_context here (mov edi,[ebp+8]), no call to GetWorld 00461020 (trial 00459860)
        CArcturusContext* world = (CArcturusContext*)m_context;
        world->Clear();                 // slots 4 and 3 of the context
        world->Load();
        CArcturusView* view = (CArcturusView*)m_view;
        m_gotItem = -1;
        m_fade = 0;
        m_msgState = MSG_IDLE;
        m_msgTick = 0;
        m_curLine = 0;
        m_noticeTimer = 0;
        m_noticeLong = 0;
        m_choiceCount = 0;
        m_choiceCursor = 0;
        m_ui = 0;
        m_overlay = 0;
        m_listener1 = 0;
        m_listener2 = 0;
        m_msgScript = 0;
        ChangeState(FRAME_MACRO);
        RestartFrameTimer();
        g_mouse.Reset();
        view->SetYawNow(g_startYaw);
        view->m_keyLock = atol(GetVar("norotate").c_str());
        m_gotoTick = tick;
    }
}

// ---------------------------------------------------------------------
// RunMacro: one frame of the cut scene.

void CArcturusFrame::RunMacro()                 // trial 00456A30
{
    g_mouse.Poll();
    if (IsKeyDown(VK_ESCAPE))
        g_sceneManager.ChangeScene(std::string("title"));

    for (;;)
    {
        if (m_macroState == 0)
        {
            // Past the end of the scene (unless a "moveto" is under way):
            // back to the field.
            if ((m_macro->m_length / 10) * 12 < m_macroTick && m_warpKind != 2)
            {
                RestartFrameTimer();
                GetWorld()->EndMacro();
                ChangeState(FRAME_FIELD);
                return;
            }
            if (m_macroNext == m_schedule.end() || m_macroNext->first != m_macroTick)
                m_macroTick++;
            else
            {
                CTokenizer tok;
                tok.Tokenize(m_macroNext->second.m_text);
                CArcturusView* view = (CArcturusView*)m_view;
                CArcturusContext* world = GetWorld();

                // The actor of the channel; none for a channel without a name.
                std::string id = m_macro->m_channels[m_macroNext->second.m_channel].m_id;
                CMacroActor* who;
                if (id.empty())
                    who = 0;
                else
                {
                    who = world->FindMacroActor(id);
                    if (who == 0)
                        EmptyVirtual();     // a debug message was stubbed out
                }

                if (tok[0].compare("say") == 0 || tok[0].compare("shout") == 0
                    || tok[0].compare("ear") == 0 || tok[0].compare("monologue") == 0)
                {
                    // say/shout/ear/monologue text [speaker]
                    if (tok[0].compare("say") == 0)
                        m_msgFast = 0;
                    else if (tok[0].compare("shout") == 0)
                        m_msgFast = 1;
                    else if (tok[0].compare("monologue") == 0)
                        m_msgFast = 2;
                    else if (tok[0].compare("ear") == 0)
                        m_msgFast = 2;
                    else
                        m_msgFast = 3;
                    if (tok.size() < 3)
                        m_speaker.erase();
                    else
                        m_speaker = tok[2];
                    m_msgState = (m_msgState != 0) + 1;     // open the box, or go on typing
                    m_text = tok[1];
                    m_textPos = 0;
                    m_msgTick = 0;
                    m_listener1 = 0;
                    m_listener2 = 0;
                    m_msgScript = 0;
                    m_macroState = 1;
                }
                else if (tok[0].compare("inc") == 0)
                    FieldIncVar(tok[1]);
                else if (tok[0].compare("dec") == 0)
                    FieldDecVar(tok[1]);
                else if (tok[0].compare("add") == 0)
                    FieldAddVar(tok[1], atoi(tok[2].c_str()));
                else if (tok[0].compare("sub") == 0)
                    FieldSubVar(tok[1], atoi(tok[2].c_str()));
                else if (tok[0].compare("set") == 0)
                    FieldSetVar(tok[1], atoi(tok[2].c_str()));
                else if (tok[0].compare("wait") == 0)
                    m_macroState = 2;
                else if (tok[0].compare("close") == 0)
                {
                    m_msgState = MSG_CLOSE;
                    m_msgTick = 0;
                    ClearMessage();
                }
                else if (tok[0].compare("setmovetype") == 0)
                    who->m_mode = atoi(tok[1].c_str());
                else if (tok[0].compare("setspr") == 0)
                {
                    // setspr sprite [action [frame]]: the sprite sheet and its
                    // .act file of the actor.
                    std::string name = tok[1];
                    who->m_spr = g_sprMgr.GetSprite(name);
                    name.replace(name.find("."), 4, ".act");
                    who->m_act = g_sprMgr.GetAct(name);
                    if (tok.size() > 2)
                    {
                        who->m_mode = 4;
                        if (tok.size() < 4)
                            who->Message(0, 0x13, atoi(tok[2].c_str()), 0, 0);
                        else
                            who->Message(0, 0x14, atoi(tok[2].c_str()), atoi(tok[3].c_str()), 0);
                    }
                }
                else if (tok[0].compare("dispbmp") == 0)
                {
                    m_fade = 300;
                    m_overlay = (CBitmapRes*)GetRes(std::string(tok[1].c_str()));
                }
                else if (tok[0].compare("dropitem") == 0)
                {
                    int count = 1;
                    if (tok.size() > 2)
                        count = atoi(tok[2].c_str());
                    g_gameData.m_itemCounts[FindItem(tok[1].c_str())] -= count;
                    if (g_gameData.m_itemCounts[FindItem(tok[1].c_str())] < 0)
                        ErrorBox("dropitem::minus count");
                }
                else if (tok[0].compare("dropgold") == 0)
                    g_gameData.m_gold -= atoi(tok[1].c_str());
                else if (tok[0].compare("getitem") == 0)
                {
                    // getitem name [count]: "<name> 획득" / "<name> <count>개 획득"
                    int count = 1;
                    if (tok.size() < 3)
                        m_msgInfo = tok[1] + std::string(" \xc8\xb9\xb5\xe6    ");     // " 획득    "
                    else
                    {
                        count = atoi(tok[2].c_str());
                        m_msgInfo = tok[1] + std::string(" ") + tok[2] + std::string("\xb0\xb3 \xc8\xb9\xb5\xe6");   // "개 획득"
                    }
                    g_gameData.m_itemCounts[FindItem(tok[1].c_str())] += count;
                    m_gotItem = FindItem(tok[1].c_str());
                    m_macroState = 2;
                }
                else if (tok[0].compare("getgold") == 0)
                {
                    // getgold n: "금 <n> 획득" for 100 frames.
                    int gold = atoi(tok[1].c_str());
                    m_notice = std::string("\xb1\xdd ") + tok[1] + std::string(" \xc8\xb9\xb5\xe6");   // "금 " ... " 획득"
                    m_noticeTimer = 100;
                    g_gameData.m_gold += gold;
                    m_macroState = 2;
                }
                else if (tok[0].compare("dir") == 0)
                    who->Message(0, 5, atoi(tok[1].c_str()), 0, 0);
                else if (tok[0].compare("see") == 0)
                {
                    // see name: face the cut scene actor called name.
                    CMacroActor* target = world->FindMacroActor(std::string(tok[1].c_str()));
                    if (target == 0)
                        ErrorBox(tok[1].c_str());
                    who->Message(target, 6, 0, 0, 0);
                }
                else if (tok[0].compare("shadow") == 0)
                    who->Message(0, 0x17, atoi(tok[1].c_str()), 0, 0);
                else if (tok[0].compare("show") == 0)
                    who->Message(0, 1, 0, 0, 0);
                else if (tok[0].compare("hide") == 0)
                    who->Message(0, 2, 0, 0, 0);
                else if (tok[0].compare("warp") == 0)
                {
                    // warp x z [y]: put the actor there at once (no y: on the ground).
                    if (tok.size() > 3)
                        who->Message(0, 3, atoi(tok[1].c_str()), atoi(tok[2].c_str()),
                                     (int)atof(tok[3].c_str()));
                    else
                        who->Message(0, 3, atoi(tok[1].c_str()), atoi(tok[2].c_str()), -1);
                }
                else if (tok[0].compare("move") == 0)
                    who->Message(0, 4, (int)atof(tok[1].c_str()), (int)atof(tok[2].c_str()), 0);
                else if (tok[0].compare("setspeed") == 0)
                    who->Message(0, 0xF, atoi(tok[1].c_str()), 0, 0);
                else if (tok[0].compare("action") == 0)
                    who->Message(0, 0x13, atoi(tok[1].c_str()), 0, 0);
                else if (tok[0].compare("motion") == 0)
                    who->Message(0, 0x14, atoi(tok[1].c_str()), atoi(tok[2].c_str()), 0);
                else if (tok[0].compare("playcd") == 0)
                {
                    EmptyVirtual();
                    EmptyVirtual(atoi(tok[1].c_str()));     // 00457CF3: push eax
                }
                else if (tok[0].compare("stopcd") == 0)
                    EmptyVirtual();
                else if (tok[0].compare("emotion") == 0)
                    who->Message(0, 0x15, atoi(tok[1].c_str()), 0, 0);
                else if (tok[0].compare("actionrepeat") == 0)
                    who->Message(0, 0x13, atoi(tok[1].c_str()), 0, 0);
                else if (tok[0].compare("setactspeed") == 0)
                    who->Message(0, 0x10, atoi(tok[1].c_str()), 0, 0);
                else if (tok[0].compare("msg") == 0)
                {
                    // msg text: the info box, until a click.
                    m_msgInfo = tok[1];
                    m_macroState = 2;
                }
                else if (tok[0].compare("header") == 0)
                {
                    m_noticeTimer = 100;
                    m_notice = tok[1];
                    if (tok.size() == 3)
                        m_noticeLong = 1;
                    else
                        m_noticeLong = 0;
                }
                else if (tok[0].compare("playwave") == 0)
                {
                    CWave* wave = dynamic_cast<CWave*>(GetRes(std::string(tok[1].c_str())));
                    wave->Play(0);                                  // build fix: the Beta CWave plays through FMOD (Play(0) as 00434770 calls it)
                }
                else if (tok[0].compare("focus") == 0)
                    view->m_follow = world->FindMacroActor(std::string(tok[1].c_str()));
                else if (tok[0].compare("nextangle") == 0)
                {
                    g_startYaw = (float)atoi(tok[1].c_str());
                    m_warpYaw = g_startYaw;
                }
                else if (tok[0].compare("setcamera") == 0)
                {
                    // setcamera yaw [distance [pitch]]: at once.
                    view->m_cur.yaw = (float)atoi(tok[1].c_str());
                    view->m_goal.yaw = view->m_cur.yaw;
                    if (tok.size() > 2)
                    {
                        view->m_cur.distance = (float)atoi(tok[2].c_str());
                        view->m_goal.distance = view->m_cur.distance;
                        if (tok.size() > 3)
                        {
                            view->m_cur.pitch = (float)atoi(tok[3].c_str());
                            view->m_goal.pitch = view->m_cur.pitch;
                        }
                    }
                }
                else if (tok[0].compare("movecamera") == 0)
                {
                    // movecamera yaw [distance [pitch]]: the camera moves there.
                    view->m_goal.yaw = (float)atoi(tok[1].c_str());
                    if (tok.size() > 2)
                    {
                        view->m_goal.distance = (float)atoi(tok[2].c_str());
                        if (tok.size() > 3)
                            view->m_goal.pitch = (float)atoi(tok[3].c_str());
                    }
                }
                else if (tok[0].compare("setcamerapos") == 0)
                {
                    // setcamerapos x y z: look at the point, follow nobody.
                    CVector pos((float)atof(tok[1].c_str()), (float)atof(tok[2].c_str()),
                                (float)atof(tok[3].c_str()));
                    view->m_cur.target = pos;
                    view->m_goal.target = pos;
                    view->m_follow = 0;
                }
                else if (tok[0].compare("movecamerapos") == 0)
                {
                    CVector pos((float)atof(tok[1].c_str()), (float)atof(tok[2].c_str()),
                                (float)atof(tok[3].c_str()));
                    view->m_goal.target = pos;
                    view->m_follow = 0;
                }
                else if (tok[0].compare("setcameraspeed") == 0)
                {
                    // setcameraspeed speed [yawStep [distanceStep [pitchStep]]]
                    view->m_speed = (float)atof(tok[1].c_str());
                    if (tok.size() > 2)
                    {
                        view->m_yawStep = (float)atof(tok[2].c_str());
                        if (tok.size() > 3)
                        {
                            view->m_distanceStep = (float)atof(tok[3].c_str());
                            if (tok.size() > 4)
                                view->m_pitchStep = (float)atof(tok[4].c_str());
                        }
                    }
                }
                else if (tok[0].compare("holdcamerapos") == 0)
                {
                    view->m_goal.target = view->m_cur.target;
                    view->m_follow = 0;
                }
                else if (tok[0].compare("moveto") == 0)
                {
                    // moveto map x z [y]: the same as the field script's.
                    if (tok.size() > 2)
                    {
                        g_startX = (float)atof(tok[2].c_str());
                        g_startZ = (float)atof(tok[3].c_str());
                        if (tok.size() < 5)
                            g_startY = -1.0f;
                        else
                            g_startY = (float)atof(tok[4].c_str());
                    }
                    m_warpKind = 2;
                    m_warpTime = 0;
                    m_warpX = g_startX;
                    m_warpY = g_startY;
                    m_warpZ = g_startZ;
                    m_warpMap = tok[1].c_str();
                }
                else if (tok[0] == "sysex")
                {
                    m_headerTick = 0;
                    if (tok[1] == "white")
                        m_headerState = 1;
                    else if (tok[1] == "vilname")
                    {
                        m_headerState = 2;
                        m_villageName = atoi(tok[2].c_str());
                    }
                    else if (tok[1] == "magic")
                        who->Message(0, 0x16, atoi(tok[2].c_str()), 0, 0);
                    else
                        ErrorBox("Unknown Sysex");
                }
                else if (tok[0] == "setframerate")
                    StartFrameTimer(atoi(tok[1].c_str()));
                else if (tok[0] == "macro")
                {
                    RestartFrameTimer();
                    world->EndMacro();
                    m_macro = dynamic_cast<CMacroRes*>(GetRes(std::string(tok[1].c_str())));
                    m_nextState = FRAME_MACRO;
                }
                else if (tok[0] == "opendoor" || tok[0] == "closedoor")
                {
                    // opendoor/closedoor model [angle]
                    int code = tok[0] == "opendoor" ? 7 : 8;
                    const char* name = tok[1].c_str();
                    CActor* model = world->FindModel(std::string(tok[1].c_str()));
                    if (model == 0)
                    {
                        ErrorBox("\xb8\xb5\xc5\xa9\xbf\xa1\xb7\xaf");              // 링크에러 (link error)
                        ErrorBox(name);
                    }
                    else if (tok.size() > 2)
                        model->Message(0, code, atoi(tok[2].c_str()), 0, 0);
                    else
                        model->Message(0, code, 0, 0, 0);
                }
                else if (tok[0] == "joinparty")
                {
                    world->RemoveParty();
                    g_gameData.m_partyOrder[g_gameData.m_partySize] = g_gameData.FindCharacter(tok[1]);
                    g_gameData.m_partySize++;
                    world->SpawnParty();
                }
                else
                    ErrorBox("Unknown Command");

                m_macroNext++;
            }
        }
        else if (m_macroState == 1)
        {
            // A message is typing: go on when it is done (or when the scene
            // is being run up to a tick).
            if (m_msgState == MSG_IDLE || m_msgState == MSG_DONE)
                m_macroState = 0;
            if (m_macroTick < m_gotoTick)
                m_macroState = 0;
        }
        else if (m_macroState == 2)
        {
            // Waiting for a click: the action keys or either mouse button.
            if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
                || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED
                || g_mouse.GetLeftEdge() == KEY_PRESSED || g_mouse.GetRightEdge() == KEY_PRESSED)
            {
                if (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED)
                    g_keyPad->Consume(BUTTON_ACTION0);
                if (g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED)
                    g_keyPad->Consume(BUTTON_ACTION1);
                m_macroState = 0;
                m_msgInfo.erase();
            }
            if (m_macroTick < m_gotoTick)
            {
                m_macroState = 0;
                m_msgInfo.erase();
            }
        }

        // A message that waits for a click (state 5) is taken back to typing.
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
                m_msgState = MSG_TYPE;
                m_msgTick = 0;
                m_curLine--;
            }
            if (m_macroTick < m_gotoTick)
            {
                m_macroState = 0;
                m_msgState = MSG_IDLE;
            }
        }

        UpdateNotice();
        UpdateMessage();
        UpdateHeader();
        GetWorld()->UpdateMacro();
        GetWorld()->TickModels();
        GetWorld()->TickEffects();
        ((CArcturusView*)m_view)->UpdateCutscene();
        g_skipCount++;

        // The skip button (the second action key, held) runs seven frames out of
        // eight without drawing them.
        if (g_keyPad->GetButton(BUTTON_ACTION1) != KEY_UP)
        {
            if (g_skipCount % 8 != 0 && m_nextState == -1)
                continue;
        }

        // Running up to a tick (SeekMacro): no drawing until it is reached.
        if (m_gotoTick != -1)
        {
            if (m_gotoTick > m_macroTick)
                continue;
            if (m_macroTick == m_gotoTick)
                m_gotoTick = -1;
        }

        if (IsKeyDown(VK_F5))
            SeekMacro(m_macroTick - 0x78);      // two seconds back
        if (FrameOnTime())
        {
            CRC* rc = m_rc;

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

            if (rc->BeginScene())
            {
                ((CArcturusView*)m_view)->DrawCutscene(rc);
                UpdateWarp();
                rc->Flush();

                CActRes* act = g_sprMgr.GetAct(std::string("system/dlgFrame.act"));
                CSprRes* spr = g_sprMgr.GetSprite(std::string("system/dlgFrame.spr"));

                // The message window, the notice and the info box.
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

                if (m_headerState == 1)
                {
                    // "sysex white": the screen turns white.
                    RECT rect;
                    rect.left = 0;
                    rect.top = 0;
                    rect.right = rc->m_width;
                    rect.bottom = rc->m_height;
                    rc->FillRectGradient(&rect, 0xFFFFFFFF, 0xFFFFFFFF);
                }
                else if (m_headerState == 2)
                {
                    // "sysex vilname": the two halves of the village name fade in
                    // (100 frames), stay (100 frames) and out (100 frames).
                    float alpha;
                    if (m_headerTick < 100)
                        alpha = (float)m_headerTick * 0.01f;
                    else if (m_headerTick <= 200)
                        alpha = 1.0f;
                    else
                        alpha = (float)(300 - m_headerTick) * 0.01f;
                    RECT rect;
                    rect.left = rc->m_centerX - 0xFB;
                    rect.top = rc->m_height - 0x8C;
                    rect.right = rc->m_centerX + 5;
                    rect.bottom = rc->m_height - 0xC;
                    // \xb8\xb6... = 마을이름-라그니01.tga (village name - Ragnie 01)
                    rc->DrawFlippedTexture(&rect, g_textures.Get("\xb8\xb6\xc0\xbb\xc0\xcc\xb8\xa7-\xb6\xf3\xb1\xd7\xb4\xcf" "01.tga"), alpha);
                    rect.left = rc->m_centerX + 5;
                    rect.right = rc->m_centerX + 0x105;
                    // 마을이름-라그니02.tga
                    rc->DrawFlippedTexture(&rect, g_textures.Get("\xb8\xb6\xc0\xbb\xc0\xcc\xb8\xa7-\xb6\xf3\xb1\xd7\xb4\xcf" "02.tga"), alpha);
                }
                rc->EndScene();
            }

            // The texts go into the back buffer once the 3D drawing is over.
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

            // The arrow that asks for a click.
            if ((m_msgState == MSG_WAIT || m_macroState == 2) && rc->BeginScene())
            {
                DrawWaitCursor(rc, rc->m_width - 0x28, rc->m_height - 0x1E);
                rc->EndScene();
            }

            if (IsKeyDown(VK_F9))
            {
                char file[40];
                g_macroShot++;
                sprintf(file, "mscreen%d.bmp", g_macroShot);
                rc->SaveScreenshot(file);
            }
            rc->Present();
        }
        WaitForNextFrame();
        return;
    }
}

// Layout trick (labelled): retail has std::allocator<char>::deallocate out of line at
// 00463CD0 (called from 00461CD0 and 0046DBE9, functions not written yet); with
// CVector::operator= inline this unit no longer emits it by itself.
static void (std::allocator<char>::*s_emitCharDeallocate)(void*, std::allocator<char>::size_type)
    = &std::allocator<char>::deallocate;
