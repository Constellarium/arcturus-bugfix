// field_script.cpp - the map script's variables and expression reader
// (00467310 (trial 00460F70)-00467E30 (trial 004619D0)) and CArcturusFrame::RunScript (trial 00461AD0, further down
// in this file).
//
// The later game's src/ArcExe/field_script.cpp grew out of this code; the
// helper names follow it. The trial's reader is the simpler one: names may
// only hold letters, digits and Korean text, there is no stack of "if"s (see
// RunScript) and a lot of commands call the actor they found without
// looking whether there was one.

#include "Common.h"
#include "FieldScript.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ArcturusActors.h"
#include "ArcturusView.h"
#include "Actor2d.h"
#include "GameData.h"
#include "MacroRes.h"
#include "ResPal.h"
#include "TextRes.h"
#include "Tokenize.h"
#include "window.h"

// 005713EC: the value of the last number or variable that FieldGetToken read.
static int s_tval;

int __cdecl FieldGetVar(std::string name)
{
    const char* text = name.c_str();
    if (*text == '#')
    {
        if (name.compare("#gold") == 0)
            return g_gameData.m_gold;
        return g_gameData.m_itemCounts[FindItem(text + 1)];
    }
    if (g_gameData.m_vars.find(name) != g_gameData.m_vars.end())
        return g_gameData.m_vars[name];
    return 0;
}

void __cdecl FieldSetVar(std::string name, int value)
{
    g_gameData.m_vars[name] = value;
}

void __cdecl FieldIncVar(std::string name)
{
    FieldSetVar(name, FieldGetVar(name) + 1);
}

void __cdecl FieldDecVar(std::string name)
{
    FieldSetVar(name, FieldGetVar(name) - 1);
}

void __cdecl FieldAddVar(std::string name, int value)
{
    FieldSetVar(name, FieldGetVar(name) + value);
}

void __cdecl FieldSubVar(std::string name, int value)
{
    FieldSetVar(name, FieldGetVar(name) - value);
}

int __cdecl FieldGetToken(const char* text, int* pos)
{
    char buf[80];
    int n = 0;
    char c;
    int i;

    c = text[(*pos)++];
    while (c > 0 && isspace(c))
        c = text[(*pos)++];

    switch (c)
    {
    case 0:
        return 0x11;
    case '>':
        return 0;
    case '<':
        return 2;
    case '=':
        return 1;
    case '!':
        if (text[*pos] == '=')
        {
            (*pos)++;
            return 0xD;
        }
        return 3;
    case '&':
        return 4;
    case '|':
        return 5;
    case '(':
        return 6;
    case ')':
        return 7;
    case '+':
        return 8;
    case '-':
        return 9;
    }

    // A word: letters and digits, and every byte of Korean text.
    while ((isalnum(c) && c > 0) || c < 0)
    {
        buf[n++] = c;
        c = text[(*pos)++];
    }
    (*pos)--;
    buf[n] = 0;

    if (strcmpi(buf, "party") == 0)
        return 10;
    if (strcmpi(buf, "item") == 0)
        return 0xB;
    if (strcmpi(buf, "if") == 0)
        return 0xF;
    if (strcmpi(buf, "elseif") == 0)
        return 0x10;

    for (i = 0; i < n; i++)
    {
        if (!isdigit(buf[i]))
        {
            s_tval = FieldGetVar(std::string(buf));
            return 0xC;
        }
    }
    s_tval = atoi(buf);
    return 0xE;
}

int __cdecl FieldParseCompare(const char* text, int* pos)
{
    int x = FieldParseOperand(text, pos);
    int op = FieldGetToken(text, pos);
    int y;

    switch (op)
    {
    case 0x11:
        return x;
    case 2:
        y = FieldParseOperand(text, pos);
        return x < y;
    case 0:
        y = FieldParseOperand(text, pos);
        return x > y;
    case 1:
        y = FieldParseOperand(text, pos);
        return x == y;
    case 0xD:
        y = FieldParseOperand(text, pos);
        return x != y;
    case 4:
        y = FieldParseOperand(text, pos);
        if (x != 0 && y != 0)
            return 1;
        break;
    case 5:
        y = FieldParseOperand(text, pos);
        return x || y;                  // (retail: jne to case 4's return 1, else the 0 just tested)
    default:
        // "expression error" and the token
        ErrorBox("\xbc\xf6\xbd\xc4 \xbf\xc0\xb7\xf9");
        ErrorBoxCaption(op);
        break;
    }
    return 0;
}

