// UIPane.h - the pages of the menu's tabs and the three tabs (Korean Beta).
//
// Included by UI.h after UITab: the desktop holds the three tabs as members and the
// tabs hold their pages as members, so all of them have to be complete there.
//
// The Beta's pages are the later game's UIPane classes (the names are the RTTI's), but
// smaller: the status tab's five pages, the diary tab's five and the tactics page. All
// pages but the item, equipment and status pages only draw the tab sheet and an empty
// page ("non-inside.bmp"). The vtables (inventory/classes.tsv) give the slots: 1
// DrawBack, 3 DrawSprites, 4 OnLeftDown, 8 OnHover, 9 Notify, 10 Refresh.

#ifndef BETA_UIPANE_H
#define BETA_UIPANE_H

// The base of the pages (RTTI only: no constructor of its own is called; the pages'
// constructors call UIObject's and store their own vtable). The deleting destructor
// of every page is the one generated body 0045D7B0.
class UIPane : public UIObject
{
public:
    virtual void DrawSprites(CRC* rc) {}        // slot 3: 00459220 (an empty `ret 4` of its own)
    virtual void OnLeftDown() {}                // slot 4: empty
    virtual void OnHover() {}                   // slot 8: empty
    // Slot 10: the tab calls it after it switched to the page.
    virtual void Refresh() {}
};

// The item page (vtable 00489290, 0x28 bytes): six radio buttons pick the kind of item,
// a scroll bar and the list of the party's items of that kind in two columns.
class UIItemPane : public UIPane
{
public:
    UIItemPane();                               // 0045ADF0
    virtual void DrawBack(CRC* rc);             // 0045B170
    virtual void DrawSprites(CRC* rc);          // 0045B5E0
    virtual void OnLeftDown();                  // 0045B950 to the children
    virtual void OnHover();                     // 0045C4C0 to the children (one body with UIEquipPane's)
    virtual void Notify(UIObject* sender, int code, int a, int b);  // 0045B980
    virtual void Refresh();                     // 0045B140
    int  ItemAt();                              // 0045BA10 the list row under the mouse, or -1

    int          m_x14;                         // +0x14
    int          m_top;                         // +0x18 the first row shown
    int          m_picked;                      // +0x1C the entry the pop-up is open for
    int          m_filter;                      // +0x20 the kind of item listed (the radio button's id)
    UIScrollBar* m_scroll;                      // +0x24
};

// The equipment page (vtable 004892C8, 0x24 bytes).
class UIEquipPane : public UIPane
{
public:
    UIEquipPane();                              // 0045BA80
    virtual void DrawBack(CRC* rc);             // 0045BB40
    virtual void DrawSprites(CRC* rc);          // 0045C180
    virtual void OnLeftDown();                  // 0045C490
    virtual void OnHover();                     // 0045C4C0
    virtual void Notify(UIObject* sender, int code, int a, int b);  // 0045C460
    virtual void Refresh();                     // 0045BB10
    int  HitSlot();                             // 0045C3E0 the equipment slot under the mouse, or -1

    int          m_x14;                         // +0x14
    int          m_top;                         // +0x18 the first row shown
    int          m_slot;                        // +0x1C the picked equipment slot, -1
    UIScrollBar* m_scroll;                      // +0x20
};

// The status page (vtable 004892F8, 0x14 bytes).
class UIStatusPane : public UIPane
{
public:
    UIStatusPane();                             // 0045C4F0
    virtual void DrawBack(CRC* rc);             // 0045C520
    virtual void DrawSprites(CRC* rc);          // 0045CA10
    virtual void OnHover();                     // 0045D4C0
};

// The pages that are empty in the Beta (0x14 bytes each): the tab sheet and
// "non-inside.bmp".
class UIMagicPane : public UIPane               // vtable 00489334
{
public:
    UIMagicPane();                              // 0045D6D0
    virtual void DrawBack(CRC* rc);             // 0045D6F0
};

class UISkillPane : public UIPane               // vtable 00489364
{
public:
    UISkillPane();                              // 0045D720
    virtual void DrawBack(CRC* rc);             // 0045D890 (one body with the diary's and the tactics')
};

class UIItemDiaryPane : public UIPane           // vtable 00489394
{
public:
    UIItemDiaryPane();                          // 0045D740
    virtual void DrawBack(CRC* rc);             // 0045D760
};

class UIMapPane : public UIPane                 // vtable 004893C4
{
public:
    UIMapPane();                                // 0045D790
    virtual void DrawBack(CRC* rc);             // 0045D7D0
};

class UIMonsterPane : public UIPane             // vtable 004893F4
{
public:
    UIMonsterPane();                            // 0045D800
    virtual void DrawBack(CRC* rc);             // 0045D820
};

class UIScrapPane : public UIPane               // vtable 00489424
{
public:
    UIScrapPane();                              // 0045D850
    virtual void DrawBack(CRC* rc);             // 0045D6F0 (one body with the magic page's)
};

class UIDiaryPane : public UIPane               // vtable 00489454
{
public:
    UIDiaryPane();                              // 0045D870
    virtual void DrawBack(CRC* rc);             // 0045D890
};

class UITacticsPane : public UIPane             // vtable 00489484
{
public:
    UITacticsPane();                            // 0045D8C0
    virtual void DrawBack(CRC* rc);             // 0045D890
};

// Tab 0 (vtable 0048968C, 0xBC bytes): Item / Equip / Status / Magic / Skill. The
// destructor is generated (body 004703B0, deleting 00471CC0).
class UIStatusTab : public UITab
{
public:
    UIStatusTab();                              // 004719F0
    virtual void Select(int n);                 // 00471CE0

    UIItemPane    m_item;                       // +0x34
    UIEquipPane   m_equip;                      // +0x5C
    UIStatusPane  m_status;                     // +0x80
    UIMagicPane   m_magic;                      // +0x94
    UISkillPane   m_skill;                      // +0xA8
};

// Tab 1 (vtable 004896BC, 0x98 bytes): Item / Map / Monster / Scrap / Diary (body of the
// generated destructor 00470440, deleting 00472020).
class UIDiaryTab : public UITab
{
public:
    UIDiaryTab();                               // 00471D50
    virtual void Select(int n);                 // 00472040

    UIItemDiaryPane m_itemDiary;                // +0x34
    UIMapPane       m_map;                      // +0x48
    UIMonsterPane   m_monster;                  // +0x5C
    UIScrapPane     m_scrap;                    // +0x70
    UIDiaryPane     m_diary;                    // +0x84
};

// Tab 2 (vtable 004896EC, 0x48 bytes): one page (body of the generated destructor
// 004704D0, deleting 00472110).
class UITacticsTab : public UITab
{
public:
    UITacticsTab();                             // 004720B0
    virtual void Select(int n);                 // 00472130

    UITacticsPane m_pane;                       // +0x34
};

#endif // BETA_UIPANE_H
