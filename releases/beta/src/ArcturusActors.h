// ArcturusActors.h - the field actor classes that the map loader and the
// context create (1999 trial): the 3D model actor, villagers, field enemies,
// particle makers, sound sources, the player and the party members, and the
// trigger zone. The later game's versions are src/ArcExe/Villager.h, FieldEnemy.h,
// ParticleMaker.h, SoundSource.h, Arcturus3dActor.h, TriggerZone.h and
// Player.h; the trial's are smaller and have no if stacks, so they hide
// nothing and the names here are the trial's own.
//
// Only members that code written so far uses are named; gaps are padding
// or offset-named fields. The classes' own code (fieldactors, villagers,
// arcturus3dactor, player modules) is not written yet. Sizes and vtables
// are in Classes.h.

#ifndef TRIAL_ARCTURUSACTORS_H
#define TRIAL_ARCTURUSACTORS_H

#include <list>
#include "Actor2d.h"

struct CTexture;                        // build fix: RC.h defines it as a struct
class CRes;                            // build fix: used by CSoundSource::m_wave

// 0x174 bytes, script name "arcturus3dactor". A model on the map that the
// script can click, animate and open or close. States (m_state): 3 waits for
// the script, 5 and 7 stand, 6 plays the animation once forwards and then
// stands (7), 8 plays a part of it backwards to m_animFrom (then 7), 9 loops
// it, 10 plays it forwards up to m_animTo (then 5).
class CArcturus3dActor : public C3dActor
{
    DECLARE_FACTORY_NAMED(CArcturus3dActor)
public:
    CArcturus3dActor() {}               // 00436530 (trial 00435B30) (the C3dActor constructor and the vtable)
    // trial 00434010 (folded with CArcturusActor::GetScene): CArcturus3dActor::Message
    // calls it with ecx = this before RunScript.
    C3dFrame* GetScene();
    // slot 3, trial 00435C90: start standing at the start of the animation.
    virtual void Reset();
    // slot 4, trial 00436620: StateStep(m_state).
    virtual bool Update();
    // slot 5, trial 00436210: 0 clicked (run ::Action), 7 play the animation (a is
    // the part, 0 for all of it) forwards, 8 backwards, 9 and 10 loop it or
    // play it once, 0xB run ::Init, 0xC wait for the script (a is the line
    // it goes on at), 0xD go on at that line.
    virtual void Message(CActor* sender, int msg, int a, int b, int c);
    // slot 6, trial 00435CB0: C3dActor::Draw with a pick box for a model that has
    // an ::Action line.
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, trial 004364B0: advance the animation by the state.
    virtual int  StateStep(int state);

    int      m_initLine;                // +0x150 line of ::Init, -1 for none
    int      m_actionLine;              // +0x154 line of ::Action
    int      m_msgLine;                 // +0x158 line of ::Msg
    int      m_animFrame;               // +0x15C animation position
    int      m_animFrom;                // +0x160 first position of the part that is played
    int      m_animTo;                  // +0x164 last position of the part that is played
    int      m_state;                   // +0x168 (7 after Reset)
    int      m_tick;                    // +0x16C
    int      m_resumeLine;              // +0x170 where message 0xD goes on
    // Beta: 0x24C bytes (C3dActor 0x21C + 0x30; the trial's own part was 0x24).
    // 0xC unknown bytes (layout guess).
    char     m_betaPad[0xC];
};

