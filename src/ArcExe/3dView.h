// 3dView.h - C3dView, the camera that orbits a target point.
//
// Derived: CArcturusView, which overrides slot 8 and adds slot 9.
//
// The camera is described by a pose: pitch and yaw angles in degrees, a
// distance, and the target point it looks at. Each frame the current pose
// moves a tenth of the way towards the goal pose (Ease), and the view
// matrix is rebuilt from it (BuildMatrix).

#ifndef ARC_3DVIEW_H
#define ARC_3DVIEW_H

#include <list>
#include "View.h"
#include "Math3d.h"

class CRC;
class C3dQuadNode;

// It has no constructor of its own; the compiler-made one only runs
// CVector() on the target.
struct CCameraPose
{
    float   pitch;      // +0x00 degrees
    float   yaw;        // +0x04 degrees, kept in 0...360
    float   distance;   // +0x08 from the target
    CVector target;     // +0x0C the point looked at
};

class C3dView : public CView
{
    DECLARE_FACTORY(C3dView)    // registrar 00432E30

public:
    C3dView();                  // 0043256D
    virtual ~C3dView();         // 00432621, slot 0 via 00432FD0

    // Slot 3: default pose, both current and goal.
    virtual void Reset();
    // Empty, but compiled out of line in this file.
    virtual void Clear();
    // Slot 6: ease the pose, then rebuild the matrices.
    virtual void Update();
    // New here: give the renderer the camera's pitch and distance.
    virtual void Draw(CRC* rc);

    void Ease();                                    // 00432770
    void BuildMatrix();                             // 00432942
    // Fill m_visible with the depth-5 quadtree nodes inside the view.
    void CollectVisible(CRC* rc, C3dQuadNode* root);    // 00432A38
    void CollectNode(CPlane* planes, C3dQuadNode* node, int depth);   // 00432B81
    // Draw the models of the visible nodes. Pass 0 draws the opaque
    // ones, pass 1 the translucent ones.
    void DrawVisible(CRC* rc, int pass);            // 00432CC3

    // Inline accessors, each placed after its first user.
#ifdef ARC_FAMILY_2001
    // The 2001 family defines GetYaw before GetPitch, matching the order
    // the inline bodies are emitted in.
    float GetYaw()      { return m_cur.yaw; }
    float GetPitch()    { return m_cur.pitch; }
#else
    float GetPitch()    { return m_cur.pitch; }         // 005A3140
    float GetYaw()      { return m_cur.yaw; }           // 00402010
#endif
    float GetDistance() { return m_cur.distance; }      // 005A5DC0
    float GetGoalDistance() { return m_goal.distance; } // 005A5DE0
    void  SetGoalYaw(float v)      { m_goal.yaw = v; }      // 005A3160
    void  SetGoalDistance(float v) { m_goal.distance = v; } // 005A3180
    void  SetGoalPitch(float v)    { m_goal.pitch = v; }    // 005A31A0
    // The cutscene camera commands (macro_frame.cpp).
    void  SetGoalTarget(float x, float y, float z)          // 005A31C0
        { m_goal.target.Set(x, y, z); }
    void  HoldTarget()  { m_cur.target = m_goal.target; }   // 005A31F0
#ifdef ARC_FAMILY_2001
    // In the 2001 family the yaw setter is a C3dView member, between
    // HoldTarget and SetPitchNow. The DVD has it in CArcturusView.
    void  SetYawNow(float v) { m_goal.yaw = v; m_cur.yaw = v; }
#endif
    void  SetPitchNow(float v)    { m_goal.pitch = v; m_cur.pitch = v; }       // 005A3210
    void  SetDistanceNow(float v) { m_goal.distance = v; m_cur.distance = v; } // 005A3230
    void  SetTargetNow(float x, float y, float z)           // 005A3250
        { m_cur.target.Set(x, y, z); m_goal.target.Set(x, y, z); }
    void  PushPose()    { m_pose60 = m_cur; m_pose78 = m_goal; }  // 005A3290
    void  PopPose()     { m_cur = m_pose60; m_goal = m_pose78; }  // 005A32C0
    // Turn the goal yaw by `d` degrees (the right mouse button on the
    // field).
    void  TurnGoalYaw(float d)     { m_goal.yaw -= d; }
    // The battle `quake`: set the target of m_pose48, and read the
    // current target.
    void  SetShake(float x, float y, float z)               // 0049C040
        { m_pose48.target.Set(x, y, z); }
    CVector GetTarget() { return m_cur.target; }             // 0049C070

protected:
    std::list<C3dQuadNode*> m_visible;  // +0x0C
    CCameraPose m_cur;          // +0x18 the pose drawn this frame
    CCameraPose m_goal;         // +0x30 the pose being moved to
    CCameraPose m_pose48;       // +0x48 placeholder; its target is the
                                //       translation of m_offset
    CCameraPose m_pose60;       // +0x60 placeholder; PushPose / PopPose
    CCameraPose m_pose78;       // +0x78 placeholder; ditto
    CVector     m_eye;          // +0x90 camera position, from BuildMatrix
    CVector     m_up;           // +0x9C
    CMatrix     m_view;         // +0xA8 the full view matrix
    CMatrix     m_offset;       // +0xD8 placeholder, a translation
};

#endif // ARC_3DVIEW_H
