// arcturus_frame.cpp - CArcturusFrame (00440520 (trial 0043D5C0)-00444E00 (trial 00440E00)).
//
// The frame of every field map. Its main loop (Run) runs the map's
// "Frame::Init" script, then each frame it dispatches on m_state: the field,
// the status menu, a battle or a cut scene. It also owns the message
// window that the script commands type into and the schedule of the cut
// scene player. The later game's frame (src/ArcExe/arcturus_frame.cpp) grew out
// of this one.
//
// Not in this file: the state steps RunField/RunMenu/RunBattle/RunMacro and
// RunScript (their own TUs), and the std::multimap/std::string template
// code the compiler made here (trial 0043D130, trial 0043D2C0-004403D0 (trial 0043D470), trial 0043E63E-trial 0043E7D0,
// 00443EC0 (trial 0043FD30)-00444D80 (trial 00440D80), listed in inventory/status-ranges.tsv as std).

#include "Common.h"
#include "ArcturusFrame.h"
#include "CCaption.h"
#include "MenuTable.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "BattleActors.h"
#include "ArcturusActors.h"
#include "Actor2d.h"
#include "GameData.h"
#include "Input.h"
#include "MacroRes.h"
#include "PickList.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "TextRes.h"
#include "TextureMgr.h"
#include "Tokenize.h"
#include "UI.h"
#include "WorldRes.h"
#include "RC.h"
#include "window.h"
#include <stdlib.h>

IMPLEMENT_FACTORY(CArcturusFrame)   // static registrar 00440580 (trial 0043D620), run by the static init trial 0043D5F0
                                    // (00440520 (trial 0043D5C0) is a guard bit with an atexit of an empty function)

// ---------------------------------------------------------------------
// Construction. The constructor (00440970 (trial 0043D9D0)) builds the strings and the
// multimap, sets the vtable and the next state to -1 ("none") and the
// pick depth to 0. Everything else of the 0x490 bytes is left as the
// allocator gave it; Begin clears what the states need.

CArcturusFrame::CArcturusFrame()
{
    m_nextState = -1;
    m_pickDepth = 0;
}

CArcturusFrame::~CArcturusFrame()       // 00440B80 (trial 0043DB70)
{
}

// Slot 3: set the counters, change into the field state, take the mouse
// edges and the camera yaw of the arrival, read the world's "norotate" and
// "playcd" variables.
void CArcturusFrame::Begin()            // trial 0043DD90
{
    m_warpTime = 0;
    m_warpKind = 3;
    C3dFrame::Begin();                  // 004132B0 (trial 00412330)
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
    ChangeState(FRAME_FIELD);
    RestartFrameTimer();
    g_mouse.Reset();                    // 0042F920 (trial 0042F150)

    view->m_cur.yaw = g_startYaw;
    view->m_goal.yaw = g_startYaw;
    view->m_keyLock = atol(GetVar("norotate").c_str());
    // the "playcd" look-ups go through g_scene (0043DEE1, 0043DF28,
    // 0043DF9B: ecx = [00495140]), "norotate" above through this
    if (((CArcturusFrame*)g_scene)->HasVar("playcd"))
    {
        if (g_cdTrack != ((CArcturusFrame*)g_scene)->GetVarInt("playcd"))
        {
            g_cdTrack = ((CArcturusFrame*)g_scene)->GetVarInt("playcd");
            EmptyVirtual();             // the CD player calls are stubbed out
            EmptyVirtual(g_cdTrack);    // 0043DFB0: the track is pushed
        }
    }
}

// Slot 5.
void CArcturusFrame::End()              // trial 0043E120
{
    C3dFrame::End();                    // 00413360 (trial 004123E0)
    g_sprMgr.Clear();                   // 00422AB0 (trial 004224B0)
}

// ---------------------------------------------------------------------
// ChangeState: what each state needs when it is entered. The state
// functions themselves are called from Run.

