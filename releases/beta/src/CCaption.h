// CCaption.h - CCaption and CCaptionDeskTop, the Korean Beta's battle widget tree
// (RTTI names). They are the later game's BICaption / BICaptionDeskTop
// (src/ArcExe/BattleUI.h): twelve of the Beta's functions are byte-identical to the
// Jewel build's. Differences the Beta's vtables show (20 slots, the later 21):
//   slot 0 is Draw (an empty `ret 4` in the base), slot 1 a pure Notify; slots 2-17
//   are the later ones (OnHotkey .. OnHover); there is no OnWheel, so Layout and Pump
//   are slots 18 and 19. The destructor is not virtual (DeleteAll's delete is direct).
// CCaptionDeskTop adds no members in the Beta: the menu classes derive from it
// (RTTI) and keep their members at +0x2C, as the later ones (which derive from
// BICaption) do.

#ifndef BETA_CCAPTION_H
#define BETA_CCAPTION_H

#include "Common.h"
#include <list>

class CRC;

class CMenu;
class CMenuTab;

// A node of the widget tree, 0x2C bytes (layout as the later game's BICaption).
// Unlike the later class its constructor only builds the list (the desktop's
// clears m_parent / m_capture / m_active) and its destructor only frees it.
class CCaption
{
public:
    CCaption();                                     // 00456EF0
    ~CCaption();                                    // 00456F50

    virtual void Draw(CRC* rc) {}                   // slot 0
    virtual void Notify(CCaption* sender, int code,
                        int a, int b, int c) = 0;   // slot 1 (pure in the Beta)
    virtual void OnHotkey() {}                      // slot 2
    virtual void OnConfirm() {}                     // slot 3
    virtual void OnSlot4() {}                       // slot 4
    virtual void OnBack() {}                        // slot 5
    virtual void OnNext() {}                        // slot 6
    virtual void OnUp() {}                          // slot 7
    virtual void OnDown() {}                        // slot 8
    virtual void OnClick() { m_active = 1; }        // slot 9
    virtual void OnSlot10() { m_active = 1; }       // slot 10
    virtual void OnSlot11() { m_active = 1; }       // slot 11
    virtual void OnSlot12() { m_active = 1; }       // slot 12
    virtual void OnMouseMove() { m_active = 1; }    // slot 13
    virtual void OnDrag() { m_active = 1; }         // slot 14
    virtual void OnSlot15() { m_active = 1; }       // slot 15
    virtual void Deactivate() { m_active = 0; }     // slot 16
    // slot 17, 00456F40: from src/ArcExe BattleUI.h; Beta bytes identical (evidence:
    // 00456f40 ?OnHover@BICaption@@UAEXXZ game:jewel-sp5-o2:battle_ui.obj exact).
    virtual void OnHover() { if (m_active == 0) m_active = 1; }
    virtual void Layout() {}                        // slot 18
    virtual void Pump() {}                          // slot 19

    // 00434770 as a member: the widget callers load ecx with the widget (CMenu::OnNext
    // 00457DAC); one body with the free PlayWave and CArcturusActor's (arcturus_actor.cpp).
    void PlayWave(const char* name);
    void DrawTree(CRC* rc);                         // 00456FB0 Draw, then the children last to first
    void AddChild(CCaption* child);                 // 00456FE0
    void RemoveChild(CCaption* child);              // 00457040
    void DeleteAll();                               // 004570B0
    void DeleteAllExcept(CCaption* keep);           // 00457120
    void GetAbsPos(int* x, int* y);                 // 00457190
    // 004571D0: fill `menu` with the rows of menu `id` of g_menuTable and add its
    // tab bar, scroll bar and title bar (tabBar: the tab bar it is rebuilt under).
    void BuildMenu(CMenu* menu, int id, CMenuTab* tabBar);
    void NotifyAll(CCaption* sender, int code,
                   int a, int b, int c);            // 004576D0
    void SetCapture(CCaption* node);                // 00457730 (the later game's, without its null test)
    void DeactivateChildren(CCaption* except);      // 00457760

    CCaption* m_parent;                 // +0x04
    CCaption* m_capture;                // +0x08 only used at the root
    int  m_x;                           // +0x0C relative to the parent
    int  m_y;                           // +0x10
    int  m_width;                       // +0x14
    int  m_height;                      // +0x18
    int  m_active;                      // +0x1C
    std::list<CCaption*> m_children;    // +0x20
};

// The root; vtable 00489058 (Draw 00459220, Notify 00459230 empty, Layout 00457800,
// Pump 00457960). One field of its own, which every widget class (they derive from
// it) has at +0x2C: their own members start at +0x30, 4 later than the later game's.
class CCaptionDeskTop : public CCaption
{
public:
    CCaptionDeskTop();                              // 00457790
    ~CCaptionDeskTop();                             // 004577B0

    virtual void Notify(CCaption* sender, int code, int a, int b, int c) {}
    virtual void Layout();                          // 00457800
    virtual void Pump();                            // 00457960

    // 004578A0: the battle command menu `id`, alone and centred (Message code 2).
    void OpenMenu(int id);

    int  m_mouseMode;                   // +0x2C 1 after a mouse move: the mouse picks, 0 after a key
};

// The battle's widget desktop (0057FA50; constructed by 0044FF90, destroyed at exit by
// 0044FFB0). Defined in battle_menu.cpp. Placeholder name.
extern CCaptionDeskTop g_battleDesk;

#endif // BETA_CCAPTION_H