// 0xCC bytes. Script names "villager" (also the default), "cow", "dove". A
// person (or animal) that stands, wanders inside a leash box around its
// home, walks where the script says and runs its ::Talk label when spoken
// to. States (m_state): 0 stands (or, with a ::Walk label, runs it), 1 wanders,
// 3 waits for the script, 4 waits m_waitTicks, 9 (set by Reset in mode 4) does
// nothing, 0xB walks to (m_goalX, m_goalZ).
class CVillager : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CVillager)
public:
    CVillager();                        // trial 0046CB30
    virtual ~CVillager();               // 00473060 (trial 0046CB60) (deleting 00472F90 (trial 0046CAF0))
    // slot 3, 004736D0 (trial 0046D160): stand on the ground facing the camera.
    virtual void Reset();
    // slot 4, 00473760 (trial 0046D200): fall or follow the ground and walk while moving.
    virtual bool Update();
    // slot 5, trial 0046CDD0: 0 spoken to, 4 walk to (a, b) then run line c, 0xB
    // run ::Init, 0xC wait for the script (line a), 0xD go on at that line,
    // 0xE the talk or walk is over, 0xF walk speed a, 0x10 animation speed
    // a, 0x11 wait a ticks then run line b, 0x12 walk to the last goal.
    virtual void Message(CActor* sender, int msg, int a, int b, int c);
    // slot 6, trial 0046D5F0
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, trial 0046CB70
    virtual int  StateStep(int state);
    // slot 8, trial 0046D410: the action (which way it faces; a stand or a walk)
    // and the frame (m_tick / m_animTicks, looping).
    virtual void Animate();

    void FollowGround();                // trial 0046D370 (the height map only, not the models)
    void Step();                        // 004737B0 (trial 0046D250) move by m_vel, stay in the leash box

    int      m_mode;                    // +0x80 from the map record: 0 and 2 face the camera
                                        //       in four ways (2 wanders), 1 and 3 in eight, 4 a
                                        //       fixed picture drawn mirrored
    // (m_animTicks is CArcturusActor's in the Beta: +0x60)
    float    m_leashX;                  // +0x88 leash box width
    float    m_x8C;                     // +0x8C
    float    m_leashZ;                  // +0x90 leash box depth
    float    m_x94;                     // +0x94
    int      m_talkLine;                // +0x98 line of ::Talk, -1 none
    int      m_walkLine;                // +0x9C line of ::Walk, -1 none
    int      m_msgLine;                 // +0xA0 line of ::Msg
    int      m_nextLine;                // +0xA4 the script line to go on at when the walk or wait ends
    int      m_pauseLine;               // +0xA8 where message 0xD goes on
    float    m_goalX;                   // +0xAC where state 0xB walks to
    float    m_goalZ;                   // +0xB0
    float    m_homeX;                   // +0xB4 home point of the leash
    float    m_homeZ;                   // +0xB8
    int      m_waitTicks;               // +0xBC how long state 4 waits
    int      m_talking;                 // +0xC0 spoken to and not yet released (message 0xE)
    int      m_scriptWalk;              // +0xC4 set by message 0x12; the next 0xE is then ignored
    int      m_walkResume;              // +0xC8 line of the ::Walk script to go on at
};

// 0xCC bytes. Script name "cow": a villager that does not turn to face who
// speaks to it, and that casts no shadow.
class CCow : public CVillager
{
    DECLARE_FACTORY_NAMED(CCow)
public:
    CCow();                             // 00473DD0 (trial 0046E2F0)
    virtual ~CCow();                    // 00473DF0 (trial 0046E310) (deleting 00473D90 (trial 0046E2B0))
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, trial 0046E320
    virtual void Draw(CRC* rc, const CMatrix* view);                        // slot 6, trial 0046E480
};

// 0xD0 bytes. Script name "dove": sits until the leader comes within 20,
// then flaps away in a circle that climbs, and is gone after 500 ticks.
class CDove : public CVillager
{
    DECLARE_FACTORY_NAMED(CDove)
public:
    // slot 9, 00459230 (Beta): no pick rectangle (the linker kept one copy of the empty bodies).
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag) {}
    CDove();                            // trial 0046EF20
    virtual ~CDove();                   // trial 0046EF40 (deleting trial 0046EEE0)
    virtual bool Update();                                                  // slot 4, 00473E00 (trial 0046EF50)
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, trial 0046EF70
    virtual void Draw(CRC* rc, const CMatrix* view);                        // slot 6, trial 0046F180
    virtual int  StateStep(int state);                                      // slot 7, trial 0046F070
    virtual void Animate();                                                 // slot 8, trial 0046EFA0

    // (Beta: no own member; the trial's m_climb is CArcturusActor::m_x64 (+0x68) in
    //  CDove::StateStep 00473EA0, and the object is 0xDC bytes like CVillager)
};