int __cdecl FieldParseOperand(const char* text, int* pos)
{
    int x = 0;
    int op = FieldGetToken(text, pos);

    switch (op)
    {
    case 3:
        x = FieldParseOperand(text, pos);
        return x == 0;
    case 6:
        x = FieldParseCompare(text, pos);
        if (FieldGetToken(text, pos) != 7)
            ErrorBox("\xb4\xdd\xb4\xc2 \xb0\xfd\xc8\xa3\xb0\xa1 \xba\xfc\xc1\xfc");   // missing closing bracket
        return x;
    case 7:
        ErrorBox("\xbc\xf6\xbd\xc4 \xbf\xc0\xb7\xf9" "2");       // expression error 2
        break;
    case 0xC:
    case 0xE:
        x = s_tval;
        break;
    }

    // An operand may be followed by "+ term" or "- term" (the term is just
    // the next token's value: a number or a variable).
    int saved = *pos;
    switch (FieldGetToken(text, pos))   // retail sub 8 / je, dec / je, sub 8 / je
    {
    case 8:
        FieldGetToken(text, pos);
        return x + s_tval;
    case 9:
        FieldGetToken(text, pos);
        return x - s_tval;
    case 0x11:
        break;
    default:
        *pos = saved;
        break;
    }
    return x;
}

// 00461020 (trial 00459860) (it sits among the macro actor's code): the frame's context as
// the field's world.
CArcturusContext* CArcturusFrame::GetWorld()
{
    return (CArcturusContext*)m_context;
}

