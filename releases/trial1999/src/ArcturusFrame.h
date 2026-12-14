// ArcturusFrame.h - CArcturusFrame, the frame of every field map of the trial:
// the field, the menu, the battle and the cut scenes are its states. 0x490
// bytes, vtable 00483874 (dtor 0043D880, Create 0043D800, IsKindOf 0043D860,
// Begin 0043DD90, Run 0043E810, End 0043E120, Message 0043F550). Code
// 0043D5C0-00441900 (this file's .cpp holds the frame; the camera that follows
// is in carcturusview.cpp).
//
// The later game's version (src/ArcExe/ArcturusFrame.h) grew out of it.
// Fields whose role is only known from where they are written carry their
// offset in the name; they are renamed when the code that uses them is
// written (the battle states, the menu and the macro player).

#ifndef TRIAL_ARCTURUSFRAME_H
#define TRIAL_ARCTURUSFRAME_H

#include "Frame3d.h"
#include "BattleActors.h"

class CActor;
class CMacroRes;
class CBitmapRes;
class CActRes;
class CSprRes;
class CArcturusContext;
class CTriggerZone;
class UIDesktop;

// One command of the macro schedule: the text of a macro record and the
// channel (actor) it belongs to. 0x14 bytes, constructor 0043E660.
struct CMacroLine
{
    CMacroLine(std::string text, int channel) : m_text(text), m_channel(channel) {}
    std::string m_text;             // +0x00
    int         m_channel;          // +0x10 index into the CMacroRes channels
};

// The frame's states (m_state, +0x8C). ChangeState moves between them.
enum
{
    FRAME_FIELD = 0,                // walk around the map, run the map's script
    FRAME_MENU = 1,                 // the status menu (UIDesktop)
    FRAME_BATTLE = 2,               // a battle (CArcturusContext::StartBattle)
    FRAME_STATE3 = 3, FRAME_STATE4 = 4, FRAME_STATE5 = 5,   // dispatch to an empty function
    FRAME_MACRO = 6                 // a cut scene (CMacroRes player)
};

// The message window's states (m_msgState, +0x42C).
enum
{
    MSG_IDLE = 0,
    MSG_OPEN = 1,                   // the box opens, then text starts after 3 frames
    MSG_TYPE = 2,                   // text appears, a character a frame
    MSG_SCROLL = 3,                 // the box is full: wait 10 frames, scroll one line
    MSG_CLOSE = 4,                  // wait 3 frames, then idle
    MSG_WAIT = 5,                   // waits for a click (the field's wait and the cut scene's message end); UpdateMessage has no case for it
    MSG_DONE = 7                    // all text shown; waits for the script to go on
};

extern int g_playerScreenX;         // 00491CAC where the party leader is on the screen (written by the player's draw)
extern int g_playerScreenY;         // 00491CB0

class CArcturusFrame : public C3dFrame
{
    DECLARE_FACTORY(CArcturusFrame) // registrar 0043D5C0/0043D620, Create 0043D800, IsKindOf 0043D860

public:
    CArcturusFrame();               // 0043D9D0
    virtual ~CArcturusFrame();      // 0043DB70 (scalar deleting 0043D880)

    virtual void Begin();           // slot 3, 0043DD90
    virtual void Run();             // slot 4, 0043E810
    virtual void End();             // slot 5, 0043E120
    // Slot 6, 0043F550: messages from the actors. Code 0 starts a battle
    // (a = kind, b = the line of the battle set in the map's script), 2 and
    // 3 and 5..8 set the battle menu's state, 4 shows a notice, 5 and 6 pick
    // the acting and the target actor.
    virtual void Message(CActor* sender, int code, int a, int b, int c);

    // 0043E130: leave the current state and prepare `state`.
    void ChangeState(int state);

