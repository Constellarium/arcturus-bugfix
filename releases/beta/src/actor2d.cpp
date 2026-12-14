// actor2d.cpp - C2dActor, the base of the actors drawn from an .act/.spr
// pair (0040D070 (trial 0040CE60)-0040D9FF). The later game has the same class
// (src/ArcExe/c2dactor.cpp); the trial's keeps pointers to its two
// resources instead of their names and the drawing is a little shorter.
// The sprite actors of the game (CArcturusActor and below) override
// Update, Animate and Draw, so these versions only run for an actor made
// by a script as "2dActor".
//
// Fall (0040D960 (trial 0040D880)) is byte for byte the later game's and is shared.

#include "Common.h"
#include "Actor2d.h"
#include "ActRes.h"
#include "ResSpr.h"
#include "Frame3d.h"
#include "RC.h"

IMPLEMENT_FACTORY_NAMED(C2dActor, "2dActor")        // registrar initializer 0040D0B0 (trial 0040CEA0), atexit 0040D460 (trial 0040D230)

// g_scene->m_context is read in place: retail has no helper here (none of
// these functions calls 00433DB0 (trial 00433DA0)).

// trial 0040D270
// 0040D480 (trial 0040D250): only the vtable.
C2dActor::C2dActor()
{
    m_spr = 0;                          // Beta: the sprite and action pointers start empty
    m_act = 0;
}

C2dActor::~C2dActor()
{
}

void C2dActor::Reset()
{
    m_pos.Set(0.0f, 0.0f, 0.0f);
    m_rot.Set(0.0f, 0.0f, 0.0f);
    m_vel.Set(0.0f, 0.0f, 0.0f);
    m_action = 0;
    m_frame = 0;
    m_state = 0;
    m_tick = 0;
    m_blocked = 0;
    m_inAir = 1;
}

// trial 0040D2B0: project the feet and the point ten units above them and queue
// every layer of the current frame that is at least partly on the screen.
// A layer is scaled by the feet's distance (7 units of the .act make one
// projection unit) and mirrored when bit 0 of its flags is set. The
// queued record's second-pass flag and colour are never set (the stack
// garbage is what the flush reads); the later game's version has the same
// flaw. The actor classes of the game all override Draw.
void C2dActor::Draw(CRC* rc, const CMatrix* view)
{
    CVector foot;
    foot.Transform(m_pos, *view);
    CVector head;
    head.Transform(m_pos - CVector(0.0f, 10.0f, 0.0f), *view);
    if (foot.z < 1.0f)
        foot.z = 1.0f;
    if (head.z < 1.0f)
        head.z = 1.0f;
    float rhwFoot = 1.0f / (foot.z - 2.0f);
    float rhwHead = 1.0f / (head.z - 2.0f);
    CActFrame* frame = m_act->m_actions[m_action]->m_frames[m_frame];
    float screenX = foot.x * rc->m_scaleX * rhwFoot + (float)rc->m_projX;
    float screenY = foot.y * rc->m_scaleY * rhwFoot + (float)rc->m_projY;
    float scale = rhwFoot * rc->m_scaleX * (1.0f / 7.0f);
    for (int i = 0; i < frame->m_layerCount; i++)
    {
        CActLayer* layer = frame->m_layers[i];
        CSprRgbaFrame* picture = m_spr->m_frames[layer->values[2]];
        float left = (float)layer->values[0] * scale;
        float right = (float)(picture->m_width + layer->values[0]) * scale;
        float top = (float)layer->values[1] * scale + screenY;
        float bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
        if (top < (float)rc->m_height && 0.0f < bottom
            && screenX - right < (float)rc->m_width && 0.0f < screenX - left)
        {
            CQueuedSprite sprite;
            float edgeA = (layer->values[3] & 1) == 0 ? left : right;
            float edgeB = (layer->values[3] & 1) == 0 ? right : left;
            sprite.top = top;
            sprite.left = screenX - edgeA;
            sprite.bottom = bottom;
            sprite.right = screenX - edgeB;
            sprite.rhwBottom = rhwFoot;
            sprite.rhwTop = rhwHead;
            sprite.frame = picture;
            rc->m_sprites.push_back(sprite);
        }
    }
}

// 0040D930 (trial 0040D730)
bool C2dActor::Update()
{
    Fall();
    Animate();
    Move();
    // retail test eax,eax / setne al (`!= 0` gives neg/sbb/neg in VC6)
    if (StateStep(m_state))
        return true;
    return false;
}

// trial 0040D760: horizontal motion with one collision test. The test point is
// a little above the feet (half a unit in the air, one on the ground). A
// step into the ground cancels the move; a point inside a model or a
// blocked cell is pushed out once and tested again.
void C2dActor::Move()
{
    CVector before = m_pos;
    C3dContext* world = g_scene->Get3dContext();

    m_pos.x += m_vel.x;
    m_pos.z += m_vel.z;

    CVector probe = m_pos;
    probe.y -= (m_inAir == 0) ? 1.0f : 0.5f;
    CVector start = probe;

    int hit = world->TestPoint(probe);
    if (hit != 1)
    {
        if (hit == 2)
            world->PushOutOfModel(&probe);
        else if (hit == 3)
            world->SlideOutOfCell(&probe);
        else
            goto done;
        if (world->TestPoint(probe) == 0)
        {
            m_pos.x = probe.x;
            m_pos.y += probe.y - start.y;
            m_pos.z = probe.z;
            goto done;
        }
    }
    m_pos = before;
    m_blocked = 1;
done:
    m_vel.x = 0.0f;
    m_vel.z = 0.0f;
}

// 0040DC40 (trial 0040D980): one of the 8 directions of action 0, by the angle between
// the camera's yaw and the actor's facing. Frame 7 - direction is shown,
// so the base class only ever has the standing poses.
void C2dActor::Animate()
{
    float angle = g_scene->Get3dView()->m_cur.yaw - m_rot.y;
    while (angle < 22.5f)
        angle += 360.0f;
    while (angle > 382.5f)
        angle -= 360.0f;
    int dir = (int)((angle - 22.5f) / 45.0f);
    if (7 < dir)
        dir -= 8;
    if (dir < 0)
        dir += 8;
    m_action = 0;
    m_frame = 7 - dir;
}
