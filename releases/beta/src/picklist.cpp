// picklist.cpp - CPickList (00443E60 (trial 0043FD00)-0043FF4F, Clear at 0041B170 (trial 0041D510)). The same
// code as the later game's (src/ArcExe/arcturus_frame.cpp, end of file).

#include "Common.h"
#include "PickList.h"

// The static initializer 00443E60 (trial 0043FD00) runs the constructor (the std::list one,
// trial 0044A500) and registers the destructor with atexit (00443E70 (trial 0043FD10)/trial 0043FD20).
CPickList g_pickList;

CPickList::~CPickList()                 // 00443EC0 (trial 0043FD30)
{
    Clear();
}

// 0041B170 (trial 0041D510): delete every record and empty the list.
void CPickList::Clear()
{
    iterator it = begin();
    while (it != end())
    {
        delete *it;
        it++;
    }
    erase(begin(), end());
}

// 00443FB0 (trial 0043FDC0)
int CPickList::HitTest(int x, int y, CActor** actor, CActor** model)
{
    iterator it = begin();
    while (it != end())
    {
        CPickRect* rect = *it;
        if (x > rect->x0 && x < rect->x1 && y > rect->y0 && y < rect->y1)
        {
            *actor = rect->object;
            *model = rect->model;
            return rect->kind;
        }
        it++;
    }
    return 0;
}

// 00444000 (trial 0043FE10)
void CPickList::Add(int x0, int x1, int y0, int y1, int kind, CActor* object)
{
    CPickRect* rect = new CPickRect;
    rect->x0 = min(x0, x1);
    rect->x1 = max(x0, x1);
    rect->y0 = y0;
    rect->y1 = y1;
    rect->kind = kind;
    rect->object = object;
    rect->model = 0;
    push_back(rect);
}

// 004440A0 (trial 0043FEB0)
void CPickList::AddModel(int x0, int x1, int y0, int y1, int kind, CActor* model)
{
    CPickRect* rect = new CPickRect;
    rect->x0 = min(x0, x1);
    rect->x1 = max(x0, x1);
    rect->y0 = y0;
    rect->y1 = y1;
    rect->kind = kind;
    rect->model = model;
    rect->object = 0;
    push_back(rect);
}
