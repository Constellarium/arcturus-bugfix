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

class CRC;
struct CCharacter;

// A round party portrait / page button / tab, 0x10 bytes (constructor
// 00469260): {id, animation tick = 0x12, selected, pulse}. One struct serves the
// three kinds of icon the menu draws: the party members (Draw 00467CA0), the
// page buttons of the other side (DrawPage 00467DE0) and the tabs (UITab,
// 00469280). Each one grows and shrinks once when it is picked or touched:
// the tick counts 0..17, and the size is 1 + sin(tick * 10 degrees) * 0.5 (when
// `pulse` is 1, a pick) or * 0.2 (a touch).
struct UIPartyIcon
{
    UIPartyIcon(int id) : m_id(id), m_tick(0x12), m_selected(0), m_pulse(0) {}  // 00469260
    void  Draw(int slot, CRC* rc);              // 00467CA0 portrait and name of a member
    void  DrawPage(int slot, CRC* rc);          // 00467DE0 diary icon and label of a page button
    void  DrawTab(int slot, CRC* rc);           // 00469280 a tab of the tab widget, and its label
    float Scale();                              // inline in all three draws: the size, and one tick on

    int m_id;                       // +0x00 the character number, or the page / tab number
    int m_tick;                     // +0x04 18 when idle
    int m_selected;                 // +0x08
    int m_pulse;                    // +0x0C
};

// The base widget (the later game's UIObject is the same).
class UIObject
{
public:
    UIObject();                                 // 00467950 (the same code as the later game's)
    virtual ~UIObject();                        // 004679A0, slot 0 via 00467980
    // The base slots are empty (00467B60 takes the CRC and returns; 00467B70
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
    virtual void Slot9() {}                     // slot 9
    virtual void Slot10() {}                    // slot 10
    // Slot 11, 00447E20 (ret 0x10): a child reports to its parent.
    virtual void Notify(UIObject* sender, int code, int a, int b) {}

    void AddChild(UIObject* child);             // 00467A30
    void RemoveChild(UIObject* child);          // 00467A80
    void DeleteAll();                           // 00467AE0
    void SetCapture();                          // 00467B40 the desktop sends the mouse to this widget first
    void ReleaseCapture();                      // 00467B50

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

// 0x268 bytes, constructor 00467F30 (deleting dtor 00467C80), the global
// g_desktop. The screen's frame, the left bar of the party (or page) icons and
// the pop-up menu; the tab, with the lists and the status page, is its child.
class UITab;
class UIDesktop : public UIObject
{
public:
    UIDesktop();                                // 00467F30
    virtual ~UIDesktop();                       // 00467B80

    virtual void DrawBack(CRC* rc);             // 00468010
    virtual void DrawFront(CRC* rc);            // 00468670 the pop-up's lines
    virtual void DrawSprites(CRC* rc);          // 00468170
    virtual void OnLeftDown();                  // 00468A50
    virtual void OnRightDown();                 // 00468D60
    virtual void OnUp();                        // 00468C90
    virtual void Slot7();                       // 00468EB0
    void CloseMenu();                           // 00468000: m_open = 0 (8 bytes, out of line; UICloseSession::OnUp jumps to it)
    virtual void OnHover();                     // 00468950

    void AddPopupItem(const char* text, int id, int arg1, int arg2);    // 00468F80
    void OpenPopup(int x, int y, UIObject* owner);                      // 00469020
    int  PopupHit();                            // 004688E0 the line under the mouse, or -1

