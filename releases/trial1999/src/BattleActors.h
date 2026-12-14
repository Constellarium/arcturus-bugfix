// BattleActors.h - the battle actor classes and the macro actor, declared
// as far as the context needs them (1999 trial). Their code is in the
// battle_* and macro_actor modules (not written yet); sizes and vtables are
// in Classes.h.

#ifndef TRIAL_BATTLEACTORS_H
#define TRIAL_BATTLEACTORS_H

#include "ArcturusActors.h"
#include "GameData.h"

class CBattleEffect;

// 0xD4 bytes, 14 slots (the 10 of CArcturusActor, then four of its own).
// The base of everything that fights and of the effects: a sprite actor
// with a ground-following walk (Fall, Move) and an animation that is stepped
// by AdvanceFrame.
class CBattleActor : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CBattleActor)     // registrar 00441A40, script name "battleactor"
public:
    CBattleActor();                         // 00441CA0
    virtual ~CBattleActor() {}              // 00441D00 (scalar deleting 00441C60)
    // slot 4, 00442950: the gauge falls back to 0 above 100, the marker
    // counts down, then Fall, Animate, Move and StateStep.
    virtual bool Update();
    // slot 5, 00442B20: 0x2718 sets m_x90 to a; 0x272D resets the gauge and
    // goes to state 10000; 0x272E sets m_xD0 to a.
    virtual void Message(CActor* sender, int msg, int a, int b, int c);
    // slot 6, 00441E20: queue the sprite's layers and its shadow.
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, 00442770: the base keeps the actor
    virtual int  StateStep(int state) { return 1; }
    // slot 8, 00442810: step the animation, then the action that faces the camera
    virtual void Animate();
    // slot 9, 00442B90: make a CBattleEffect of table entry `def` and kind `kind` at
    // this actor's position moved by (dx, dy - 10, dz), with the screen offset
    // (offX, offY); `flag` goes to its +0x94 (the effect then glows). It
    // joins the world's battle list and keeps this actor as its owner.
    virtual CActor* SpawnEffect(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag);
    // slot 10, 00442780: what TickBattle does for each actor while a menu is open: the
    // marker counts down and the action follows the camera.
    virtual void TickMenu();
    // slot 11, 00442750: go to a state.
    virtual void ChangeState(int state);
    // slot 12, 00441D10: follow the ground, or fall and jump.
    virtual void Fall();
    // slot 13, 004429B0: move by the velocity, stopped by blocked cells and models.
    virtual void Move();

    // 00442890: start an animation: action, ticks per frame, what happens at its end
    // (0 stop at the last frame and finish, 1 loop).
    void SetAnim(int action, int delay, int endRule);
    // 004428D0: count a tick and step the frame when its delay is over.
    void AdvanceFrame();
    // 00442B70: ask the frame (Message code 4) to show the notice `text`.
    void ShowNotice(const char* text);
    // 00442CC0: show a damage number (digits of `value`, none from 1000) over the actor:
    // kind 0 green, 1 red, 2 white digits of the other set.
    int  ShowNumber(int value, int kind, float dx, float dy, float dz);
    // 00443050: show the battle word (battletext.act action `id`) that jumps
    // off the actor.
    class CBattleMsg* ShowWord(int id, float dx, float dy, float dz);

    float   m_gauge;                    // +0x80 the time gauge, 0 to 100 (the bar at the top of the battle screen)
    int     m_savedState;               // +0x84 the state a hurt actor goes back to (enemies)
    int     m_savedTick;                // +0x88 and its tick
    int     m_index;                    // +0x8C place in the battle (enemy or party number)
    int     m_x90;                      // +0x90 set by message 0x2718
    int     m_x94;                      // +0x94 an effect that SpawnEffect was given a flag for glows (Init sets its colour dim)
    CVector m_home;                     // +0x98 where an enemy stood when it set out to attack (x, 0, z)
    int     m_marker;                   // +0xA4 the frame sets 10 here on the actor that is aimed at; the sprite
                                        //       is drawn a second time (the aim glow) while it is above 0
    float   m_flip;                     // +0xA8 changes sign at every bump of Move
    float   m_scaleX;                   // +0xAC sprite scale across, 1.0
    float   m_scaleY;                   // +0xB0 sprite scale down, 1.0
    DWORD   m_color;                    // +0xB4 sprite colour (ARGB), 0xFFFFFFFF
    int     m_animBase;                 // +0xB8 the first of the four facing actions (set by SetAnim)
    int     m_frameTick;                // +0xBC ticks on the current frame
    int     m_frameDelay;               // +0xC0 ticks a frame lasts
    int     m_endRule;                  // +0xC4 0 stop at the last frame, 1 loop
    int     m_animDone;                 // +0xC8 the animation has ended
    int     m_wallHits;                 // +0xCC bumps of Move in a row
    int     m_xD0;                      // +0xD0 set by message 0x272E
};

