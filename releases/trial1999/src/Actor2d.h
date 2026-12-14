// Actor2d.h - C2dActor and CArcturusActor, the sprite actors of the trial
// (1999). The later game's versions are src/ArcExe/Actor2d.h and
// ArcturusActor.h (which this header hides); the trial's are smaller:
// the actor keeps pointers to its sprite and animation resources instead
// of their names, and CArcturusActor has no tick counter or footstep state.
//
// C2dActor    0x48 bytes, vtable 00483364 (9 slots), code 0040CE60-0040D9FF
// CArcturusActor 0x80 bytes, vtable 004836A8 (10 slots), code 00433B50-004358F0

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
    DECLARE_FACTORY_NAMED(C2dActor)     // registrar 0040CF50, script name "2dActor"
public:
    C2dActor() {}                       // 0040D250: only the vtable
    // slot 3, 0040D270: standing still, in the air (the first tick lets
    // the actor fall onto the ground).
    virtual void Reset();
    // slot 4, 0040D730: fall, animate, move, then StateStep; false when
    // StateStep returns 0.
    virtual bool Update();
    // slot 6: queue the current sprite frame
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, 0040D220: the per-state logic for one tick (the base keeps the actor)
    virtual int StateStep(int state) { return 1; }
    // slot 8, 0040D980: the action and frame that face the camera
    virtual void Animate();

    void Fall();                        // 0040D880
    void Move();                        // 0040D760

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
    DECLARE_FACTORY_NAMED(CArcturusActor)   // registrar 00433B50, script name "arcturusactor"
public:
    CArcturusActor();                   // 00433CF0
    virtual ~CArcturusActor();          // 00433D30 (deleting 00433CB0)
    // slot 5, 00433E50. Codes: 1 show, 2 hide, 3 move to (a, b, c) (c -1 =
    // on the ground), 5 face angle a, 6 face the sender, 0xB run the
    // ::Init label, 0x17 set m_flag70 to a.
    virtual void Message(CActor* sender, int msg, int a, int b, int c);
    // slot 6, 00434F40: queue the layers of the current frame, their pick
    // rectangles (kind 2) and the shadow (actor_draw.cpp).
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 9, 00434F30: make an effect (a battle effect, number or word)
    // at this actor and give it to the world. The field actors make none:
    // the base returns 0 (ret 0x20, so eight arguments).
    virtual CActor* SpawnEffect(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag) { return 0; }

    void FaceTo(float x, float z);      // 00433D80
    // 00434020: play the wave `name` of the current scene. A member (the
    // callers pass the actor in ecx, it returns with ret 4) that does not use
    // `this`; inside the actor classes it hides title.cpp's PlaySound.
    void PlaySound(const char* name);
    void Walk(float step);              // 00433E20 take a step of that length the way the actor faces
    // 004341B0: the effect set number `id` (a burst of sparks, a ring of stars...), made at
    // this actor with SpawnEffect.
    void SpawnPreset(int id);
    float Distance3d(float x, float y, float z);    // 00433DE0
    float Distance2d(float x, float z); // 00433DB0 the distance on the ground from this actor to (x, z)
    // 00433DA0: the scene's world. A member: CFieldEnemy, CBattleEffect and
    // the battle players call it with the actor in ecx (it ignores `this`).
    // Other places read g_scene->m_context themselves.
    CArcturusContext* GetWorld();
    // 00434010: the scene (g_scene). A member: CArcturusActor::Message, the
    // villagers and the cow call it with ecx = the actor. CArcturus3dActor
    // has the same one; the linker kept one copy.
    C3dFrame* GetScene();

    int         m_visible;              // +0x48 drawn only while set
    std::string m_name;                 // +0x4C actor name (script label prefix)
    float       m_groundY;              // +0x5C ground height under the actor
    int         m_initLine;             // +0x60 line of ::Init, -1 for none
    int         m_x64;                  // +0x64
    int         m_x68;                  // +0x68
    int         m_x6C;                  // +0x6C
    int         m_flag70;               // +0x70 1 from the constructor
    int         m_destX;                // +0x74 where the actor was told to go (whole ground coordinates; the
    int         m_destZ;                // +0x78 battle's party members keep them here)
    int         m_baseAction;           // +0x7C
};

#endif // TRIAL_ACTOR2D_H
