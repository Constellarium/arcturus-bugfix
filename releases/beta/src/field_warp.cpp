// field_warp.cpp - CArcturusFrame::UpdateWarp (trial 0045C330, 803 bytes): the
// black fade that "warpparty" and "moveto" (and the start of a map) draw
// over the scene. The field (RunField) and the cut scenes (RunMacro) call it
// once a frame between the 3D drawing and the 2D text.
//
// m_warpKind: 0 nothing, 1 "warpparty": fade out over 25 frames, move the
// party, fade in; 2 "moveto": fade out over 25 frames, then go to the map
// m_warpMap; 3 fade in (the first frames of a map).

#include "Common.h"
#include "ArcturusFrame.h"
#include "ArcturusContext.h"
#include "ArcturusView.h"
#include "GameData.h"
#include "RC.h"
#include "SceneManager.h"

void CArcturusFrame::UpdateWarp()               // trial 0045C330
{
    float t = m_warpTime * 0.04f;               // 0 to 1 over 25 frames
    // the black fade is drawn in place in each state (retail has no helper)
    RECT rect;
    DWORD color;

    switch (m_warpKind)
    {
    case 0:
        m_rc->Flush();
        return;

    case 1:
        m_rc->Flush();
        rect.top = 0;
        rect.bottom = m_rc->m_height;
        rect.left = 0;
        rect.right = m_rc->m_width;
        color = (int)(t * 255.0f) << 24;
        m_rc->FillRectGradient(&rect, color, color);
        if (m_warpTime > 25)
        {
            // Black: put the party at the new place, then fade in.
            // m_view is read again for each statement (retail reloads [esi+4]);
            // the goal and the start yaw take the one value
            ((CArcturusView*)m_view)->m_cur.yaw = m_warpYaw;
            ((CArcturusView*)m_view)->m_goal.yaw = g_startYaw = ((CArcturusView*)m_view)->m_cur.yaw;
            ((C3dContext*)m_context)->m_focus->Message(0, 3, (int)m_warpX, (int)m_warpZ, (int)m_warpY);   // build fix: m_focus is C3dContext's
            m_warpTime = 0;
            m_warpKind = 3;
        }
        m_warpTime++;
        return;

    case 2:
        m_rc->Flush();
        rect.top = 0;
        rect.bottom = m_rc->m_height;
        rect.left = 0;
        rect.right = m_rc->m_width;
        color = (int)(t * 255.0f) << 24;
        m_rc->FillRectGradient(&rect, color, color);
        m_warpTime++;
        if (m_warpTime > 25)
        {
            // one value, m_view read for each target (retail: edx stored twice)
            ((CArcturusView*)m_view)->m_goal.yaw = ((CArcturusView*)m_view)->m_cur.yaw = m_warpYaw;
            g_sceneManager.ChangeScene(m_warpMap);
        }
        break;

    case 3:
        m_rc->Flush();
        rect.top = 0;
        rect.bottom = m_rc->m_height;
        rect.left = 0;
        rect.right = m_rc->m_width;
        // the fade-in alpha 1 - t is kept in 0..1 (retail tests 1 - t both
        // times, after filling the rect)
        if (1.0f - t > 1.0f)
            t = 0.0f;
        if (1.0f - t < 0.0f)
            t = 1.0f;
        color = (int)((1.0f - t) * 255.0f) << 24;
        m_rc->FillRectGradient(&rect, color, color);
        if (m_warpTime > 25)
            m_warpKind = 0;
        m_warpTime++;
        break;
    }
}
