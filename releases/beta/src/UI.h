// UI.h - the trial's in-game menu (0x467B80-0x46C8xx, written later): only
// what the frame creates and talks to is declared here.
//
// The trial's menu is a UIDesktop (0x268 bytes) that owns vectors of 0x10 byte
// party icons and a tree of widgets. The base widget is the same as the later
// game's (src/ArcExe/UI.h): a vtable, a list of children and a parent. The
// later game's UI is the descendant of these classes.

#ifndef TRIAL_UI_H
#define TRIAL_UI_H

#include "Common.h"
#include "MenuTable.h"

class CRC;
class CSprRes;
class CActRes;
struct CCharacter;

// The Beta's menu icon, 0x34 bytes, no vtable (constructor 00472140): a sprite action
// with a label, at (x, y). The trial's 0x10-byte UIPartyIcon {id, tick, selected, pulse}
// grew the place, the sprite, the act and the label; the three kinds of icon (the party
// members, the diary icons and the tabs) all take their files in Setup. Each one grows
// and shrinks once when it is picked or touched: the tick counts 0..17, and the size is
// 1 + sin(tick * 10 degrees) * 0.5 (when `pulse` is 1, a pick) or * 0.2 (a touch).
struct UIPartyIcon
{
    UIPartyIcon();                              // 00472140
    // 00472170: place it, load its sprite and act, and set its action, frame and label.
    void  Setup(int x, int y, const char* act, const char* spr, int action, int frame, const char* label);
    void  Draw(CRC* rc);                        // 004722B0 a party member or a diary icon (label beside it)
    void  DrawTab(CRC* rc);                     // 004723D0 a tab (label to the right)
    // Start the pulse: 1 a pick (to 1.5 times the size), 0 a touch (1.2 times). Inline (the
    // later game's UIZoomIcon::Pulse).
    void  Pulse(int kind) { m_tick = 0; m_pulse = kind; }

    int         m_x;                // +0x00
    int         m_y;                // +0x04
    CSprRes*    m_spr;              // +0x08
    CActRes*    m_act;              // +0x0C
    int         m_action;           // +0x10 the action of the act (the character or tab number)
    int         m_frame;            // +0x14
    std::string m_label;            // +0x18
    int         m_tick;             // +0x28 18 when idle
    int         m_selected;         // +0x2C
    int         m_pulse;            // +0x30
};

// A tab icon (inferred): the tabs' constructors keep the pointer `new` returned instead of
// the constructor's return value, which is what an inline constructor that only calls
// UIPartyIcon's gives (the later game's tab icons are a subclass too, UIZoomIcon).
struct UITabIcon : public UIPartyIcon
{
    UITabIcon() {}
};

// The base widget (the later game's UIObject is the same).
class UIObject
{
public:
    UIObject();                                 // 0046FEE0 (trial 00467950) (the same code as the later game's)
    virtual ~UIObject();                        // 0046FF40 (trial 004679A0), slot 0 via 0046FF20 (trial 00467980)
    // The base slots are empty (trial 00467B60 takes the CRC and returns; trial 00467B70
    // takes nothing). RunMenu calls 1, 3 and 2 in turn to draw, and 4-6 and 8
    // for the mouse.
    virtual void DrawBack(CRC* rc) {}           // slot 1: back buffer locked, first (under the sprites)
    virtual void DrawFront(CRC* rc) {}          // slot 2: back buffer locked, last (text over the sprites)
    virtual void DrawSprites(CRC* rc) {}        // slot 3: inside BeginScene
    virtual void OnLeftDown() {}                // slot 4: left button pressed
    virtual void OnRightDown() {}               // slot 5: right button pressed
    virtual void OnUp() {}                      // slot 6: either button released
    virtual void Slot7() {}                     // slot 7
    virtual void OnHover() {}                   // slot 8: once a frame
    // (the trial's Slot9 / Slot10 are not in the Beta: UIObject has 10 slots, vtable
    //  004895D8, with Notify at slot 9)
    // Slot 11, trial 00447E20 (ret 0x10): a child reports to its parent.
    virtual void Notify(UIObject* sender, int code, int a, int b) {}