    // The message window.
    void UpdateMessage();           // 0043F260 one frame of the text box
    void AddChar(char c);           // 0043F050 append to the current line, wrap
    void AddWideChar(char lead, char trail);    // 0043F130 the same for two bytes
    void ScrollLines();             // 0043EC90 drop the top line
    void ClearMessage();            // 0043EE70 empty the lines and the speaker
    void UpdateHeader();            // 0043F4E0 the header banner's timer
    void UpdateNotice();            // 0043F530 the notice's countdown

    // 00461AD0 (script TU): run the map script's commands from line `line` on;
    // `prefix` is the label prefix of the object that asked.
    void RunScript(int line, std::string prefix);
    CArcturusContext* GetWorld();   // 00459860: m_context as the field's world

    // The per-state steps called by Run.
    void RunField();                // 0045C670 (menus TU)
    void RunMenu();                 // 00454E50 (ui TU)
    void RunBattle();               // 0044DC60 (battle TU)
    void RunMacro();                // 00456A30 (macro actor TU)
    // States 3, 4 and 5 are empty in the trial: Run 0043EC2D-0043EC4A calls
    // 00467B70 (the linker's one copy of every empty function) three times
    // with ecx = this. The later game has UpdateResults, UpdateShop and
    // UpdateUnused in these slots (src/ArcExe/arcturus_frame.cpp).
    void RunResults();
    void RunShop();
    void RunUnused();
    void UpdateWarp();              // 0045C330 the black fade of a warp (field_warp.cpp)
    void SeekMacro(int tick);       // 00456880 run the cut scene again up to `tick` (F5 goes 120 ticks back)
    // message_draw.cpp: the frames and texts RunField and RunMacro both draw
    // 0044B110: list the battle foes that can be aimed at into m_targets.
    void BuildTargets(int mode);

    // ---- the battle screen (battle_menu.cpp, battle_frame.cpp) ----------
    int  ItemUsable(int page, int index);       // 0044A590 can the member use entry `index` of page `page`
    void ClampMenus();                          // 0044A7A0 keep the menu windows on the screen
    void DrawMenuTexts();                       // 0044AB10 the entries of the main window
    void DrawSubTexts();                        // 0044ADA0 the entries of the second window
    // 0044AFD0 the entries of a page, no cursor. Five arguments (ret 0x14):
    // the callers pass the preview box (x, y, columns, rows) as for DrawBox;
    // the columns are not used.
    void DrawPageTexts(int x, int y, int cols, int rows, int mode);
    void ConfirmMenu();                         // 0044B370 the entry under the cursor was chosen
    void ClickMenu();                           // 0044BC70 open or close the second window with the mouse
    void RunBattleMenu();                       // 0044BFA0 one frame of the command menu
    int  HitMenu();                             // 0044C660 what the mouse is on in the main window
    int  HitSub();                              // 0044C7C0 1 when the mouse is inside the second window
    int  HitPreview();                          // 0044C820 1 when the mouse is inside the preview
    void DrawMenuFrame(int x, int y, int cols, int rows);   // 0044C880
    void DrawNoticeFrame();                     // 0044CC80
    void DrawNoticeText();                      // 0044CF20
    void DrawScrollBar();                       // 0044CFB0
    void PickAim(float* x, float* z);           // 0044D3A0 choose a place on the ground
    int  PickTarget();                          // 0044D8E0 choose a foe or a member
    void DrawNotice();                          // 0044DAA0
    void UpdateNoticeCamera();                  // 0044DAE0 while a notice shows: count it down and keep the camera

