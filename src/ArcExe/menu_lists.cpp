// menu_lists.cpp - the four list objects behind the menus.
//
// The four list objects behind the menus: the item list (inventory and
// storage), the magic list, the skill list and the diary list. The
// status pages, the battle menus, the shop and the diary pages call
// Build every time they open, then read the arrays. Each Build works in
// two passes over the same source: the first pass counts the entries
// that pass the filter, the second fills the arrays that were allocated
// for exactly that many.
//


#include "Common.h"
#include "App.h"
#include "Item.h"
#include "Magic.h"
#include "Skill.h"
#include "Monster.h"
#include "Scrap.h"
#include "Session.h"
#include "MenuLists.h"

// ---------------------------------------------------------------------
// The item list
// ---------------------------------------------------------------------

CItemList g_items;

CItemList::CItemList()
{
    m_names = 0;
    m_counts = 0;
    m_ids = 0;
    m_count = 0;
}

CItemList::~CItemList()
{
    Clear();
}

// The category picks a set of item types (item+0x44). Category 15 and
// anything above 19 have no
// case, so they list every owned item.
void CItemList::Build(int category, int storage)
{
    int i;
    int k;

    Clear();
    m_count = 0;
    m_category = category;

    // Pass 1: count.
    for (i = 0; i < g_itemTable.GetCount(); i++)
    {
        int type = g_itemTable.m_items[i]->m_type;
        switch (category)
        {
        case 0:  if (type != 7 && type != 8) continue; break;
        case 1:  if (type != 9 && type != 10 && type != 12) continue; break;
        case 2:  if (type != 14) continue; break;
        case 3:  if (type != 13) continue; break;
        case 4:  if (type != 11) continue; break;
        case 5:  if (type < 7) continue; break;             // no equipment
        case 6:  if (type != 0) continue; break;
        case 7:  if (type != 1 && type != 2 && type != 3) continue; break;
        case 8:  if (type != 5) continue; break;
        case 9:  if (type != 4 && type != 6) continue; break;
        case 10: if (type > 6) continue; break;             // equipment only
        case 11: if (type <= 6 || type >= 13 || type == 11) continue; break;
        case 12: if (type != 1 && type != 2 && type != 3) continue; break;
        case 13: if (type != 4) continue; break;
        case 14: if (type != 5 && type != 6) continue; break;
        case 16: if (type != 7) continue; break;
        case 17: if (type != 9) continue; break;
        case 18: if (type != 10 && type != 11) continue; break;
        case 19: if (type != 8) continue; break;
        }
        if (storage)
        {
            if (g_session.GetStoredCount(i) > 0)
                m_count++;
        }
        else
        {
            if (g_session.GetItemCount(i) > 0)
                m_count++;
        }
    }

    if (m_count == 0)
        return;

    m_names = new std::string[m_count];
    m_ids = new int[m_count];
    m_counts = new int[m_count];

    // Pass 2: fill, with the same filter.
    k = 0;
    for (i = 0; i < g_itemTable.GetCount(); i++)
    {
        int type = g_itemTable.m_items[i]->m_type;
        int owned;
        if (storage)
            owned = g_session.GetStoredCount(i);
        else
            owned = g_session.GetItemCount(i);
        if (owned > 0)
        {
            switch (category)
            {
            case 0:  if (type != 7 && type != 8) continue; break;
            case 1:  if (type != 9 && type != 10 && type != 12) continue; break;
            case 2:  if (type != 14) continue; break;
            case 3:  if (type != 13) continue; break;
            case 4:  if (type != 11) continue; break;
            case 5:  if (type < 7) continue; break;
            case 6:  if (type != 0) continue; break;
            case 7:  if (type != 1 && type != 2 && type != 3) continue; break;
            case 8:  if (type != 5) continue; break;
            case 9:  if (type != 4 && type != 6) continue; break;
            case 10: if (type > 6) continue; break;
            case 11: if (type <= 6 || type >= 13 || type == 11) continue; break;
            case 12: if (type != 1 && type != 2 && type != 3) continue; break;
            case 13: if (type != 4) continue; break;
            case 14: if (type != 5 && type != 6) continue; break;
            case 16: if (type != 7) continue; break;
            case 17: if (type != 9) continue; break;
            case 18: if (type != 10 && type != 11) continue; break;
            case 19: if (type != 8) continue; break;
            }
#if defined(ARC_FAMILY_2001)
            // The 2001 family uses the item key (+0x04).
            m_names[k] = g_itemTable.m_items[i]->m_key;
#else
            m_names[k] = g_itemTable.m_items[i]->m_name;
#endif
            m_ids[k] = i;
            // Both branches store the same value; the code has the test
            // anyway.
            if (storage)
                m_counts[k] = owned;
            else
                m_counts[k] = owned;
            k++;
        }
    }
}

