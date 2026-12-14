// fieldzone.cpp - CTriggerZone (0045A550 (trial 00454890)-0045A790 (trial 00454AD0)): a rectangle on the
// ground that runs script labels when the party leader walks in or out.

#include "Common.h"
#include "ArcturusActors.h"
#include "ArcturusFrame.h"

CTriggerZone::CTriggerZone()
{
    m_inside = 0;                       // 0045A550 (trial 00454890)
}

CTriggerZone::~CTriggerZone()
{
}

// Called once per field frame with the leader. The zone is the rectangle
// +-m_halfX, +-m_halfZ around (m_x, m_z) and +-10 in height.
// The edge structure of src/ArcExe field_trigger.cpp CTriggerZone::Test (an inside
// flag, Enter / Leave only on the crossing, the latch stored last), without its delay and g_zone
// (0045A5B0).
void CTriggerZone::Test(CActor* leader)
{
    const CVector& p = ((C2dActor*)leader)->m_pos;
    int inside;
    if (m_x + m_halfX > p.x && m_x - m_halfX < p.x
     && m_z + m_halfZ > p.z && m_z - m_halfZ < p.z
     && m_y + 10.0f > p.y && m_y - 10.0f < p.y)
        inside = 1;
    else
        inside = 0;

    if (inside && !m_inside && m_enterLine != -1)
        ((CArcturusFrame*)g_scene)->RunScript(m_enterLine, m_name);
    else if (!inside && m_inside && m_leaveLine != -1)
        ((CArcturusFrame*)g_scene)->RunScript(m_leaveLine, m_name);
    m_inside = inside;
}

// 0045A7A0 (trial 00454AE0): go on with the script of this zone's name at the line that a
// "wait", "say" or the like in it asked to be resumed at.
void CTriggerZone::Run()
{
    ((CArcturusFrame*)g_scene)->RunScript(m_resumeLine, m_name);
}
