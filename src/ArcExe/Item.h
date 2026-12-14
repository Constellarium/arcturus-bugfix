// Item.h - the item table built from diary/item.txt.
//
// ITM is the RTTI name of the item base class. Only the members that the
// reconstructed files use are declared; the gaps are padding.

#ifndef ARC_ITEM_H
#define ARC_ITEM_H

#include <list>
#include <vector>

class ITM
{
public:
    // The two virtual methods are pure in ITM; every item class answers them.
    // Slot 0: one figure of the item by stat id (16 = the target kind,
    // 17 = a status bit, 6 = BP, 25 = HP, ...).
    virtual int  Get(int stat) = 0;
    // Slot 1: parameter i of the item's parameter list, by reference.
    virtual int& Param(int i) = 0;
    // No linked skill or spell.
    ITM() : m_linkKind(0), m_link1(-1), m_link2(-1) {}
    // No declared destructor: the implicit one (not virtual) does not
    // store the vtable again. The table deletes items through ITM*.

    std::string m_key;              // +0x04 item key, the Korean name in item.txt
#if !defined(ARC_FAMILY_2001)
    // The 2001 family has no display name: its item objects are 0x10
    // smaller, and the ITM constructor builds three strings, at +0x04,
    // +0x14 and +0x24.
    std::string m_name;             // +0x14 display name
#endif
    std::string m_description;      // +0x24
    std::string m_sprite;           // +0x34 sprite name
    int         m_type;             // +0x44 0 weapon, 1 shield, 2 armour, ...
    int         m_price;            // +0x48 shop price
    int         m_supplyVolume;     // +0x4C
    int         m_50;               // +0x50 not traced
    int         m_linkKind;         // +0x54 0 skill, 1 magic
    int         m_link1;            // +0x58 linked skill or magic id
    int         m_link2;            // +0x5C second linked id
};

class ITMWeapon : public ITM
{
public:
    virtual int  Get(int stat);     // 00585D0F
    virtual int& Param(int i);      // 00585C5B

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 2
    int m_p3;           // +0x6C stat 4
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 6
    int m_p6;           // +0x78 stat 7
    int m_p7;           // +0x7C stat 26
    int m_p8;           // +0x80 stat 9
    int m_p9;           // +0x84 stat 24
    int m_p10;          // +0x88 stat 17
};

class ITMShield : public ITM
{
public:
    virtual int  Get(int stat);     // 00585E8D
    virtual int& Param(int i);      // 00585DF5

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 2
    int m_p3;           // +0x6C stat 4
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 6
    int m_p6;           // +0x78 stat 7
    int m_p7;           // +0x7C stat 26
    int m_p8;           // +0x80 stat 9
};

class ITMArmor : public ITM
{
public:
    virtual int  Get(int stat);     // 00585FDF
    virtual int& Param(int i);      // 00585F55

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 2
    int m_p3;           // +0x6C stat 4
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 6
    int m_p6;           // +0x78 stat 7
    int m_p7;           // +0x7C stat 26
};

class ITMHelmet : public ITM
{
public:
    virtual int  Get(int stat);     // 00586122
    virtual int& Param(int i);      // 00586098

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 2
    int m_p3;           // +0x6C stat 4
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 6
    int m_p6;           // +0x78 stat 7
    int m_p7;           // +0x7C stat 26
};

class ITMShoes : public ITM
{
public:
    virtual int  Get(int stat);     // 00586265
    virtual int& Param(int i);      // 005861DB

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 3
    int m_p3;           // +0x6C stat 4
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 6
    int m_p6;           // +0x78 stat 7
    int m_p7;           // +0x7C stat 26
};

class ITMAcc1 : public ITM
{
public:
    virtual int  Get(int stat);     // 005863A8
    virtual int& Param(int i);      // 0058631E

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 2
    int m_p3;           // +0x6C stat 4
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 6
    int m_p6;           // +0x78 stat 7
    int m_p7;           // +0x7C stat 26
};

class ITMAcc2 : public ITM
{
public:
    virtual int  Get(int stat);     // 005864EB
    virtual int& Param(int i);      // 00586461

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 2
    int m_p3;           // +0x6C stat 4
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 6
    int m_p6;           // +0x78 stat 7
    int m_p7;           // +0x7C stat 26
};

class ITMRestore : public ITM
{
public:
    virtual int  Get(int stat);     // 0058660A
    virtual int& Param(int i);      // 005865A4

    int m_p0;           // +0x60 stat 16
    int m_p1;           // +0x64 stat 17
    int m_p2;           // +0x68 stat 13
    int m_p3;           // +0x6C stat 14
    int m_p4;           // +0x70 stat 15
};

class ITMGrenade : public ITM
{
public:
    virtual int  Get(int stat);     // 005866DB
    virtual int& Param(int i);      // 00586681

    int m_p0;           // +0x60 stat 16
    int m_p1;           // +0x64 stat 18
    int m_p2;           // +0x68 stat 17
    int m_p3;           // +0x6C stat 9
};

class ITMUpitem : public ITM
{
public:
    virtual int  Get(int stat);     // 005867CE
    virtual int& Param(int i);      // 0058675C

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 4
    int m_p3;           // +0x6C stat 3
    int m_p4;           // +0x70 stat 19
    int m_p5;           // +0x74 stat 16
};

class ITMUpitem2 : public ITM
{
public:
    virtual int  Get(int stat);     // 005868E6
    virtual int& Param(int i);      // 00586868

    int m_p0;           // +0x60 stat 23
    int m_p1;           // +0x64 stat 20
    int m_p2;           // +0x68 stat 21
    int m_p3;           // +0x6C stat 22
    int m_p4;           // +0x70 stat 5
    int m_p5;           // +0x74 stat 16
    int m_p6;           // +0x78 stat 17
};