void CArcturusFrame::ChangeState(int state)     // 004410D0 (trial 0043E130)
{
    CArcturusContext* ctx = (CArcturusContext*)m_context;

    m_state = state;
    m_stateTick = 0;
    switch (state)
    {
    case FRAME_FIELD:
        // Close the menu if it was open and let the camera follow the
        // leader again.
        if (m_ui != 0)
        {
            delete m_ui;
            m_ui = 0;
        }
        ((CArcturusView*)m_view)->m_follow = (C2dActor*)ctx->m_focus;
        break;

    case FRAME_MENU:
        // Build the status menu (the Beta's desktop makes its icons, its tabs and the
        // "close session" child itself).
        {   // build fix: braces, so the later case labels do not skip these locals
            m_x47C[0] = 0;
            m_x47C[1] = 0;
            m_x47C[2] = 0;
            m_x47C[3] = 0;
            m_ui = new UIDesktop;                           // 004700A0: the Beta desktop makes its icons and tabs
        }
        break;

    case FRAME_BATTLE:
        // Make the enemies and the party of the set the script described,
        // and list the foes that can be aimed at.
        ctx->StartBattle(m_battleKind, &m_setup);
        RestartFrameTimer();
        m_menuMode = 0;
        m_noticeTimer = 0;
        {
            int n = 0;
            std::list<CActor*>::iterator it;
            for (it = ctx->m_foes.begin(); it != ctx->m_foes.end(); it++)
                m_targets[n++] = *it;
        }
        m_targetCount = ctx->m_foes.size();
        m_target = m_targets[0];
        m_targetCursor = 0;
        break;

    case FRAME_MACRO:
        // Start the cut scene and build its schedule: every command of every
        // channel under the key frame * 12 + step, so that map order is run
        // order.
        m_macroTick = 0;
        ctx->StartMacro(m_macro);
        m_schedule.clear();
        for (int ch = 0; ch < m_macro->m_channelCount; ch++)
        {
            std::multimap<int, CMacroRecord*>& records = m_macro->m_channels[ch].m_records;
            std::multimap<int, CMacroRecord*>::iterator r;
            for (r = records.begin(); r != records.end(); r++)
            {
                CMacroRecord* rec = r->second;
                int key = r->first * 12 + rec->m_step;
                m_schedule.insert(std::make_pair(key, CMacroLine(rec->m_text, ch)));
            }
        }
        m_macroState = 0;
        m_macroNext = m_schedule.begin();
        m_gotoTick = -1;
        RestartFrameTimer();
        break;
    }
    g_mouse.Reset();
}

// ---------------------------------------------------------------------
// Slot 4: the main loop.

void CArcturusFrame::Run()              // trial 0043E810
{
    // The map's script has a "Frame::Init" label; its commands run once
    // before the first frame.
    // Through g_scene, not `this` (0043E83F: ecx = [00495140]).
    C3dWorldRes* world = dynamic_cast<C3dWorldRes*>(g_scene->GetByType("rsw"));
    CTextRes* text = dynamic_cast<CTextRes*>(g_scene->GetRes(world->m_scr));
    int line = text->FindLabel("Frame::Init") + 1;
    if (line != 0)
        RunScript(line, "");

    while (m_running && !g_quit)
    {
        PumpMessage();
        g_pads.Update();
        EmptyVirtual();
        if (m_nextState != -1)
        {
            ChangeState(m_nextState);
            m_nextState = -1;
        }

        if (m_fade > 2)                 // 0043EA5F: cmp 2; jle
        {
            // A picture fades in and out over the scene (m_fade counts down
            // from 300: in over 50 frames, out over the last 50). It is
            // drawn into the back buffer, then a white wash whose alpha is
            // the rest of the fade is put over everything.
            // one variable: 1.0 until the picture's alpha is worked out in
            // it (retail reloads [esp+0x14] for m_fade >= 50), then the wash
            float wash = 1.0f;
            if (m_rc->LockBackBuffer())
            {
                if (m_fade < 50)
                    wash = m_fade * 0.02f;
                if (m_fade > 250)
                    wash = (300 - m_fade) * 0.02f;
                if (wash < 0.0f)
                    wash = 0.0f;
                else if (wash > 1.0f)
                    wash = 1.0f;
                wash = 1.0f - wash;
                m_rc->DrawBitmap(m_rc->m_centerX - 320, m_rc->m_centerY - 240, m_overlay);
                m_rc->UnlockBackBuffer();
            }
            if (m_rc->BeginScene())
            {
                RECT rect;
                rect.top = m_rc->m_centerY - 240;
                rect.bottom = rect.top + 480;
                rect.left = m_rc->m_centerX - 320;
                rect.right = rect.left + 640;
                int alpha = (int)(wash * -255.0f);
                DWORD color = 0xFFFFFF - (alpha << 24);
                m_rc->FillRectGradient(&rect, color, color);
                m_rc->EndScene();
            }
            m_rc->Present();
            if (m_fade == 3)
                m_overlay = 0;
            m_fade--;
        }
        else if (m_fade >= 1)
        {
            // The last two frames of a fade: the screen is white.
            if (m_rc->BeginScene())
            {
                RECT rect;
                rect.top = 0;
                rect.left = 0;
                rect.bottom = 480;
                rect.right = 640;
                m_rc->FillRectGradient(&rect, 0xFFFFFFFF, 0xFFFFFFFF);
                m_rc->EndScene();
            }
            m_rc->Present();
            m_fade--;
        }
        else
        {
            switch (m_state)
            {
            case FRAME_FIELD:   RunField();   break;
            case FRAME_MENU:    RunMenu();    break;
            case FRAME_BATTLE:  RunBattle();  break;
            case FRAME_STATE3:  RunResults(); break;
            case FRAME_STATE4:  RunShop();    break;
            case FRAME_STATE5:  RunUnused();  break;
            case FRAME_MACRO:   RunMacro();   break;
            default:
                ErrorBox("oops");
            }
        }
    }
}

