// PickList.h - CPickList: the screen rectangles that mouse clicks are tested
// against (g_pickList at 0056FE28). Code: HitTest/Add/AddModel 00443FB0 (trial 0043FDC0)-0043FF4F,
// destructor 00443EC0 (trial 0043FD30), Clear 0041B170 (trial 0041D510) (the linker kept one copy of this code
// for every list of heap records, so the ground's list uses it too).
//
// The later game's CPickList (src/ArcExe/ArcturusFrame.h) is the same class.

#ifndef TRIAL_PICKLIST_H
#define TRIAL_PICKLIST_H

#include "Common.h"

class CActor;

// One pick rectangle, 0x1C bytes.
struct CPickRect
{
    int     x0;                     // +0x00 the smaller of the two x
    int     x1;                     // +0x04 the larger
    int     y0;                     // +0x08
    int     y1;                     // +0x0C
    int     kind;                   // +0x10 1 player, 2 actor, 3 model, 5 battle actor
    CActor* object;                 // +0x14
    CActor* model;                  // +0x18
};

class CPickList : public std::list<CPickRect*>
{
public:
    ~CPickList();                   // 00443EC0 (trial 0043FD30)
    void Clear();                   // 0041B170 (trial 0041D510): delete every record
    // What is under (x, y): 0 nothing, otherwise the kind of the first
    // rectangle that has the point strictly inside; the object and the
    // model are returned through the pointers.
    int  HitTest(int x, int y, CActor** actor, CActor** model);     // 00443FB0 (trial 0043FDC0)
    void Add(int x0, int x1, int y0, int y1, int kind, CActor* object);     // 00444000 (trial 0043FE10)
    void AddModel(int x0, int x1, int y0, int y1, int kind, CActor* model); // 004440A0 (trial 0043FEB0)
};
extern CPickList g_pickList;        // 0056FE28

#endif