    void AddChild(UIObject* child);             // 0046FFD0 (trial 00467A30)
    void RemoveChild(UIObject* child);          // trial 00467A80
    void DeleteAll();                           // 00470020 (trial 00467AE0)
    void SetCapture();                          // 00470080 (trial 00467B40) the desktop sends the mouse to this widget first
    void ReleaseCapture();                      // 00470090 (trial 00467B50)

protected:
    std::list<UIObject*> m_children;            // +0x04
    UIObject* m_parent;                         // +0x10
};

// One line of the desktop's pop-up menu, 0x5C bytes.
struct UIPopupItem
{
    char m_text[0x50];              // +0x00
    int  m_id;                      // +0x50 what the line does
    int  m_arg1;                    // +0x54 (the row of the party or of the list)
    int  m_arg2;                    // +0x58
};

// The list of the items the party has, of one kind (a tab of the item page).
// At 005713F8, 0x10 bytes; used by the tab only.
class CItemList
{
public:
    // 0046E0A0: from src/ArcExe menu_lists.cpp; Beta bytes identical (evidence: 0046e0a0
    // ??0CItemList@@QAE@XZ game:jewel-sp5-o2:menu_lists.obj exact). Trial 00465880.
    CItemList() { m_names = 0; m_qty = 0; m_index = 0; m_count = 0; }
    ~CItemList() { Clear(); }                   // the thunk trial 00465890 jumps to Clear
    void Build(int filter);                     // trial 004658A0
    void Clear();                               // 0046E4B0 (trial 00465BA0)

    int          m_category;                    // +0x00 Beta (as the later game): the list's category
    int          m_count;                       // +0x04 (trial +0x00)
    std::string* m_names;                       // +0x08 the names (a new[] array)
    int*         m_index;                       // +0x0C the item table index of each
    int*         m_qty;                         // +0x10 how many the party has
};
extern CItemList g_itemList;                    // 005801D8 (trial 005713F8)

// 0x28 bytes, vtable 00483FF0: a vertical scroll bar of the item list.
class UIScrollBar : public UIObject
{
public:
    UIScrollBar();                              // 004724A0 (trial 0046C3B0); out of line: the panes call it
    void SetBounds(int x, int y, int length);   // 004724C0 (trial 0046C400) the value goes to 0
    int  ThumbOffset();                         // 004726C0 (trial 0046C5F0)
    int  ValueAt(int y);                        // 004726E0 (trial 0046C610)

    virtual void DrawSprites(CRC* rc);          // trial 0046C420
    virtual void OnLeftDown();                  // trial 0046C630
    virtual void OnUp();                        // trial 0046C700 (a jump to ReleaseCapture)
    virtual void OnHover();                     // 004727E0 (trial 0046C710) drags the thumb

    int m_x;                        // +0x14
    int m_y;                        // +0x18
    int m_length;                   // +0x1C the shaft in cells of 20 pixels
    int m_value;                    // +0x20 the top row
    int m_count;                    // +0x24 the number of rows
};

// 0x34 bytes, vtable 00483FBC: a radio button of the item list (its label and
// a small box).
class UIRadioBtn : public UIObject
{
public:
    UIRadioBtn() { m_state = 0; }                // inline in UITab::Rebuild
    // No destructor is declared: the generated one (trial 0046C240) does not store
    // the vtable pointer.
    // 0045AF50 (trial 0046C0A0): an inline COMDAT, emitted in the pane unit that calls it.
    void Setup(int x, int y, std::string label, int id)
    {
        m_x = x;
        m_y = y;
        m_label = label;
        m_id = id;
    }

    virtual void DrawBack(CRC* rc);             // trial 0046C7B0
    virtual void DrawSprites(CRC* rc);          // trial 0046C7E0
    virtual void OnLeftDown();                  // trial 0046C760
    virtual void Notify(UIObject* sender, int code, int a, int b);  // trial 0046C860

    int         m_x;                // +0x14
    int         m_y;                // +0x18
    int         m_id;               // +0x1C the kind of item it picks
    std::string m_label;            // +0x20
    int         m_state;            // +0x30 1 when picked
};