// Empty in the trial (folded into trial 00467B70 by the linker).
void CArcturusFrame::RunResults()
{
}

void CArcturusFrame::RunShop()
{
}

void CArcturusFrame::RunUnused()
{
}

// ---------------------------------------------------------------------
// The message window. The script's message command puts the text into
// m_text, sets m_msgState to MSG_OPEN and calls UpdateMessage every frame;
// the box has five lines that are typed out a character a frame (a click,
// the action keys or the left mouse button show the rest at once).

// Drop the top line: the others move up, the last line is empty and the
// current line is the one above it, so that the typing goes on at the end
// of what was the last line.
void CArcturusFrame::ScrollLines()      // 00442060 (trial 0043EC90)
{
    for (int i = 0; i < 4; i++)
        m_line[i] = m_line[i + 1];
    m_line[4] = std::string();
    m_curLine = 3;
}

// Empty the box. The speaker is dropped unless the text was typed
// without one (m_msgFast = 1 keeps the typing instant).
void CArcturusFrame::ClearMessage()     // 00442240 (trial 0043EE70)
{
    for (int i = 0; i < 5; i++)
        m_line[i] = std::string();
    m_curLine = 0;
    m_msgSkip = (m_msgFast == 1) ? 1 : 0;
    m_speaker.erase(0, std::string::npos);
}

// Append one character to the current line; when the line is wider than
// the limit, go on with the next one.
void CArcturusFrame::AddChar(char c)    // 00442420 (trial 0043F050)
{
    m_line[m_curLine] += c;
    int width = CRC::TextWidth(m_line[m_curLine].c_str());
    // the limit is worked out in place (retail has no helper): 570 without
    // a speaker, else a quarter of the screen less (at most 270) plus 300
    if (m_speaker.size() == 0)
    {
        if (width > 570)
            m_curLine++;
    }
    else
    {
        // a ?: minimum: retail add ecx,-320 (if/assign gives sub, exp/ll.cpp)
        int limit = m_rc->m_centerX - 320 > 270 ? 270 : m_rc->m_centerX - 320;
        if (width > limit + 300)
            m_curLine++;
    }
}

// The same for a two byte character (or an "&" colour code): both
// bytes go into the line, then the width is checked.
void CArcturusFrame::AddWideChar(char lead, char trail)     // 00442500 (trial 0043F130)
{
    m_line[m_curLine] += lead;
    m_line[m_curLine] += trail;
    int width = CRC::TextWidth(m_line[m_curLine].c_str());
    // the limit is worked out in place (retail has no helper): 570 without
    // a speaker, else a quarter of the screen less (at most 270) plus 300
    if (m_speaker.size() == 0)
    {
        if (width > 570)
            m_curLine++;
    }
    else
    {
        // a ?: minimum: retail add ecx,-320 (if/assign gives sub, exp/ll.cpp)
        int limit = m_rc->m_centerX - 320 > 270 ? 270 : m_rc->m_centerX - 320;
        if (width > limit + 300)
            m_curLine++;
    }
}

