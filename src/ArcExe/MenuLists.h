// MenuLists.h - the four list objects that the menus rebuild each time
// they open: items, spells, skills and diary entries.
//
// Each Build call clears the list, counts the matching entries in a
// first pass, allocates the arrays and fills them in a second pass with
// the same filter.

#ifndef ARC_MENULISTS_H
#define ARC_MENULISTS_H

// The items of the inventory or of the inn storage, filtered by an item
// category (shop, inventory, battle item menu, storage).
class CItemList
{
public:
    CItemList();                        // 005FE1AF
    ~CItemList();                       // 005FE1E5
    // List the owned items of one category. storage != 0
    // reads the inn storage instead of the inventory.
    void Build(int category, int storage);
    void Clear();                       // 005FE7E5

public:
    int          m_category;            // +0x00
    int          m_count;               // +0x04
    std::string* m_names;               // +0x08 display names
    int*         m_ids;                 // +0x0C item ids
    int*         m_counts;              // +0x10 how many are owned
};

// The learned spells of one party member, filtered by element.
class CMagicList
{
public:
    CMagicList();                       // 005FE8BF
    ~CMagicList();                      // 005FE8EA
    // Category 0 fire, 1 water, 2 wind, 3 earth, 4 all.
    void Build(int category, int partySlot);
    void Clear();                       // 005FEC92

public:
    int  m_category;                    // +0x00 -1 until the first Build
    int  m_count;                       // +0x04
    int* m_ids;                         // +0x08 spell indexes
};

// The learned skills of one party member, filtered by point cost.
class CSkillList
{
public:
    CSkillList();                       // 005FED06
    ~CSkillList();                      // 005FED31
    // Category 0, 1, 2 = skills with a cost in pool 1, 2, 3;
    // 3 = all.
    void Build(int category, int partySlot);
    void Clear();                       // 005FF04C

public:
    int  m_category;                    // +0x00 -1 until the first Build
    int  m_count;                       // +0x04
    int* m_ids;                         // +0x08 skill indexes
};

// The entries of one diary page: items, monsters or scraps that have a
// non-zero diary level.
class CDiaryList
{
public:
    CDiaryList();                       // 005FF0C0
    ~CDiaryList();                      // 005FF10A
    // Kind 0 items, 1 monsters, 4 scraps (2 and 3 are
    // obsolete); category 0-4 filters by the entry's diary category.
    void Build(int kind, int category);
    void Clear();                       // 005FF8C3

public:
    int          m_category;            // +0x00
    int          m_kind;                // +0x04 -1 until the first Build
    int          m_count;               // +0x08
    std::string* m_names;               // +0x0C
    std::string* m_keys;                // +0x10 item keys (kind 0 only)
    int*         m_ids;                 // +0x14 entry indexes
    int*         m_levels;              // +0x18 diary levels
};

extern CItemList  g_items;           // 00E45AD8
extern CMagicList g_spells;          // 00E45AC8
extern CSkillList g_skillList;          // 00E45AB8
extern CDiaryList g_diaryList;          // 00E45A98

#endif // ARC_MENULISTS_H