// 0xD8 bytes. A word or a number that floats over an actor for 100 ticks
// (registrar 00443250, script name "battlemsg").
class CBattleMsg : public CBattleActor
{
    DECLARE_FACTORY_NAMED(CBattleMsg)
public:
    CBattleMsg();                       // 00443480
    // slot 4, 004434B0: follow the owner's head, rise with a slowing speed
    // while action is 0, and end after 100 ticks.
    virtual bool Update();
    CBattleActor* m_owner;              // +0xD4 the actor it floats over, or 0
};

// 0xD8 bytes (registrar 004434F0..., script name "battlenumber"). The
// digits of a damage number. Nothing of its own (the vtable is
// CBattleMsg's with its own destructor).
class CBattleNumber : public CBattleMsg
{
    DECLARE_FACTORY_NAMED(CBattleNumber)
public:
    CBattleNumber();               // 00443740, out of line: the factory's Create calls it
};

// 0x124 bytes. One of the 34 effects of the table at 0048F4B0 (a few spark,
// hit or magic sprites): `def` is its table entry, `kind` the way it moves.
// The motion for each kind is in Update (00444320, a switch of 58 cases).
class CBattleEffect : public CBattleActor
{
    DECLARE_FACTORY_NAMED(CBattleEffect)    // registrar 004437B0, script name "battleeffect"
public:
    CBattleEffect();                    // 00443A10
    virtual bool Update();              // slot 4, 00444320
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, 004473D0
    virtual void Draw(CRC* rc, const CMatrix* view);                        // slot 6, 00447650
    virtual void TickMenu();            // slot 10, 00444200: the screen offset of a hit star follows its angle
    // slot 14, 00443A80: set up for table entry `def` and kind `kind` (the four
    // other arguments are 0 and not read).
    virtual void Init(int def, int kind, int u0, int u1, int u2, int u3);
    // slot 15, 004475A0: stay on the ground, or jump with `gravity` and land.
    virtual void Bounce(float gravity);
    // slot 16, 00447520: move by the velocity and take `drag` off each axis.
    virtual void Drift(float drag);

    // 004474B0: like AdvanceFrame, with the frame count from the table.
    void AdvanceEffectFrame();

    int         m_kind;                 // +0xD4 the way it moves (0..0x39)
    int         m_def;                  // +0xD8 entry of the effect table
    int         m_frames;               // +0xDC frames of the entry
    int         m_halfW;                // +0xE0 half width, in pixels at scale 1 (the table's; the star flips it)
    int         m_halfH;                // +0xE4 half height
    int         m_xE8;                  // +0xE8 message 0x2719
    int         m_xEC;                  // +0xEC message 0x2719
    int         m_offX;                 // +0xF0 screen offset from the owner's picture
    int         m_offY;                 // +0xF4
    int         m_onScreen;             // +0xF8 message 0x271A: drawn at the owner's screen place + the offset
    int         m_angle;                // +0xFC degrees (message 0x271B)
    int         m_x100;                 // +0x100 second angle or speed (message 0x271C)
    int         m_x104;                 // +0x104 extra radius
    int         m_radius;               // +0x108 base radius of the orbit
    int         m_rot;                  // +0x10C the quad's turn in degrees
    float       m_x110;                 // +0x110 a second vertical speed (-2, -3 and so on)
    CVector     m_anchor;               // +0x114 where the orbit is centred (message 0x271E)
    CActor*     m_owner;                // +0x120 the actor that made it
};

// 0xE4 bytes. An enemy: the script name is the monster's name in the table.
// The states it knows (the numbers are the message codes of the battle):
//   10000 stands, 0x2712 walks up to its target, 0x2713 attacks,
//   0x2717 walks back, 0x2718 hurt, 0x271B dies (fades, bursts), 0x2734 gone,
//   0x271D has a full gauge and picks its next move, 0x2736 stunned (wanders).
class CBattleEnemy : public CBattleActor
{
    DECLARE_FACTORY_NAMED(CBattleEnemy)
public:
    CBattleEnemy();                     // 00447E70
    virtual bool Update();              // slot 4, 004484B0
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, 00448580
    virtual void Draw(CRC* rc, const CMatrix* view);                        // slot 6, 004487F0
    virtual int  StateStep(int state);  // slot 7, 00447FA0
    virtual void ChangeState(int state);                                    // slot 11, 00447EA0
    // slot 14, 00447E20: empty (the battle screen calls it for each foe when it draws the time bar)
    virtual void DrawIcon(CRC* rc, int x, int y, int flag) {}

    // The party member it is after (the base's +0x7C holds it for a fighter).
    CArcturusActor* Target() const { return (CArcturusActor*)m_baseAction; }

