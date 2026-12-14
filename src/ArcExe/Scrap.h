// Scrap.h - the diary's scrap dictionary.
//
// A scrap is one diary entry (a person, a place, a piece of history, a
// concept, ...). Each has a name and a category, and one page of text per
// diary level (level 1 when it is unlocked, level 2 after the library).

#ifndef ARC_SCRAP_H
#define ARC_SCRAP_H

#include "Common.h"

// One entry of m_scraps.
struct CScrap
{
    std::string name;       // +0x00 the words between < and >, space-joined
    int         category;   // +0x10 the last number after the >
};

// The data part. The constructors are written out: with implicit ones
// the object has each destructor before its constructor, while the
// original writes both constructors before both destructors.
struct CScrapTable
{
    CScrapTable() {}
    int m_count;                                        // +0x00 entries read
    std::map<int, CScrap> m_scraps;                     // +0x04 by entry number
    std::map<int, std::map<int, std::string> > m_pages; // +0x14 entry -> level -> text
};

// The dictionary itself. It adds no data; its empty constructor and
// destructor only call the CScrapTable ones, which is why the two pairs
// of wrappers exist.
class CScrapDict : public CScrapTable
{
public:
    CScrapDict() {}
    int Load(const char* folder);       // 0057890F: folder + "scraps.txt"
    int Parse(const char* path);        // 005789D9
    int Find(std::string name);         // 00579120: entry number, or -1
};

extern CScrapDict g_scrapDict;          // 00E2D088

#endif