    std::vector<UIPartyIcon*> m_members;        // +0x14 one icon per party member
    std::vector<UIPartyIcon*> m_pages;          // +0x24 five page icons
    UITab*        m_tab;                        // +0x34 the tab widget
    UIPartyIcon*  m_current;                    // +0x38 the selected icon
    int           m_index;                      // +0x3C its number in the party
    UIPartyIcon*  m_hover;                      // +0x40 the icon under the mouse
    int           m_side;                       // +0x44 0 the party, 1 the page buttons
    int           m_cursorX;                    // +0x48 the marker that follows the selected icon
    int           m_cursorY;                    // +0x4C
    int           m_goalX;                      // +0x50 where it is going (a fifth of the way a frame)
    int           m_goalY;                      // +0x54
    UIObject*     m_capture;                    // +0x58 the widget that has the mouse first
    int           m_open;                       // +0x5C 1 while the menu is open
    UIPopupItem   m_items[5];                   // +0x60
    int           m_itemCount;                  // +0x22C
    int           m_popup;                      // +0x230 1 while the pop-up is shown
    int           m_popupCols;                  // +0x234 its width in cells of 20 pixels, minus the two ends
    int           m_popupRows;                  // +0x238 its height in lines of 20 pixels
    int           m_popupX;                     // +0x23C
    int           m_popupY;                     // +0x240
    UIObject*     m_popupOwner;                 // +0x244 the widget that asked for it
    std::string   m_help1;                      // +0x248 the two help lines at the bottom
    std::string   m_help2;                      // +0x258
};

extern UIDesktop* g_desktop;                    // 0057441C
extern UITab* g_tab;                            // 00574418
extern CCharacter* g_curChar;                   // 00574420 the member the menu shows
extern int g_menuFrame;                         // 00574424 counts the frames drawn by the desktop

// The list of the items the party has, of one kind (a tab of the item page).
// At 005713F8, 0x10 bytes; used by the tab only.
class CItemList
{
public:
    CItemList() : m_count(0), m_names(0), m_index(0), m_qty(0) {}   // 00465880
    ~CItemList() { Clear(); }                   // the thunk 00465890 jumps to Clear
    void Build(int filter);                     // 004658A0
    void Clear();                               // 00465BA0

    int          m_count;                       // +0x00
    std::string* m_names;                       // +0x04 the names (a new[] array)
    int*         m_index;                       // +0x08 the item table index of each
    int*         m_qty;                         // +0x0C how many the party has
};
extern CItemList g_itemList;                    // 005713F8

// 0x28 bytes, vtable 00483FF0: a vertical scroll bar of the item list.
class UIScrollBar : public UIObject
{
public:
    UIScrollBar();                              // 0046C3B0; out of line: retail calls it (UITab::Rebuild, UITab::Notify)
    void SetBounds(int x, int y, int length);   // 0046C400 the value goes to 0
    int  ThumbOffset();                         // 0046C5F0
    int  ValueAt(int y);                        // 0046C610

    virtual void DrawSprites(CRC* rc);          // 0046C420
    virtual void OnLeftDown();                  // 0046C630
    virtual void OnUp();                        // 0046C700 (a jump to ReleaseCapture)
    virtual void OnHover();                     // 0046C710 drags the thumb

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
    UIRadioBtn() : m_state(0) {}                // inline in UITab::Rebuild
    // No destructor is declared: the generated one (0046C240) does not store
    // the vtable pointer.
    void Setup(int x, int y, std::string label, int id);        // 0046C0A0

    virtual void DrawBack(CRC* rc);             // 0046C7B0
    virtual void DrawSprites(CRC* rc);          // 0046C7E0
    virtual void OnLeftDown();                  // 0046C760
    virtual void Notify(UIObject* sender, int code, int a, int b);  // 0046C860

    int         m_x;                // +0x14
    int         m_y;                // +0x18
    int         m_id;               // +0x1C the kind of item it picks
    std::string m_label;            // +0x20
    int         m_state;            // +0x30 1 when picked
};

// 0x54 bytes, constructor 00469440, the global g_tab: the five tabs of the
// page and what each shows (the item list, the equipment, the status).
class UITab : public UIObject
{
public:
    UITab();                                    // 00469440
    // No destructor is declared: the generated one (004696B0, body 004696D0)
    // does not store the vtable pointer.
    void SetPage(int page);                     // 0046BCD0: m_page = page, then Rebuild(0)
    void Rebuild(int sub);                      // 0046BCF0
    int  ItemAt();                              // 00469720 the item under the mouse, or -1