// The base of the menu's three tabs (vtable 0048965C, 0x34 bytes; the later game's
// UITab, src/ArcExe UIWidgets.h): a row of tab icons over the page that is shown. The
// subclasses (UIPane.h) hold their pages as members and only set m_sel / m_page in
// Select; the drawing and the mouse are this class's.
class UIPane;
class UITab : public UIObject
{
public:
    UITab();                                    // 004717A0
    virtual ~UITab();                           // 00471800 (slot 0 via 004717E0)
    virtual void DrawBack(CRC* rc);             // 00471830 the page, then the tab sheet "tabN-5.bmp"
    virtual void DrawSprites(CRC* rc);          // 004718A0 the page, then the tab icons
    virtual void OnLeftDown();                  // 004718E0 a click on a tab icon shows its page
    virtual void OnHover();                     // 00471980 the tab icon under the mouse pulses
    // Slot 10: show page `n`.
    virtual void Select(int n) { m_sel = n; }   // 004717D0

    int                       m_sel;            // +0x14 page shown
    UIPane*                   m_page;           // +0x18
    UIPartyIcon*              m_curTab;         // +0x1C picked tab icon
    UIPartyIcon*              m_hoverTab;       // +0x20
    std::vector<UIPartyIcon*> m_tabs;           // +0x24
};

// 0x18 bytes, vtable 00483894: the button at the top right that closes the
// menu.
class UICloseSession : public UIObject
{
public:
    UICloseSession() { m_pressed = 0; }         // inline (the vtable is stored first)
    virtual void DrawSprites(CRC* rc);          // trial 004690B0
    virtual void OnLeftDown();                  // trial 004691D0
    virtual void OnUp();                        // trial 00469220
    int           m_pressed;                    // +0x14 1 while the button is held down
};

#include "UIPane.h"

// 0x3F4 bytes (Beta; trial 0x268), constructor 004700A0, destructor 00470520 (deleting
// 00470390), the global g_desktop. The screen's frame, the left bar of icons (the party
// on the status tab, the diary icons on the diary tab) and the pop-up menu. The Beta
// holds its three tabs as members (the trial made one UITab and kept a pointer): this is
// the 0x18C bytes found before m_capture.
class UIDesktop : public UIObject
{
public:
    UIDesktop();                                // 004700A0
    virtual ~UIDesktop();                       // 00470520

    virtual void DrawBack(CRC* rc);             // 004707B0
    virtual void DrawFront(CRC* rc);            // 00470B20 the pop-up's lines
    virtual void DrawSprites(CRC* rc);          // 00470870
    virtual void OnLeftDown();                  // 00470F10
    virtual void OnRightDown();                 // 00471420
    virtual void OnUp();                        // 00471340
    virtual void Slot7();                       // 00471590
    virtual void OnHover();                     // 00470E00
    void CloseMenu();                           // 00468000 (trial): m_open = 0 (UICloseSession::OnUp)

    void SelectTab(int n);                      // 00470760 0 status, 1 diary, 2 tactics
    void AddPopupItem(const char* text, int id, int arg1, int arg2);    // 00471670 (trial 00468F80)
    void OpenPopup(int x, int y, UIObject* owner);                      // 00471710 (trial 00469020)
    int  PopupHit();                            // 00470D90 (trial 004688E0) the line under the mouse, or -1

    int                       m_tabIndex;       // +0x14 the tab shown (SelectTab)
    std::vector<UIPartyIcon*> m_members;        // +0x18 one icon per party member
    std::vector<UIPartyIcon*> m_pages;          // +0x28 the five diary icons
    UIStatusTab   m_statusTab;                  // +0x38
    UIDiaryTab    m_diaryTab;                   // +0xF4
    UITacticsTab  m_tacticsTab;                 // +0x18C
    UITab*        m_tab;                        // +0x1D4 the tab shown
    UIPartyIcon*  m_current;                    // +0x1D8 the selected icon
    int           m_index;                      // +0x1DC the selected icon's number
    UIPartyIcon*  m_hover;                      // +0x1E0 the icon under the mouse (OnHover 00470E00)
    UIObject*     m_capture;                    // +0x1E4 the widget that has the mouse first
    int           m_open;                       // +0x1E8 1 while the menu is open
    UIPopupItem   m_items[5];                   // +0x1EC
    int           m_itemCount;                  // +0x3B8
    int           m_popup;                      // +0x3BC 1 while the pop-up is shown
    int           m_popupCols;                  // +0x3C0 its width in cells of 20 pixels, minus the two ends
    int           m_popupRows;                  // +0x3C4 its height in lines of 20 pixels
    int           m_popupX;                     // +0x3C8
    int           m_popupY;                     // +0x3CC
    UIObject*     m_popupOwner;                 // +0x3D0 the widget that asked for it
    std::string   m_help1;                      // +0x3D4 the two help lines at the bottom
    std::string   m_help2;                      // +0x3E4

