// battle_actor.cpp - the battle's actor classes: CBattleActor (the base:
// a sprite actor that walks on the ground), CBattleMsg and CBattleNumber
// (the words and digits that float over a fighter) and CBattleEffect (the
// sparks, hits and spells). Code 004456A0 (trial 00441A40)-00448270 (trial 00447C00) of the 1999 trial.
//
// The fighters (CBattleEnemy, CBattlePlayer and the classes made from them)
// are in battle_enemy.cpp and battle_player.cpp.

#include "Common.h"
#include "BattleActors.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "ActRes.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "TextureMgr.h"
#include "Frame3d.h"
#include "window.h"
#include <math.h>
#include <stdlib.h>

IMPLEMENT_FACTORY_NAMED(CBattleActor, "battleactor")        // static registrar at 00570530
IMPLEMENT_FACTORY_NAMED(CBattleMsg, "battlemsg")            // 00570458
IMPLEMENT_FACTORY_NAMED(CBattleNumber, "battlenumber")      // 00570380
IMPLEMENT_FACTORY_NAMED(CBattleEffect, "battleeffect")      // 00570608
IMPLEMENT_FACTORY_NAMED(CBattleEffect2, "battleeffect2")    // Beta (placement in this unit a guess)
IMPLEMENT_FACTORY_NAMED(CBattleNature, "battlenature")
IMPLEMENT_FACTORY_NAMED(CBattlePlayerBullet, "battleplayerbullet")
IMPLEMENT_FACTORY_NAMED(CBattleEnemyBullet, "battleenemyBullet")

#define DEG_TO_RAD 0.017453289f           // 00483490; a literal (see BUILD.md)

// The world the battle runs in (the scene's context).
// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DB0 (trial 00433DA0)).

// ---------------------------------------------------------------------
// CBattleActor

// The visible flag and the scales are set right after the gauge (the Beta loads
// 1.0f before the vptr store; parked earlier as "vptr store position").
CBattleActor::CBattleActor()                // 00445900 (trial 00441CA0)
{
    m_gauge = 0.0f;
    m_visible = 1;
    m_scaleX = 1.0f;
    m_scaleY = 1.0f;
    m_x90 = 0;
    m_baseAction = 0;
    m_marker = 0;
    m_xD0 = 0;
    m_wallHits = 0;
    m_xCC = 0x80000000;
    m_color = 0xFFFFFFFF;
}

// trial 00441D10: stand on the ground, or - when the actor is off the ground (a
// jump, or the ground fell away) - fall, and land on the first free point.
// The in-air branch first and an if / else on the ground, as the later
// CBattleObject::Fall (src/ArcExe battle_object.cpp); the Beta's own TestPoint loop kept.
void CBattleActor::Fall(float gravity)  // 00445980 (trial 00441D10)
{
    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
    m_groundY = world->GetGroundHeight(&m_pos);
    if (m_inAir != 0)
    {
        m_pos.y = m_pos.y + m_vel.y;
        m_vel.y = gravity * 0.2f + m_vel.y;
        if (m_vel.y >= 0.0f)
        {
            if (world->TestPoint(m_pos) != 0)
            {
                m_inAir = 0;
                if (world->TestPoint(m_pos) != 0)
                {
                    do
                    {
                        m_pos.y = m_pos.y - 1.0f;
                    } while (world->TestPoint(m_pos) != 0);
                }
            }
        }
    }
    else
    {
        float ground = world->GetGroundHeight(&m_pos);
        if (ground < m_pos.y + 3.0f)
        {
            m_pos.y = ground;
        }
        else
        {
            m_inAir = 1;
            m_vel.y = gravity * 0.2f;
        }
    }
}

