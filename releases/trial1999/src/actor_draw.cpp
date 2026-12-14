// actor_draw.cpp - the sprite drawing of the field actors. Retail has the
// routine written out in each Draw (00434F40, 0045F3C0, 00460580, 0046D5F0,
// 0046E480, 0046F180, 00438840, 00455DC0, and CFieldEnemy::Draw 00436C90 in
// arcturus3dactor.cpp), each copy with its own differences (see the comment
// above the field-actor classes in ArcturusActors.h). The shape follows
// retail CDove::Draw: both points transformed before the clamps, the two
// error tests returning early, the mirror test once per layer with the edge
// tests in each arm, the sprite filled after.

#include "Common.h"
#include "ArcturusActors.h"
#include "BattleActors.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ActRes.h"
#include "ResSpr.h"
#include "SprMgr.h"
#include "PickList.h"
#include "RC.h"
#include "Frame3d.h"
#include "Ground.h"
#include "window.h"

void CEffectSpr::Draw(CRC* rc, const CMatrix* view)   // 00438840
{
    if (m_visible == 0)
        return;
    // (the effect sprite never looks at the point above the head)
    CVector foot;
    foot.Transform(m_pos, *view);
    if (foot.z < 1.0f)
        foot.z = 1.0f;
    float rhwFoot = 1.0f / (foot.z - 2.0f);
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
        // the effect sprite is always mirrored (its test pairs the edges as usual)
        left = -((float)layer->values[0] * scale);
        picture = m_spr->m_frames[layer->values[2]];
        right = -((float)(picture->m_width + layer->values[0]) * scale);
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
        sprite.rhwTop = rhwFoot;
        sprite.m_secondPass = 0;
        sprite.color = 0xFFFFFFFF;
        sprite.frame = m_spr->m_frames[layer->values[2]];     // looked up again (retail)
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
    }
}

void CMacroActor::Draw(CRC* rc, const CMatrix* view)  // 00455DC0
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
        // a cut scene actor faces the camera in the picture only while it stands or walks
        if (!((m_state == 0 || m_state == 1) && m_mode != 4))
        {
            // mirrored: the edges change sides and pair the other way round
            left = -((float)layer->values[0] * scale);
            picture = m_spr->m_frames[layer->values[2]];
            right = -((float)(picture->m_width + layer->values[0]) * scale);
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - left < (float)rc->m_width && screenX - right > 0.0f))
                continue;
        }
        else
        {
            left = (float)layer->values[0] * scale;
            picture = m_spr->m_frames[layer->values[2]];
            right = (float)(picture->m_width + layer->values[0]) * scale;
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - right < (float)rc->m_width && screenX - left > 0.0f))
                continue;
        }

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
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
    }

    if (m_flag70 == 0)
        return;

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

void CVillager::Draw(CRC* rc, const CMatrix* view)    // 0046D5F0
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
        if (m_mode == 4)
        {
            // mirrored: the edges change sides and pair the other way round
            left = -((float)layer->values[0] * scale);
            picture = m_spr->m_frames[layer->values[2]];
            right = -((float)(picture->m_width + layer->values[0]) * scale);
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - left < (float)rc->m_width && screenX - right > 0.0f))
                continue;
        }
        else
        {
            left = (float)layer->values[0] * scale;
            picture = m_spr->m_frames[layer->values[2]];
            right = (float)(picture->m_width + layer->values[0]) * scale;
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - right < (float)rc->m_width && screenX - left > 0.0f))
                continue;
        }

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
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
        g_pickList.Add((int)sprite.left, (int)sprite.right, (int)top, (int)bottom, 2, this);
    }

    if (m_flag70 == 0)
        return;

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

void CCow::Draw(CRC* rc, const CMatrix* view)         // 0046E480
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
        if (m_mode == 4)
        {
            // mirrored: the edges change sides and pair the other way round
            left = -((float)layer->values[0] * scale);
            picture = m_spr->m_frames[layer->values[2]];
            right = -((float)(picture->m_width + layer->values[0]) * scale);
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - left < (float)rc->m_width && screenX - right > 0.0f))
                continue;
        }
        else
        {
            left = (float)layer->values[0] * scale;
            picture = m_spr->m_frames[layer->values[2]];
            right = (float)(picture->m_width + layer->values[0]) * scale;
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - right < (float)rc->m_width && screenX - left > 0.0f))
                continue;
        }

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
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
        g_pickList.Add((int)sprite.left, (int)sprite.right, (int)top, (int)bottom, 2, this);
    }
}

void CDove::Draw(CRC* rc, const CMatrix* view)        // 0046F180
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
        if (m_mode == 4)
        {
            // mirrored: the edges change sides and pair the other way round
            left = -((float)layer->values[0] * scale);
            picture = m_spr->m_frames[layer->values[2]];
            right = -((float)(picture->m_width + layer->values[0]) * scale);
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - left < (float)rc->m_width && screenX - right > 0.0f))
                continue;
        }
        else
        {
            left = (float)layer->values[0] * scale;
            picture = m_spr->m_frames[layer->values[2]];
            right = (float)(picture->m_width + layer->values[0]) * scale;
            bottom = (float)(picture->m_height + layer->values[1]) * scale + screenY;
            top = (float)layer->values[1] * scale + screenY;
            if (!(top < (float)rc->m_height && bottom > 0.0f
                  && screenX - right < (float)rc->m_width && screenX - left > 0.0f))
                continue;
        }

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
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
    }
}

void CArcturusActor::Draw(CRC* rc, const CMatrix* view) // 00434F40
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
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
        g_pickList.Add((int)sprite.left, (int)sprite.right, (int)top, (int)bottom, 2, this);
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

void CPlayer::Draw(CRC* rc, const CMatrix* view)      // 0045F3C0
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
        ErrorBoxCaption(m_action);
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
        sprite.rhwBottom = (i == 1) ? rhwTop : rhwFoot;
        sprite.rhwTop = rhwTop;
        sprite.m_secondPass = 0;
        sprite.color = 0xFFFFFFFF;
        sprite.frame = m_spr->m_frames[layer->values[2]];     // looked up again (retail)
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
        g_pickList.Add((int)sprite.left, (int)sprite.right, (int)top, (int)bottom, 1, this);
        g_playerScreenX = (int)screenX;
        g_playerScreenY = (int)screenY;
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

void CPartyPlayer::Draw(CRC* rc, const CMatrix* view) // 00460580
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
        ErrorBoxCaption(m_action);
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
        sprite.rhwBottom = (i == 1) ? rhwTop : rhwFoot;
        sprite.rhwTop = rhwTop;
        sprite.m_secondPass = 0;
        sprite.color = 0xFFFFFFFF;
        sprite.frame = m_spr->m_frames[layer->values[2]];     // looked up again (retail)
        sprite.m_unused = layer->values[3];
        rc->m_sprites.push_back(sprite);
        g_pickList.Add((int)sprite.left, (int)sprite.right, (int)top, (int)bottom, 1, this);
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
