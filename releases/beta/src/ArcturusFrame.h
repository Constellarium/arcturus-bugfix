// ArcturusFrame.h - CArcturusFrame, the frame of every field map of the trial:
// the field, the menu, the battle and the cut scenes are its states. 0x490
// bytes, vtable 00483874 (dtor 00440820 (trial 0043D880), Create 004407A0 (trial 0043D800), IsKindOf trial 0043D860,
// Begin trial 0043DD90, Run trial 0043E810, End trial 0043E120, Message trial 0043F550). Code
// 00440520 (trial 0043D5C0)-trial 00441900 (this file's .cpp holds the frame; the camera that follows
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
// channel (actor) it belongs to. 0x14 bytes, constructor 004414B0 (trial 0043E660).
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
    DECLARE_FACTORY(CArcturusFrame) // registrar 00440520 (trial 0043D5C0)/00440580 (trial 0043D620), Create 004407A0 (trial 0043D800), IsKindOf trial 0043D860

public:
    CArcturusFrame();               // 00440970 (trial 0043D9D0)
    virtual ~CArcturusFrame();      // 00440B80 (trial 0043DB70) (scalar deleting 00440820 (trial 0043D880))

    virtual void Begin();           // slot 3, trial 0043DD90
    virtual void Run();             // slot 4, trial 0043E810
    virtual void End();             // slot 5, trial 0043E120
    // Slot 6, trial 0043F550: messages from the actors. Code 0 starts a battle
    // (a = kind, b = the line of the battle set in the map's script), 2 and
    // 3 and 5..8 set the battle menu's state, 4 shows a notice, 5 and 6 pick
    // the acting and the target actor.
    virtual void Message(CActor* sender, int code, int a, int b, int c);

    // 004410D0 (trial 0043E130): leave the current state and prepare `state`.
    void ChangeState(int state);

    // The message window.
    void UpdateMessage();           // 00442630 (trial 0043F260) one frame of the text box
    void AddChar(char c);           // 00442420 (trial 0043F050) append to the current line, wrap
    void AddWideChar(char lead, char trail);    // 00442500 (trial 0043F130) the same for two bytes
    void ScrollLines();             // 00442060 (trial 0043EC90) drop the top line
    void ClearMessage();            // 00442240 (trial 0043EE70) empty the lines and the speaker
    void UpdateHeader();            // trial 0043F4E0 the header banner's timer
    void UpdateNotice();            // 00442940 (trial 0043F530) the notice's countdown
    int  OverlayShown();            // 00442960 (Beta) 1 while anything is shown over the scene
    void DrawHeader();              // 004429D0 (Beta) banner, header pictures, caption boxes
    void DrawCrowdTexts();          // 00442DC0 (Beta) the captions' texts
    void DrawFrames();              // 00442EC0 (Beta) message, notice, info and choice boxes, compass

    // trial 00461AD0 (script TU): run the map script's commands from line `line` on;
    // `prefix` is the label prefix of the object that asked.
    void RunScript(int line, std::string prefix);
    CArcturusContext* GetWorld();   // 00461020 (trial 00459860): m_context as the field's world

    // The per-state steps called by Run.
    void RunField();                // trial 0045C670 (menus TU)
    void RunMenu();                 // 0045AB10 (trial 00454E50) (ui TU)
    void RunBattle();               // trial 0044DC60 (battle TU)
    void RunMacro();                // trial 00456A30 (macro actor TU)
    // States 3, 4 and 5 are empty in the trial: Run 0043EC2D-0043EC4A calls
    // trial 00467B70 (the linker's one copy of every empty function) three times
    // with ecx = this. The later game has UpdateResults, UpdateShop and
    // UpdateUnused in these slots (src/ArcExe/arcturus_frame.cpp).
    void RunResults();
    void RunShop();
    void RunUnused();
    void UpdateWarp();              // trial 0045C330 the black fade of a warp (field_warp.cpp)
    void SeekMacro(int tick);       // 0045E230 (trial 00456880) run the cut scene again up to `tick` (F5 goes 120 ticks back)
    // message_draw.cpp: the frames and texts RunField and RunMacro both draw
    // trial 0044B110: list the battle foes that can be aimed at into m_targets.
    void BuildTargets(int mode);
    // 00450B40 (Message code 9): the battle command `a` was picked in the menu: keep it
    // (m_command) and set up the aim it needs (m_menuMode, the target list).
    void OnCommand(int a);

    // ---- the battle screen (battle_menu.cpp, battle_frame.cpp) ----------
    int  ItemUsable(int page, int index);       // trial 0044A590 can the member use entry `index` of page `page`
    void ClampMenus();                          // trial 0044A7A0 keep the menu windows on the screen
    void DrawMenuTexts();                       // trial 0044AB10 the entries of the main window
    void DrawSubTexts();                        // trial 0044ADA0 the entries of the second window
    // trial 0044AFD0 the entries of a page, no cursor. Five arguments (ret 0x14):
    // the callers pass the preview box (x, y, columns, rows) as for DrawBox;
    // the columns are not used.
    void DrawPageTexts(int x, int y, int cols, int rows, int mode);
    void ConfirmMenu();                         // trial 0044B370 the entry under the cursor was chosen
    void ClickMenu();                           // trial 0044BC70 open or close the second window with the mouse
    void RunBattleMenu();                       // trial 0044BFA0 one frame of the command menu
    int  HitMenu();                             // trial 0044C660 what the mouse is on in the main window
    int  HitSub();                              // trial 0044C7C0 1 when the mouse is inside the second window
    int  HitPreview();                          // trial 0044C820 1 when the mouse is inside the preview
    void DrawMenuFrame(int x, int y, int cols, int rows);   // trial 0044C880
    void DrawNoticeText();                      // 00450140 (trial 0044CF20)
    void DrawScrollBar();                       // trial 0044CFB0
    void PickAim(float* x, float* z);           // 004501D0 (trial 0044D3A0) choose a place on the ground
    int  PickTarget();                          // 00450710 (trial 0044D8E0) choose a foe or a member
    void DrawNotice();                          // trial 0044DAA0
    void UpdateNoticeCamera();                  // 004509C0 (trial 0044DAE0) while a notice shows: count it down and keep the camera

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
    // Beta: 12 targets (PickTarget 00450710 indexes +0xB4 + 4 * i, its cursor is +0xE4 and
    // its count +0xE8; the count of 12 is inferred), and no battle-menu ints here (the Beta's
    // battle menu is the CMenu classes): m_setup starts at +0xEC (Message 0044385C writes
    // its foe count there and the item count at +0x1E0).
    CActor*     m_targets[12];      // +0xB4 the foes that can be aimed at
    int         m_targetCursor;     // +0xE4 (trial +0xDC) index of m_target in m_targets
    int         m_targetCount;      // +0xE8 (trial +0xE0)
    CBattleSetup m_setup;           // +0xEC (trial +0xF8) filled by Message code 0 (0x198 bytes: to +0x284;
                                    // ~CArcturusFrame destroys its m_itemName[10] at +0x1F0)
    int         m_pickDepth;        // +0x284 (Beta) non 0 while the ground draw fills the pick list
    int         m_pickX;            // +0x288 (Beta: Message 00443750 code 0) the mouse position the pick tests
    int         m_pickY;            // +0x28C
    int         m_zoomTimer;        // +0x290 frames the camera stays close (Message code 3)
    int         m_aimDX;            // +0x294
    int         m_aimDZ;            // +0x298
    int         m_flashCount;       // +0x29C Message code 7: how many screen flashes are left
    int         m_flashDelay;       // +0x2A0
    int         m_flashRed;         // +0x2A4
    int         m_damage;           // +0x2A8 the hit counter the battle shows (Message code 8 adds one)
    int         m_damageTimer;      // +0x2AC frames the counter stays (Message code 8's argument)
    int         m_command;          // +0x2B0 Beta: the battle command picked in the menu (00450B40, Message
                                    //  code 9, stores it; -1 when a battle is set up). Placeholder name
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
    std::string m_choices[10];      // +0x2EC the entries of the "choose" menu (Beta: ten; the constructor
                                    //  00440970 builds 10 strings here, the trial 5)
    std::string m_choiceOwner;      // +0x38C the label prefix whose script asked
    int         m_choiceCount;      // +0x39C the entries of the "choose" menu in m_choices
    int         m_choiceCursor;     // +0x3A0 0 when the menu opens
    int         m_choiceLine;       // +0x3A4 the script line of the "choose" (+10000 inside an if's then-part)
    // Beta: the "choose" menu's box (DrawFrames 00442EC0 widens m_choiceWidth to the
    // widest entry and draws the box at (m_choiceX, m_choiceY + 20)).
    int         m_choiceWidth;      // +0x3A8 pixels
    int         m_choiceX;          // +0x3AC
    int         m_choiceY;          // +0x3B0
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
    // Beta: 0xC more here; trial +0x444..+0x478 sit 0x10 later
    // (UpdateNotice 00442940 reads m_noticeTimer at +0x464).
    int         m_x448;             // +0x448 set by the battle runner 00450C50 (not named yet)
    int         m_compassAngle;     // +0x44C the compass's north, from a frame variable (00440DF0);
                                    //  name from the later game, which has the same compass
    int         m_x450;             // +0x450 set by the cut scene and the script (not named yet)
    std::string m_notice;           // +0x444 the notice text (Message code 4)
    int         m_noticeTimer;      // +0x454 frames the notice has left (50 at the start)
    int         m_gotItem;          // +0x458 the item index "getitem" gave last, -1 after Begin
    int         m_noticeLong;       // +0x45C 1 when "header" has a second word
    std::string m_msgInfo;          // +0x460 text of "msg" and "getitem", cleared by "close"
    int         m_headerTick;       // +0x470 frames of the header banner
    int         m_headerState;      // +0x474 0 off, 1 short (6 frames), 2 long (300 frames)
    int         m_villageName;      // +0x478 the number "sysex vilname" was given (the cut scene draws a fixed name)
    // build fix: the trial's battle command menu fields. The Beta frame has none of them
    // (Message 00443750 code 0 clears m_pickX.. at +0x288, right after m_setup and
    // m_pickDepth; code 2 opens the Beta's command menu in the global menu objects
    // 0057FA50 / 0057FA80); the trial's battle menu code still uses them, so they sit in
    // the Beta bytes before m_speaker. Their offsets are not the Beta's.
    // The battle command menu is up to three windows of 20 pixel rows:
    // the main one (m_menuX/Y/Cols/Rows, the cursor and m_menuScroll rows
    // scrolled), a second one that a choice opens beside it (m_sub*; the
    // main window's state is parked here while it is open), and a preview
    // of the choice under the cursor (m_preview*).
    // Beta: these are static (the Beta frame has no room for them: its +0x48C..+0x5B4
    // holds the banner and caption members below); the trial's battle menu code that
    // uses them is a build fix that does not match the Beta.
    static int  m_menuHover;        // +0x290 what the mouse is on: -100 up arrow, -99 down arrow, -98 scroll
                                    //        bar, -97 title bar, -1 nothing
    static int  m_subMode;          // +0x294 the page (mode) the main window had before the second one opened
    static int  m_subCursor;        // +0x298 its cursor
    static int  m_subScroll;        // +0x29C its scroll
    static int  m_menuScroll;       // +0x2A0 the first row shown in the main window
    static int  m_subX;             // +0x2A4 the second window: place, columns, rows
    static int  m_subY;             // +0x2A8
    static int  m_subCols;          // +0x2AC 6 at the start
    static int  m_subRows;          // +0x2B0 7
    static int  m_previewX;         // +0x2B4 the preview window
    static int  m_previewY;         // +0x2B8
    static int  m_previewCols;      // +0x2BC
    static int  m_previewRows;      // +0x2C0
    static int  m_dragDX;           // +0x2C4 where the title bar was grabbed
    static int  m_dragDY;           // +0x2C8
    static int  m_subOpen;          // +0x2CC the second window is open
    static int  m_previewOpen;      // +0x2D0 the preview is drawn
    static int  m_hoverTab;         // +0x2D4 the tab button under the mouse (100 to 103), -1
    static int  m_tab;              // +0x2D8 the tab of the item pages: 0 skills, 1 to 3 the other three
    static int  m_menuTick;
    // build fix: the trial's battle-command-menu ints (trial +0xE4..+0xF4), used only by the
    // trial's battle menu code (not the Beta's); static as well.
    static int  m_menuCursor;
    static int  m_menuX;            // screen centre x - 120
    static int  m_menuY;            // screen centre y - 25
    static int  m_menuCols;         // 6
    static int  m_menuRows;         // 7
    // Beta +0x48C..+0x5B4 (named from the draws 004429D0 / 00442DC0 and the cut scene's
    // "sysex vilname", "header" and "crowd" commands in 0045E3D0):
    std::string m_vilLeft;          // +0x48C "sysex vilname left.tga right.tga": the two halves
    std::string m_vilRight;         // +0x49C  of the village name (m_headerState 2)
    int         m_picTick[5];       // +0x4AC "header n time file": frames shown (counts up,
                                    //  off after 3 * m_picTime), 0 off
    int         m_picTime[5];       // +0x4C0 the fade in and out time
    std::string m_picFile[5];       // +0x4D4 the texture; slot n's place on the screen is fixed
                                    //  (0 to 3 the corners, 4 the centre)
    int         m_crowdTimer[6];    // +0x524 "crowd n rows text": frames left (100)
    int         m_crowdStyle[6];    // +0x53C the box's frame (DrawTitleFrame's action)
    std::string m_crowdText[6];     // +0x554 the text; slot n's place on the screen is fixed
    int         m_x47C[4];          // +0x5B4 (trial +0x47C) cleared when the menu opens
    UIDesktop*  m_ui;               // +0x5C4 (trial +0x48C) the status menu while the state is FRAME_MENU
    // Beta: 0x5C8 bytes (trial 0x490); the 0x138 extra bytes are placed by region above
    // (members before +0x3B0 moved by other amounts: not done yet).
};

// battle_menu.cpp: what the battle's menu modes are (see there).
int IsMenuMode(int mode);           // trial 0044A710 the modes that show the menu windows (int: mov eax,1 / xor eax,eax)
int IsTargetMode(int mode);         // trial 0044A750 the modes that choose a foe
bool IsAllyMode(int mode);          // trial 0044A790 the mode that chooses a member
int  PageRows(int mode);            // trial 0044B260 the number of entries of the page of a mode

#endif