// One frame of the message window.
void CArcturusFrame::UpdateMessage()    // 00442630 (trial 0043F260)
{
    switch (m_msgState)
    {
    case MSG_IDLE:
        return;

    case MSG_OPEN:
        // After three frames start typing from the top.
        if (m_msgTick > 2)
        {
            m_msgTick = 0;
            m_msgState = MSG_TYPE;
            m_textPos = 0;
            ClearMessage();
            m_msgTick++;
            return;
        }
        break;

    case MSG_TYPE:
    {
        bool full = false;
        while (m_textPos < (int)m_text.size())
        {
            unsigned char ch = m_text[m_textPos++];
            if (ch < 0x80 && ch != '&')
                AddChar(ch);
            else
            {
                char next = m_text[m_textPos++];
                AddWideChar(ch, next);
            }
            if (m_curLine == 5)
            {
                full = true;
                break;
            }
            if (g_keyPad->m_button[BUTTON_ACTION0] == KEY_PRESSED
                || g_keyPad->m_button[BUTTON_ACTION1] == KEY_PRESSED
                || g_mouse.m_edge[0] == KEY_PRESSED)
                m_msgSkip = 1;
            if (m_msgSkip == 0)
            {
                m_msgTick++;            // one character a frame
                return;
            }
        }
        if (!full)
        {
            m_curLine++;
            if (m_curLine != 5)
            {
                // All text is shown: wait for the script, tell the actors.
                m_textPos = 0;
                m_msgState = MSG_DONE;
                if (m_listener1 != 0)
                    m_listener1->Message(0, 0xD, 0, 0, 0);
                if (m_listener2 != 0)
                    m_listener2->Message(0, 0xD, 0, 0, 0);
                if (m_msgScript != 0)
                    m_msgScript->Run();
                return;
            }
        }
        // The box is full: wait, then scroll.
        m_msgTick = 0;
        m_curLine = 4;
        m_msgState = MSG_SCROLL;
        m_msgTick = 1;
        return;
    }

    case MSG_SCROLL:
        if (m_msgTick > 9)
        {
            ScrollLines();
            m_msgTick = 0;
            m_msgState = MSG_TYPE;
            m_msgTick++;
            return;
        }
        break;

    case MSG_CLOSE:
        if (m_msgTick > 2)
        {
            m_msgTick = 0;
            m_msgState = MSG_IDLE;
        }
        break;
    }
    m_msgTick++;
}

// 004428B0 (trial 0043F4E0; the Beta adds the picture and caption timers): count the
// header pictures up (off after three fade times) and the captions down, then the
// banner (state 1 is shown for six frames, state 2 for 300).
void CArcturusFrame::UpdateHeader()
{
    int i;
    for (i = 0; i < 5; i++)
    {
        if (m_picTick[i] > 0)
        {
            m_picTick[i]++;
            if (m_picTick[i] >= m_picTime[i] * 3)
                m_picTick[i] = 0;
        }
    }
    for (i = 0; i < 6; i++)
    {
        if (m_crowdTimer[i] > 0)
            m_crowdTimer[i]--;
    }
    switch (m_headerState)      // retail sub/je, dec/je, dec/jne
    {
    case 0:
        return;
    case 1:
        if (m_headerTick > 5)
            m_headerState = 0;
        break;
    case 2:
        if (m_headerTick > 300)
            m_headerState = 0;
        break;
    }
    m_headerTick++;
}

// The notice's countdown.
void CArcturusFrame::UpdateNotice()     // 00442940 (trial 0043F530)
{
    if (m_noticeTimer != 0)
        m_noticeTimer--;
}

// ---------------------------------------------------------------------
// Beta only (written from the Beta bytes): what the field and the cut scene draw over
// the scene (RunField 004654D0 and the cut scene 0045E3D0 call these in turn; the trial
// drew them inline).

// 00442960: 1 while anything is shown over the scene.
int CArcturusFrame::OverlayShown()
{
    if (m_headerState > 0)
        return 1;
    for (int i = 0; i < 6; i++)
    {
        if (m_crowdTimer[i] > 0)
            return 1;
    }
    if (m_noticeTimer != 0)
        return 1;
    if (!m_msgInfo.empty())
        return 1;
    if (m_msgState > 1 && m_msgState != 4)
        return 1;
    return m_choiceCount != 0;
}

