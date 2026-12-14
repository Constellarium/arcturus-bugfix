// Frame3d.h - C3dFrame, C3dContext and C3dView of the trial.
// Code: C3dContext 00411960-00412160, C3dFrame 00412190-00412400,
// C3dView 00413090-00413370.

#ifndef TRIAL_FRAME3D_H
#define TRIAL_FRAME3D_H

#include "Frame.h"
#include "View.h"
#include "Context.h"
#include "Math3d.h"
#include "RC.h"

class C3dAttr;
class C3dGround;
class C3dActor;
class CActor;

// ---------------------------------------------------------------------
// C3dContext, 0x38 bytes, vtable 004834B4.
// Ground, collision map, the actors on the ground and the 3D models.
class C3dContext : public CContext
{
    DECLARE_FACTORY(C3dContext)     // registrar 004118A0, Create 00411960, IsKindOf 004119C0

public:
    C3dContext();                   // 00411A20
    virtual ~C3dContext();          // 00411AB0 (scalar deleting 004119E0)

    virtual void Load();            // slot 3, 00411B80: the base version
    virtual void Clear();           // slot 4, 00411B90: exact match with the later game

    // 00411C40: can an actor stand at p? 0 free, 1 below the height map,
    // 2 inside a 3D model's box, 3 a blocked cell.
    int   TestPoint(CVector p);
    // 00411D40: push *p out of the model it is in.
    void  PushOutOfModel(CVector* p);
    // 00411DA0: move *p half a unit towards the edge of its blocked cell,
    // along the shorter way.
    void  SlideOutOfCell(CVector* p);
    // 00411FE0: ask every actor to update; delete and unlink those that
    // say they are finished.
    void  UpdateActors();
    // 00412040: the ground height under *pos, raised by the models.
    float GetGroundHeight(const CVector* pos);
    // 00412100: delete one actor and take it off the actor list.
    void  RemoveActor(CActor* actor);

    C3dGround*          m_ground;   // +0x10
    C3dAttr*            m_attr;     // +0x14
    std::list<CActor*>  m_actors;   // +0x18 actors on the map (the 2D ones)
    std::list<C3dActor*> m_models;  // +0x24 3D models
    CActor*             m_focus;    // +0x30 the player
    float               m_waterLevel;   // +0x34
};

// ---------------------------------------------------------------------
// C3dView, 0x84 bytes, vtable 004834F4. The camera. Unlike the later
// game's it has no easing: the pose is set by the frame's script and
// stays.
class C3dView : public CView
{
    DECLARE_FACTORY(C3dView)        // registrar 00413090, Create 00413110, IsKindOf 00413170

public:
    C3dView();                      // 004131D0
    virtual ~C3dView();             // 004131F0 (scalar deleting 00413190)

    virtual void Reset();           // slot 3, 00413200
    virtual void Clear() {}         // slot 4, 00467B70 (empty)
    virtual void Slot5() {}         // slot 5, 00402CC0
    virtual void Update() {}        // slot 6, 00402CC0
    // slot 7: CView::SetLink (0040B9A0)
    virtual void Draw(CRC* rc);     // slot 8, 00413290

    float   m_pitch;                // +0x0C degrees, -45
    float   m_yaw;                  // +0x10
    float   m_distance;             // +0x14 300
    float   m_goalPitch;            // +0x18
    float   m_goalYaw;              // +0x1C
    float   m_goalDistance;         // +0x20
    CVector m_eye;                  // +0x24 the camera position
    CVector m_up;                   // +0x30 (0, 1, 0)
    CVector m_target;               // +0x3C
    CVector m_goalTarget;           // +0x48
    CMatrix m_matrix;               // +0x54 view matrix
};

// ---------------------------------------------------------------------
// C3dFrame, 0x64 bytes, vtable 004834D4. A frame with a 3D context, a
// 3D view and a render context.
class C3dFrame : public CFrame
{
    DECLARE_FACTORY(C3dFrame)       // registrar 004121C0, Create 00412240, IsKindOf 004122A0

public:
    C3dFrame();                     // 00412300
    virtual ~C3dFrame();            // 00412320 (scalar deleting 004122C0)

    virtual void Begin();           // slot 3, 00412330
    virtual void Run();             // slot 4, 00412350
    virtual void End();             // slot 5, 004123E0

    C3dContext* Get3dContext() { return (C3dContext*)m_context; }
    C3dView*    Get3dView() { return (C3dView*)m_view; }

    // +0x50: the camera limits, set by CArcturusContext::Load. The .rsw's
    // z range goes to the x limits and its x range to the z limits.
    float       m_minX;             // +0x50
    float       m_maxX;             // +0x54
    float       m_minZ;             // +0x58
    float       m_maxZ;             // +0x5C
    CRC*        m_rc;               // +0x60
};

// The scene that is running (00495140), set by CSceneManager::Run and
// ChangeScene; every scene in the trial is a C3dFrame.
extern C3dFrame* g_scene;

#endif
