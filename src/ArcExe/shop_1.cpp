// shop_1.cpp - the shop and library lists.
//
// The data side of the shop and the library: the parsers for shop.txt
// and library.txt, and the filter that turns the shop list into the
// rows of the shop box. Both text files are loaded once at game start
// (CTextRes, see TextRes.h); the parsers only walk their lines.
//
// Both files use the same block format, one entry per line:
//
//   #shop 3            (or #library 3)
//   <item key> [percent]
//   ...
//   #end
//
#include "Common.h"
#include "App.h"
#include "Tokenizer.h"
#include "TextRes.h"
#include "Item.h"
#if defined(ARC_FAMILY_2001)
// No UI headers here: retail's inlined string assigns push -1, not npos from memory.
#include "ShopList.h"
#else
#include "Shop.h"
#endif
#include "PlaneConsts.h"

CShopList    g_shopList;
CLibraryList g_libraryList;

CShopList::CShopList()
{
}

CShopList::~CShopList()
{
}

// Find the line "#shop number" and read the entries up to "#end".
// Empty lines are skipped while searching, but not inside the block.
void CShopList::Load(int number)
{
    CTokenizer args;               // the words of the current line
    int unused = 1;                     // set and never read

    m_count = 0;
    std::vector<std::string>::iterator it = g_shopText.m_lines.begin();
    args.Split(it->c_str());
    while (args.size() == 0)
    {
        it++;
        args.Split(it->c_str());
    }

    while (args[0] != "#shop" || atoi(args[1].c_str()) != number)
    {
        it++;
        // Bug: the it is split before the end check, so the
        // last pass reads the slot past the end of the it list.
        args.Split(it->c_str());
        if (it == g_shopText.m_lines.end())
        {
            // "There is no shop with that number."
            MessageBoxA(g_hWnd,
                "\xc7\xd8\xb4\xe7 \xb9\xf8\xc8\xa3\xc0\xc7 "
                "\xbb\xf3\xc1\xa1\xc0\xcc \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9.",
                "Shop Load Error", 0);
            return;
        }
        // Bug: no end check while skipping empty lines.
        while (args.size() == 0)
        {
            it++;
            args.Split(it->c_str());
        }
    }

    it++;
    args.Split(it->c_str());
    // Bug: a block without "#end" runs off the end of the list.
    while (args[0] != "#end")
    {
        if (args.size() == 1)
        {
            m_names.push_back(args[0]);
            m_percents.push_back(100);
            m_count++;
        }
        else
        {
            m_names.push_back(args[0]);
            m_percents.push_back(atoi(args[1].c_str()));
            m_count++;
        }
        it++;
        args.Split(it->c_str());
    }
}

void CShopList::Clear()
{
    m_names.erase(m_names.begin(), m_names.end());
    m_percents.erase(m_percents.begin(), m_percents.end());
}

CLibraryList::CLibraryList()
{
}

CLibraryList::~CLibraryList()
{
}

// The same parser as CShopList::Load, for "#library number". A library
// entry has no percentage: both branches below store only the name.
// Unlike the shop, the library clears itself first.
void CLibraryList::Load(int number)
{
    Clear();
    CTokenizer args;               // the words of the current line
    int unused = 1;                     // set and never read

    m_count = 0;
    std::vector<std::string>::iterator it = g_libraryText.m_lines.begin();
    args.Split(it->c_str());
    while (args.size() == 0)
    {
        it++;
        args.Split(it->c_str());
    }

    while (args[0] != "#library" || atoi(args[1].c_str()) != number)
    {
        it++;
        // Bug: split before the end check, as in the shop.
        args.Split(it->c_str());
        if (it == g_libraryText.m_lines.end())
        {
            // "There is no library with that number."
            ShowError("\xc7\xd8\xb4\xe7 \xb9\xf8\xc8\xa3\xc0\xc7 "
                      "\xb5\xb5\xbc\xad\xb0\xfc\xc0\xcc "
                      "\xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9.");
            return;
        }
        while (args.size() == 0)
        {
            it++;
            args.Split(it->c_str());
        }
    }

    it++;
    args.Split(it->c_str());
    while (args[0] != "#end")
    {
        if (args.size() == 1)
        {
            m_names.push_back(args[0]);
            m_count++;
        }
        else
        {
            m_names.push_back(args[0]);
            m_count++;
        }
        it++;
        args.Split(it->c_str());
    }
}

void CLibraryList::Clear()
{
    m_names.erase(m_names.begin(), m_names.end());
}

CShopView::CShopView()
{
}

CShopView::~CShopView()
{
}

// Rebuild the rows from g_shopList. The category picks a list of item
// types; the rows come out grouped by type in that order, and within a
// type in shop.txt order. The price is the item price scaled by the
// shop's percentage (integer division, so it rounds towards zero).
void CShopView::Filter(int category)
{
    Reset();
    std::vector<int> types;
    int i;
    unsigned int k;
#if !defined(ARC_FAMILY_2001)
    int id;
#endif

    switch (category)
    {
    case 0:  types.push_back(0); break;                 // weapon
    case 1:  types.push_back(2); break;                 // armour
    case 2:  types.push_back(1); break;                 // shield
    case 3:  types.push_back(3); break;                 // helmet
    case 4:  types.push_back(4); break;                 // shoes
    case 5:                                             // show all
        for (i = 0; i < 15; i++)
            types.push_back(i);
        break;
    case 6:                                             // recovery
        types.push_back(7);
        types.push_back(8);
        types.push_back(10);
        types.push_back(11);
        break;
    case 7:                                             // attack
        types.push_back(9);
        types.push_back(12);
        break;
    case 8:  types.push_back(13); break;                // catalyst
    case 9:                                             // accessory
        types.push_back(5);
        types.push_back(6);
        break;
    case 10: types.push_back(14); break;                // other
    case 11:                                            // show all
        for (i = 0; i < 15; i++)
            types.push_back(i);
        break;
    case 12:
        for (i = 0; i < 15; i++)
            types.push_back(i);
        break;
    }

    for (k = 0; k < types.size(); k++)
    {
        for (i = 0; i < g_shopList.m_count; i++)
        {
            // Bug: an unknown key gives id -1, and the next
            // line reads m_items[-1].
#if defined(ARC_FAMILY_2001)
            // In the 2001 family `id` is declared in the loop, so its
            // stack slot is shared.
            int id = g_itemTable.FindKey(g_shopList.m_names[i].c_str());
#else
            id = g_itemTable.FindKey(g_shopList.m_names[i].c_str());
#endif
            if (g_itemTable.m_items[id]->m_type == types[k])
            {
#if defined(ARC_FAMILY_2001)
                // The 2001 family shows the shop list's own key string
                // instead of the item's name.
                m_names.push_back(g_shopList.m_names[i]);
#else
                m_names.push_back(g_itemTable.m_items[id]->m_name);
#endif
                m_prices.push_back(g_shopList.m_percents[i]
                                   * g_itemTable.m_items[id]->m_price / 100);
                m_itemIds.push_back(id);
                m_count++;
            }
        }
    }
}

void CShopView::Reset()
{
    m_count = 0;
    m_names.erase(m_names.begin(), m_names.end());
    m_prices.erase(m_prices.begin(), m_prices.end());
    m_itemIds.erase(m_itemIds.begin(), m_itemIds.end());
}