    // inferred inline (one g_desktop load per call in UIStatusPane::OnHover 0045D4C0)
    void SetHelp(const char* line1, const char* line2) { m_help1 = line1; m_help2 = line2; }
};

extern UIDesktop* g_desktop;                    // 00584508
extern CCharacter* g_curChar;                   // 0058450C the member the menu shows
extern int g_menuFrame;                         // 00584510 counts the frames drawn by the desktop

// 0045A4A0: draw the scene's bitmap `name` at (x, y); "DrawBitmap : bitmap %s not found"
// when the scene has none.
void DrawBitmap(CRC* rc, int x, int y, const char* name);

// CMenuItem (one row of a command menu) is in MenuTable.h.

// One page of the command menu, 0x14 bytes.
struct CMenuPage
{
    CMenuPage() {}                  // only the list: 0045A1E9 sets m_id and m_flag after it
    ~CMenuPage();                   // trial 00459FD0: deletes its items
    std::list<CMenuItem*> m_items;  // +0x00
    int         m_flag;             // +0x0C 1 for every page
    int         m_id;               // +0x10 the page number
};
// The list of the pages; at exit (and when it is cleared) it deletes them.
class CMenuPageList : public std::list<CMenuPage*>
{
public:
    ~CMenuPageList();               // trial 0045A0B0 (the static destructor reaches it by the thunk 0044FFD0 (trial 0044A540))
    // trial 0045A190: build the twelve pages. A member: start-up calls it with
    // ecx = 00570DD0 and it keeps `this` in ebx.
    void BuildCommandMenus();
};
extern CMenuPageList g_menuPages;              // 00570DD0

// ui_text.cpp. The small font is the sprite sheet "system/font.spr": frames 0-9
// the digits, 10-35 A-Z, 36-61 a-z, 0x7C "/", 0x7D "%" and "-", 0x7E "." and
// "!"; a second set of the same 62 starts at frame 62 (`flag` 1) in the other
// colour. (x, y) is the left end of the text on its baseline.
// 00459550 (trial 004544E0): a number drawn with the small digits of the status screens;
// `flag` is 1 for the current value, 0 for the one after the slash.
void DrawNumber(CRC* rc, int x, int y, int value, int flag);
// 00459650 (trial 004545E0): the same, with (x, y) at its right end.
void DrawNumberRight(CRC* rc, int x, int y, int value, int flag);
// 00459270 (trial 00454200): a short text in the small font.
void DrawSmallText(CRC* rc, int x, int y, const char* text, int flag);
// 004594B0 (trial 00454440): the same, with (x, y) at its right end (as wide as the text
// measured by the letters' widths).
void DrawSmallTextRight(CRC* rc, int x, int y, const char* text, int flag);
// 00459760: digits and signs in the numbers of "system/system.spr" (`flag` 1: the other colour).
void DrawSysText(CRC* rc, int x, int y, const char* text, int flag);
// 004598D0: the same, with (x, y) at its right end.
void DrawSysTextRight(CRC* rc, int x, int y, const char* text, int flag);
// 0045A0E0: the frame of the desktop's pop-up, `cols` cells wide and `rows` lines high.
void DrawDialogFrame(CRC* rc, int x, int y, int cols, int rows, int action, DWORD color);   // 00459AB0
void DrawTitleFrame(CRC* rc, int x, int y, int cols, int action, DWORD color);              // 00459E30
void DrawPopupFrame(CRC* rc, int x, int y, int cols, int rows);
// 00459940 (trial 004546F0): the turning arrow of "system/cursors.spr" that asks for a click,
// drawn at (x, y); every call turns it 4 degrees more.
void DrawWaitCursor(CRC* rc, int x, int y);
// 0045A900 (trial 00454C40): read the item table (the "AITM" file): g_items and g_itemCount.
int LoadItems(const char* file);

#endif