// 0xA0 bytes. A monster that walks on the field and starts the battle.
// States (m_state): 0 stands (and turns now and then), 1 walks, 2 walks home
// once it has strayed more than 150 from where it was placed. Close to the
// leader it turns to face and chases; when the leader is nearer than 10 the
// frame gets message 0 with m_battleLine and the monster is gone (Update
// returns false).
class CFieldEnemy : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CFieldEnemy)
public:
    // slot 9, 00459230 (Beta): no pick rectangle (the linker kept one copy of the empty bodies).
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag) {}
    CFieldEnemy();                      // 00437440 (trial 00436880) (dtor 00437460 (trial 004368A0))
    // slot 4, 00437620 (trial 00436A60): fall, animate, move, StateStep, then the contact test.
    virtual bool Update();
    // slot 6, trial 00436C90: the field actors' sprite routine (copy FIELD_DRAW_ENEMY)
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, trial 004368B0
    virtual int  StateStep(int state);
    // slot 8, trial 00436AC0: the action is 3 (standing) or 7 (walking) minus the
    // way it faces the camera in quarters; the frame follows the tick.
    virtual void Animate();
    // trial 00436B80: move by the speed, only on level ground; a block stops it.
    void Move();

    float    m_originX;                 // +0x80 the record's position (x)
    float    m_originZ;                 // +0x84 (z)
    int      m_box[4];                  // +0x88 the record's four numbers as integers
    int      m_enterLine;               // +0x98 line of ::Enter
    int      m_battleLine;              // +0x9C line of ::Battle
};

// 0xA0 bytes, script name "particleeffect". One spark of water, smoke or
// mist: a textured square that is queued rotated (CQueuedRotQuad) and has no
// action or sprite of its own. The particle makers make them and the
// context's effect list owns them; Update returns false when one is over.
class CParticleEffect : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CParticleEffect)
public:
    CParticleEffect();                  // trial 00437800
    virtual ~CParticleEffect();         // trial 00437880 (deleting 00437910 (trial 004377C0))
    // slot 4, trial 00437890: by kind. 0 a drop that falls (100 ticks), 1 smoke that
    // drifts, turns and fades in and out (100), 2 a ripple that grows and
    // fades (50), 3 a turning square that grows and shrinks (90).
    virtual bool Update();
    // slot 6, trial 00437A60: queue the square at m_pos, m_halfWidth and m_halfHeight
    // big, turned by m_angle degrees.
    virtual void Draw(CRC* rc, const CMatrix* view);

    int      m_unk80;                   // +0x80 not used by the particle code
    int      m_kind;                    // +0x84 (not set by the constructor)
    int      m_halfWidth;               // +0x88 (32)
    int      m_halfHeight;              // +0x8C (32)
    int      m_angle;                   // +0x90 degrees
    DWORD    m_color;                   // +0x94 (white)
    CTexture* m_texture;                // +0x98 from the texture manager
    int      m_pad9C;                   // +0x9C
};

// 0x84 bytes, script name "particle". A particle maker placed on the map:
// type 0 makes a splash (nine drops and a ripple every 67 ticks), type 1 smoke
// (one puff every 30). Update is the maker's own, the others are empty or the
// actor's.
class CParticleMaker : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CParticleMaker)
public:
    CParticleMaker();                   // trial 00437F50: vtable, then +0x40 = 0
    virtual ~CParticleMaker();          // trial 00437F70 (deleting trial 00437F10)
    virtual bool Update();              // slot 4, trial 00437F80
    virtual void Message(CActor* sender, int msg, int a, int b, int c) {}   // slot 5, trial 00448C40
    virtual void Draw(CRC* rc, const CMatrix* view) {}                      // slot 6, trial 00465830
    int      m_type;                    // +0x80 emitter type, from the record
};

