// arcturus_frame.cpp - CArcturusFrame (0043D5C0-00440E00).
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
// code the compiler made here (0043D130, 0043D2C0-0043D470, 0043E63E-0043E7D0,
// 0043FD30-00440D80, listed in inventory/status-ranges.tsv as std).

#include "Common.h"
#include "ArcturusFrame.h"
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
#include "Tokenize.h"
#include "UI.h"
#include "WorldRes.h"
#include "RC.h"
#include "window.h"
#include <stdlib.h>

IMPLEMENT_FACTORY(CArcturusFrame)   // static registrar 0043D620, run by the static init 0043D5F0
                                    // (0043D5C0 is a guard bit with an atexit of an empty function)

// ---------------------------------------------------------------------
// Construction. The constructor (0043D9D0) builds the strings and the
// multimap, sets the vtable and the next state to -1 ("none") and the
// pick depth to 0. Everything else of the 0x490 bytes is left as the
// allocator gave it; Begin clears what the states need.

CArcturusFrame::CArcturusFrame()
{
    m_nextState = -1;
    m_pickDepth = 0;
}

CArcturusFrame::~CArcturusFrame()       // 0043DB70
{
}

// Slot 3: set the counters, change into the field state, take the mouse
// edges and the camera yaw of the arrival, read the world's "norotate" and
// "playcd" variables.
void CArcturusFrame::Begin()            // 0043DD90
{
    m_warpTime = 0;
    m_warpKind = 3;
    C3dFrame::Begin();                  // 00412330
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
    g_mouse.Reset();                    // 0042F150

    view->m_yaw = g_startYaw;
    view->m_goalYaw = g_startYaw;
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
void CArcturusFrame::End()              // 0043E120
{
    C3dFrame::End();                    // 004123E0
    g_sprMgr.Clear();                   // 004224B0
}

// ---------------------------------------------------------------------
// ChangeState: what each state needs when it is entered. The state
// functions themselves are called from Run.

void CArcturusFrame::ChangeState(int state)     // 0043E130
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
        // Build the status menu: one portrait per party member, five page
        // buttons, the tab page and the "close session" child.
        {   // build fix: braces, so the later case labels do not skip these locals
            m_x47C[0] = 0;
            m_x47C[1] = 0;
            m_x47C[2] = 0;
            m_x47C[3] = 0;
            m_ui = new UIDesktop;                           // 00467F30
            for (int i = 0; i < g_gameData.m_partySize; i++)
            {
                UIPartyIcon* icon = new UIPartyIcon(g_gameData.m_chars[g_gameData.m_partyOrder[i]].m_index);
                m_ui->m_members.push_back(icon);
            }
            m_ui->m_current = m_ui->m_members[0];
            m_ui->m_current->m_selected = 1;
            for (int p = 0; p < 5; p++)
                m_ui->m_pages.push_back(new UIPartyIcon(p));
            UITab* tab = new UITab;                         // 00469440
            tab->SetPage(0);                                // 0046BCD0
            m_ui->AddChild(tab);
            m_ui->m_tab = tab;
            m_ui->AddChild(new UICloseSession);             // vtable 0048xxxx, +0x14 = 0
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

void CArcturusFrame::Run()              // 0043E810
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

// Empty in the trial (folded into 00467B70 by the linker).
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
void CArcturusFrame::ScrollLines()      // 0043EC90
{
    for (int i = 0; i < 4; i++)
        m_line[i] = m_line[i + 1];
    m_line[4] = std::string();
    m_curLine = 3;
}

// Empty the box. The speaker is dropped unless the text was typed
// without one (m_msgFast = 1 keeps the typing instant).
void CArcturusFrame::ClearMessage()     // 0043EE70
{
    for (int i = 0; i < 5; i++)
        m_line[i] = std::string();
    m_curLine = 0;
    m_msgSkip = (m_msgFast == 1) ? 1 : 0;
    m_speaker.erase(0, std::string::npos);
}

// Append one character to the current line; when the line is wider than
// the limit, go on with the next one.
void CArcturusFrame::AddChar(char c)    // 0043F050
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
void CArcturusFrame::AddWideChar(char lead, char trail)     // 0043F130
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
void CArcturusFrame::UpdateMessage()    // 0043F260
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

// The header banner (state 1 is shown for six frames, state 2 for 300).
void CArcturusFrame::UpdateHeader()     // 0043F4E0
{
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
void CArcturusFrame::UpdateNotice()     // 0043F530
{
    if (m_noticeTimer != 0)
        m_noticeTimer--;
}

// ---------------------------------------------------------------------
// Slot 6: messages. Code 0 comes from a field enemy that touched the
// leader: read its battle set from the map's script (the lines from
// `line` on: "enemy name x z", "player x z", "item name", up to "return")
// and ask for the battle state.

void CArcturusFrame::Message(CActor* sender, int code, int a, int b, int c)     // 0043F550
{
    switch (code)
    {
    case 0:
    {
        if (b == -1)
        {
            ErrorBox("Battle Set Not Defined");
            break;
        }
        m_nextState = FRAME_BATTLE;
        m_battleKind = a;
        m_target = 0;
        m_zoomTimer = 0;
        m_tab = 0;
        m_pickY = 0;
        m_pickX = 0;
        m_aimDZ = 0;
        m_aimDX = 0;
        m_menuTick = 0;
        m_flashCount = 0;
        m_flashDelay = 0;
        m_flashRed = 0;
        m_damage = 0;
        m_damageTimer = 0;
        CFieldEnemy* enemy = (CFieldEnemy*)sender;
        m_battleX = enemy->m_originX;
        m_battleZ = enemy->m_originZ;

        std::vector<std::string> words;
        CTextRes* text = dynamic_cast<CTextRes*>(GetByType("scr"));
        CVector* playerPos = m_setup.m_playerPos;
        m_setup.m_foeCount = 0;
        m_setup.m_itemCount = 0;
        int line = b;
        for (;;)
        {
            // The next line that has words in it.
            for (;;)
            {
                Tokenize(words, text->m_lines[line]);
                if (words.size() != 0)
                    break;
                line++;
            }
            if (words[0] == "enemy")
            {
                if (words.size() != 4)
                    ErrorBox("\xc0\xfb\x20\xb9\xe8\xc4\xa1\xbc\xbc\xc6\xae\x20\xb9\xae\xb9\xfd\x20\xbf\xc0\xb7\xf9");  // "적 배치세트 문법 오류" (syntax error in an enemy set)
                int n = m_setup.m_foeCount;
                m_setup.m_foeName[n] = words[1];
                float z = (float)atof(words[3].c_str());
                float x = (float)atof(words[2].c_str());
                m_setup.m_foePos[n].Set(x, 0.0f, z);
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
        // The battle asks for its command menu (sender is the party member).
        BuildTargets(0);
        if (m_targetCount == 0)
            return;
        EmptyVirtual();
        CBattlePlayer* player = (CBattlePlayer*)sender;
        bool special = player->m_char->m_special == 100;
        if (a == 0)
            m_menuMode = special ? 13 : 1;
        else if (a == 1)
            m_menuMode = special ? 14 : 10;
        else if (!special)
            m_menuMode = 12;
        else
            m_menuMode = 6;
        m_subMode = m_menuMode;
        m_menuCursor = 0;
        m_subCursor = 0;
        m_menuTick = 0;
        m_tab = 0;
        m_menuScroll = 0;
        m_subScroll = 0;
        m_menuX = m_rc->m_width / 2 - 120;
        m_subX = m_menuX;
        m_menuCols = 6;
        m_subCols = 6;
        m_menuY = m_rc->m_height / 2 - 25;
        m_subOpen = 0;
        m_subY = m_menuY;
        m_previewOpen = 0;
        m_menuRows = 7;
        m_subRows = 7;
        m_battleLeader = sender;
        m_menuActor = sender;
        break;
    }

    case 3:
        m_zoomTimer = a;
        break;

    case 4:
        // A notice (a is a C string) for 50 frames.
        m_notice = (const char*)a;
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
    }
}
