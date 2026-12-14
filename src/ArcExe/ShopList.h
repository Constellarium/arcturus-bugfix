// ShopList.h - the shop and library lists and the shop rows.
//
// Mirrors Shop.h's CShopList, CLibraryList and CShopView declarations for the 2001 family.

#ifndef ARC_SHOPLIST_H
#define ARC_SHOPLIST_H

#include <vector>
#include <string>

// The items of the open shop, read from shop.txt by Load. Each entry
// is an item key and a price percentage (100 when the line has none).
class CShopList
{
public:
    CShopList();
    ~CShopList();
    // Empty both lists. m_count is not reset here; Load does that.
    void Clear();
    // Read the `#shop N` block. A missing number shows "Shop Load Error".
    void Load(int number);

public:
    int                      m_count;    // +0x00 number of entries
    std::vector<std::string> m_names;    // +0x04 item keys
    std::vector<int>         m_percents; // +0x14 price in percent
    int                      m_frames;   // +0x24 counted up by every shop frame
};

extern CShopList g_shopList;

// The names of one library, read from library.txt by Load (the field
// command `calllibrary N`).
class CLibraryList
{
public:
    CLibraryList();
    ~CLibraryList();
    void Clear();
    // Read the `#library N` block. A missing number shows an error box.
    void Load(int number);

public:
    int                      m_count;   // +0x00
    std::vector<std::string> m_names;   // +0x04 diary scrap names
};

extern CLibraryList g_libraryList;

// The rows the shop box shows: the shop list filtered by one category,
// with the final prices.
class CShopView
{
public:
    CShopView();
    ~CShopView();
    // Rebuild the rows for a category (0-12).
    void Filter(int category);
    void Reset();

public:
    int                      m_count;   // +0x00 number of rows
    std::vector<std::string> m_names;   // +0x04 display names
    std::vector<int>         m_prices;  // +0x14 final prices
    std::vector<int>         m_itemIds; // +0x24 item ids
};

extern CShopView g_shopView;

#endif // ARC_SHOPLIST_H
