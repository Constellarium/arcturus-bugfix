// Actor2d.h - C2dActor and CArcturusActor, the sprite actors of the trial
// (1999). The later game's versions are src/ArcExe/Actor2d.h and
// ArcturusActor.h (which this header hides); the trial's are smaller:
// the actor keeps pointers to its sprite and animation resources instead
// of their names, and CArcturusActor has no tick counter or footstep state.
//
// C2dActor    0x48 bytes, vtable 00483364 (9 slots), code 0040D070 (trial 0040CE60)-0040D9FF
// CArcturusActor 0x80 bytes, vtable 004836A8 (10 slots), code 00433A40 (trial 00433B50)-00435920 (trial 004358F0)

#ifndef TRIAL_ACTOR2D_H
#define TRIAL_ACTOR2D_H

#include "Actor3d.h"
#include <stdlib.h>

class CArcturusContext;
class C3dFrame;

// A random number 0 .. n-1, 0 for n == 0: the later game's Rand
// (src/ArcExe/ArcturusActor.h, COMDAT 00471090 there). The trial inlines it:
// CBattlePlayer::Update 00450C0B tests the count for its own `if`, then again
// (jne / xor edx,edx / jmp) before rand() % n.
inline int Rand(int n)
{
    if (n == 0)
        return 0;
    return rand() % n;
}

class CSprRes;
class CActRes;
class CArcturusContext;

class C2dActor : public CActor
{
    DECLARE_FACTORY_NAMED(C2dActor)     // registrar 0040D160 (trial 0040CF50), script name "2dActor"
public:
    // 0040D480 (trial 0040D250): only the vtable. Out of line: the CArcturusActor
    // constructor (00433BE0) calls it.
    C2dActor();
    // Out of line in the Beta: CArcturusActor's destructor (00433C30) calls it
    // (0040BBA0 body: only the base vtable store; one copy with the other empty ones).
    virtual ~C2dActor();
    // slot 3, trial 0040D270: standing still, in the air (the first tick lets
    // the actor fall onto the ground).
    virtual void Reset();
    // slot 4, 0040D930 (trial 0040D730): fall, animate, move, then StateStep; false when
    // StateStep returns 0.
    virtual bool Update();
    // slot 6: queue the current sprite frame
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, trial 0040D220: the per-state logic for one tick (the base keeps the actor)
    virtual int StateStep(int state) { return 1; }
    // slot 8, 0040DC40 (trial 0040D980): the action and frame that face the camera
    virtual void Animate();

    void Fall();                        // 0040D960 (trial 0040D880)
    void Move();                        // trial 0040D760

    CVector  m_pos;                     // +0x04 (y grows downwards)
    CVector  m_rot;                     // +0x10 y is the facing in degrees
    CVector  m_vel;                     // +0x1C
    int      m_inAir;                   // +0x28
    int      m_action;                  // +0x2C
    int      m_frame;                   // +0x30
    CSprRes* m_spr;                     // +0x34
    CActRes* m_act;                     // +0x38
    int      m_state;                   // +0x3C
    int      m_tick;                    // +0x40
    int      m_blocked;                 // +0x44
};

