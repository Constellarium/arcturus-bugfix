// BattleEnemy3d2.h - twelve 3D ground monsters.
//
// Each class only overrides the AI and the state change; everything
// else comes from CBattleGroundEnemy3d.

#ifndef ARC_BATTLEENEMY3D2_H
#define ARC_BATTLEENEMY3D2_H

#include "BattleEnemy.h"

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

DECLARE_GROUND_MONSTER(CBattleGardian3d)       // 가디안
DECLARE_GROUND_MONSTER(CBattleMessiah3d)       // 메시아
DECLARE_GROUND_MONSTER(CBattleBiyolen33d)      // 비요른3
DECLARE_GROUND_MONSTER(CBattleBiyolen13d)      // 비요른1
DECLARE_GROUND_MONSTER(CBattleBiyolen23d)      // 비요른2
DECLARE_GROUND_MONSTER(CBattleGoat3d)          // 산양
DECLARE_GROUND_MONSTER(CBattleBeholder3d)      // 비홀더
DECLARE_GROUND_MONSTER(CBattleHammer)          // 아르테미스
DECLARE_GROUND_MONSTER(CBattleRhinoceros)      // 와일드버팔로
DECLARE_GROUND_MONSTER(CBattleSeaHorse)        // 발러스
DECLARE_GROUND_MONSTER(CBattleWaterElf)        // 미디안
DECLARE_GROUND_MONSTER(CBattleLakesis)         // 라케시스

#endif // ARC_BATTLEENEMY3D2_H
