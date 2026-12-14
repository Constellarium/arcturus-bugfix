// c2dactor.cpp - C2dActor, the base of every actor drawn from an .act/.spr sprite set.
//
// The player, the NPCs, the battle actors and the cutscene actors
// all derive from it through CArcturusActor. The base versions here are
// simple: Update falls, turns the sprite towards the camera, moves with
// a single collision test and runs the state; Draw queues every layer of
// the current frame for the depth-written sprite pass. The game's own
// actors override Update, Animate and Draw, so most of this file only
// runs for a script-created "2dActor".
//

#include "Common.h"
#include "Actor2d.h"
#include "ActRes.h"
#include "Sprite.h"
#include "ResMgr.h"
#include "3dContext.h"
#include "RC.h"
#include "3dView.h"
#include "ArcturusFrame.h"

IMPLEMENT_FACTORY_NAMED(C2dActor, "2dActor")

// The members are cleared one by one in the body; the two names are set
// to "" even though the strings start out empty.
C2dActor::C2dActor()
{
    m_inAir = 0;
    m_sprName = "";
    m_resName = "";
    m_state = 0;
    m_tick = 0;
    m_blocked = 0;
    m_action = 0;
    m_frame = 0;
}

C2dActor::~C2dActor()
{
}

void C2dActor::Reset()
{
    CActor::Reset();
    m_pos.Set(0, 0, 0);
    m_rot.Set(0, 0, 0);
    m_vel.Set(0, 0, 0);
    m_action = 0;
    m_frame = 0;
    m_inAir = 1;
    m_state = 0;
    m_tick = 0;
    m_blocked = 0;
}

// Project the feet and a point 10 units above them, then queue every
// layer of the current frame that is at least partly on the screen.
// Each layer is scaled by the feet distance (7 units of the .act are one
// projection unit) and mirrored when bit 0 of its flags is set.
// Bug: the piece's `tinted` and `colour` words are never set, so
// reads whatever the stack held. When `tinted` happens to be
// non-zero the pass uses the stale alpha byte as the alpha-test
// reference. Latent: every actor class in the game overrides Draw. The
// layer's colour, scale, rotation and type (RGBA frames) are ignored too.
//
// The local names are picked so that VC6's name-hash ordering of the
// frame reproduces the original layout; groundPt, frame, i and head are declared after the
// two resource lookups because their constructors run there.
void C2dActor::Draw(CRC* rc, CMatrix* view)
{
    float        headInv;       // 1 / (z - 2) of the head point
    CActRes*     resAct;
    float        sprScale;      // screen pixels per .act unit
    CScreenVertex spt;      // only the first two floats are written; the name only places it in the /Od frame
    CDepthSprite entry;
    CSprRes*     graphics;
    float        feetRecip;     // 1 / (z - 2) of the feet
    float        y0;            // the layer's rectangle, scaled,
    float        y1;            // relative to the feet
    float        l;
    float        right0;
    CActLayer*   layer;

    graphics = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());
    resAct = (CActRes*)GetResMgr()->Get(m_resName.c_str());

    CVector groundPt;           // the feet in camera space
    CActFrame* frame;
    int i;
    CVector head;               // 10 units above the feet

    groundPt.Transform(m_pos, *view);
    head.Transform(m_pos - CVector(0, 10.0f, 0), *view);
    if (groundPt.z < CLIP_NEAR + 2.0f)
        groundPt.z = CLIP_NEAR + 2.0f;
    if (head.z < CLIP_NEAR + 2.0f)
        head.z = CLIP_NEAR + 2.0f;
    feetRecip = 1.0f / (groundPt.z - 2.0f);
    headInv = 1.0f / (head.z - 2.0f);

    spt.sx = groundPt.x * feetRecip * rc->m_projScaleX + rc->m_centerX;
    spt.sy = groundPt.y * feetRecip * rc->m_proj08 + rc->m_centerY;
    sprScale = feetRecip * rc->m_projScaleX / 7.0f;

    frame = resAct->GetFrame(m_action, m_frame);
    for (i = 0; i < frame->m_layerCount; i++)
    {
        layer = frame->m_layers[i];
        l = layer->x * sprScale;
        right0 = (layer->x + graphics->m_frames[layer->index]->m_width) * sprScale;
        y1 = (layer->y + graphics->m_frames[layer->index]->m_height) * sprScale;
        y0 = layer->y * sprScale;
        if (spt.sy + y0 >= rc->m_height || spt.sy + y1 <= 0.0f
         || spt.sx - right0 >= rc->m_width || spt.sx - l <= 0.0f)
            continue;

        entry.top = spt.sy + y0;
        entry.bottom = spt.sy + y1;
        entry.left = spt.sx - ((layer->flags & 1) == 0 ? l : right0);
        entry.right = spt.sx - ((layer->flags & 1) == 0 ? right0 : l);
        entry.rhw = feetRecip;
        entry.rhwHead = headInv;
        entry.rotation = 0;
        entry.frame = graphics->m_frames[layer->index];
        rc->QueueDepthSprite(entry);
    }
}

