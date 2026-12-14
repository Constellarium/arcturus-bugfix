// Monster.h - the monster table read from diary/monster.txt.
//
// The names MonsterTypeInfo and CMonsterMgr come from the game's error
// string "Error In MonsterTypeInfo CMonsterMgr :: GetMonsterTypeInfo(int
// index)". The comments give the monster.txt tag that fills each field.

#ifndef ARC_MONSTER_H
#define ARC_MONSTER_H

#include <string>
#include <vector>
#include <map>

// One monster. The constructor, the destructor and the copy constructor
// are the implicit ones: they only handle the five strings, so a field
// without a tag keeps what new[] left there unless #monster sets a
// default for it.
struct MonsterTypeInfo
{
    std::string name;           // +0x00 #monster, first <...> group
    int         type;           // +0x10 #type: 0 ground, 1 flying,
                                //       2 human melee, 3 human mage,
                                //       4 machine, 5 apostle
    int         level;          // +0x14 #level (1 without a word)
    int         is3d;           // +0x18 #is3d (0 without a word)
    std::string desc;           // +0x1C #desc
    std::string sprName;        // +0x2C #sprname
    std::string actName;        // +0x3C #actname
    std::string rmaName;        // +0x4C #rmaname
    int         hp;             // +0x5C #hp
    int         shp;            // +0x60 #shp
    int         attr;           // +0x64 #attr, the element
    int         stateId;        // +0x68 #stateId
    int         phyAtk;         // +0x6C #phyAtk
    int         phyDef;         // +0x70 #phyDef
    int         magDef;         // +0x74 #magDef
    int         spd;            // +0x78 #spd
    int         luck;           // +0x7C #luck
    int         range;          // +0x80 read from the #duration data key, the number times 100
    int         magDefRate;     // +0x84 #magDefRate
    int         isMagic[5];     // +0x88 #ability1..5: 1 spell, 0 skill
    int         ability[5];     // +0x9C #ability1..5: the table index
    int         expGain;        // +0xB0 #expGain
    int         goldGain;       // +0xB4 #goldGain
    int         tactics[4];     // +0xB8 #tactics, see battle-ai.md
    float       captionZoom;    // +0xC8 #captionZoom
    float       apCaptionZoom;  // +0xCC #apCaptionZoom
    int         stunEffectDeltaY; // +0xD0 #stunEffectDeltaY
    float       shadowZoom;     // +0xD4 #shadowZoom
    float       radius;         // +0xD8 #radius
};

// One entry of the diary name map, 0x34 bytes (the map node is 0x48
// bytes), filled from the #monster line.
struct CMonsterName
{
    std::string name;           // +0x00 first <...> group
    std::string name2;          // +0x10 second <...> group
    int         category;       // +0x20 the word after the second group
    std::string key;            // +0x24 the word after that
};

class CMonsterMgr
{
public:
    // Bug: a bad index shows an error box but the record is still copied
    // (bug).
    MonsterTypeInfo GetMonsterTypeInfo(int index);
    void Free();                    // 005A8EAF: free the record array
    // The index of the monster called `name`, or -1 after two error boxes.
    int  Find(const char* name);
#if !defined(ARC_FAMILY_2001)
    // Look `text` up in the kr list; m_text gets the jp line at the same
    // position, or `text` itself.
    void Translate(const char* text, std::vector<std::string>& kr,
                   std::vector<std::string>& jp);
#endif
    int  Load(const char* name);    // 005A9091
    // The index of the first diary name equal to `name`, or -1.
    int  FindName(std::string name);

    int              m_size;        // +0x00 array size (#monster lines)
    MonsterTypeInfo* m_records;     // +0x04
    int              m_count;       // +0x08 records closed by #end; the
                                    //       menus use this count
    std::map<int, CMonsterName> m_names;    // +0x0C diary names by index
    // +0x1C the diary text pages: monster -> page (#1, #2, #3) -> text
    std::map<int, std::map<int, std::string> > m_pages;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family builds and frees only the two maps.
    std::string      m_text;        // +0x2C Translate's result
#endif
};

extern CMonsterMgr g_monsterTable;          // 00E2D490

#endif // ARC_MONSTER_H