// 0x88 bytes, script name "sound". A sound source placed on the map. It does
// nothing in the field (its owner plays the wave); only the actor's own
// message handling remains.
class CSoundSource : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CSoundSource)
public:
    CSoundSource();                     // 00437950 (trial 00438500)
    virtual ~CSoundSource();            // 004379A0 (trial 00438520) (deleting trial 004384C0)
    virtual bool Update() { return true; }                                  // slot 4, trial 00448C30
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, trial 00438530
    virtual void Draw(CRC* rc, const CMatrix* view) {}                      // slot 6, trial 00465830
    CRes*    m_wave;                    // +0x80 (Beta +0x94) the sound resource of the record's file
    float    m_volume;                  // +0x84 (Beta +0x98): the minimum distance for CWave::Play3d
    int      m_x9C;                     // Beta +0x9C (0xA4 bytes; trial 0x88): unknown
    int      m_xA0;                     // Beta +0xA0
};

// 0x8C bytes, script name "effectspr". The emotion bubble above a cutscene
// actor's head (system/emotion.spr and .act): action m_emotion, drawn
// mirrored, frame tick / 5 up to 7, gone after 100 ticks.
class CEffectSpr : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CEffectSpr)
public:
    // slot 9, 00459230 (Beta): no pick rectangle (the linker kept one copy of the empty bodies).
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag) {}
    CEffectSpr();                       // trial 004387A0
    virtual ~CEffectSpr();              // trial 004387C0 (deleting trial 00438760)
    virtual bool Update();              // slot 4, trial 004387D0
    virtual void Draw(CRC* rc, const CMatrix* view);    // slot 6, trial 00438840
    int      m_emotion;                 // +0x80 the action
    int      m_kind;                    // +0x84 0 follows the owner
    CArcturusActor* m_owner;            // +0x88
};

// 0x3C bytes. Where the party leader was on one tick that it was moving or
// in the air; the followers play these back (the oldest first) so that they
// walk the leader's path.
struct CTrail
{
    CVector pos;                        // +0x00
    CVector rot;                        // +0x0C
    CVector vel;                        // +0x18
    int     tick;                       // +0x24 m_tick
    int     state;                      // +0x28 m_state
    float   targetFacing;               // +0x2C
    float   facing;                     // +0x30
    float   groundY;                    // +0x34
    int     inAir;                      // +0x38
};

enum { FIELD_DRAW_ACTOR, FIELD_DRAW_PLAYER, FIELD_DRAW_PARTY,
       FIELD_DRAW_VILLAGER, FIELD_DRAW_COW, FIELD_DRAW_DOVE, FIELD_DRAW_SPRITE, FIELD_DRAW_MACRO,
       FIELD_DRAW_ENEMY };

// 434F40, 45F3C0, 460580 and 436C90 (the field monster, FIELD_DRAW_ENEMY: it
// takes the foot's depth for both ends of every layer, never picks and always
// casts a shadow) are copies of one routine: queue the
// layers of the actor's current frame, a pick rectangle for each and the
// shadow. `style` gives their differences: a field actor picks as kind 2 and
// draws every layer at the foot's depth; the two party classes pick as
// kind 1 and give the second layer the depth of the point above the head;
// only the leader publishes where it is on the screen (g_playerScreenX/Y).
// The villagers (46D5F0, 46E480, 46F180) are field actors that draw mirrored
// in mode 4; the villager casts a shadow only while m_flag74 is set, the
// cow never does and the dove neither casts one nor can be picked. The effect
// sprite (438840) is drawn mirrored, takes the foot's depth for both ends of
// every layer, and has neither a shadow nor a pick. The cut scene actor
// (455DC0) draws mirrored unless it stands or walks (and is not in mode 4), casts
// a shadow while m_flag74 is set, and has no pick.
// (Each Draw has its own copy of the routine; there is no shared function.)