bool C2dActor::Update()
{
    Fall();
    Animate();
    Move();
    int keep = StateStep(m_state);
    if (keep == 0)
        return false;
    return true;
}

// Gravity. In the air the actor falls 0.25 units per tick faster each
// tick; once it is falling (not rising) and inside something solid it
// lands and is pushed up a unit at a time until it is free. On the
// ground it snaps to the ground height when that is less than 3 units
// below the feet, and otherwise starts to fall.
void C2dActor::Fall()
{
    CVector before = m_pos;     // copied, never used
    C3dContext* c3d = (C3dContext*)g_gameFrame->GetContext();

    if (m_inAir)
    {
        m_pos.y += m_vel.y;
        m_vel.y += 0.25f;
        if (m_vel.y < 0.0f)
        {
            // still rising: nothing to test
        }
        else if (c3d->IsSolid(m_pos))
        {
            m_inAir = 0;
            while (c3d->IsSolid(m_pos))
                m_pos.y -= 1.0f;
        }
    }
    else
    {
        float ground = c3d->GetGroundHeight(&m_pos);
        if (ground < m_pos.y + 3.0f)
            m_pos.y = ground;
        else
        {
            m_inAir = 1;
            m_vel.y = 0.25f;
        }
    }
}

// Horizontal motion with one collision test. The test point is a little
// above the feet (half a unit in the air, one unit on the ground). A
// step that is too high cancels the move; a point inside a model or a
// blocked cell is pushed out once and tested again. The CArcturusActor
// version adds the map bounds and the type-4 cells.
void C2dActor::Move()
{
    CVector before = m_pos;
    C3dContext* c3d = (C3dContext*)g_gameFrame->GetContext();

    m_pos.x += m_vel.x;
    m_pos.z += m_vel.z;

    CVector probe;
    CVector start;
    probe = m_pos;
    if (m_inAir)
        probe.y -= 0.5f;
    else
        probe.y -= 1.0f;
    start = probe;

    switch (c3d->TestPoint(probe))
    {
    case 1:
        m_pos = before;
        m_blocked = 1;
        break;
    case 2:
        c3d->PushOutOfModel(&probe);
        if (c3d->TestPoint(probe))
        {
            m_pos = before;
            m_blocked = 1;
        }
        else
        {
            m_pos.x = probe.x;
            m_pos.y += probe.y - start.y;
            m_pos.z = probe.z;
        }
        break;
    case 3:
        c3d->SlideOutOfCell(&probe);
        if (c3d->TestPoint(probe))
        {
            m_pos = before;
            m_blocked = 1;
        }
        else
        {
            m_pos.x = probe.x;
            m_pos.y += probe.y - start.y;
            m_pos.z = probe.z;
        }
        break;
    }

    if (!m_inAir)
    {
        m_vel.x = 0;
        m_vel.z = 0;
    }
}

// Pick one of the 8 directions of action 0 from the angle between the
// camera and the actor's facing. Frame 7 - dir of action 0 is used, so
// the base class only ever shows the standing poses.
void C2dActor::Animate()
{
    float angle = ((C3dView*)g_gameFrame->CFrame::GetView())->GetYaw();
    angle -= m_rot.y;
    while (angle < 22.5f)
        angle += 360.0f;
    while (angle > 382.5f)
        angle -= 360.0f;
    int dir = (int)((angle - 22.5f) / 45.0f);
    if (dir > 7)
        dir -= 8;
    if (dir < 0)
        dir += 8;
    m_action = 0;
    m_frame = 7 - dir;
}