// 004429D0: the banner ("sysex white" turns the screen white, "sysex vilname" fades the
// village name in and out), the header pictures (fading in and out over m_picTime
// frames, in a corner or the centre) and the caption boxes.
void CArcturusFrame::DrawHeader()
{
    int x, y;
    float alpha;
    RECT rect;
    switch (m_headerState)
    {
    case 1:
        rect.top = 0;
        rect.bottom = m_rc->m_height;
        rect.left = 0;
        rect.right = m_rc->m_width;
        m_rc->FillRectGradient(&rect, 0xFFFFFFFF, 0xFFFFFFFF);
        break;
    case 2:
    {
        int tick = m_headerTick;
        if (tick < 100)
            alpha = (float)tick * 0.01f;
        else if (tick > 200)
            alpha = (float)(301 - tick) * 0.01f;
        else
            alpha = 1.0f;
        rect.top = m_rc->m_height - 0x8C;
        rect.bottom = m_rc->m_height - 0xC;
        rect.left = m_rc->m_centerX - 0xFB;
        rect.right = m_rc->m_centerX + 5;
        m_rc->DrawFlippedTexture(&rect, g_textures.Get(m_vilLeft.c_str()), alpha);
        rect.left = m_rc->m_centerX + 5;
        rect.right = m_rc->m_centerX + 0x105;
        m_rc->DrawFlippedTexture(&rect, g_textures.Get(m_vilRight.c_str()), alpha);
        break;
    }
    }
    int i;
    for (i = 0; i < 5; i++)
    {
        int tick = m_picTick[i];
        if (tick > 0)
        {
            int time = m_picTime[i];
            if (tick < time)
                alpha = (float)tick / time;
            else if (tick > time * 2)
                alpha = (float)(time * 3 - tick + 1) / time;
            else
                alpha = 1.0f;
            CTexture* tex = g_textures.Get(m_picFile[i].c_str());
            switch (i)
            {
            case 0:                         // top right
                rect.top = 64;
                rect.bottom = tex->m_height + 64;
                rect.left = m_rc->m_width - tex->m_width - 1;
                rect.right = m_rc->m_width - 1;
                break;
            case 1:                         // bottom right
                rect.bottom = m_rc->m_height - 64;
                rect.top = m_rc->m_height - tex->m_height - 64;
                rect.left = m_rc->m_width - tex->m_width - 1;
                rect.right = m_rc->m_width - 1;
                break;
            case 2:                         // top left
                rect.top = 64;
                rect.bottom = tex->m_height + 64;
                rect.left = 0;
                rect.right = tex->m_width;
                break;
            case 3:                         // bottom left
                rect.bottom = m_rc->m_height - 64;
                rect.top = m_rc->m_height - tex->m_height - 64;
                rect.left = 0;
                rect.right = tex->m_width;
                break;
            case 4:                         // the centre
                rect.top = m_rc->m_centerY - tex->m_height / 2;
                rect.bottom = m_rc->m_centerY + tex->m_height / 2;
                rect.left = m_rc->m_centerX - tex->m_width / 2;
                rect.right = m_rc->m_centerX + tex->m_width / 2;
                break;
            }
            m_rc->DrawFlippedTexture(&rect, tex, alpha);
        }
    }
    for (i = 0; i < 6; i++)
    {
        int width = CRC::TextWidth(m_crowdText[i].c_str()) + 40;
        if (m_crowdTimer[i] > 0)
        {
            switch (i)
            {
            case 0: x = 50; y = 50; break;
            case 1: x = m_rc->m_centerX - width / 2; y = 50; break;
            case 2: x = m_rc->m_width - width - 50; y = 50; break;
            case 3: x = 50; y = 350; break;
            case 4: x = m_rc->m_centerX - width / 2; y = 350; break;
            case 5: x = m_rc->m_width - width - 50; y = 350; break;
            }
            DrawTitleFrame(m_rc, x, y, (width - 40) / 40, m_crowdStyle[i], 0xCCFFFFFF);
        }
    }
}

