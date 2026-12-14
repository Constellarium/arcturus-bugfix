// View.h - CView, the base camera class.
//
// Derived: C3dView and CArcturusView, which keep slots 5 and 7 from here.

#ifndef ARC_VIEW_H
#define ARC_VIEW_H

#include "Object.h"

class CView : public CObject
{
    DECLARE_FACTORY(CView)      // slots 1 Create (00466780), 2 IsKindOf (004667F0)

public:
    CView();                    // 0046664D
    virtual ~CView();           // 0046666C, slot 0 via 00466840

    // Slot 3: forget both links. Called when a frame starts.
    virtual void Reset() { m_link0 = 0; m_link1 = 0; }
    // Slot 4: called when a frame ends (CFrame::End). Empty here.
    virtual void Clear() {}
    // Slot 5: purpose not identified; no class overrides it.
    virtual void Slot5() {}
    // Slot 6: per-frame update. C3dView eases the camera here.
    virtual void Update() {}
    // Slot 7: store a link. Only `which` and `value` are used.
    virtual void SetLink(int unused1, int which, int value, int unused2, int unused3);

protected:
    int m_link0;    // +0x04, set by SetLink(…, 0, value, …)
    int m_link1;    // +0x08, set by SetLink(…, 1, value, …)
};

#endif // ARC_VIEW_H
