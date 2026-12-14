// ArcturusView.h - CArcturusView, the camera of the field scene, the cutscenes
// and the battle. 0xD8 bytes, vtable 00488878. Code 00444D80-00445660.
//
// The Beta's is the later game's class (src/ArcExe/ArcturusView.h) at an early
// stage: C3dView eases the pose and builds the matrix; this class adds the
// follow target, the fixed-step cutscene camera, the battle camera (slot 9) and
// three draw functions that walk the quadtree and differ in their actor lists.
// Names follow the later game (placeholders there too).

#ifndef TRIAL_ARCTURUSVIEW_H
#define TRIAL_ARCTURUSVIEW_H

#include "Frame3d.h"

class C2dActor;

class CArcturusView : public C3dView
{
    DECLARE_FACTORY(CArcturusView)  // registrar 00444D80 (trial 00440D80), Create 00444E00, IsKindOf 00444E60

public:
    CArcturusView();                // 00444EC0 (trial 00440EC0)
    virtual ~CArcturusView();       // 00444F10 (trial 00440F10) (scalar deleting 00444E80)

    // Slot 8, 00445360: draw the field (the visible models, the ground, the
    // map's actors, the effects).
    virtual void Draw(CRC* rc);
    // Slot 9, 00444F20, new: the follow camera with the turn and zoom keys
    // (the later game's UpdateBattle).
    virtual void UpdateBattle();

    // 00445070: the cutscene camera, fixed steps towards the goal pose.
    void UpdateCutscene();
    // 004452F0: the battle camera; the Beta only takes the height of the
    // point (x, z and the distance are not read).
    void UpdateBattleAt(float x, float y, float z, float distance);
    // 00445450: the cutscene draw (the cutscene actors, the effects).
    void DrawCutscene(CRC* rc);
    // 00445540: the battle draw (the battle objects, the effects; the ground
    // fills the pick list while the frame is picking).
    void DrawBattle(CRC* rc);

    C2dActor*   m_follow;           // +0xC0 the actor the camera follows
    float       m_speed;            // +0xC4 look-at point, units a frame (2)
    float       m_yawStep;          // +0xC8 degrees a frame (5)
    float       m_pitchStep;        // +0xCC degrees a frame (2)
    float       m_distanceStep;     // +0xD0 units a frame (1)
    int         m_keyLock;          // +0xD4 the turn and zoom keys are off
                                    // (the world's "norotate" variable)
};

#endif
