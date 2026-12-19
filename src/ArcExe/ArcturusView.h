// ArcturusView.h - CArcturusView, the game's camera (field, cutscenes and
// battle).
//
// C3dView eases the current pose a tenth of the way to the goal pose
// each frame. CArcturusView adds a second way to move: by at most a fixed
// step per frame (m_speed and the three step members), plus a follow
// target, the scene bounds, and the player's turn and zoom keys.

#ifndef ARC_ARCTURUSVIEW_H
#define ARC_ARCTURUSVIEW_H

#include "3dView.h"

class CActor;
class C2dActor;
class C3dAnimModelRes;

class CArcturusView : public C3dView
{
    DECLARE_FACTORY(CArcturusView)  // registrar 004A8430

public:
    CArcturusView();                // 004A698D
    virtual ~CArcturusView();       // 004A6BCE, slot 0 via 004A85A0

    // Slot 8: draw the field.
    virtual void Draw(CRC* rc);
    // New here: the battle camera.
    virtual void UpdateBattle();

    // Draw one model in screen space, for the battle HUD.
    void DrawModel(CRC* rc, int x, int y, C3dAnimModelRes* res,
                   float scale, CVector angle, int mode, int frame);   // 004A6C25
    // Put the look-at point and its goal on `pos` at once.
    void SetTarget(CVector pos);                    // 004A6E72
    // The per-frame steps of a cutscene and of the field.
    void UpdateCutscene();                          // 004A70A1
    // Set the camera yaw at once, both the goal and the current value:
    // the `nextangle` of a cutscene.
#ifndef ARC_FAMILY_2001
    void SetYawNow(float yaw) { m_goal.yaw = yaw; m_cur.yaw = yaw; }
#endif
    // BUG-CAM-003: allow exiting overview to glide with the 50-unit field margin.
    void UpdateField(float edgeMargin = 150.0f);    // 004A740D
    // Keep a copy of both poses, and put it back.
    void SavePose();                                // 004A7781
    void RestorePose();                             // 004A77B6
    // The battle camera with an explicit look-at point.
    void UpdateBattleAt(float x, float y, float z, float distance);  // 004A77EA
    // The other three draw functions: a cutscene, a cutscene without
    // effects, and a battle.
    void DrawCutscene(CRC* rc);                     // 004A7D59
    void DrawPlain(CRC* rc);                        // 004A7F91
    void DrawBattle(CRC* rc);                       // 004A8157

    // Public: the field frame reads and sets these directly.
public:
    C2dActor*   m_follow;           // +0x108 follow target, or null
    C2dActor*   m_10C;              // +0x10C the follow target before a party
                                    // change (macro_frame.cpp), not read here
    float       m_speed;            // +0x110 look-at point, units a frame
    float       m_yawStep;          // +0x114 degrees a frame
    float       m_pitchStep;        // +0x118 degrees a frame
    float       m_distanceStep;     // +0x11C units a frame
    CCameraPose m_savedCur;         // +0x120 SavePose / RestorePose
    CCameraPose m_savedGoal;        // +0x138
    int         m_keyLock;          // +0x150 turn and zoom keys off
    int         m_noMap;            // +0x154 cleared, not read here
    int         m_waterSet;         // +0x158 passed to the ground draw
    int         m_waveWater;        // +0x15C ditto
    std::string m_skyName;          // +0x160
    CMatrix     m_modelView;        // +0x170 35 degrees, for DrawModel
    CMatrix     m_modelView2;       // +0x1A0 71.565 degrees, not used here
    int         m_extendClip;       // +0x1D0 passed to the ground draw
};

#endif // ARC_ARCTURUSVIEW_H
