// arcturus3dactor.cpp - CArcturus3dActor (00436300 (trial 00435900)-00437210 (trial 00436650)), the clickable,
// animated model on the field ("arcturus3dactor"), and CFieldEnemy
// (00437210 (trial 00436650)-trial 00436C90 + 0x92A), the monster that walks about on the field and
// starts the battle.
//
// The trial's CArcturus3dActor is a good deal smaller than the later game's:
// it has no draw matrix of its own and no zone name; the pick box of a
// clickable model is worked out from the corner projections that Draw
// already has.

#include "Common.h"
#include "ArcturusActors.h"
#include "BattleActors.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ActRes.h"
#include "PickList.h"
#include "Ground.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "RC.h"
#include "Frame3d.h"
#include "window.h"
#include <math.h>
#include <stdlib.h>

#define CLIP_NEAR 1.0f                // 00483394; a literal (see BUILD.md)

// ---------------------------------------------------------------------
// CArcturus3dActor

IMPLEMENT_FACTORY_NAMED(CArcturus3dActor, "arcturus3dactor")

// trial 00435C90
void CArcturus3dActor::Reset()
{
    m_state = 7;
    m_animFrame = 0;
    m_tick = 0;
}

// trial 00436620
bool CArcturus3dActor::Update()
{
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// trial 004364B0: the frames move by the animation speed times 80 a tick.
int CArcturus3dActor::StateStep(int state)
{
    switch (state)
    {
    case 6:
        m_animFrame = (int)((double)m_animFrame + m_animSpeed * 80.0f);
        if (m_animFrame >= m_animLen - 0x50)
        {
            m_state = 7;
            m_animFrame = 0;
            m_tick = 0;
        }
        SetAnimFrame(m_animFrame);
        break;
    case 8:
        m_animFrame = (int)((double)m_animFrame - m_animSpeed * 80.0f);
        if (m_animFrame <= m_animFrom)
        {
            m_animFrame = m_animFrom;
            m_state = 7;
            m_tick = 0;
        }
        SetAnimFrame(m_animFrame);
        break;
    case 9:
        m_animFrame = (int)((double)m_animFrame + m_animSpeed * 80.0f);
        if (m_animFrame >= m_animLen - 1)
            m_animFrame = 0;
        SetAnimFrame(m_animFrame);
        break;
    case 10:
        m_animFrame = (int)((double)m_animFrame + m_animSpeed * 80.0f);
        if (m_animFrame >= m_animTo)
        {
            m_animFrame = m_animTo;
            m_state = 5;
            m_tick = 0;
        }
        SetAnimFrame(m_animFrame);
        break;
    }
    return 1;
}

// trial 00436210
void CArcturus3dActor::Message(CActor* sender, int msg, int a, int b, int c)
{
    // cases in retail's order (a jump-table switch keeps the source order)
    switch (msg)
    {
    case 9:
        m_state = 10;
        m_tick = 0;
        break;
    case 10:
        m_state = 9;
        m_tick = 0;
        break;
    case 0:
        // clicked: run ::Action, unless a message or a choice is up
        if (m_actionLine == -1)
            return;
        if (((CArcturusFrame*)g_scene)->m_msgState != 0)
            return;
        if (((CArcturusFrame*)g_scene)->m_choiceCount != 0)
            return;
        ((CArcturusFrame*)GetScene())->RunScript(m_actionLine, m_name);
        break;
    case 7:
        EmptyVirtual("Open : %d \n", a);    // debug output, stubbed (retail calls the empty trial 00402CC0)
        if (a == 0)
        {
            m_animFrom = 0;
            m_animFrame = 0;
            m_animTo = m_animLen - 0xA0;
        }
        else
        {
            m_animFrom = a * 0x640 - 0x640;
            m_animFrame = m_animFrom;
            m_animTo = a * 0x640 - 0x1E0;
        }
        m_state = 6;
        m_tick = 0;
        break;
    case 8:
        EmptyVirtual("Clse : %d \n", a);    // debug output, stubbed
        if (a == 0)
        {
            m_animFrom = 0;
            m_animTo = m_animLen - 0xA0;
        }
        else
        {
            m_animFrom = a * 0x640 - 0x640;
            m_animTo = a * 0x640 - 0x1E0;
        }
        m_animFrame = m_animTo;
        m_state = 8;
        m_tick = 0;
        break;
    case 0xB:
        if (m_initLine == -1)
            return;
        ((CArcturusFrame*)GetScene())->RunScript(m_initLine, m_name);
        break;
    case 0xC:
        m_state = 3;
        m_resumeLine = a;
        m_tick = 0;
        break;
    case 0xD:
        ((CArcturusFrame*)GetScene())->RunScript(m_resumeLine, m_name);
        break;
    }
}

// trial 00435CB0: the same as C3dActor::Draw (trial 0040FA10), with the pick box in
// between the visibility test and the drawing.
void CArcturus3dActor::Draw(CRC* rc, const CMatrix* view)
{
    CMatrix pivot;
    pivot.SetTranslation(m_pivot.x, m_pivot.y, m_pivot.z);
    CMatrix keyed;
    keyed.Multiply(pivot, m_keyMatrix);
    CMatrix model;
    model.Multiply(keyed, *view);
    CMatrix boxView;
    boxView.Multiply(m_keyMatrix, *view);

    float topScreen[4][3];
    float bottomScreen[4][3];
    for (int i = 0; i < 4; i++)
    {
        CVector a, b;
        a.Transform(m_top[i], boxView);
        b.Transform(m_bottom[i], boxView);
        if (a.z < CLIP_NEAR)
            a.z = CLIP_NEAR;
        if (b.z < CLIP_NEAR)
            b.z = CLIP_NEAR;
        float oowA = 1.0f / a.z;
        topScreen[i][0] = a.x * rc->m_scaleX * oowA + (float)rc->m_projX;
        topScreen[i][1] = a.y * oowA * rc->m_scaleY + (float)rc->m_projY;
        topScreen[i][2] = oowA;
        float oowB = 1.0f / b.z;
        bottomScreen[i][0] = b.x * rc->m_scaleX * oowB + (float)rc->m_projX;
        bottomScreen[i][1] = b.y * oowB * rc->m_scaleY + (float)rc->m_projY;
        bottomScreen[i][2] = oowB;
    }

    bool anyRightOfLeft = false, anyBelowTop = false, anyLeftOfRight = false, anyAboveBottom = false;
    int j;
    for (j = 0; j < 4; j++)
        if (topScreen[j][0] > 0.0f)
            anyRightOfLeft = true;
    for (j = 0; j < 4; j++)
        if (topScreen[j][1] > 0.0f)
            anyBelowTop = true;
    for (j = 0; j < 4; j++)
        if (topScreen[j][0] < (float)rc->m_width)
            anyLeftOfRight = true;
    for (j = 0; j < 4; j++)
        if (bottomScreen[j][1] < (float)rc->m_height)
            anyAboveBottom = true;
    if (!(anyBelowTop && anyRightOfLeft && anyLeftOfRight && anyAboveBottom))
        return;

    // A model with an ::Action line can be clicked: its screen box is the
    // span of the top corners across and from the top of the lower corners
    // to the bottom of the upper ones.
    if (m_actionLine != -1)
    {
        // the windows.h min / max macros, nested (retail evaluates each
        // pair again for the result)
        int l = (int)min(min(topScreen[0][0], topScreen[1][0]), min(topScreen[2][0], topScreen[3][0]));
        int r = (int)max(max(topScreen[0][0], topScreen[1][0]), max(topScreen[2][0], topScreen[3][0]));
        int t = (int)min(min(bottomScreen[0][1], bottomScreen[1][1]), min(bottomScreen[2][1], bottomScreen[3][1]));
        int bt = (int)max(max(topScreen[0][1], topScreen[1][1]), max(topScreen[2][1], topScreen[3][1]));
        g_pickList.AddModel(l, r, t, bt, 3, this);
    }

    bool mirrored = false;

    if (m_scale.x < 0.0f)

        mirrored = true;
    if (m_scale.y < 0.0f)
        mirrored = !mirrored;
    if (m_scale.z < 0.0f)
        mirrored = !mirrored;
    m_root->Draw(rc, model, mirrored ? 1 : 0);
}

// ---------------------------------------------------------------------
// CFieldEnemy

IMPLEMENT_FACTORY_NAMED(CFieldEnemy, "enemy")

CFieldEnemy::CFieldEnemy()                                      // 00437440 (trial 00436880)
{
}

// trial 00436C90: the field actors' sprite routine written out (retail has a copy
// here as in each Draw; see actor_draw.cpp).
void CFieldEnemy::Draw(CRC* rc, const CMatrix* view)
{
    if (m_visible == 0)
        return;
    // The foot and the point 10 above it (retail transforms both, then clamps).
    CVector foot;
    foot.Transform(m_pos, *view);
    CVector head;
    head.Transform(m_pos - CVector(0.0f, 10.0f, 0.0f), *view);
    if (foot.z < 1.0f)
        foot.z = 1.0f;
    if (head.z < 1.0f)
        head.z = 1.0f;
    float rhwFoot = 1.0f / (foot.z - 2.0f);
    float rhwTop = 1.0f / (head.z - 2.0f);
    float screenX = foot.x * rc->m_scaleX * rhwFoot + (float)rc->m_projX;
    float screenY = foot.y * rc->m_scaleY * rhwFoot + (float)rc->m_projY;
    float scale = rhwFoot * rc->m_scaleX * (1.0f / 7.0f);

    if (m_action >= m_act->m_actionCount)
    {
        ErrorBox("Error : CArcturusActor::Render - Illegal action");
        ErrorBox((std::string("name : ") + m_name).c_str());
        ErrorBoxCaption(m_action);
        return;
    }
    CActAction* action = m_act->m_actions[m_action];
    if (m_frame >= action->m_frameCount)
    {
        ErrorBox("Error : CArcturusActor::Render - Illegal motion");
        ErrorBox((std::string("name : ") + m_name).c_str());
        ErrorBoxCaption(m_frame);
        return;
    }
    CActFrame* frame = action->m_frames[m_frame];
    // Looking the cell up reports a position outside the map.
    ((CArcturusContext*)g_scene->Get3dContext())->m_ground->GetCellColour(m_pos.x, m_pos.z);
    for (int i = 0; i < frame->m_layerCount; i++)
    {
        CActLayer* layer = frame->m_layers[i];
        CSprRgbaFrame* picture;
        float left, right, top, bottom;
        left = (float)layer->values[0] * scale;
        picture = m_spr->m_frames[layer->values[2]];
        right = (float)(picture->m_width + layer->values[0]) * scale;
        bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
        top = (float)layer->values[1] * scale + screenY;
        if (!(top < (float)rc->m_height && bottom > 0.0f
              && screenX - right < (float)rc->m_width && screenX - left > 0.0f))
            continue;

        CQueuedSprite sprite;
        sprite.top = top;
        sprite.bottom = bottom;
        sprite.left = screenX - ((layer->values[3] & 1) == 0 ? left : right);
        sprite.right = screenX - ((layer->values[3] & 1) == 0 ? right : left);
        sprite.rhwBottom = rhwFoot;
        sprite.rhwTop = rhwTop;
        sprite.m_secondPass = 0;
        sprite.color = 0xFFFFFFFF;
        sprite.frame = m_spr->m_frames[layer->values[2]];     // looked up again (retail)
        rc->m_sprites.push_back(sprite);
    }

    // The shadow: the first layer of the first frame of shadow.act, on the
    // ground under the actor.
    CVector under(m_pos.x, m_groundY, m_pos.z);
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
        && quad.right < (float)rc->m_width && 0.0f < quad.left)
    {
        quad.rhwBottom = rhw;
        quad.rhwTop = rhw;
        quad.color = 0x80000000;
        quad.frame = shadowPicture;
        rc->m_quadSprites.push_back(quad);
    }
}