class ITMFood : public ITM
{
public:
    virtual int  Get(int stat);     // 00586A2C
    virtual int& Param(int i);      // 00586994

    int m_p0;           // +0x60 stat 6
    int m_p1;           // +0x64 stat 10
    int m_p2;           // +0x68 stat 11
    int m_p3;           // +0x6C stat 12
    int m_p4;           // +0x70 stat 13
    int m_p5;           // +0x74 stat 14
    int m_p6;           // +0x78 stat 15
    int m_p7;           // +0x7C stat 16
    int m_p8;           // +0x80 stat 25
};

class ITMDownitem : public ITM
{
public:
    virtual int  Get(int stat);     // 00586B68
    virtual int& Param(int i);      // 00586AF6

    int m_p0;           // +0x60 stat 0
    int m_p1;           // +0x64 stat 1
    int m_p2;           // +0x68 stat 4
    int m_p3;           // +0x6C stat 3
    int m_p4;           // +0x70 stat 19
    int m_p5;           // +0x74 stat 16
};

class ITMSystem : public ITM
{
public:
    virtual int  Get(int stat);     // 00586C2C
    virtual int& Param(int i);      // 00586C02

    int m_p0;           // +0x60 stat 8
};

class ITMEvent : public ITM
{
public:
    virtual int  Get(int stat);     // 00586C88
    virtual int& Param(int i);      // 00586C5E

    int m_p0;           // +0x60 stat 27
};

// One upgrade-level block of item.txt (#1-#3), 0x40 bytes, kept in the
// table's level list.
struct CItemLevel
{
    CItemLevel() {}                 // 00462830 (folded, empty)
    ~CItemLevel() {}                // 005980B0 (folded, empty)
    // No item, level 0, every override -1.
    void Reset();
    // True if any override is not -1.
    int  HasOverride();

    int m_item;                     // +0x00 item id
    int m_level;                    // +0x04 level 1-3
    int m_type;                     // +0x08 override of ITM::m_type, -1 none
    int m_price;                    // +0x0C override of m_price
    int m_supplyVolume;             // +0x10 override of m_supplyVolume
    int m_params[11];               // +0x14 overrides of Param(0..10)
};

// One entry of the diary name map, 0x34 bytes.
struct CItemName
{
    std::string name;           // +0x00 display name
    std::string name2;          // +0x10 second name
    int         category;       // +0x20 diary category 0-4 (#item line)
    std::string key;            // +0x24 item key
};

// The loader's parse record of one item, 0x88 bytes.
struct CItemRecord
{
    // No linked skill or spell.
    CItemRecord() { linkKind = 0; link1 = -1; link2 = -1; }

    std::string key;            // +0x00 item key
#if !defined(ARC_FAMILY_2001)
    // The 2001 family has no display name: its parse records are 0x78
    // bytes, and #type is stored at +0x10.
    std::string name;           // +0x10 display name
#endif
    int         type;           // +0x20 #type
    std::string desc;           // +0x24 #desc
    std::string sprName;        // +0x34 #sprname
    int         price;          // +0x44 #price
    int         supply;         // +0x48 #supply
    int         m_4C;           // +0x4C not used
    int         params[11];     // +0x50 #param
    int         linkKind;       // +0x7C 0 skill, 1 magic
    int         link1;          // +0x80 #magicskillname
    int         link2;          // +0x84 #magicskillname2
};

class CItemTable
{
public:
    int GetCount() { return m_count; }
    ITM* GetItem(int id) { return m_items[id]; }
    // The id of the item with this key. An unknown key shows
    // two error boxes (a message, then the key) and returns -1.
    int FindKey(const char* key);
    // Parse diary/item.txt. Returns 1.
    int Load(const char* name);
    // Free the objects and the level list.
    void Clear();
#if !defined(ARC_FAMILY_2001)
    // m_text = the jp line at the position of text in kr,
    // or text itself when kr has no such line.
    void Translate(const char* text, std::vector<std::string>& kr,
                   std::vector<std::string>& jp);
#endif
    // The item id whose diary name entry has this key, or -1.
    int FindNameKey(std::string key);
    // Apply the upgrade block for (item, level) to the item object.
    // Bug: returns after the lowest matching upgrade block, so a higher one is not applied.
    void ApplyLevel(int item, int level);
    // A weapon whose kind (Get(7)) is 2, 3, 7, 8, 9, 11, 12
    // or 13. Probably the two-handed test (low confidence).
    int IsWeaponKind(int item);  // suggested rename: IsTwoHandedWeapon, but changed optimized builds
    // An ITMAcc2 whose kind (Get(7)) is 1, 4 or 5. Not traced.
    int IsAcc2Kind(int item);  // suggested rename: IsTwoSlotAccessory, but changed optimized builds

    CItemTable() { m_items = 0; m_records = 0; }

    int   m_count;                  // +0x00
    ITM** m_items;                  // +0x04 one object per item id
    CItemRecord* m_records;         // +0x08 the loader's parse records
    std::list<CItemLevel*> m_levels;  // +0x0C upgrade blocks
    int   m_nameCount;              // +0x18 item count from pass 1
    std::map<int, CItemName> m_names; // +0x1C diary names by item id
    // +0x2C diary text: item id -> level -> text (the same map type as
    // CScrapTable::m_pages, so the linker shares its code).
    std::map<int, std::map<int, std::string> > m_texts;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family has no Translate and no result string: its
    // constructor and destructor stop at the +0x2C map.
    std::string m_text;             // +0x3C result of Translate
#endif
};

extern CItemTable g_itemTable;      // 00E2D0E8
extern int g_noParam;               // 00E2D134 what Param returns for a bad index

#endif // ARC_ITEM_H
