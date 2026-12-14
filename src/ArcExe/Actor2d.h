// Actor2d.h - C2dActor, an actor drawn from an .act sprite set
// (script name "2dActor").
#ifndef ARC_ACTOR2D_H
#define ARC_ACTOR2D_H

#include "Actor.h"
#include "Math3d.h"

class CRC;

class C2dActor : public CActor
{
    DECLARE_FACTORY_NAMED(C2dActor)     // registrar 00401A50, slots 1 and 2
public:
    C2dActor();                         // 004010CB
    virtual ~C2dActor();                // 004011BC, slot 0 via 00401E20
    // Slot 3: back to the start: no motion, standing, in the air, so the
    // first tick lets the actor fall onto the ground.
    virtual void Reset();
    // Slot 4: fall, pick the sprite frame, move, then run the current
    // state. Returns false when StateStep returns 0.
    virtual bool Update();
    virtual void Draw(CRC* rc, CMatrix* view);
    // Slot 7: the per-state logic for one tick. The base version returns
    // 1, which keeps the actor; subclasses override it.
    virtual int StateStep(int state) { return 1; }
    virtual void Animate();

    // The two motion helpers that Update calls. The CArcturusActor
    // versions, ApplyGravity and MoveWithCollision, are extended copies
    // of these.
    void Fall();                        // 0040163E
    void Move();                        // 0040176B

    CVector     m_pos;                  // +0x04 position (y grows downwards)
    CVector     m_rot;                  // +0x10 rotation; y is the facing in degrees
    CVector     m_vel;                  // +0x1C velocity per tick (x, y, z)
    int         m_inAir;                // +0x28 1 while falling or jumping
    int         m_action;               // +0x2C current action of the sprite set
    int         m_frame;                // +0x30 current frame of that action
    std::string m_sprName;              // +0x34 name of the .spr (the pictures)
    std::string m_resName;              // +0x44 name of the .act (the animation)
    int         m_state;                // +0x54
    int         m_tick;                 // +0x58 ticks spent in the state
    int         m_blocked;              // +0x5C set when Move hits something
};

#endif // ARC_ACTOR2D_H
