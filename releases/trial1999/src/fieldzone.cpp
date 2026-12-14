// fieldzone.cpp - CTriggerZone (00454890-00454AD0): a rectangle on the
// ground that runs script labels when the party leader walks in or out.

#include "Common.h"
#include "ArcturusActors.h"
#include "ArcturusFrame.h"

CTriggerZone::CTriggerZone()
{
    m_inside = 0;                       // 00454890
}

CTriggerZone::~CTriggerZone()
{
}

// Called once per field frame with the leader. The zone is the rectangle
// +-m_halfX, +-m_halfZ around (m_x, m_z) and +-10 in height.
void CTriggerZone::Test(CActor* leader)
{
    const CVector& p = ((C2dActor*)leader)->m_pos;
    if (m_x + m_halfX <= p.x || p.x <= m_x - m_halfX
        || m_z + m_halfZ <= p.z || p.z <= m_z - m_halfZ
        || m_y + 10.0f <= p.y || p.y <= m_y - 10.0f)
    {
        // outside: the first frame after leaving runs ::Leave
        if (m_inside != 0 && m_leaveLine != -1)
            ((CArcturusFrame*)g_scene)->RunScript(m_leaveLine, m_name);
        m_inside = 0;
        return;
    }
    // inside: the first frame inside runs ::Enter
    if (m_inside == 0 && m_enterLine != -1)
        ((CArcturusFrame*)g_scene)->RunScript(m_enterLine, m_name);
    m_inside = 1;
}

// 00454AE0: go on with the script of this zone's name at the line that a
// "wait", "say" or the like in it asked to be resumed at.
void CTriggerZone::Run()
{
    ((CArcturusFrame*)g_scene)->RunScript(m_resumeLine, m_name);
}
