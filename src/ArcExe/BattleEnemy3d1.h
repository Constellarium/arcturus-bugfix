// BattleEnemy3d1.h - seventeen 3D ground monsters.
//
// Like the monsters in BattleEnemy3d2.h, each class only overrides the
// AI and the state change; everything else comes from CBattleGroundEnemy3d.

#ifndef ARC_BATTLEENEMY3D1_H
#define ARC_BATTLEENEMY3D1_H

#include "BattleEnemy.h"

#ifndef DECLARE_GROUND_MONSTER
#define DECLARE_GROUND_MONSTER(cls)                                 \
class cls : public CBattleGroundEnemy3d                             \
{                                                                   \
    DECLARE_FACTORY_NAMED(cls)                                      \
public:                                                             \
    cls();                                                          \
    virtual ~cls();                                                 \
    virtual int  StateStep(int state);          /* 7 */             \
    virtual void ChangeState(int state);        /* 15 */            \
};
#endif

DECLARE_GROUND_MONSTER(CBattleWolfMan3d)            // 늑대인간
DECLARE_GROUND_MONSTER(CBattleSphinx3d)             // 스핑크스
DECLARE_GROUND_MONSTER(CBattleHwangChung3d)         // 황충
DECLARE_GROUND_MONSTER(CBattleGagoile3d)            // 가고일
DECLARE_GROUND_MONSTER(CBattleGorem3d)              // 고렘
DECLARE_GROUND_MONSTER(CBattleLurker3d)             // 러커
DECLARE_GROUND_MONSTER(CBattleTuttle3d)             // 괴물거북
DECLARE_GROUND_MONSTER(CBattleCentipede3d)          // 지네
DECLARE_GROUND_MONSTER(CBattleTiamath3d)            // 티아마스
DECLARE_GROUND_MONSTER(CBattleTreasureBox3d)        // 저주받은_상자
DECLARE_GROUND_MONSTER(CBattleTreasureBox2_3d)      // 미믹
DECLARE_GROUND_MONSTER(CBattleCrazyKnifeMonster3d)  // 제노사
DECLARE_GROUND_MONSTER(CBattleGhostKnife3d)         // 유령검
DECLARE_GROUND_MONSTER(CBattleSpearEvil3d)          // 사도_창
DECLARE_GROUND_MONSTER(CBattleKnifeEvil3d)          // 사도_칼
DECLARE_GROUND_MONSTER(CBattleGhostKnifeKnight3d)   // 유령기사_칼
DECLARE_GROUND_MONSTER(CBattleGhostSpearKnight3d)   // 유령기사_창

#endif // ARC_BATTLEENEMY3D1_H