// trial 004429B0: move by the velocity. A free point is taken; a point in a model
// or in a blocked cell is pushed out of it if that makes it free; otherwise
// the actor stays where it was and is marked blocked. The velocity is
// used up either way.
void CBattleActor::Move()
{
    CVector old = m_pos;
    CArcturusContext* world = (CArcturusContext*)g_scene->Get3dContext();
    m_pos.x = m_pos.x + m_vel.x;
    m_pos.z = m_pos.z + m_vel.z;
    // p and before are assigned (retail calls CVector::operator= trial 004124E0),
    // old is copied in place
    CVector p;
    p = m_pos;
    if (m_inAir)            // retail: one load, fsub 0.5 / fsub 1.0 in the arms
        p.y = p.y - 0.5f;
    else
        p.y = p.y - 1.0f;
    CVector before;
    before = p;
    // each case settles itself; VC6 merges the repeated "moved" and
    // "blocked" code (retail: case 2 jumps into case 3's moved code)
    switch (world->TestPoint(p))    // retail dec / je, dec / je, dec / jne
    {
    case 1:
        m_pos = old;
        m_blocked = 1;
        break;
    case 2:
        world->PushOutOfModel(&p);
        if (world->TestPoint(p) == 0)
        {
            m_pos.x = p.x;
            m_pos.z = p.z;
            m_pos.y = (p.y - before.y) + m_pos.y;
        }
        else
        {
            m_pos = old;
            m_blocked = 1;
        }
        break;
    case 3:
        world->SlideOutOfCell(&p);
        if (world->TestPoint(p) == 0)
        {
            m_pos.x = p.x;
            m_pos.z = p.z;
            m_pos.y = (p.y - before.y) + m_pos.y;
        }
        else
        {
            m_pos = old;
            m_blocked = 1;
        }
        break;
    default:
        // free
        m_wallHits = 0;
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
        return;
    }
    m_flip = -m_flip;
    m_vel.x = 0.0f;
    m_vel.z = 0.0f;
    m_wallHits++;
}



// 00446620 (trial 004428D0): count a tick. When a frame has been shown for m_frameDelay ticks the next
// one comes; after the last the animation stops (rule 0) or starts again (rule 1).
void CBattleActor::AdvanceFrame()
{
    m_tick++;
    if (m_animDone == 0)
    {
        m_frameTick++;
        if (m_frameTick == m_frameDelay)
        {
            m_frameTick = 0;
            m_frame++;
            int count = m_act->m_actions[m_action]->m_frameCount;
            if (m_frame >= count)    // retail cmp frame,count / jl
            {
                switch (m_endRule)   // retail sub edx,0 / je / dec edx / jne: a switch
                {
                case 0:
                    m_animDone = 1;
                    m_frame = count - 1;
                    break;
                case 1:
                    m_frame = 0;
                    break;
                }
            }
        }
    }
}

// trial 00442780: what TickBattle calls for each actor while a menu is open: the
// aim marker counts down and the action turns with the camera, the frame
// stays.
void CBattleActor::TickMenu()
{
    if (0 < m_marker)
        m_marker--;
    // the facing step is worked out in place (retail has no helper)
    float turn = ((CArcturusView*)g_scene->m_view)->m_cur.yaw - m_rot.y;
    if (turn < 0.0f)
        turn = turn + 360.0f;
    if (turn >= 360.0f)
        turn = turn - 360.0f;
    int step = (int)turn / 90;
    if (step > 3)
        step = step - 4;
    if (step < 0)
        step = step + 4;
    m_action = (m_animBase - step) + 3;
}

// trial 00442810
void CBattleActor::Animate()
{
    // the facing step is worked out in place (retail has no helper)
    float turn = ((CArcturusView*)g_scene->m_view)->m_cur.yaw - m_rot.y;
    if (turn < 0.0f)
        turn = turn + 360.0f;
    if (turn >= 360.0f)
        turn = turn - 360.0f;
    int step = (int)turn / 90;
    if (step > 3)
        step = step - 4;
    if (step < 0)
        step = step + 4;
    AdvanceFrame();
    m_action = (m_animBase - step) + 3;
}

// trial 00442750
void CBattleActor::ChangeState(int state)
{
    m_tick = 0;
    m_state = state;
}

// 004465E0 (trial 00442890)
// The store order of the later CBattleObject::SetAnim (src/ArcExe battle_object.cpp).
void CBattleActor::SetAnim(int action, int delay, int endRule)
{
    m_animBase = action;
    m_action = action;
    m_frame = 0;
    m_frameTick = 0;
    m_frameDelay = delay;
    m_endRule = endRule;
    m_animDone = 0;
}

