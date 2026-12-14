// SkillList.h - CNameList, a list of skill or spell ids.
//
// The name is left over from when the list was thought to hold names.
// The equipment hooks pass one to the level-up grants, which add the ids
// of what that level teaches. The original used its own class around the
// list rather than std::list itself: a plain std::list local builds the
// allocator in the caller, while this class builds it in its constructor.

#ifndef ARC_SKILLLIST_H
#define ARC_SKILLLIST_H

#include <list>
#include <string>

class CNameList : public std::list<int>  // suggested rename: CLearnedList, but changed optimized builds
{
public:
    // +0x0C: set to 1 before granting spells and to 0 before granting
    // skills, so it says which table the ids belong to. Nothing reads it.
    // The constructor leaves it uninitialised.
    int m_isMagic;
    // LevelSkills clears the list through this non-template inline. A
    // list<int>::clear call would be emitted with the other list<int>
    // members, after ~CSession.
    void Clear() { erase(begin(), end()); }
};

#endif // ARC_SKILLLIST_H
