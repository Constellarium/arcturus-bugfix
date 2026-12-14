// CMenu.h - the Korean Beta's menu widgets (RTTI names CMenu, CMenuList,
// CMenuScrollBar, CMenuTab, CMenuScroller): the later game's BIMenu, BIMenuList,
// BIMenuScrollBar, BIMenuTab, BIScroller (src/ArcExe/BattleUI.h), deriving from
// CCaptionDeskTop here. Layouts from the Beta constructors (00457C80, 004582A0,
// 00458950, 00458F10, 00459110) and the operator new sizes in BuildMenu.

#ifndef BETA_CMENU_H
#define BETA_CMENU_H

#include "CCaption.h"

class CMenuList;
class CMenuTab;

// One menu window; vtable 004890AC, 0x44 bytes (operator new in BuildMenu's callers).
class CMenu : public CCaptionDeskTop
{
public:
    CMenu();                                        // 00457C80

    virtual void Draw(CRC* rc);                     // 004580B0 the frame (DrawPopupFrame)
    virtual void OnHotkey();                        // 00457CF0
    virtual void OnConfirm();                       // 00457CB0
    virtual void OnBack();                          // 00457D20
    virtual void OnNext();                          // 00457D60 the next tab of its tab bar
    virtual void OnUp();                            // 00457E80
    virtual void OnDown();                          // 00457E30
    virtual void OnClick();                         // 00457ED0
    virtual void OnMouseMove();                     // 00457F70
    virtual void Deactivate();                      // 00459130
    virtual void OnHover();                         // 00458010
    virtual void Layout() {}                        // slot 18 (empty)

    void RefreshRows();                             // 00458270

    int  m_rowCount;                    // +0x30 (later game +0x2C: OnUp / OnDown 00457E30 read it here)
    int  m_cursor;                      // +0x34 (later +0x30)
    int  m_scroll;                      // +0x38 first visible row (seven rows are shown)
    CMenuList* m_opener;                // +0x3C the row that opened it (as later: CMenuList::OnBack)
    CMenuTab*  m_tabBar;                // +0x40
};

// One row of a menu; vtable 00489100, 0x58 bytes (BuildMenu 004571D0).
class CMenuList : public CCaptionDeskTop
{
public:
    CMenuList();                                    // 004582A0

    virtual void Draw(CRC* rc);                     // 00458760
    virtual void Notify(CCaption* sender, int code, int a, int b, int c);  // 004588E0
    virtual void OnHotkey();                        // 004582E0 its key is down
    virtual void OnConfirm();                       // 00458420
    virtual void OnBack();                          // 00458450
    virtual void OnNext();                          // 00458480
    virtual void OnUp();                            // 004584C0 (OnDown is the same)
    virtual void OnDown();                          // 004585A0
    virtual void OnClick();                         // 004585B0
    virtual void OnMouseMove();                     // 004586C0
    virtual void Deactivate();                      // 00458700
    virtual void OnHover();                         // 004585F0
    virtual void Layout() {}                        // slot 18 (empty)

    std::string m_text;                 // +0x30 label
    int  m_highlight;                   // +0x40 drawn red ("&r")
    int  m_kind;                        // +0x44 the command (Message code 9); 6 opens m_submenu, -1 none
    char m_hotkey;                      // +0x48 virtual key (GetAsyncKeyState)
    int  m_index;                       // +0x4C its row number
    int  m_submenu;                     // +0x50 -1 = none
    CMenu* m_open;                      // +0x54 the open submenu
};

// The scroll bar of a menu; vtable 00489154, 0x3C bytes.
class CMenuScrollBar : public CCaptionDeskTop
{
public:
    CMenuScrollBar();                               // 00458950

    virtual void Draw(CRC* rc);                     // 00458C10
    virtual void OnUp();                            // 00458970
    virtual void OnDown();                          // 004589C0
    virtual void OnClick();                         // 00458B30
    virtual void OnMouseMove();                     // 00458B20
    virtual void OnDrag();                          // 00458AA0
    virtual void Deactivate();                      // 00458A00
    virtual void OnHover();                         // 00458A20
    virtual void Layout() {}                        // slot 18 (empty)

    int  m_upState;                     // +0x30 0 hover, 1 pressed, 2 normal (as the later game)
    int  m_downState;                   // +0x34
    int  m_thumbState;                  // +0x38
};

// The tab bar under a menu; vtable 004891B0, 0x44 bytes.
class CMenuTab : public CCaptionDeskTop
{
public:
    CMenuTab();                                     // 00458F10

    virtual void Draw(CRC* rc);                     // 00458FF0 "UserInterface\tab0N.bmp"
    virtual void OnClick();                         // 00458F40
    virtual void Deactivate();                      // 00459130 (one body with CMenu's)
    virtual void Layout() {}                        // slot 18 (empty)

    int  m_tab;                         // +0x30 the tab shown, 0-3
    int  m_ids[4];                      // +0x34 the menu of each tab, -1 none
};

// The title bar that drags a menu; vtable 00489204, 0x38 bytes.
class CMenuScroller : public CCaptionDeskTop
{
public:
    CMenuScroller();                                // 00459110

    virtual void OnClick();                         // 00459140
    virtual void OnDrag();                          // 004591B0
    virtual void Deactivate();                      // 00459130 (one body with CMenu's)

    int  m_dragX;                       // +0x30 mouse offset to the window
    int  m_dragY;                       // +0x34
};

#endif // BETA_CMENU_H