// 004466A0 (trial 00442950)
bool CBattleActor::Update()
{
    if (m_gauge > 100.0f)
        m_gauge = 0.0f;
    if (0 < m_marker)
        m_marker--;
    Fall(1.0f);
    Animate();
    Move();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// 004468C0 (trial 00442B20)
void CBattleActor::Message(CActor* sender, int msg, int a, int b, int c)
{
    // Beta codes (004468C0: sub 0x2717 / je, sub 0x13 / je, dec / jne): 0x2717,
    // 0x272A, 0x272B. The trial's were 0x2718, 0x272D, 0x272E.
    switch (msg)
    {
    case 0x2717:
        m_x90 = a;
        break;
    case 0x272A:
        m_gauge = 0.0f;
        ChangeState(10000);
        break;
    case 0x272B:
        m_xD0 = a;
        break;
    }
}

// 00446910 (trial 00442B70): the frame shows the notice `text` (Message code 4).
void CBattleActor::ShowNotice(const char* text)
{
    g_scene->Message(this, 4, (int)text, 0, 0);
}

// trial 00442B90
CActor* CBattleActor::SpawnEffect(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    CBattleEffect* effect = new CBattleEffect2;
    effect->m_pos = m_pos;
    effect->m_pos.x = dx + effect->m_pos.x;
    effect->m_pos.y = (dy - 10.0f) + effect->m_pos.y;
    effect->m_pos.z = dz + effect->m_pos.z;
    effect->m_anchor = effect->m_pos;
    effect->m_offX = offX;
    effect->m_offY = offY;
    ((CArcturusContext*)g_scene->Get3dContext())->m_battle.push_back(effect);
    effect->m_owner = this;
    effect->m_baseAction = m_baseAction;    // read before flag (retail)
    effect->m_x94 = flag;
    effect->Init(def, kind, 0, 0, 0, 0);
    return effect;
}

// 00446A90 (Beta): the same with a CBattleNature.
CActor* CBattleActor::SpawnNature(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    CBattleEffect* effect = new CBattleNature;
    effect->m_pos = m_pos;
    effect->m_pos.x = dx + effect->m_pos.x;
    effect->m_pos.y = (dy - 10.0f) + effect->m_pos.y;
    effect->m_pos.z = dz + effect->m_pos.z;
    effect->m_anchor = effect->m_pos;
    effect->m_offX = offX;
    effect->m_offY = offY;
    ((CArcturusContext*)g_scene->Get3dContext())->m_battle.push_back(effect);
    effect->m_owner = this;
    effect->m_baseAction = m_baseAction;    // read before flag (retail)
    effect->m_x94 = flag;
    effect->Init(def, kind, 0, 0, 0, 0);
    return effect;
}

// 00446CA0 (Beta): the same with a CBattlePlayerBullet.
CActor* CBattleActor::SpawnPlayerBullet(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    CBattleEffect* effect = new CBattlePlayerBullet;
    effect->m_pos = m_pos;
    effect->m_pos.x = dx + effect->m_pos.x;
    effect->m_pos.y = (dy - 10.0f) + effect->m_pos.y;
    effect->m_pos.z = dz + effect->m_pos.z;
    effect->m_anchor = effect->m_pos;
    effect->m_offX = offX;
    effect->m_offY = offY;
    ((CArcturusContext*)g_scene->Get3dContext())->m_battle.push_back(effect);
    effect->m_owner = this;
    effect->m_baseAction = m_baseAction;    // read before flag (retail)
    effect->m_x94 = flag;
    effect->Init(def, kind, 0, 0, 0, 0);
    return effect;
}

// 00446EB0 (Beta): the same with a CBattleEnemyBullet.
CActor* CBattleActor::SpawnEnemyBullet(int def, int kind, float dx, float dy, float dz, int offX, int offY, int flag)
{
    CBattleEffect* effect = new CBattleEnemyBullet;
    effect->m_pos = m_pos;
    effect->m_pos.x = dx + effect->m_pos.x;
    effect->m_pos.y = (dy - 10.0f) + effect->m_pos.y;
    effect->m_pos.z = dz + effect->m_pos.z;
    effect->m_anchor = effect->m_pos;
    effect->m_offX = offX;
    effect->m_offY = offY;
    ((CArcturusContext*)g_scene->Get3dContext())->m_battle.push_back(effect);
    effect->m_owner = this;
    effect->m_baseAction = m_baseAction;    // read before flag (retail)
    effect->m_x94 = flag;
    effect->Init(def, kind, 0, 0, 0, 0);
    return effect;
}

// trial 00442CC0
int CBattleActor::ShowNumber(int value, int kind, float dx, float dy, float dz)
{
    DWORD color = 0xFFFFFFFF;
    int digits;
    // retail cmp value,999 / jle, cmp value,100 / jl, cmp value,10 / setge
    if (value > 999)
        digits = 0;
    else if (value >= 100)
        digits = 3;
    else
        digits = (value >= 10) + 1;
    // kind becomes the action of battletext.act (0 the first set, 1 the
    // second); retail rewrites the argument slot itself (mov [esp+0x3C],esi)
    if (kind == 0)
    {
        color = 0xFF00FF00;
    }
    else if (kind == 1)
    {
        color = 0xFFFF0000;
        kind = 0;
    }
    else if (kind == 2)
    {
        kind = 1;
    }
    for (int i = 0; i < digits; i++)
    {
        int digit;                      // retail: cmp digits,1 / jne, then 2, then 3
        if (digits == 1)
            digit = value;
        // the remainders are written out: retail has the multiply-back
        // (lea/shl/sub), VC6 turns a signed % into cdq/idiv
        else if (digits == 2)
        {
            if (i == 0)
                digit = value / 10;
            else
                digit = value - value / 10 * 10;
        }
        else if (digits == 3)
        {
            if (i == 0)
                digit = value / 100;
            else if (i == 1)
                digit = (value - value / 100 * 100) / 10;
            else
            {
                // retail: the rest of 100, then rest + rest / -10 * 10
                // (imul 0x99999999 / lea [ecx+edx*2]), i.e. rest - rest / 10 * 10
                int rest = value - value / 100 * 100;
                digit = rest - rest / 10 * 10;
            }
        }
        CBattleNumber* number = new CBattleNumber;
        number->m_pos = m_pos;
        number->m_vel.y = -1.0f;
        number->m_inAir = 1;
        number->m_pos.x = (float)(i * 3) + number->m_pos.x + dx;
        number->m_pos.y = (dy - 9.0f) + number->m_pos.y;
        number->m_pos.z = dz + number->m_pos.z;
        number->m_spr = g_sprMgr.GetSprite(std::string("system/battletext.spr"));
        number->m_act = g_sprMgr.GetAct(std::string("system/battletext.act"));
        number->m_action = kind;
        number->m_frame = digit;
        number->m_frameTick = 0;
        number->m_color = color;
        number->m_animDone = 1;
        number->m_owner = this;
        ((CArcturusContext*)g_scene->Get3dContext())->m_battle.push_back(number);
    }
    return 0;
}

// trial 00443050
CBattleMsg* CBattleActor::ShowWord(int id, float dx, float dy, float dz)
{
    CBattleMsg* word = new CBattleMsg;
    word->m_pos = m_pos;
    word->m_pos.x = dx + word->m_pos.x;
    word->m_pos.y = (dy - 12.0f) + word->m_pos.y;
    word->m_pos.z = dz + word->m_pos.z;
    // retail stores vel.y and m_inAir after the second rand() call
    word->m_vel.x = (float)(sin((double)(rand() % 360)) * 0.5);
    word->m_vel.z = (float)(cos((double)(rand() % 360)) * -0.5);
    word->m_vel.y = -0.5f;
    word->m_inAir = 1;
    word->m_spr = g_sprMgr.GetSprite(std::string("system/battletext.spr"));
    word->m_act = g_sprMgr.GetAct(std::string("system/battletext.act"));
    word->SetAnim(id, 0, 0);
    ((CArcturusContext*)g_scene->Get3dContext())->m_battle.push_back(word);
    return word;
}

// trial 00441E20: queue the layers of the current frame (the sprite, drawn
// twice while the actor is aimed at) and a shadow on the ground. The
// scale and the colour are the actor's. An action or a frame that the .act
// does not have is reported in a message box.
void CBattleActor::Draw(CRC* rc, const CMatrix* view)
{
    if (m_visible == 0)
        return;

    // The foot and the point 10 above it.
    CVector foot;
    foot.Transform(m_pos, *view);
    CVector top;
    top.Transform(m_pos - CVector(0.0f, 10.0f, 0.0f), *view);
    if (foot.z < 1.0f)
        foot.z = 1.0f;
    if (top.z < 1.0f)
        top.z = 1.0f;
    float rhwFoot = 1.0f / (foot.z - 2.0f);
    float rhwTop = 1.0f / (top.z - 2.0f);
    float screenX = foot.x * rc->m_scaleX * rhwFoot + (float)rc->m_projX;
    float screenY = foot.y * rc->m_scaleY * rhwFoot + (float)rc->m_projY;
    float scale = rhwFoot * rc->m_scaleX * (1.0f / 7.0f);

    if (m_action < m_act->m_actionCount)
    {
        CActAction* action = m_act->m_actions[m_action];
        if (m_frame < action->m_frameCount)
        {
            CActFrame* frame = action->m_frames[m_frame];
            for (int i = 0; i < frame->m_layerCount; i++)
            {
                CActLayer* layer = frame->m_layers[i];
                CSprRgbaFrame* picture = m_spr->m_frames[layer->values[2]];
                float left = (float)layer->values[0] * scale * m_scaleX;
                float right = (float)(picture->m_width + layer->values[0]) * scale * m_scaleX;
                float top2 = m_scaleY * (float)layer->values[1] * scale + screenY;
                float bottom = (float)(picture->m_height + layer->values[1]) * m_scaleY * scale + screenY;
                if (top2 < (float)rc->m_height && 0.0f < bottom
                    && screenX - right < (float)rc->m_width && screenX - left > 0.0f)
                {
                    CQueuedSprite sprite;
                    float edgeA = (layer->values[3] & 1) == 0 ? left : right;
                    float edgeB = (layer->values[3] & 1) == 0 ? right : left;
                    sprite.top = top2;
                    sprite.left = screenX - edgeA;
                    sprite.bottom = bottom;
                    sprite.right = screenX - edgeB;
                    sprite.rhwBottom = rhwFoot;
                    sprite.rhwTop = rhwTop;
                    sprite.m_secondPass = m_marker;
                    sprite.color = m_color;
                    sprite.frame = picture;
                    rc->m_sprites.push_back(sprite);
                }
            }

            // The shadow: the first layer of the first frame of shadow.act, on the
            // ground a little above the point under the actor.
            CVector under(m_pos.x, m_groundY - 0.05f, m_pos.z);
            CVector shadow;
            shadow.Transform(under, *view);
            if (shadow.z < 1.0f)
                shadow.z = 1.0f;
            float rhw = 1.0f / (shadow.z - 2.0f);
            float shadowX = shadow.x * rc->m_scaleX * rhw + (float)rc->m_projX;
            float shadowY = shadow.y * rc->m_scaleY * rhw + (float)rc->m_projY;
            CSprRes* shadowSpr = g_sprMgr.GetSprite(std::string("shadow.spr"));
            CActRes* shadowAct = g_sprMgr.GetAct(std::string("shadow.act"));
            CActLayer* shadowLayer = shadowAct->m_actions[0]->m_frames[0]->m_layers[0];
            int shadowOffX = shadowLayer->values[0];
            int shadowOffY = shadowLayer->values[1];
            CSprRgbaFrame* shadowPicture = shadowSpr->m_frames[0];
            float shadowScale = rhw * rc->m_scaleX * (1.0f / 7.0f);
            CQueuedQuad quad;
            quad.top = (float)shadowOffY * shadowScale + shadowY;
            quad.bottom = (float)(shadowPicture->m_height + shadowOffY) * shadowScale + shadowY;
            quad.right = shadowX - (float)(shadowOffX + shadowPicture->m_width) * shadowScale;
            quad.left = shadowX - (float)shadowOffX * shadowScale;
            if (quad.top < (float)rc->m_height && 0.0f < quad.bottom
                && quad.right < (float)rc->m_width && quad.left > 0.0f)
            {
                quad.rhwBottom = rhw;
                quad.rhwTop = rhw;
                quad.color = 0x80000000;
                quad.frame = shadowPicture;
                rc->m_quadSprites.push_back(quad);
            }
        }
        else
        {
            ErrorBox("Error : CArcturusActor::Render - Illegal motion");
            ErrorBox((std::string("name : ") + m_name).c_str());
            ErrorBoxCaption(m_frame);
        }
    }
    else
    {
        ErrorBox("Error : CArcturusActor::Render - Illegal action");
        ErrorBox((std::string("name : ") + m_name).c_str());
        ErrorBoxCaption(m_action);
    }
}

// ---------------------------------------------------------------------
// CBattleMsg, CBattleNumber

CBattleMsg::CBattleMsg()                    // trial 00443480
{
    m_owner = NULL;
    m_tick = 0;
}

// trial 004434B0: sit 19 above the owner; a word whose action is 0 (a number) also
// rises, slowing by a tenth each tick. Gone after 100 ticks.
bool CBattleMsg::Update()
{
    if (m_owner != NULL)
    {
        m_pos.x = m_owner->m_pos.x;
        m_pos.y = m_owner->m_pos.y - 19.0f;
        m_pos.z = m_owner->m_pos.z;
    }
    if (m_action == 0)
    {
        m_pos.y = m_pos.y + m_vel.y;
        m_vel.y = m_vel.y * (10.0f / 11.0f);
    }
    // over after tick 100 (retail cmp 100 / setle on the incremented tick;
    // the source had `< 100`, one tick short)
    m_tick++;
    if (m_tick > 100)
        return false;
    return true;
}

// 00447860 (trial 00443740) (Create calls it, so it is not inline)
CBattleNumber::CBattleNumber()              // 00447860: the Beta clears these three
{
    m_owner = 0;
    m_tick = 0;
    m_betaPad = 0;
}
