// ArcturusView.h - CArcturusView, the camera of the field scene, the cutscenes
// and the battle. 0x9C bytes, vtable 004838CC. Code 00440E00-00441900.
//
// On top of C3dView it follows an actor with eased steps and offers the
// field, battle and cutscene cameras and three draw functions that differ in
// which actor lists they draw. The later game's version
// (src/ArcExe/ArcturusView.h) is the same idea with more modes.

#ifndef TRIAL_ARCTURUSVIEW_H
#define TRIAL_ARCTURUSVIEW_H

#include "Frame3d.h"

class C2dActor;

class CArcturusView : public C3dView
{
    DECLARE_FACTORY(CArcturusView)  // registrar 00440D80 (static init 00440D50), Create 00440E00, IsKindOf 00440E60

public:
    CArcturusView();                // 00440EC0
    virtual ~CArcturusView();       // 00440F10 (scalar deleting 00440E80, static dtor 00440EB0)

    // Slot 6, 00440F20: the field camera. Follow the actor, keep the
    // target inside the map, ease the yaw and pitch, move to the distance,
    // build the view matrix.
    virtual void Update();
    // Slot 8, 00441900: draw the field (3D models, the map's actors, the
    // effects, then the ground).
    virtual void Draw(CRC* rc);

    // The battle camera: ease towards the point (x, y, z) at pitch
    // `pitch`... see the .cpp. 00441320
    void UpdateBattleAt(float x, float y, float z, float distance);
    // The cutscene camera, 00441530: follow m_follow (or the goal target)
    // with fixed speed steps, clamp, turn and zoom by the step sizes.
    void UpdateCutscene();
    // 00441200: the battle draw (models, the battle objects, the ground; the
    // ground variant that fills the pick list while the frame is picking).
    void DrawBattle(CRC* rc);
    // 004417F0: the cutscene draw (models, the cutscene actors, effects,
    // ground).
    void DrawCutscene(CRC* rc);

    C2dActor*   m_follow;           // +0x84 the actor the camera follows
    float       m_speed;            // +0x88 look-at point, units a frame (2)
    float       m_yawStep;          // +0x8C degrees a frame (5)
    float       m_pitchStep;        // +0x90 degrees a frame (2)
    float       m_distanceStep;     // +0x94 units a frame (1)
    int         m_keyLock;          // +0x98 the turn and zoom keys are off
                                    // (the world's "norotate" variable)

private:
};

#endif