void CItemList::Clear()
{
    if (m_names)
    {
        delete[] m_names;
        m_names = 0;
    }
    if (m_counts)
    {
        delete m_counts;
        m_counts = 0;
    }
    if (m_ids)
    {
        delete m_ids;
        m_ids = 0;
    }
}

// ---------------------------------------------------------------------
// The magic list
// ---------------------------------------------------------------------

CMagicList g_spells;

CMagicList::CMagicList()
{
    m_ids = 0;
    m_count = 0;
    m_category = -1;
}

CMagicList::~CMagicList()
{
    Clear();
}

// Only for a magic user (C+0x698 == 1). The category is the spell
// element (#magicAttr, +0x40): 0 fire (3), 1 water (1), 2 wind (4),
// 3 earth (2), 4 every learned spell.
void CMagicList::Build(int category, int partySlot)
{
    int slot = g_session.m_party[partySlot];
    int i;
    int k;

    if (g_session.m_chars[slot].m_usesMagic != 1)
    {
        ShowError("\xb8\xc5\xc1\xf7\xb8\xc7\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9");
                                        // "매직맨이 아닙니다" ("not a magic user")
        return;
    }

    Clear();
    m_count = 0;
    m_category = category;

    for (i = 0; i < g_magicTable.GetCount(); i++)
    {
        switch (category)
        {
        case 0:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 3
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        case 1:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 1
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        case 2:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 4
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        case 3:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 2
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        case 4:
            if (g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        }
    }

    if (m_count == 0)
        return;

    m_ids = new int[m_count];
    k = 0;
    for (i = 0; i < g_magicTable.GetCount(); i++)
    {
        switch (category)
        {
        case 0:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 3
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        case 1:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 1
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        case 2:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 4
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        case 3:
            if (g_magicTable.GetMagicTypeInfo(i)->element == 2
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        case 4:
            if (g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        }
    }
}

void CMagicList::Clear()
{
    if (m_ids)
    {
        delete m_ids;
        m_ids = 0;
    }
}

// ---------------------------------------------------------------------
// The skill list
// ---------------------------------------------------------------------

CSkillList g_skillList;

CSkillList::CSkillList()
{
    m_ids = 0;
    m_count = 0;
    m_category = -1;
}

CSkillList::~CSkillList()
{
    Clear();
}

// Only for a skill user (C+0x698 == 0). Categories 0, 1 and 2 list the
// learned skills with a non-zero #cost in pool 1, 2 or 3; category 3
// lists every learned skill.
void CSkillList::Build(int category, int partySlot)
{
    int slot = g_session.m_party[partySlot];
    int i;
    int k;

    if (g_session.m_chars[slot].m_usesMagic != 0)
    {
        ShowError("\xbd\xba\xc5\xb3\xb8\xc7\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9");
                                        // "스킬맨이 아닙니다" ("not a skill user")
        return;
    }

    Clear();
    m_count = 0;
    m_category = category;

    for (i = 0; i < g_skillTable.GetCount(); i++)
    {
        switch (category)
        {
        case 0:
            if (g_skillTable.GetSkillTypeInfo(i)->cost[0] != 0
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        case 1:
            if (g_skillTable.GetSkillTypeInfo(i)->cost[1] != 0
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        case 2:
            if (g_skillTable.GetSkillTypeInfo(i)->cost[2] != 0
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        case 3:
            if (g_session.m_chars[slot].m_learned[i] != 0)
                m_count++;
            break;
        }
    }

    if (m_count == 0)
        return;

    m_ids = new int[m_count];
    k = 0;
    for (i = 0; i < g_skillTable.GetCount(); i++)
    {
        switch (category)
        {
        case 0:
            if (g_skillTable.GetSkillTypeInfo(i)->cost[0] != 0
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        case 1:
            if (g_skillTable.GetSkillTypeInfo(i)->cost[1] != 0
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        case 2:
            if (g_skillTable.GetSkillTypeInfo(i)->cost[2] != 0
                && g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        case 3:
            if (g_session.m_chars[slot].m_learned[i] != 0)
                m_ids[k++] = i;
            break;
        }
    }
}

void CSkillList::Clear()
{
    if (m_ids)
    {
        delete m_ids;
        m_ids = 0;
    }
}

// ---------------------------------------------------------------------
// The diary list
// ---------------------------------------------------------------------

CDiaryList g_diaryList;

CDiaryList::CDiaryList()
{
    m_kind = -1;
    m_count = 0;
    m_names = 0;
    m_keys = 0;
    m_ids = 0;
    m_levels = 0;
}

CDiaryList::~CDiaryList()
{
    Clear();
}

// kind 0 lists items (diary levels G+0x1047C), 1 monsters (G+0x1147C),
// 4 scraps (G+0x12C7C); 2 (events) and 3 (maps) only show an error box.
// category 0-4 filters by the entry's diary category. For monsters,
// category 2 takes 2 and 3, 3 takes 4, and 4 takes everything else.
// Unlike the other lists, the arrays are allocated even when nothing
// was counted.
void CDiaryList::Build(int kind, int category)
{
    int total;
    int i;
    int k;

    Clear();
    m_count = 0;
    m_category = category;

    // Pass 1: count.
    switch (kind)
    {
    case 0:
        total = g_itemTable.m_nameCount;
        for (i = 0; i < total; i++)
        {
            int type = g_itemTable.m_names[i].category;
            switch (category)
            {
            case 0: if (type != 0) continue; break;
            case 1: if (type != 1) continue; break;
            case 2: if (type != 2) continue; break;
            case 3: if (type != 3) continue; break;
            case 4: if (type != 4) continue; break;
            }
            if (g_session.m_itemDiary[i] != 0)
                m_count++;
        }
        break;
    case 1:
        total = g_monsterTable.m_count;
        for (i = 0; i < total; i++)
        {
            int type = g_monsterTable.m_names[i].category;
            switch (category)
            {
            case 0: if (type != 0) continue; break;
            case 1: if (type != 1) continue; break;
            case 2: if (type != 2 && type != 3) continue; break;
            case 3: if (type != 4) continue; break;
            case 4:
                if (type == 0 || type == 1 || type == 2 || type == 3 || type == 4)
                    continue;
                break;
            }
            if (g_session.m_monsterDiary[i] != 0)
                m_count++;
        }
        break;
    case 2:
        ShowError("buildList event : obsolete!");
        break;
    case 3:
        ShowError("buildList map : obsolete!");
        break;
    case 4:
        total = g_scrapDict.m_count;
        for (i = 0; i < total; i++)
        {
            int type = g_scrapDict.m_scraps[i].category;
            switch (category)
            {
            case 0: if (type != 0) continue; break;
            case 1: if (type != 1) continue; break;
            case 2: if (type != 2) continue; break;
            case 3: if (type != 3) continue; break;
            case 4: if (type != 4) continue; break;
            }
            if (g_session.m_scrapDiary[i] != 0)
                m_count++;
        }
        break;
    }

    m_names = new std::string[m_count];
    m_keys = new std::string[m_count];
    m_ids = new int[m_count];
    m_levels = new int[m_count];

    // Pass 2: fill. Here the level test comes before the filter.
    k = 0;
    switch (kind)
    {
    case 0:
        total = g_itemTable.m_nameCount;
        for (i = 0; i < total; i++)
        {
            int type = g_itemTable.m_names[i].category;
            if (g_session.m_itemDiary[i] != 0)
            {
                switch (category)
                {
                case 0: if (type != 0) continue; break;
                case 1: if (type != 1) continue; break;
                case 2: if (type != 2) continue; break;
                case 3: if (type != 3) continue; break;
                case 4: if (type != 4) continue; break;
                }
                m_names[k] = g_itemTable.m_names[i].name;
                m_keys[k] = g_itemTable.m_names[i].key;
                m_ids[k] = i;
                m_levels[k] = g_session.m_itemDiary[i];
                k++;
            }
        }
        m_category = category;
        break;
    case 1:
        total = g_monsterTable.m_count;
        for (i = 0; i < total; i++)
        {
            int type = g_monsterTable.m_names[i].category;
            if (g_session.m_monsterDiary[i] != 0)
            {
                switch (category)
                {
                case 0: if (type != 0) continue; break;
                case 1: if (type != 1) continue; break;
                case 2: if (type != 2 && type != 3) continue; break;
                case 3: if (type != 4) continue; break;
                case 4:
                    if (type == 0 || type == 1 || type == 2 || type == 3 || type == 4)
                        continue;
                    break;
                }
                m_names[k] = g_monsterTable.m_names[i].name;
                m_ids[k] = i;
                m_levels[k] = g_session.m_monsterDiary[i];
                k++;
            }
        }
        break;
    case 2:
        ShowError("buildList event : obsolete!");
        break;
    case 3:
        ShowError("buildList map : obsolete!");
        break;
    case 4:
        total = g_scrapDict.m_count;
        for (i = 0; i < total; i++)
        {
            int type = g_scrapDict.m_scraps[i].category;
            if (g_session.m_scrapDiary[i] != 0)
            {
                switch (category)
                {
                case 0: if (type != 0) continue; break;
                case 1: if (type != 1) continue; break;
                case 2: if (type != 2) continue; break;
                case 3: if (type != 3) continue; break;
                case 4: if (type != 4) continue; break;
                }
                m_names[k] = g_scrapDict.m_scraps[i].name;
                m_ids[k] = i;
                m_levels[k] = g_session.m_scrapDiary[i];
                k++;
            }
        }
        break;
    }

    m_kind = kind;
}

void CDiaryList::Clear()
{
    if (m_names)
    {
        delete[] m_names;
        m_names = 0;
    }
    if (m_keys)
    {
        delete[] m_keys;
        m_keys = 0;
    }
    if (m_levels)
    {
        delete m_levels;
        m_levels = 0;
    }
    if (m_ids)
    {
        delete m_ids;
        m_ids = 0;
    }
}