    virtual void DrawBack(CRC* rc);             // 00469790
    virtual void DrawSprites(CRC* rc);          // 0046AD60
    virtual void OnLeftDown();                  // 0046B860
    virtual void OnHover();                     // 0046BA50
    virtual void Notify(UIObject* sender, int code, int a, int b);  // 0046C290

    int           m_page;                       // +0x14 0 the menu (Item, Equip, Status, Magic, Skill), 1 the diary
    int           m_sub;                        // +0x18 the tab shown
    UIPartyIcon*  m_selected;                   // +0x1C the picked tab icon
    UIPartyIcon*  m_hover;                      // +0x20 the one under the mouse
    UIScrollBar*  m_scroll;                     // +0x24 the list's bar (0 when the list is short)
    std::vector<UIPartyIcon*> m_menuTabs;       // +0x28 ids 0-4
    std::vector<UIPartyIcon*> m_diaryTabs;      // +0x38 ids 5-9
    int           m_rows;                       // +0x48 the number of items in the list
    int           m_top;                        // +0x4C the first row shown
    int           m_picked;                     // +0x50 the item the pop-up was opened on
};

// 0x18 bytes, vtable 00483894: the button at the top right that closes the
// menu.
class UICloseSession : public UIObject
{
public:
    UICloseSession() : m_pressed(0) {}          // inline
    virtual void DrawSprites(CRC* rc);          // 004690B0
    virtual void OnLeftDown();                  // 004691D0
    virtual void OnUp();                        // 00469220
    int           m_pressed;                    // +0x14 1 while the button is held down
};

// One entry of a command menu page, 0x18 bytes.
struct CMenuItem
{
    CMenuItem(std::string text, char key, int index);   // 0045BED0
    std::string m_text;             // +0x00 the label with its key in brackets
    char        m_key;              // +0x10 the key that picks it
    int         m_index;            // +0x14 its number on the page
};

// One page of the command menu, 0x14 bytes.
struct CMenuPage
{
    CMenuPage() {}                  // only the list: 0045A1E9 sets m_id and m_flag after it
    ~CMenuPage();                   // 00459FD0: deletes its items
    std::list<CMenuItem*> m_items;  // +0x00
    int         m_flag;             // +0x0C 1 for every page
    int         m_id;               // +0x10 the page number
};
// The list of the pages; at exit (and when it is cleared) it deletes them.
class CMenuPageList : public std::list<CMenuPage*>
{
public:
    ~CMenuPageList();               // 0045A0B0 (the static destructor reaches it by the thunk 0044A540)
    // 0045A190: build the twelve pages. A member: start-up calls it with
    // ecx = 00570DD0 and it keeps `this` in ebx.
    void BuildCommandMenus();
};
extern CMenuPageList g_menuPages;              // 00570DD0

// ui_text.cpp. The small font is the sprite sheet "system/font.spr": frames 0-9
// the digits, 10-35 A-Z, 36-61 a-z, 0x7C "/", 0x7D "%" and "-", 0x7E "." and
// "!"; a second set of the same 62 starts at frame 62 (`flag` 1) in the other
// colour. (x, y) is the left end of the text on its baseline.
// 004544E0: a number drawn with the small digits of the status screens;
// `flag` is 1 for the current value, 0 for the one after the slash.
void DrawNumber(CRC* rc, int x, int y, int value, int flag);
// 004545E0: the same, with (x, y) at its right end.
void DrawNumberRight(CRC* rc, int x, int y, int value, int flag);
// 00454200: a short text in the small font.
void DrawSmallText(CRC* rc, int x, int y, const char* text, int flag);
// 00454440: the same, with (x, y) at its right end (as wide as the text
// measured by the letters' widths).
void DrawSmallTextRight(CRC* rc, int x, int y, const char* text, int flag);
// 004546F0: the turning arrow of "system/cursors.spr" that asks for a click,
// drawn at (x, y); every call turns it 4 degrees more.
void DrawWaitCursor(CRC* rc, int x, int y);
// 00454C40: read the item table (the "AITM" file): g_items and g_itemCount.
int LoadItems(const char* file);

#endif
