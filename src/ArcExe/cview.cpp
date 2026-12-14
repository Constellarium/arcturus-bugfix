// cview.cpp - CView, the base camera class.

#include "Common.h"
#include "View.h"

// CView has no script name, so the registrar only enters it in the prototype map.
IMPLEMENT_FACTORY(CView)

// The links are left uninitialised. Reset clears them before the view is used.
CView::CView()
{
}

CView::~CView()
{
}

void CView::SetLink(int unused1, int which, int value, int unused2, int unused3)
{
    switch (which)
    {
    case 0:
        m_link0 = value;
        break;
    case 1:
        m_link1 = value;
        break;
    }
}
