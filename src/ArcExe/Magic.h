// Magic.h - the spell table read from diary/magic.txt.
//
// The record name MagicTypeInfo comes from the game's own error string
// "Error In MagicTypeInfo GetMagicTypeInfo(int index)".

#ifndef ARC_MAGIC_H
#define ARC_MAGIC_H

#include <string>
#include <vector>

// One spell. The comments give the magic.txt tag that fills each field.
// The constructor and destructor are the implicit ones: they only build
// and destroy the three strings, so the numbers of a spell without a tag
// stay as new[] left them.
struct MagicTypeInfo
{
    std::string name;           // +0x00 #magic, first <...> group
    std::string engName;        // +0x10 #magic, second <...> group
    std::string desc;           // +0x20 #desc, after the kr/jp lookup
    char        catalyst;       // +0x30 #attr: catalyst index, 0 = none
    int         targetType;     // +0x34 #targettype (0 one ally ... 6)
    int         power;          // +0x38 #power
    int         powerSign;      // +0x3C #power: 0 if the word starts
                                //       with '+', otherwise 1
    int         element;        // +0x40 #magicAttr: 1 water, 2 earth,
                                //       3 fire, 4 wind
    // #cost: the four point costs. The loader stores the words in the
    // order +0x44, +0x48, +0x50, +0x4C. The names follow the battle code;
    // the file header lists "water, earth, wind, fire", so words 3 and 4
    // may be swapped against the header.
    int         costWater;      // +0x44 word 1
    int         costEarth;      // +0x48 word 2
    int         costWind;       // +0x4C word 4
    int         costFire;       // +0x50 word 3
    int         useType;        // +0x54 #usetype: 0 battle, 1 field, 2 both
    int         kind;           // +0x58 #class (0 attack, 1 heal, ...)
    int         level;          // +0x5C #level
    int         minLevel;       // +0x60 #enlevel
    int         stateBits;      // +0x64 #stateid, eight 0/1 words
    int         restoreBits;    // +0x68 #restorestateid, the same bits
    char        key[4];         // +0x6C #key
    int         effect[6];      // +0x70 #effect
};

class CMagicTable
{
public:
    // Bug: a bad index shows an error box but the pointer is still
    // returned (bug).
    MagicTypeInfo* GetMagicTypeInfo(int index);
    int GetCount() { return m_count; }
    // True for a cooperative spell, one that costs both water and wind:
    // Ai and Sizz cast it together.
    int  IsCooperative(int index);
    void Free();                    // 005A33D9: free the record array
    // The index of the spell called `name`, or -1 after two error boxes.
    int  Find(const char* name);
#if !defined(ARC_FAMILY_2001)
    // Look `text` up in the kr list; m_text gets the jp line at the same
    // position, or `text` itself.
    void Translate(const char* text, std::vector<std::string>& kr,
                   std::vector<std::string>& jp);
#endif
    int  Load(const char* name);    // 005A3565

    int            m_count;         // +0x00
    MagicTypeInfo* m_records;       // +0x04
#if !defined(ARC_FAMILY_2001)
    // The 2001 family keeps only the count and the records, so
    // g_magicTable needs no constructor or destructor.
    std::string    m_text;          // +0x08 Translate's result
#endif
};
extern CMagicTable g_magicTable;    // 00E2D318

#endif // ARC_MAGIC_H