class CArcturusActor : public C2dActor
{
    DECLARE_FACTORY_NAMED(CArcturusActor)   // registrar 00433A40 (trial 00433B50), script name "arcturusactor"
public:
    CArcturusActor();                   // 00433BE0 (trial 00433CF0)
    virtual ~CArcturusActor();          // 00433C30 (trial 00433D30) (deleting 00433BA0 (trial 00433CB0))
    // slot 5, trial 00433E50. Codes: 1 show, 2 hide, 3 move to (a, b, c) (c -1 =
    // on the ground), 5 face angle a, 6 face the sender, 0xB run the
    // ::Init label, 0x17 set m_flag74 to a.
    virtual void Message(CActor* sender, int msg, int a, int b, int c);
    // slot 6, trial 00434F40: queue the layers of the current frame, their pick
    // rectangles (kind 2) and the shadow (actor_draw.cpp).
    virtual void Draw(CRC* rc, const CMatrix* view);
    // Beta vtable (14 slots; the trial has 10, slot 9 its SpawnEffect returning 0):
    // slot 9, 00435950: a pick rectangle of kind 2 for this actor (the later
    // game's AddPickRect, same bytes as the Jewel build).
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);
    // slot 10, 00435720: make a CBattleEffect2 at this actor and give it to the
    // world's battle list (the trial's SpawnEffect, one class per slot now).
    virtual CActor* SpawnEffect(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag);
    // slots 11-13 make a CBattleNature, CBattlePlayerBullet, CBattleEnemyBullet in
    // CBattleActor (placeholder names after the classes). The base shows "oops"
    // and returns 0; retail has one copy of the three identical bodies (00435930).
    virtual CActor* SpawnNature(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag);
    virtual CActor* SpawnPlayerBullet(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag);
    virtual CActor* SpawnEnemyBullet(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag);

    // 00433E60 (Beta; name from its trace strings "ProcessAccel::block\n" ...): step by
    // the velocity, test the point, push out of a model / cell or go back; the velocity
    // is cleared unless the state is 5 (a jump).
    void ProcessAccel();
    // 00434040 (Beta; placeholder name): follow the ground, or the fall / jump arc
    // (state 5 lands into state 0).
    void ProcessFall();
    // 00433C80: the sprite direction (0..3) of facing `angle` as the camera sees it.
    int  PickDirection(float angle);
    // 00434770 as a member: the actor callers load ecx with the actor (CDove::StateStep
    // 00473F32, the battle actors); the linker folded it with the free PlayWave.
    void PlayWave(const char* name);
    void FaceTo(float x, float z);      // 00433D90 (trial 00433D80)
    void Walk(float step);              // 00433E30 (trial 00433E20) take a step of that length the way the actor faces
    // 00434900 (trial 004341B0): the effect set number `id` (a burst of sparks, a ring of stars...), made at
    // this actor with SpawnEffect.
    void SpawnPreset(int id);
    float Distance3d(float x, float y, float z);    // 00433DF0 (trial 00433DE0)
    float Distance2d(float x, float z); // 00433DC0 (trial 00433DB0) the distance on the ground from this actor to (x, z)
    // 00433DB0 (trial 00433DA0): the scene's world. A member: CFieldEnemy, CBattleEffect and
    // the battle players call it with the actor in ecx (it ignores `this`).
    // Other places read g_scene->m_context themselves.
    CArcturusContext* GetWorld();
    // trial 00434010: the scene (g_scene). A member: CArcturusActor::Message, the
    // villagers and the cow call it with ecx = the actor. CArcturus3dActor
    // has the same one; the linker kept one copy.
    C3dFrame* GetScene();

    int         m_visible;              // +0x48 drawn only while set
    std::string m_name;                 // +0x4C actor name (script label prefix)
    float       m_groundY;              // +0x5C ground height under the actor
    // Beta +0x60..+0x70 (the trial had m_initLine +0x60, the walking speed +0x64, the
    // battle screen x / y +0x68 / +0x6C): the villager and macro constructors store
    // their frame delay at +0x60 (9, 5; the trial kept it in each subclass), Message
    // (00434130) tests the ::Init line at +0x64, the macro constructor stores 1.0f at
    // +0x68 where the trial stored the int speed 1.
    int         m_animTicks;            // +0x60 ticks per frame (subclasses set it)
    int         m_initLine;             // +0x64 line of ::Init, -1 for none
    float       m_x64;                  // +0x68 the walking speed (a float in the Beta)
    int         m_x68;                  // +0x6C battle screen x (placement a guess)
    int         m_x6C;                  // +0x70 battle screen y (placement a guess)
    int         m_flag74;               // +0x74 1 from the constructor (trial +0x70); message 0x17 sets it
    int         m_destX;                // +0x78 where the actor was told to go (whole ground coordinates; the
    int         m_destZ;                // +0x7C battle's party members keep them here)
    int         m_x80;                  // +0x80 1 from the constructor; message 1 clears it (Beta)
    int         m_baseAction;           // +0x84 (trial +0x7C; placement a guess)
    int         m_x88;                  // +0x88 0 from the constructor (Beta)
    int         m_x8C;                  // +0x8C (Beta)
    int         m_x90;                  // +0x90 (Beta)
};

#endif // TRIAL_ACTOR2D_H