// 00442DC0: the captions' texts (into the back buffer, after the boxes).
void CArcturusFrame::DrawCrowdTexts()
{
    int x, y;
    for (int i = 0; i < 6; i++)
    {
        int width = CRC::TextWidth(m_crowdText[i].c_str()) + 40;
        if (m_crowdTimer[i] > 0)
        {
            switch (i)
            {
            case 0: x = 50; y = 50; break;
            case 1: x = m_rc->m_centerX - width / 2; y = 50; break;
            case 2: x = m_rc->m_width - width - 50; y = 50; break;
            case 3: x = 50; y = 350; break;
            case 4: x = m_rc->m_centerX - width / 2; y = 350; break;
            case 5: x = m_rc->m_width - width - 50; y = 350; break;
            }
            m_rc->DrawTextInverse(x, y - 20, m_crowdText[i].c_str(), 0);
        }
    }
}

// 00442EC0: the boxes: the message window, the notice, the info box, the compass
// (on the field, while no warp runs and the turn keys are on: the needle shows the
// way the leader faces, the dial the map's north) and the "choose" menu.
void CArcturusFrame::DrawFrames()
{
    if (m_msgState > 0 && !((m_msgState == 5 || m_msgState == 4) && m_curLine == 0))
        DrawDialogFrame(m_rc, m_rc->m_centerX - 300, m_rc->m_height - 100, 14, 5, m_msgFast, 0xCCFFFFFF);
    if (m_noticeTimer != 0)
    {
        DrawTitleFrame(m_rc, m_rc->m_width / 2 - CRC::TextWidth(m_notice.c_str()) / 40 * 20 - 20,
                       m_noticeLong * 100 + 0x35, CRC::TextWidth(m_notice.c_str()) / 40 + 1, 0, 0xCCFFFFFF);
    }
    if (!m_msgInfo.empty())
    {
        DrawTitleFrame(m_rc, m_rc->m_width / 2 - CRC::TextWidth(m_msgInfo.c_str()) / 40 * 20 - 20,
                       0x99, CRC::TextWidth(m_msgInfo.c_str()) / 40 + 1, 0, 0xCCFFFFFF);
    }
    if (m_state == 0 && m_warpKind == 0)
    {
        CArcturusView* view = (CArcturusView*)m_view;
        if (view->m_keyLock == 0)
        {
            CArcturusContext* world = (CArcturusContext*)m_context;
            int needle = (int)(view->m_cur.yaw - ((CPlayer*)world->m_focus)->m_facing + 180.0f);
            while (needle < 0)
                needle += 360;
            while (needle >= 360)
                needle -= 360;
            m_rc->DrawActFrame(64, 64, g_sprMgr.GetAct(std::string("system\\news.act")),
                               g_sprMgr.GetSprite(std::string("system\\news.spr")), 0, 0, 1.0f,
                               (int)(view->GetYaw() + m_compassAngle), 0xFFFFFFFF);
            m_rc->DrawActFrame(64, 64, g_sprMgr.GetAct(std::string("system\\news.act")),
                               g_sprMgr.GetSprite(std::string("system\\news.spr")), 1, 0, 1.0f,
                               needle, 0xFFFFFFFF);
        }
    }
    if (m_choiceCount != 0)
    {
        for (int i = 0; i < m_choiceCount; i++)
        {
            if (m_choiceWidth < CRC::TextWidth(m_choices[i].c_str()))
                m_choiceWidth = CRC::TextWidth(m_choices[i].c_str());
        }
        DrawDialogFrame(m_rc, m_choiceX, m_choiceY + 20, m_choiceWidth / 40, m_choiceCount, 0, 0xCCFFFFFF);
    }
}

// 00443260: not inline in the Beta (called from DrawFrames above).
float C3dView::GetYaw()
{
    return m_cur.yaw;
}

// ---------------------------------------------------------------------
// Slot 6: messages. Code 0 comes from a field enemy that touched the
// leader: read its battle set from the map's script (the lines from
// `line` on: "enemy name x z", "player x z", "item name", up to "return")
// and ask for the battle state.