// The commands that put text in the message window ("say", "wait", "msg",
// "getitem"...) tell whoever owns the label, so that it goes on when the
// player has read the text: a map actor or a trigger zone or a 3D model,
// tried in this order. `resume` is the line to go on at.
// (written out at each use, as retail: GetWorld() is called for each search;
// the map actor, then the trigger zone, then the 3D model)
// Run the map script from line `line` for the label prefix `prefix` (the
// name of a map actor, a 3D model or a trigger zone), until a command that
// waits or ends it. A line number above 10000 means that the script was
// stopped inside the then-part of an "if": `thenRan` is the flag for that,
// and it is passed on (as +10000) to every line the commands will resume
// at. The same variable also remembers whether the last "if" or "elseif"
// held, which "else" and "elseif" look at.
//
// BUG-FIELD-010 (the trial's, kept in the later game too): when "else" or
// "elseif" is reached after a part that ran, RunScript skips to the "endif"
// and returns, so the lines after the "endif" are not run.
// Nested "if"s are not counted: the first "else", "elseif" or "endif" ends
// the skip.
void CArcturusFrame::RunScript(int line, std::string prefix)
{
    CTokenizer tok;
    int thenRan = 0;
    if (line > 10000)
    {
        line = line % 10000;
        thenRan = 1;
    }
    CTextRes* script = dynamic_cast<CTextRes*>(GetByType("scr"));
    CArcturusContext* world;

    for (;;)
    {
        tok.Tokenize(script->GetLine(line));
        tok.ToLowerAll();
        if (tok.size() == 0)
        {
            line++;
            continue;
        }
        world = GetWorld();

        if (tok[0].compare("inc") == 0)
        {
            FieldIncVar(tok[1]);
            line++;
        }
        else if (tok[0].compare("dec") == 0)
        {
            FieldDecVar(tok[1]);
            line++;
        }
        else if (tok[0].compare("add") == 0)
        {
            FieldAddVar(tok[1], atoi(tok[2].c_str()));
            line++;
        }
        else if (tok[0].compare("sub") == 0)
        {
            FieldSubVar(tok[1], atoi(tok[2].c_str()));
            line++;
        }
        else if (tok[0].compare("set") == 0)
        {
            FieldSetVar(tok[1], atoi(tok[2].c_str()));
            line++;
        }
        else if (tok[0].compare("if") == 0)
        {
            int pos = 0;
            FieldGetToken(script->GetLine(line).c_str(), &pos);     // the word "if"
            thenRan = FieldParseCompare(script->GetLine(line).c_str(), &pos);
            if (thenRan == 0)
            {
                // Skip to the next else, elseif or endif and handle it.
                while (tok[0].compare("else") != 0 && tok[0].compare("elseif") != 0 && tok[0].compare("endif") != 0)
                {
                    line++;
                    tok.Tokenize(script->GetLine(line));
                    tok.ToLowerAll();
                }
            }
            else
                line++;
        }
        else if (tok[0].compare("else") == 0)
        {
            if (thenRan == 0)
                line++;
            else
            {
                while (tok[0].compare("endif") != 0)
                {
                    line++;
                    tok.Tokenize(script->GetLine(line));
                    tok.ToLowerAll();
                }
                return;
            }
        }
        else if (tok[0].compare("elseif") == 0)
        {
            if (thenRan != 0)
            {
                while (tok[0].compare("endif") != 0)
                {
                    line++;
                    tok.Tokenize(script->GetLine(line));
                    tok.ToLowerAll();
                }
                return;
            }
            int pos = 0;
            FieldGetToken(script->GetLine(line).c_str(), &pos);     // the word "elseif"
            thenRan = FieldParseCompare(script->GetLine(line).c_str(), &pos);
            if (thenRan == 0)
            {
                line++;
                tok.Tokenize(script->GetLine(line));
                tok.ToLowerAll();
                while (tok[0].compare("else") != 0 && tok[0].compare("elseif") != 0 && tok[0].compare("endif") != 0)
                {
                    line++;
                    tok.Tokenize(script->GetLine(line));
                    tok.ToLowerAll();
                }
            }
            else
                line++;
        }
        else if (tok[0].compare("endif") == 0)
            line++;
        else if (tok[0].compare("return") == 0)
        {
            // The label ends: tell the owner that it may go on.
            CActor* actor = world->FindMapActor(prefix);
            if (actor != 0)
                actor->Message(0, 0xE, 0, 0, 0);
            CActor* model = world->FindModel(prefix);
            if (model != 0)
                model->Message(0, 0xE, 0, 0, 0);
            return;
        }
        else if (tok[0].compare("playcd") == 0)
        {
            EmptyVirtual(atoi(tok[1].c_str()));     // the track number is passed to the empty function (004621D0)
            line++;
        }
        else if (tok[0].compare("stopcd") == 0)
        {
            EmptyVirtual();
            line++;
        }
        else if (tok[0].compare("playwave") == 0)
        {
            CWave* wave = dynamic_cast<CWave*>(GetRes(tok[1]));
            wave->Play(0);                                  // build fix: the Beta CWave plays through FMOD (Play(0) as 00434770 calls it)
            line++;
        }
        else if (tok[0].compare("error") == 0)
        {
            ErrorBox(tok[1].c_str());
            line++;
        }
        else if (tok[0].compare("delay") == 0)
        {
            // Go on at the next line after tok[1] frames. (From here on a
            // missing actor is not checked for: the call goes through a
            // null pointer.)
            CActor* actor = world->FindMapActor(prefix);
            actor->Message(0, 0x11, atoi(tok[1].c_str()), thenRan * 10000 + line + 1, 0);
            return;
        }
        else if (tok[0].compare("setbg") == 0)
        {
            if (tok.size() < 2)
                m_overlay = 0;
            else
                m_overlay = (CBitmapRes*)GetRes(tok[1]);
            line++;
        }
        else if (tok[0].compare("move") == 0)
        {
            CActor* actor = world->FindMapActor(prefix);
            actor->Message(0, 4, (int)atof(tok[1].c_str()), (int)atof(tok[2].c_str()), thenRan * 10000 + line + 1);
            return;
        }
        else if (tok[0].compare("warp") == 0)
        {
            CActor* actor = world->FindMapActor(prefix);
            if (tok.size() < 4)
                g_startY = -1.0f;
            else
                g_startY = (float)atof(tok[3].c_str());
            actor->Message(0, 3, atoi(tok[1].c_str()), atoi(tok[2].c_str()), (int)g_startY);
            line++;
        }
        else if (tok[0].compare("warpparty") == 0)
        {
            if (tok.size() < 4)
                g_startY = -1.0f;
            else
                g_startY = (float)atof(tok[3].c_str());
            m_warpKind = 1;
            m_warpTime = 0;
            m_warpYaw = g_startYaw;
            m_warpX = (float)atof(tok[1].c_str());
            m_warpY = g_startY;
            m_warpZ = (float)atof(tok[2].c_str());
            return;
        }
        else if (tok[0].compare("dir") == 0)
        {
            CActor* actor = world->FindMapActor(prefix);
            actor->Message(0, 5, atoi(tok[1].c_str()), 0, 0);
            line++;
        }
        else if (tok[0].compare("see") == 0)
        {
            CActor* actor = world->FindMapActor(prefix);
            CActor* other = world->FindMapActor(tok[1]);
            actor->Message(other, 6, 0, 0, 0);
            line++;
        }
        else if (tok[0].compare("show") == 0 || tok[0].compare("hide") == 0)
        {
            // "show [name]" and "hide [name]": the label's own actor when
            // there is no name.
            int code = tok[0].compare("show") == 0 ? 1 : 2;
            CActor* actor;
            if (tok.size() > 1)
                actor = world->FindMapActor(tok[1]);
            else
                actor = world->FindMapActor(prefix);
            actor->Message(0, code, 0, 0, 0);
            line++;
        }
        else if (tok[0].compare("choose") == 0)
        {
            // choose entry1 entry2 ...: open a menu. The frame runs the
            // chosen "case" from m_choiceLine when the player has picked.
            m_choiceCount = (int)tok.size() - 1;
            for (int i = 0; i < m_choiceCount; i++)
                m_choices[i] = tok[i + 1];
            m_choiceCursor = 0;
            m_choiceLine = thenRan * 10000 + line;
            m_choiceOwner = prefix;
            return;
        }
        else if (tok[0].compare("case") == 0)
            line++;
        else if (tok[0].compare("break") == 0)
        {
            // The end of a case: skip to the line after the "endchoose".
            while (tok[0].compare("endchoose") != 0)
            {
                line++;
                tok.Tokenize(script->GetLine(line));
                tok.ToLowerAll();
            }
            line++;
        }
        else if (tok[0].compare("shadow") == 0)
        {
            CActor* actor = world->FindMapActor(prefix);
            actor->Message(0, 0x17, atoi(tok[1].c_str()), 0, 0);
            line++;
        }
        else if (tok[0].compare("opendoor") == 0 || tok[0].compare("closedoor") == 0)
        {
            // opendoor/closedoor [angle]: the 3D model of the label.
            int code = tok[0].compare("opendoor") == 0 ? 7 : 8;
            const char* name = tok[1].c_str();
            CActor* model = world->FindModel(tok[1]);
            if (model == 0)
            {
                ErrorBox("\xb8\xb5\xc5\xa9\xbf\xa1\xb7\xaf");              // 링크에러 (link error)
                ErrorBox(name);
            }
            else if (tok.size() < 3)
                model->Message(0, code, 0, 0, 0);
            else
                model->Message(0, code, atoi(tok[2].c_str()), 0, 0);
            line++;
        }
        else if (tok[0].compare("say") == 0 || tok[0].compare("shout") == 0
                 || tok[0].compare("ear") == 0 || tok[0].compare("monologue") == 0)
        {
            // say/shout/ear/monologue text [speaker]: type the text into the
            // message window. The first word picks the kind of box.
            if (tok[0].compare("say") == 0)
                m_msgFast = 0;
            else if (tok[0].compare("shout") == 0)
                m_msgFast = 1;
            else if (tok[0].compare("ear") == 0)
                m_msgFast = 2;
            else if (tok[0].compare("monologue") == 0)
                m_msgFast = 2;
            else
                m_msgFast = 3;
            if (tok.size() < 3)
                m_speaker.erase();
            else
                m_speaker = tok[2];
            m_msgScript = 0;
            m_listener1 = GetWorld()->FindMapActor(prefix);
            if (m_listener1 == 0)
            {
                m_msgScript = GetWorld()->FindZone(prefix);
                if (m_msgScript != 0)
                    m_msgScript->SetResumeLine(thenRan * 10000 + line + 1);
                else
                {
                    m_listener2 = GetWorld()->FindModel(prefix);
                    if (m_listener2 != 0)
                        m_listener2->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
                }
            }
            else
                m_listener1->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
            world->m_focus->Message(0, 0xC, 0, 0, 0);
            m_msgState = (m_msgState != 0) + 1;     // MSG_OPEN, or MSG_TYPE if a box is already open
            m_text = tok[1];
            m_textPos = 0;
            m_msgTick = 0;
            return;
        }
        else if (tok[0].compare("wait") == 0)
        {
            // Hold the label until the owner is told (Message code 0xC) to go on.
            m_text.erase();
            m_textPos = 0;
            m_msgTick = 0;
            m_msgState = MSG_WAIT;
            m_msgScript = 0;
            m_listener1 = GetWorld()->FindMapActor(prefix);
            if (m_listener1 == 0)
            {
                m_msgScript = GetWorld()->FindZone(prefix);
                if (m_msgScript != 0)
                    m_msgScript->SetResumeLine(thenRan * 10000 + line + 1);
                else
                {
                    m_listener2 = GetWorld()->FindModel(prefix);
                    if (m_listener2 != 0)
                        m_listener2->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
                }
            }
            else
                m_listener1->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
            return;
        }
        else if (tok[0].compare("close") == 0)
        {
            m_msgState = MSG_CLOSE;
            m_msgTick = 0;
            m_msgInfo.erase();
            ClearMessage();
            world->m_focus->Message(0, 0xD, 0, 0, 0);
            line++;
        }
        else if (tok[0].compare("header") == 0)
        {
            // header text [second]: the banner at the top of the screen.
            m_noticeTimer = 100;
            m_notice = tok[1];
            m_noticeLong = tok.size() == 3 ? 1 : 0;
            m_msgScript = 0;
            m_listener1 = world->FindMapActor(prefix);
            if (m_listener1 != 0)
                m_listener1->Message(0, 0x12, thenRan * 10000 + line + 1, 0, 0);
            else
            {
                m_msgScript = world->FindZone(prefix);
                if (m_msgScript != 0)
                    m_msgScript->SetResumeLine(thenRan * 10000 + line + 1);
                else
                {
                    m_listener2 = world->FindModel(prefix);
                    if (m_listener2 != 0)
                        m_listener2->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
                }
            }
            line++;
        }
        else if (tok[0].compare("msg") == 0)
        {
            m_msgInfo = tok[1];
            m_textPos = 0;
            m_msgTick = 0;
            m_msgState = MSG_WAIT;
            m_msgScript = 0;
            m_listener1 = GetWorld()->FindMapActor(prefix);
            if (m_listener1 == 0)
            {
                m_msgScript = GetWorld()->FindZone(prefix);
                if (m_msgScript != 0)
                    m_msgScript->SetResumeLine(thenRan * 10000 + line + 1);
                else
                {
                    m_listener2 = GetWorld()->FindModel(prefix);
                    if (m_listener2 != 0)
                        m_listener2->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
                }
            }
            else
                m_listener1->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
            world->m_focus->Message(0, 0xC, 0, 0, 0);
            return;
        }
        else if (tok[0].compare("dropitem") == 0)
        {
            int count = 1;
            if (tok.size() > 2)
                count = atoi(tok[2].c_str());
            g_gameData.m_itemCounts[FindItem(tok[1].c_str())] -= count;
            if (g_gameData.m_itemCounts[FindItem(tok[1].c_str())] < 0)
                ErrorBox("dropitem::minus count");
            line++;
        }
        else if (tok[0].compare("dropgold") == 0)
        {
            g_gameData.m_gold -= atoi(tok[1].c_str());
            line++;
        }
        else if (tok[0].compare("getitem") == 0)
        {
            // getitem item [count]: the message window's second text says
            // what the party got.
            int count = 1;
            if (tok.size() < 3)
                m_msgInfo = tok[1] + " \xc8\xb9\xb5\xe6    ";                // " 획득    "
            else
            {
                count = atoi(tok[2].c_str());
                m_msgInfo = tok[1] + " " + tok[2] + "\xb0\xb3 \xc8\xb9\xb5\xe6";  // "개 획득"
            }
            g_gameData.m_itemCounts[FindItem(tok[1].c_str())] += count;
            m_gotItem = FindItem(tok[1].c_str());
            m_textPos = 0;
            m_msgTick = 0;
            m_msgState = MSG_WAIT;
            m_msgScript = 0;
            m_listener1 = GetWorld()->FindMapActor(prefix);
            if (m_listener1 == 0)
            {
                m_msgScript = GetWorld()->FindZone(prefix);
                if (m_msgScript != 0)
                    m_msgScript->SetResumeLine(thenRan * 10000 + line + 1);
                else
                {
                    m_listener2 = GetWorld()->FindModel(prefix);
                    if (m_listener2 != 0)
                        m_listener2->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
                }
            }
            else
                m_listener1->Message(0, 0xC, thenRan * 10000 + line + 1, 0, 0);
            world->m_focus->Message(0, 0xC, 0, 0, 0);
            return;
        }
        else if (tok[0].compare("getgold") == 0)
        {
            int gold = atoi(tok[1].c_str());
            m_notice = tok[1] + "\xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6";       // "길드 획득" (the binary says 길드, not 골드)
            m_noticeTimer = 100;
            g_gameData.m_gold += gold;
            line++;
        }
        else if (tok[0].compare("setangle") == 0)
        {
            g_startYaw = (float)atoi(tok[1].c_str());
            m_warpYaw = g_startYaw;
            line++;
        }
        else if (tok[0].compare("addangle") == 0)
        {
            // Turn from the camera's present yaw.
            C3dView* view = (C3dView*)m_view;
            view->m_goal.yaw = view->m_cur.yaw;
            g_startYaw = view->m_goal.yaw;
            g_startYaw = (float)atoi(tok[1].c_str()) + g_startYaw;
            if (g_startYaw >= 360.0f)
                g_startYaw = g_startYaw - 360.0f;
            if (g_startYaw < 0.0f)
                g_startYaw = g_startYaw + 360.0f;
            m_warpYaw = g_startYaw;
            line++;
        }
        else if (tok[0] == "nextangle")
        {
            g_startYaw = (float)atoi(tok[1].c_str());
            m_warpYaw = g_startYaw;
            line++;
        }
        else if (tok[0] == "setspeed")
        {
            CActor* actor = world->FindMapActor(prefix);
            actor->Message(0, 0xF, atoi(tok[1].c_str()), 0, 0);
            line++;
        }
        else if (tok[0] == "setactspeed")
        {
            CActor* actor = world->FindMapActor(prefix);
            actor->Message(0, 0x10, atoi(tok[1].c_str()), 0, 0);
            line++;
        }
        else if (tok[0] == "joinparty")
        {
            world->RebuildFollowers();
            g_gameData.m_partyOrder[g_gameData.m_partySize] = g_gameData.FindCharacter(tok[1]);
            g_gameData.m_partySize++;
            world->SpawnParty();
            line++;
            g_partyChanged = 1;
        }
        else if (tok[0] == "leaveparty")
            line++;                         // nothing happens
        else if (tok[0] == "macro")
        {
            m_macro = dynamic_cast<CMacroRes*>(GetRes(tok[1]));
            m_nextState = FRAME_MACRO;
            return;
        }
        else if (tok[0] == "dispbmp")
        {
            m_fade = 300;
            m_overlay = (CBitmapRes*)GetRes(std::string(tok[1].c_str()));
            line++;
        }
        else if (tok[0] == "moveto")
        {
            // moveto map x z [y]: go to another map.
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
            return;
        }
        else
        {
            ErrorBox("Unknown Command");
            ErrorBoxCaption(line);
            ErrorBox(tok[0].c_str());
            return;
        }
    }
}