// 0xA0 bytes. The party leader ("player"); the focus of the camera.
class CPlayer : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CPlayer)
public:
    // slot 9, 00466D60 (Beta; same bytes as the later game's): a pick rectangle of kind 1,
    // and the leader's screen point when `flag` is 0.
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);
    CPlayer();                          // 00465E30 (trial 0045E5D0)
    virtual ~CPlayer();                 // 00465EC0 (trial 0045E660) (deleting 00465DF0 (trial 0045E590))
    // slot 4, trial 0045E6D0: talk to or examine what is in reach when the action
    // key (or the mouse) asks, follow the ground, animate, move; while
    // moving or in the air, leave a CTrail; then StateStep.
    virtual bool Update();
    // slot 5, 004661C0 (trial 0045E900): 5 face the angle a, 6 face the sender, 0xC the script
    // takes the control, 0xD gives it back, 0x18 face the sender and pass it
    // on to the follower; others as CArcturusActor.
    virtual void Message(CActor* sender, int msg, int a, int b, int c);
    // slot 6, trial 0045F3C0
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, trial 0045ED10: steer from the keys or the mouse (state 0 stands,
    // 1 walks), turn towards it and jump.
    virtual int  StateStep(int state);
    // slot 8, trial 0045F1C0: the action (which of the eight ways it faces) and
    // the frame of a stand, a walk or a jump.
    virtual void Animate();

    void FollowGround();                // 00466450 (trial 0045EB80)

    // Beta order (constructor 00465E30, Message 004661C0): the two facings come first,
    // then the script flag (trial +0x80 / +0x84 / +0x88).
    float    m_targetFacing;            // +0x94 the way it wants to face (degrees)
    float    m_facing;                  // +0x98 the way it faces now
    int      m_scripted;                // +0x9C 1 while the script has the control
    std::list<CTrail*> m_trail;         // +0x8C (allocator, head +0x90, size +0x94); newest first
    CPlayer* m_follower;                // +0x98 the next party member behind
    float    m_inputAngle;              // +0x9C the key or mouse direction, as an angle on the screen
};

// 0xA4 bytes. The other party members ("partyplayer"), each following
// the one before it.
class CPartyPlayer : public CPlayer
{
    DECLARE_FACTORY_NAMED(CPartyPlayer)
public:
    CPartyPlayer();                     // 00467010 (trial 0045FFE0)
    virtual ~CPartyPlayer();            // 00467030 (trial 00460000) (deleting 00466FD0 (trial 0045FFA0))
    // slot 4, trial 00460010: play back the oldest CTrail of the leader once it is 13
    // ticks behind (or at once while it is in the air); stand and face the
    // leader's way otherwise.
    virtual bool Update();
    // slot 6, trial 00460580
    virtual void Draw(CRC* rc, const CMatrix* view);

    CPlayer* m_leader;                  // +0xA0
};

// 0x38 bytes: a rectangle on the ground that runs script labels when the
// party leader walks into or out of it.
class CTriggerZone
{
public:
    CTriggerZone();                     // 0045A550 (trial 00454890)
    ~CTriggerZone();
    // 0045A5B0 (trial 004548F0): called once per field frame with the leader.
    void Test(CActor* leader);
    // 0045A790 (trial 00454AD0): where the script of this name goes on (a "wait", "say", ...
    // in a label that this zone's script ran has to come back to).
    void SetResumeLine(int line) { m_resumeLine = line; }
    // 0045A7A0 (trial 00454AE0): run the script on the frame from m_resumeLine, with the
    // zone's name as the label prefix.
    void Run();

    float       m_x;                    // +0x00 centre
    float       m_y;                    // +0x04
    float       m_z;                    // +0x08
    float       m_halfX;                // +0x0C half size in x
    float       m_halfZ;                // +0x10 half size in z
    int         m_inside;               // +0x14 the leader was inside last frame
    int         m_resumeLine;           // +0x18 set by SetResumeLine
    std::string m_name;                 // +0x1C label prefix in the script
    int         m_enterLine;            // +0x2C ::Enter, or -1
    int         m_leaveLine;            // +0x30 ::Leave, or -1
    int         m_initLine;             // +0x34 ::Init, or -1
};

#endif // TRIAL_ARCTURUSACTORS_H
