// ui_tab.cpp - the list of the party's items that the menu's item and equipment pages
// show (CItemList, 0x46E0A0-0x46E510; trial 0x4658A0-0x465BA0).
//
// The trial's tab widget (trial 0x469280-0x46C290) that was here is gone; the
// Beta's tabs and pages are in ui_desktop.cpp and ui_pane.cpp.

#include "Common.h"
#include "UI.h"
#include "GameData.h"
#include "Input.h"
#include "ResSpr.h"
#include "ActRes.h"
#include "SprMgr.h"
#include "RC.h"
#include "Frame3d.h"
#include "window.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

CItemList g_itemList;                           // 005801D8 (trial 005713F8)

// (the scene's bitmaps are looked up in place: dynamic_cast<CBitmapRes*>(GetRes(...)) at every use, as retail)
// ---- CItemList ----

// Does an item of `kind` belong to the tab `filter` (0 recovery, 1 attack, 2
// valuables, 3 catalysts, 4 others, 5 everything but the lowest kinds; any other
// number takes all)?
// (retail has this switch written in both loops of CItemList::Build, each case
// jumping to the count: an inline function at /Ob1)
inline bool KindMatches(int filter, int kind)
{
    switch (filter)
    {
    case 0:  return kind == 7 || kind == 8;
    case 1:  return kind == 9 || kind == 12;
    case 2:  return kind == 14;
    case 3:  return kind == 15;
    case 4:  return kind == 10 || kind == 11 || kind == 13;
    case 5:  return kind >= 7;
    }
    return true;
}

// trial 004658A0: list the items of one tab that the party has (count not 0).
void CItemList::Build(int filter)
{
    Clear();
    m_count = 0;
    int i;
    for (i = 0; i < g_itemCount; i++)
    {
        if (KindMatches(filter, g_items[i].m_kind) && g_gameData.m_itemCounts[i] != 0)
            m_count++;
    }
    m_names = new std::string[m_count];
    m_index = new int[m_count];
    m_qty = new int[m_count];
    int n = 0;
    for (i = 0; i < g_itemCount; i++)
    {
        if (g_gameData.m_itemCounts[i] != 0 && KindMatches(filter, g_items[i].m_kind))
        {
            m_names[n] = g_items[i].m_name;
            m_index[n] = i;
            m_qty[n] = g_gameData.m_itemCounts[i];
            n++;
        }
    }
}

// 0046E4B0 (trial 00465BA0): forget the list.
void CItemList::Clear()
{
    if (m_names != 0)
    {
        delete[] m_names;
        m_names = 0;
    }
    if (m_qty != 0)
    {
        delete[] m_qty;
        m_qty = 0;
    }
    if (m_index != 0)
    {
        delete[] m_index;
        m_index = 0;
    }
}