// 00437620 (trial 00436A60)
bool CFieldEnemy::Update()                  // 00437620 (Beta)
{
    ProcessFall();
    Animate();
    ProcessAccel();
    StateStep(m_state);

    // the leader is on it: the frame takes the battle's centre from the enemy's origin,
    // starts the battle, and the monster goes
    if (GetWorld()->FlatDistanceToFocus(this) < 10.0f)     // call 00433DB0 (trial 00433DA0)
    {
        ((CArcturusFrame*)g_scene)->m_battleX = m_originX;
        ((CArcturusFrame*)g_scene)->m_battleZ = m_originZ;
        g_scene->Message(this, 0, 0, m_battleLine, 0);
        return false;
    }
    return true;
}

// trial 004368B0: 0 stands, 1 walks, 2 walks home.
int CFieldEnemy::StateStep(int state)
{
    // retail calls 00433DB0 (trial 00433DA0) (GetWorld) once for each
    float distance = GetWorld()->FlatDistanceToFocus(this);
    C2dActor* focus = GetWorld()->GetFocus();

    if (state == 0)
    {
        if (m_tick > 100)
        {
            m_state = 1;
            m_tick = 0;
            m_rot.y = (float)(rand() % 360);
        }
        if (m_tick > 20 && distance < 30.0f)
        {
            m_state = 1;
            m_tick = 0;
            FaceTo(focus->m_pos.x, focus->m_pos.z);
        }
    }
    else if (state == 1)
    {
        Walk(0.7f);
        if (m_tick > 100)
        {
            m_state = 0;
            m_tick = 0;
        }
        if (m_tick > 50 && distance < 30.0f)
        {
            m_state = 1;
            m_tick = 0;
            FaceTo(focus->m_pos.x, focus->m_pos.z);
        }
        // strayed too far from where it was placed: go home
        int dx = (int)(m_pos.x - m_originX);
        int dz = (int)(m_pos.z - m_originZ);
        if (abs(dx) + abs(dz) > 150)
        {
            FaceTo(m_originX, m_originZ);
            m_state = 2;
            m_tick = 0;
            return 1;
        }
    }
    else if (state == 2)
    {
        Walk(1.0f);
        int dz = (int)(m_pos.z - m_originZ);
        int dx = (int)(m_pos.x - m_originX);
        if (abs(dz) + abs(dx) < 30)
        {
            m_state = 0;
            m_tick = 0;
            return 1;
        }
    }
    return 1;
}