    CEnemySlot* m_slot;                 // +0xD4 this enemy's entry in the enemy table (00572FBC...)
    int         m_reach;                // +0xD8 how close it has to come to hit (15)
    float       m_wanderX;              // +0xDC where a stunned enemy shuffles to, from its place
    float       m_wanderZ;              // +0xE0
};

// 0x174 bytes (script name "battle3dactor"): a model actor that does nothing in the battle.
class CBattle3dActor : public CArcturus3dActor
{
    DECLARE_FACTORY_NAMED(CBattle3dActor)
public:
    CBattle3dActor();              // 00448C00, out of line: the factory's Create calls it
    virtual bool Update() { return true; }                                  // slot 4, 00448C30
    virtual void Message(CActor* sender, int msg, int a, int b, int c) {}   // slot 5, 00448C40
};

// 0xEC bytes (script name "battleflyingenemy"). Hovers `m_hover` above the
// ground, and falls when hit.
class CBattleFlyingEnemy : public CBattleEnemy
{
    DECLARE_FACTORY_NAMED(CBattleFlyingEnemy)
public:
    CBattleFlyingEnemy();               // 00448E90
    virtual bool Update();              // slot 4, 00448ED0
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, 004490F0
    virtual void Fall();                // slot 12, 00448FA0: hover, or tumble after a hit
    int         m_hitTimer;             // +0xE4 ticks left of the tumble after a hit (50), 1 when stunned
    float       m_hover;                // +0xE8 how far above the ground it floats (15)
};

// 0xE4 bytes (script name "멧돼지", wild boar). It charges.
class CBattleWildBoar : public CBattleEnemy
{
    DECLARE_FACTORY_NAMED(CBattleWildBoar)
public:
    CBattleWildBoar();                  // 004494A0
    virtual int  StateStep(int state);  // slot 7, 00449610
    virtual void ChangeState(int state);                                    // slot 11, 004494D0
    virtual void DrawIcon(CRC* rc, int x, int y, int flag);                 // slot 14, 004498D0
};

// 0xE4 bytes (script name "고슴도치", hedgehog). It rolls at its target.
class CBattleHedgehog : public CBattleEnemy
{
    DECLARE_FACTORY_NAMED(CBattleHedgehog)
public:
    CBattleHedgehog();                  // 00449C00
    virtual int  StateStep(int state);  // slot 7, 00449D40
    virtual void ChangeState(int state);                                    // slot 11, 00449C30
    virtual void DrawIcon(CRC* rc, int x, int y, int flag);                 // slot 14, 00449F10
};

// 0xEC bytes (script name "잠자리", dragonfly). A flying enemy with a reach of 20.
class CBattleDragonFly : public CBattleFlyingEnemy
{
    DECLARE_FACTORY_NAMED(CBattleDragonFly)
public:
    CBattleDragonFly();                 // 0044A240
    virtual int  StateStep(int state);  // slot 7, 0044A320
    virtual void ChangeState(int state);                                    // slot 11, 0044A270
    virtual void DrawIcon(CRC* rc, int x, int y, int flag);                 // slot 14, 0044A3C0
};

// 0xF8 bytes. A party member in the battle (CBattleSiz, CBattleMaria,
// CBattleElluard). The party member walks up to the foe it was sent against
// (message 10000), hits it, and walks back. States, besides the enemies' (see
// battle_enemy.cpp): 0x2721 runs to a place (message 0x2720), 0x2723-0x2728
// the fall, bounces and getting up after a hard hit, 0x272E waits to counter
// (the foe's hit is answered by 0x272F), and the three characters' own
// moves.
class CBattlePlayer : public CBattleActor
{
    DECLARE_FACTORY_NAMED(CBattlePlayer)
public:
    CBattlePlayer();                    // 00450AE0
    virtual bool Update();              // slot 4, 00450B30
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, 00451570
    virtual void Draw(CRC* rc, const CMatrix* view);                        // slot 6, 004513F0
    virtual int  StateStep(int state);  // slot 7, 00450EB0
    virtual void ChangeState(int state);                                    // slot 11, 00450C90

    CArcturusActor* Target() const { return (CArcturusActor*)m_baseAction; }

    int         m_charIndex;            // +0xD4 the character's number (g_gameData.m_partyOrder entry)
    int         m_flashHp;              // +0xD8 the hit point bar blinks
    int         m_flashBp;              // +0xDC the skill point bar blinks
    int         m_xE0;                  // +0xE0 the choice made (the second argument of the casting messages; 0 from the constructor)
    int         m_xE4;                  // +0xE4 1 while it is out to hit a foe (message 10000 clears it)
    int         m_xE8;                  // +0xE8 how it hits: 1 or 2 (2 is shown on the time bar); the word for
                                        //       a landed hit is 5 or 8
    int         m_reach;                // +0xEC how close it has to come to hit (20)
    int         m_auto;                 // +0xF0 1 when the computer plays this member
    CCharacter* m_char;                 // +0xF4 the character's record
};

