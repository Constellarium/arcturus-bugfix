// Frame3d.h - C3dFrame, C3dContext and C3dView of the trial.
// Code: C3dContext 00412090 (trial 00411960)-004130E0 (trial 00412160), C3dFrame trial 00412190-00413380 (trial 00412400),
// C3dView 004140F0 (trial 00413090)-00414950 (trial 00413370).

#ifndef TRIAL_FRAME3D_H
#define TRIAL_FRAME3D_H

#include "QuadTree.h"      // src/ArcExe (the Beta has the later game's quadtree)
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
// C3dContext, 0xD8 bytes in the Beta (trial 0x38), vtable 00488304. The Beta
// adds the later game's scene quadtree root at +0x38 (C3dQuadNode, 0xA0 bytes;
// src/ArcExe/QuadTree.h, the same code: 00412870-004130D0).
// Ground, collision map, the actors on the ground and the 3D models.
class C3dContext : public CContext
{
    DECLARE_FACTORY(C3dContext)     // registrar 00411FB0 (trial 004118A0), Create 00412090 (trial 00411960), IsKindOf trial 004119C0

public:
    C3dContext();                   // 00412150 (trial 00411A20)
    virtual ~C3dContext();          // 004121F0 (trial 00411AB0) (scalar deleting 00412110 (trial 004119E0))

    virtual void Load();            // slot 3, trial 00411B80: the base version
    virtual void Clear();           // slot 4, 004122E0 (trial 00411B90): exact match with the later game

    // 00412390 (trial 00411C40): can an actor stand at p? 0 free, 1 below the height map,
    // 2 inside a 3D model's box, 3 a blocked cell.
    int   TestPoint(CVector p);
    // 00412450 (trial 00411D40): push *p out of the model it is in.
    void  PushOutOfModel(CVector* p);
    // 004124E0 (trial 00411DA0): move *p half a unit towards the edge of its blocked cell,
    // along the shorter way.
    void  SlideOutOfCell(CVector* p);
    // 00412730 (trial 00411FE0): ask every actor to update; delete and unlink those that
    // say they are finished.
    void  UpdateActors();
    // trial 00412040: the ground height under *pos, raised by the models.
    float GetGroundHeight(const CVector* pos);
    // 00412810 (trial 00412100): delete one actor and take it off the actor list.
    void  RemoveActor(CActor* actor);
    void  BuildQuadTree();          // 00412FF0 (as the later game)
    void  FreeQuadTree();           // 004130A0 (same bytes as the later game)

    C3dGround*          m_ground;   // +0x10
    C3dAttr*            m_attr;     // +0x14
    std::list<CActor*>  m_actors;   // +0x18 actors on the map (the 2D ones)
    std::list<C3dActor*> m_models;  // +0x24 3D models
    CActor*             m_focus;    // +0x30 the player
    float               m_waterLevel;   // +0x34
    C3dQuadNode         m_quadRoot;     // +0x38 root of the scene quadtree (Beta)
};

// ---------------------------------------------------------------------
// C3dView, 0xC0 bytes, vtable 00488344. The camera. The Beta's is the later
// game's (src/ArcExe 3dView.h): a current and a goal pose, Ease moves the
// one a tenth of the way to the other each frame, BuildMatrix makes the
// view matrix, and the scene quadtree decides what is drawn. The Beta's
// class is smaller (no m_pose48 shake pose and no offset matrix: Reset
// 00414320 and BuildMatrix 00414570 do not touch them) and its slot 8 is
// the FMOD listener update (00414390).

// 0x18 bytes, as the later game's (src/ArcExe 3dView.h).
struct CCameraPose
{
    float   pitch;      // +0x00 degrees
    float   yaw;        // +0x04 degrees, kept in 0...360
    float   distance;   // +0x08 from the target
    CVector target;     // +0x0C the point looked at
};

class C3dView : public CView
{
    DECLARE_FACTORY(C3dView)        // registrar 004140F0 (trial 00413090), Create 00414190 (trial 00413110), IsKindOf 004141F0

public:
    C3dView();                      // 00414250
    virtual ~C3dView();             // 004142C0 (scalar deleting 00414210)

    virtual void Reset();           // slot 3, 00414320
    virtual void Clear() {}         // slot 4, 00401B80 (empty, shared)
    virtual void Slot5() {}         // slot 5, 0042EED0
    virtual void Update();          // slot 6, 00414370: Ease, then BuildMatrix
    // slot 7: CView::SetLink (0040BBB0 (trial 0040B9A0))
    virtual void Draw(CRC* rc);     // slot 8, 00414390: pitch and distance to the CRC, the FMOD listener
    float GetYaw();                 // 00443260 (Beta, out of line; arcturus_frame.cpp)
    // adapted from src/ArcExe 3dView.h SetYawNow: the parameter makes the copy go
    // through the FPU (fld; fst goal; fstp cur), as at 0045E2E5 in CArcturusFrame::SeekMacro.
    void SetYawNow(float yaw) { m_goal.yaw = yaw; m_cur.yaw = yaw; }

    void Ease();                                    // 00414420
    void BuildMatrix();                             // 00414570
    // Fill m_visible with the depth-5 quadtree nodes inside the view.
    void CollectVisible(CRC* rc, C3dQuadNode* root);    // 00414610
    void CollectNode(CPlane* planes, C3dQuadNode* node, int depth);   // 004147B0
    // Draw the models of the visible nodes once each (Beta: one pass).
    void DrawVisible(CRC* rc);                      // 004148C0

    std::list<C3dQuadNode*> m_visible;  // +0x0C
    CCameraPose m_cur;              // +0x18 the pose drawn this frame (-45, 0, 300)
    CCameraPose m_goal;             // +0x30 the pose being moved to
    CCameraPose m_save48;           // +0x48 two poses not touched by the C3dView code
    CCameraPose m_save60;           // +0x60  (the later game's PushPose / PopPose pair; inferred)
    CVector     m_eye;              // +0x78 camera position, from BuildMatrix
    CVector     m_up;               // +0x84 (0, 1, 0)
    CMatrix     m_view;             // +0x90 the view matrix
};

// ---------------------------------------------------------------------
// C3dFrame, 0x64 bytes, vtable 004834D4. A frame with a 3D context, a
// 3D view and a render context.
class C3dFrame : public CFrame
{
    DECLARE_FACTORY(C3dFrame)       // registrar 00413140 (trial 004121C0), Create 004131C0 (trial 00412240), IsKindOf trial 004122A0

public:
    C3dFrame();                     // 00413280 (trial 00412300)
    virtual ~C3dFrame();            // 004132A0 (trial 00412320) (scalar deleting 00413240 (trial 004122C0))

    virtual void Begin();           // slot 3, 004132B0 (trial 00412330)
    virtual void Run();             // slot 4, 004132D0 (trial 00412350)
    virtual void End();             // slot 5, 00413360 (trial 004123E0)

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
