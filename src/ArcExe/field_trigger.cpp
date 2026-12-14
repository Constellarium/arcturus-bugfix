// field_trigger.cpp - the field trigger zone (CTriggerZone).
//
// A trigger zone is how doors, map exits and story checkpoints work.
// When the party leader steps in, the zone runs its ::Enter label; when
// it steps out, ::Leave. The box is only 20 units tall, so a jump can
// pass over it.

#include "Common.h"
#include "Actor.h"
#include "TriggerZone.h"
#include "Actor2d.h"

CTriggerZone::CTriggerZone()
{
    m_inside = 0;
    m_delay = 0;
}

CTriggerZone::~CTriggerZone()
{
}

void CTriggerZone::Test(C2dActor* leader)
{
    // The box is open: the comparisons are strict, so the border itself
    // is outside.
    int inside;
    if (m_x + m_halfX > leader->m_pos.x && m_x - m_halfX < leader->m_pos.x
     && m_z + m_halfZ > leader->m_pos.z && m_z - m_halfZ < leader->m_pos.z
     && m_y + 10.0f > leader->m_pos.y && m_y - 10.0f < leader->m_pos.y)
        inside = 1;
    else
        inside = 0;

    if (inside && !m_inside && m_enterLine != -1) {
        g_zone = m_name;
        g_gameFrame->RunScript(m_enterLine, m_name, &m_lines);
    } else if (!inside && m_inside && m_leaveLine != -1) {
        g_zone = m_name;
        g_gameFrame->RunScript(m_leaveLine, m_name, &m_lines);
    }
    m_inside = inside;

    if (m_delay != 0) {
        m_delay--;
        if (m_delay <= 0)
            g_gameFrame->RunScript(m_delayLine, m_name, &m_lines);
    }
}

void CTriggerZone::SetDelayed(int frames, int line)
{
    m_delay = frames;
    m_delayLine = line;
}

void CTriggerZone::SetResume(int line)
{
    m_resumeLine = line;
}

void CTriggerZone::Resume()
{
    g_gameFrame->RunScript(m_resumeLine, m_name, &m_lines);
}