// The same pick rectangle in both CBattleEnemy::Draw (004487F0) and
// CBattlePlayer::Draw (004513F0): the actor's first layer on the screen, kind 5.
void AddBattlePick(CBattleActor* actor, CRC* rc, const CMatrix* view);

// 0xF8 bytes, script name "battlesiz".
class CBattleSiz : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleSiz)
public:
    CBattleSiz();            // 00451BB0, out of line: the factory functions call it
    virtual bool Update();              // slot 4, 004522E0
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, 00452B10
    virtual int  StateStep(int state);  // slot 7, 00452360
    virtual void ChangeState(int state);                                    // slot 11, 00451BE0
};

// 0xF8 bytes, script name "battlemaria".
class CBattleMaria : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleMaria)
public:
    CBattleMaria();          // 00452EA0, out of line: the factory functions call it
    virtual bool Update();              // slot 4, 004534D0
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, 00453A10
    virtual int  StateStep(int state);  // slot 7, 00453550
    virtual void ChangeState(int state);                                    // slot 11, 00452ED0
};

// 0xF8 bytes, script name "battleelluard".
class CBattleElluard : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleElluard)
public:
    CBattleElluard();        // 00453CB0, out of line: the factory functions call it
    virtual bool Update();              // slot 4, 00453E80
    virtual void Message(CActor* sender, int msg, int a, int b, int c);     // slot 5, 004541A0
    virtual int  StateStep(int state);  // slot 7, 00453F00
    virtual void ChangeState(int state);                                    // slot 11, 00453CE0
};

// 0xB0 bytes, script name "macroactor". A cutscene actor: stands in for a map
// actor while a macro runs (it is made from the macro's channel, with the map
// actor's sprite) and, when the macro ends, hands its end pose back to it.
// Its states: 0 stands, 1 walks to (m_goalX, m_goalZ), 2 plays an action once
// and then holds its last frame (4), 3 plays an action over and over, 5 shows
// one frame. The mode is the map actor's own (0 and 2 face the camera in four
// ways, 1 and 3 in eight, 4 draws one picture mirrored).
class CMacroActor : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CMacroActor)
public:
    CMacroActor();                      // 00455380
    virtual ~CMacroActor();             // 004553D0 (deleting 00455340)
    // slot 4, 004557E0: fall and move, then Animate and StateStep.
    virtual bool Update();
    // slot 5, 00455820: 1 show, 2 hide, 3 put at (a, b) and height c (-1 the ground),
    // 4 walk to (a, b), 5 face the angle a, 6 turn to the sender, 0xF walking speed a,
    // 0x10 ticks per frame a, 0x13 play action a (c == 1 over and over), 0x14 show
    // frame b of action a, 0x15 an emotion bubble a above it, 0x16 a == 1 or 2 start
    // a battle effect preset, 0x17 set the shadow flag.
    virtual void Message(CActor* sender, int msg, int a, int b, int c);
    // slot 6, 00455DC0
    virtual void Draw(CRC* rc, const CMatrix* view);
    // slot 7, 004556D0
    virtual int  StateStep(int state);
    // slot 8, 00455430
    virtual void Animate();
    // slot 9, 00455C90: the same as CBattleActor's, but the effect joins the
    // context's effect list.
    virtual CActor* SpawnEffect(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag);

    std::string m_id;                   // +0x80 name of the map actor it stands in for
    float       m_goalX;                // +0x90 where state 1 walks to
    float       m_goalZ;                // +0x94
    int         m_animTicks;            // +0x98 ticks per frame (5)
    int         m_mode;                 // +0x9C
    int         m_writeBack;            // +0xA0 copy the end pose back to the map actor
    float       m_turnTarget;           // +0xA4 the angle of the last turn's goal
    float       m_turnFacing;           // +0xA8 the facing the actor takes towards it
    int         m_padAC;                // +0xAC
};

// The battle set-up that the frame fills in (Message code 0) and
// CArcturusContext::StartBattle reads: how many enemies, their names and their
// places, the places of the party members, and the items the battle offers.
// 0x148 bytes; it is the member at +0xF8 of CArcturusFrame (destructor
// 0043D8E0, the arrays are built by the frame's constructor).
struct CBattleSetup
{
    int         m_foeCount;             // +0x00
    std::string m_foeName[6];           // +0x04 monster names
    CVector     m_foePos[6];            // +0x64 x and z are used, y is 0
    CVector     m_playerPos[6];         // +0xAC the code fills as many as the set lists
    int         m_itemCount;            // +0xF4
    std::string m_itemName[10];         // +0xF8 item names, "item" lines
};

#endif