    // ---- layout ------------------------------------------------------
    int         m_warpKind;         // +0x64 what the field does at the end of the next frames: 1 "warpparty" (stay on the
                                    //       map), 2 "moveto" (go to another map), 3 after Begin (enter the map); set by RunScript
    int         m_warpTime;         // +0x68 frames since the warp was asked for (0 when it is)
    float       m_warpYaw;          // +0x6C g_startYaw at that moment
    std::string m_warpMap;          // +0x70 the map "moveto" goes to (empty after Begin)
    float       m_warpX;            // +0x80 where the party appears
    float       m_warpY;            // +0x84 height, -1 to put it on the ground
    float       m_warpZ;            // +0x88
    int         m_state;            // +0x8C FRAME_*
    int         m_nextState;        // +0x90 a state to enter at the top of the next frame, or -1
    int         m_stateTick;        // +0x94 frames in this state (0 at ChangeState)
    int         m_battleKind;       // +0x98 0 normal, 1 ambush, others (Message code 0's `a`)
    float       m_battleX;          // +0x9C the field enemy's origin the battle is fought around
    float       m_battleZ;          // +0xA0
    int         m_menuMode;         // +0xA4 the battle command menu's page (1, 6, 10, 12, 13, 14)
    CActor*     m_battleLeader;     // +0xA8 the party member that acts
    CActor*     m_menuActor;        // +0xAC the actor the menu belongs to
    CActor*     m_target;           // +0xB0 the foe aimed at
    CActor*     m_targets[10];      // +0xB4 the foes that can be aimed at
    int         m_targetCursor;     // +0xDC index of m_target in m_targets
    int         m_targetCount;      // +0xE0
    int         m_menuCursor;       // +0xE4
    int         m_menuX;            // +0xE8 screen centre x - 120
    int         m_menuY;            // +0xEC screen centre y - 25
    int         m_menuCols;           // +0xF0 6
    int         m_menuRows;           // +0xF4 7
    CBattleSetup m_setup;           // +0xF8 filled by Message code 0 (0x198 bytes: to +0x290;
                                    // ~CArcturusFrame destroys its m_itemName[10] at +0x1F0)
    // The battle command menu is up to three windows of 20 pixel rows:
    // the main one (m_menuX/Y/Cols/Rows, the cursor and m_menuScroll rows
    // scrolled), a second one that a choice opens beside it (m_sub*; the
    // main window's state is parked here while it is open), and a preview
    // of the choice under the cursor (m_preview*).
    int         m_menuHover;        // +0x290 what the mouse is on: -100 up arrow, -99 down arrow, -98 scroll
                                    //        bar, -97 title bar, -1 nothing
    int         m_subMode;          // +0x294 the page (mode) the main window had before the second one opened
    int         m_subCursor;        // +0x298 its cursor
    int         m_subScroll;        // +0x29C its scroll
    int         m_menuScroll;       // +0x2A0 the first row shown in the main window
    int         m_subX;             // +0x2A4 the second window: place, columns, rows
    int         m_subY;             // +0x2A8
    int         m_subCols;          // +0x2AC 6 at the start
    int         m_subRows;          // +0x2B0 7
    int         m_previewX;         // +0x2B4 the preview window
    int         m_previewY;         // +0x2B8
    int         m_previewCols;      // +0x2BC
    int         m_previewRows;      // +0x2C0
    int         m_dragDX;           // +0x2C4 where the title bar was grabbed
    int         m_dragDY;           // +0x2C8
    int         m_subOpen;          // +0x2CC the second window is open
    int         m_previewOpen;      // +0x2D0 the preview is drawn
    int         m_hoverTab;         // +0x2D4 the tab button under the mouse (100 to 103), -1
    int         m_tab;              // +0x2D8 the tab of the item pages: 0 skills, 1 to 3 the other three
    int         m_pickDepth;        // +0x2DC non 0 while the ground draw fills the pick list
    int         m_pickX;            // +0x2E0 the mouse position the pick tests
    int         m_pickY;            // +0x2E4
    int         m_zoomTimer;             // +0x2E8 frames the camera stays close (Message code 3)
    int         m_aimDX;             // +0x2EC
    int         m_aimDZ;             // +0x2F0
    int         m_menuTick;             // +0x2F4
    int         m_flashCount;             // +0x2F8 Message code 7: how many screen flashes are left
    int         m_flashDelay;             // +0x2FC
    int         m_flashRed;             // +0x300
    int         m_damage;             // +0x304 the hit counter the battle shows (Message code 8 adds one)
    int         m_damageTimer;             // +0x308 frames the counter stays (Message code 8's argument)
    CMacroRes*  m_macro;            // +0x30C the cut scene being played
    int         m_macroTick;        // +0x310 the cut scene's tick (frames * 12 steps), counted by RunMacro
    int         m_macroState;       // +0x314 what RunMacro does next: 0 run the next command, 1 a message is typing, 2 wait for a click
    std::multimap<int, CMacroLine> m_schedule;  // +0x318 time key (frame * 12 + step) -> command
    std::multimap<int, CMacroLine>::iterator m_macroNext;   // +0x328 the next command to run
    int         m_gotoTick;         // +0x32C the tick to jump to (StartMacro), -1 when none
    int         m_cursor;           // +0x330 which mouse cursor the field shows (RunField): 0 walk, 1 talk (m_pickActor),
                                    //        2 examine (m_pickModel), 3 far away, 4 the party, 5 turning the camera,
                                    //        6 a message is up, 7 a menu is up
    CActor*     m_pickActor;        // +0x334 the actor under the cursor when m_cursor is 1
    CActor*     m_pickModel;        // +0x338 the model under the cursor when m_cursor is 2
    CBitmapRes* m_overlay;          // +0x33C the picture shown over the scene
    int         m_fade;             // +0x340 frames of fade left; 3 and more draw m_overlay
    std::string m_choices[5];       // +0x344 the entries of the "choose" menu
    std::string m_choiceOwner;      // +0x394 the label prefix whose script asked
    int         m_choiceCount;      // +0x3A4 the entries of the "choose" menu in m_choices
    int         m_choiceCursor;     // +0x3A8 0 when the menu opens
    int         m_choiceLine;       // +0x3AC the script line of the "choose" (+10000 inside an if's then-part)
    std::string m_speaker;          // +0x3B0 the name shown on the message window
    int         m_msgFast;          // +0x3C0 the box kind: 0 say, 1 shout (typed instantly), 2 ear or monologue
    std::string m_line[5];          // +0x3C4 the lines of the message window
    int         m_curLine;          // +0x414 the line being typed
    int         m_textPos;          // +0x418 next character of m_text
    std::string m_text;             // +0x41C the whole message
    int         m_msgState;         // +0x42C MSG_*
    int         m_msgTick;          // +0x430 frames in this message state
    int         m_msgSkip;          // +0x434 1: show the rest of the text now (a click or key)
    CActor*     m_listener1;        // +0x438 told (code 0xD) when the text is done
    CActor*     m_listener2;        // +0x43C told as well
    CTriggerZone* m_msgScript;      // +0x440 a trigger zone whose script goes on when the text is done (CTriggerZone::Run)
    std::string m_notice;           // +0x444 the notice text (Message code 4)
    int         m_noticeTimer;      // +0x454 frames the notice has left (50 at the start)
    int         m_gotItem;          // +0x458 the item index "getitem" gave last, -1 after Begin
    int         m_noticeLong;       // +0x45C 1 when "header" has a second word
    std::string m_msgInfo;          // +0x460 text of "msg" and "getitem", cleared by "close"
    int         m_headerTick;       // +0x470 frames of the header banner
    int         m_headerState;      // +0x474 0 off, 1 short (6 frames), 2 long (300 frames)
    int         m_villageName;      // +0x478 the number "sysex vilname" was given (the cut scene draws a fixed name)
    int         m_x47C[4];          // +0x47C cleared when the menu opens
    UIDesktop*  m_ui;               // +0x48C the status menu while the state is FRAME_MENU
};

// battle_menu.cpp: what the battle's menu modes are (see there).
int IsMenuMode(int mode);           // 0044A710 the modes that show the menu windows (int: mov eax,1 / xor eax,eax)
int IsTargetMode(int mode);         // 0044A750 the modes that choose a foe
bool IsAllyMode(int mode);          // 0044A790 the mode that chooses a member
int  PageRows(int mode);            // 0044B260 the number of entries of the page of a mode

#endif