void CArcturusFrame::Message(CActor* sender, int code, int a, int b, int c)     // trial 0043F550
{
    switch (code)
    {
    case 0:
    {
        // (Beta 00443750: the field enemy's origin is not taken here; the set's lines
        // come through CTextRes::GetLine and are lowered)
        if (b == -1)
        {
            ErrorBox("Battle Set Not Defined");
            break;
        }
        m_nextState = FRAME_BATTLE;
        m_battleKind = a;
        m_target = 0;
        m_zoomTimer = 0;
        m_pickY = 0;
        m_pickX = 0;
        m_aimDZ = 0;
        m_aimDX = 0;
        m_flashCount = 0;
        m_flashDelay = 0;
        m_flashRed = 0;
        m_damage = 0;
        m_damageTimer = 0;
        m_command = -1;

        CTokenizer words;
        CTextRes* text = dynamic_cast<CTextRes*>(GetByType("scr"));
        m_setup.m_foeCount = 0;
        m_setup.m_itemCount = 0;
        CVector* playerPos = m_setup.m_playerPos;
        int line = b;
        for (;;)
        {
            words.Tokenize(text->GetLine(line));
            words.ToLowerAll();
            if (words.size() == 0)
            {
                line++;
                continue;
            }
            if (words[0] == "enemy")
            {
                if (words.size() != 4)
                    ErrorBox("\xc0\xfb\x20\xb9\xe8\xc4\xa1\xbc\xbc\xc6\xae\x20\xb9\xae\xb9\xfd\x20\xbf\xc0\xb7\xf9");  // "적 배치세트 문법 오류" (syntax error in an enemy set)
                m_setup.m_foeName[m_setup.m_foeCount] = words[1];
                float z = (float)atof(words[3].c_str());
                float x = (float)atof(words[2].c_str());
                m_setup.m_foePos[m_setup.m_foeCount].Set(x, 0.0f, z);
                m_setup.m_foeCount++;
                line++;
                continue;
            }
            if (words[0] == "player")
            {
                if (words.size() != 3)
                    ErrorBox("\xc7\xc3\xb7\xb9\xc0\xcc\xbe\xee\x20\xb9\xe8\xc4\xa1\xbc\xbc\xc6\xae\x20\xb9\xae\xb9\xfd\x20\xbf\xc0\xb7\xf9");  // "플레이어 배치세트 문법 오류" (syntax error in a player set)
                float z = (float)atof(words[2].c_str());
                float x = (float)atof(words[1].c_str());
                playerPos->Set(x, 0.0f, z);
                playerPos++;
                line++;
                continue;
            }
            if (words[0] == "item")
            {
                m_setup.m_itemName[m_setup.m_itemCount] = words[1];
                m_setup.m_itemCount++;
                line++;
                continue;
            }
            if (words[0] == "event")
            {
                line++;
                continue;
            }
            if (words[0] != "return")
                ErrorBox("unknown battle set");
            break;
        }
        break;
    }

    case 2:
    {
        // The battle asks for its command menu (sender is the party member); from the
        // Beta bytes (00443B87). Menu 0 is the main menu, 6 the one of a member whose
        // magic is a skill, 8 the one without magic; the attack row is renamed for a
        // member with the special attack.
        BuildTargets(0);
        if (m_targetCount == 0)
            return;
        m_battleLeader = sender;
        m_menuActor = sender;
        m_menuMode = 1;
        int menu = a == 0 ? 0 : (a == 1 ? 6 : 8);
        g_menuTable.SetRow(menu,
            std::string(((CBattlePlayer*)sender)->m_char->m_special == 100
                ? "\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd(A)"         // 필살공격(A)
                : "\xb0\xf8\xb0\xdd(A)"),                           // 공격(A)
            'A', 0, 0, -1);
        g_battleDesk.OpenMenu(menu);
        g_mouse.Reset();
        break;
    }

    case 3:
        m_zoomTimer = a;
        break;

    case 4:
        // A notice (a is a C string) for 50 frames.
        m_notice = std::string((const char*)a);
        m_noticeTimer = 50;
        break;

    case 5:
        m_battleLeader = sender;
        break;

    case 6:
        m_target = sender;
        break;

    case 7:
        m_flashCount = a;
        m_flashDelay = b;
        m_flashRed = c;
        break;

    case 8:
        m_damageTimer = a;
        m_damage++;
        break;

    case 9:
        // The battle command `a` was picked in the menu (CMenuList::OnHotkey / OnConfirm).
        OnCommand(a);
        break;
    }
}
