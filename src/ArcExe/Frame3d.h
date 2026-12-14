// Frame3d.h - C3dFrame, the base of every top-level screen that draws
// with the 3D device. Derived: CArcturusFrame, CTitleFrame, CLogoFrame,
// CMovieFrame, CWorldMapFrame.

#ifndef ARC_FRAME3D_H
#define ARC_FRAME3D_H

#include "Frame.h"

class CRC;
class C3dContext;
class C3dView;

class C3dFrame : public CFrame
{
    DECLARE_FACTORY(C3dFrame)   // registrar 00411670

public:
    C3dFrame();                 // 004114FD
    virtual ~C3dFrame();        // 0041151C

    virtual void Begin();       // slot 3, 00411538: CFrame::Begin, then
                                // asks the device for a renderer (+0x30)
    virtual void Run();         // slot 4, 0041155B: the main loop
    virtual void End();         // slot 5, 00411629: CFrame::End, then
                                // hands the renderer back

    // The CFrame members m_context and m_view, typed for a 3D scene.
    C3dContext* Get3dContext() { return (C3dContext*)m_context; }
    C3dView*    Get3dView()    { return (C3dView*)m_view; }

public:
    // +0x20 to +0x2C: only CArcturusFrame uses them, as the bounds of
    // the map that keep the camera target inside.
    float m_minX;               // +0x20
    float m_maxX;               // +0x24
    float m_minZ;               // +0x28
    float m_maxZ;               // +0x2C
    CRC* m_rc;                  // +0x30 the renderer
};

#endif // ARC_FRAME3D_H
