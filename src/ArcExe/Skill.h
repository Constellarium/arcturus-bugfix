// Skill.h - the skill table read from diary/skill.txt.
//
// Both names come from the game's own error string "Error In
// SkillTypeInfo CSkillMgr :: GetSkillTypeInfo(int index)". The table
// works like the spell table in Magic.h, with a different record layout.

#ifndef ARC_SKILL_H
#define ARC_SKILL_H

#include <string>
#include <vector>

// One skill. The comments give the skill.txt tag that fills each field.
// The constructor and destructor are the implicit ones: they only build
// and destroy the three strings, so the numbers of a skill without a tag
// stay as new[] left them.
struct SkillTypeInfo
{
    std::string name;           // +0x00 #skill, first <...> group
    std::string engName;        // +0x10 #skill, second <...> group
    std::string desc;           // +0x20 #desc, after the kr/jp lookup
    int         targetType;     // +0x30 #targettype
    int         power;          // +0x34 #power
    int         powerSign;      // +0x38 #power: 0 if the word starts
                                //       with '+' (flat bonus), otherwise
                                //       1 (percentage)
    // #cost: the three point costs, in the order of the pools that
    // GetSkillCost checks (I.S.P., E.S.P., P.S.P.).
    int         cost[3];        // +0x3C
    char        key[4];         // +0x48 #key
    int         useType;        // +0x4C #usetype
    int         level;          // +0x50 #level (cost discount, 005CE166)
    int         classType;      // +0x54 #classtype
    int         range;          // +0x58 read from the #duration data key; used as a distance
    int         splash;         // +0x5C #splash
    int         minLevel;       // +0x60 #enlevel
    int         probability;    // +0x64 #probability
    int         attr;           // +0x68 #attr (read by 005F089D)
    int         stateBits;      // +0x6C #stateid, eight 0/1 words
    int         restoreBits;    // +0x70 #restorestateid, the same bits
    int         effect[6];      // +0x74 #effect
};

class CSkillMgr
{
public:
    // Bug: a bad index shows an error box but the pointer is still
    // returned (bug).
    SkillTypeInfo* GetSkillTypeInfo(int index);
    int GetCount() { return m_count; }
    void Free();                    // 005FC8A7: free the record array
    // 1 if a skill called `name` exists, else 0. Unlike Find, no error box.
    int  Exists(const char* name);
    // The index of the skill called `name`, or -1 after two error boxes.
    int  Find(const char* name);
#if !defined(ARC_FAMILY_2001)
    // Look `text` up in the kr list; m_text gets the jp line at the same
    // position, or `text` itself.
    void Translate(const char* text, std::vector<std::string>& kr,
                   std::vector<std::string>& jp);
#endif
    int  Load(const char* name);    // 005FCA90

    int            m_count;         // +0x00
    SkillTypeInfo* m_records;       // +0x04
#if !defined(ARC_FAMILY_2001)
    // The 2001 family keeps only the count and the records, so
    // g_skillTable needs no constructor or destructor.
    std::string    m_text;          // +0x08 Translate's result
#endif
};
extern CSkillMgr g_skillTable;      // 00E45A70

#endif // ARC_SKILL_H
