// BattleTotals.h - the battle totals, filled during the battle and read
// by the results screen.
//
// battle_result.cpp and battle_event.cpp still use one extern per field
// (g_resultExp and the others) instead of this record.

#ifndef ARC_BATTLETOTALS_H
#define ARC_BATTLETOTALS_H

class CBattleTotals
{
public:
    // Clears the record when a battle starts (message 0 of CArcturusFrame).
    void Reset()
    {
        m_result = 0;
        m_itemCount = 0;
        m_exp = 0;
        m_gold = 0;
        m_partySize = 0;
        m_mvp = -1;
        m_enemyLevel = 1;
    }

    int m_itemCount;                // +0x00 the item drops
    int m_items[10];                // +0x04 their item ids
    int m_exp;                      // +0x2C the experience won
    int m_gold;                     // +0x30 the money won
    int m_partySize;                // +0x34
    int m_party[4];                 // +0x38 the members' character ids
    int m_mvp;                      // +0x48 the character id of the MVP, -1 = none
    int m_result;                   // +0x4C set by `endbattle`
    int m_enemyLevel;               // +0x50 the level of the last enemy killed
};

extern CBattleTotals g_battleTotals;    // 00E2A8C0

#endif // ARC_BATTLETOTALS_H