// trial 00436AC0
void CFieldEnemy::Animate()
{
    float angle = g_scene->Get3dView()->m_cur.yaw - m_rot.y;
    if (angle < 0.0f)
        angle += 360.0f;
    if (angle >= 360.0f)
        angle -= 360.0f;
    int dir = (int)angle / 90;
    if (dir > 3)
        dir -= 4;
    if (dir < 0)
        dir += 4;

    CActAction* action;
    switch (m_state)        // retail test / je, jle, cmp 2 / jg: cases 0 and 1-2
    {
    case 0:
        m_action = 3 - dir;
        action = m_act->m_actions[m_action];
        m_frame = (m_tick / 4) % action->m_frameCount;
        break;
    case 1:
    case 2:
        m_action = 7 - dir;
        action = m_act->m_actions[m_action];
        m_frame = (m_tick / 4) % action->m_frameCount;
        break;
    }
    m_tick++;
}

// trial 00436B80: like C2dActor::Move (trial 0040D760), but the probe is always one
// below the feet, only a model's box can be pushed out of and a blocked
// cell just stops the step.
void CFieldEnemy::Move()
{
    CVector before = m_pos;
    C3dContext* world = g_scene->Get3dContext();

    m_pos.x += m_vel.x;
    m_pos.z += m_vel.z;

    // probe and start are assigned (retail calls CVector::operator= trial 004124E0)
    CVector probe;
    probe = m_pos;
    probe.y -= 1.0f;
    CVector start;
    start = probe;

    switch (world->TestPoint(probe))    // retail dec / je x3
    {
    case 2:
        world->PushOutOfModel(&probe);
        if (world->TestPoint(probe) == 0)
        {
            m_pos.x = probe.x;
            m_pos.z = probe.z;
            m_pos.y = (probe.y - start.y) + m_pos.y;
            m_vel.x = 0.0f;
            m_vel.z = 0.0f;
            return;
        }
        // fall through: blocked
    case 1:
    case 3:
        m_pos = before;
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
        return;
    default:
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
        return;
    }
}

// trial 00434010 (the linker folded it with CArcturusActor::GetScene)
C3dFrame* CArcturus3dActor::GetScene()
{
    return g_scene;
}
