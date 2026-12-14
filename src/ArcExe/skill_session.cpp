// skill_session.cpp - the equipment skill hooks
// (CEquipSkill::Reset, OnEquip and OnUnequip).
//
// Some skills come with a piece of equipment or with a weapon kind
// rather than with the character. The equip routine calls OnUnequip
// for the item that came off and OnEquip for the item that went on;
// the party refresh calls OnEquip for all eight slots. Both are long
// hand-written lists of item keys and English character names, then a
// table by weapon kind (the item's Get(7)), and both end by running the
// level-up grants again, so a skill that the level table also gives
// comes straight back.
//
// The Korean string literals are written as hex escapes; the comment
// after each gives the text. Item keys and skill names are the game's own.

#include "Common.h"
#include "Item.h"
#include "Session.h"
#include "SkillList.h"

void CEquipSkill::Reset()
{
}

// Grant the skills that come with item `item` (an item id) on
// character `charId`. Called after the item went on.
void CEquipSkill::OnEquip(int charId, int item)
{
    std::string name = g_session.m_chars[charId].m_engName;
    int curLevel = g_session.m_chars[charId].m_level;

    if (g_itemTable.m_items[item]->m_key == "\xc4\xbf\xc6\xb2\xb7\xaf\xbd\xba") {  // 커틀러스
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xb9\xf6\xc6\xbc\xc4\xc3\x5f\xb7\xb9\xc0\xcc");  // 버티컬_레이
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xd9\xb8\xae\xbb\xe7\xb4\xd9") {  // 바리사다
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xbc\xd2\xb4\xd0\x5f\xbf\xa7\xc1\xf6");  // 소닉_엣지
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xdd\xb6\xf3\xb4\xd9") {  // 콜라다
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc7\xc1\xb7\xb9\xc0\xd3\x5f\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5");  // 프레임_블레이드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc8\xad\xc0\xcc\xbe\xee\xba\xea\xb7\xa3\xb5\xe5") {  // 화이어브랜드
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xba\xed\xb7\xb9\xc0\xcc\xc1\xee\x5f\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5");  // 블레이즈_블레이드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbf\xc0\xb6\xdf\xc5\xac\xb7\xb9\xb8\xa3") {  // 오뜨클레르
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xb6\xf3\xc0\xcc\xc6\xae\x5f\xba\xed\xb7\xb9\xbd\xba");  // 라이트_블레스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xcc\xb6\xf5\xb5\xb5\xb8\xae\xbb\xe7") {  // 미란도리사
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xbb\xfe\xc0\xcc\xb4\xd7\x5f\xc7\xca\xb6\xf3");  // 샤이닝_필라
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5") {  // 바제랄드
        if (name == "sizz2") {
            g_session.AddMagic(charId, "\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5");  // 바제랄드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xba\xc5\xe6\xb4\xeb\xb0\xc5") {  // 스톤대거
        if (name == "peach" || name == "carrot") {
            g_session.LearnSkill(charId, "\xb1\xe6\xc6\xbc\x5f\xbb\xe7\xc5\xa9\xb8\xae\xc6\xc4\xc0\xcc\xbd\xba");  // 길티_사크리파이스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbe\xc6\xc1\xb6\xbd\xba") {  // 아조스
        if (name == "peach" || name == "carrot") {
            g_session.LearnSkill(charId, "\xb9\xed\xc5\xb8\xc0\xcc\xc1\xee");  // 뱁타이즈
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc5\xa9\xb7\xb9\xc0\xcc\xb8\xf0\xbe\xee") {  // 크레이모어
        if (name == "maria" || name == "maria2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xbe\xc6\xb9\xd4\x5f\xc5\xa9\xb7\xa1\xbc\xc5");  // 아밋_크래셔
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xf0\xb1\xd7\xb7\xb9\xc0\xcc") {  // 모그레이
        if (name == "maria" || name == "maria2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc7\xc3\xb7\xa1\xbd\xac\x5f\xbe\xd6\xb7\xce\xbf\xec");  // 플래쉬_애로우
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc2\xea\xbf\xcd\xc0\xcc\xc7\xda\xb4\xf5") {  // 쯔와이핸더
        if (name == "maria" || name == "maria2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc5\xa9\xb7\xa1\xbd\xac\x5f\xbe\xc6\xb8\xd3");  // 크래쉬_아머
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xf3\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5") {  // 몬블레이드
        if (name == "maria" || name == "maria2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xb5\xa5\xbd\xba\x5f\xc6\xe4\xb3\xce\xc6\xbc");  // 데스_페널티
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xab\xc5\xb8\xb3\xaa") {  // 카타나
        if (name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc3\xdf\xbb\xe7\xbf\xec\x28\xf5\xd5\xde\xde\xe9\xeb\x29");  // 추사우(秋沙雨)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xab\xc7\xfc\xb5\xb5") {  // 무형도
        if (name == "kreutzer") {
            g_session.LearnSkill(charId, "\xb8\xf9\xb0\xdf\x28\xd9\xd3\xcc\xb8\x29");  // 몽견(夢見)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xa5\xc1\xf6\xb5\xb5") {  // 칠지도
        if (name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc8\xab\xb7\xc3\x28\xfb\xf5\xd6\xa5\x29");  // 홍련(紅蓮)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xb8\xc0\xda\xb0\xe2\xc1\xa4") {  // 구자겸정
        if (name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc3\xb5\xbd\xc5\xb6\xf4\x28\xf4\xb8\xe3\xea\xd5\xa5\x29");  // 천신락(天神樂)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xc7\xb9\xf6\xbe\xd7\xbd\xba") {  // 실버액스
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xbd\xba\xc5\xe8\x5f\xb0\xa1\xbd\xba\xc6\xae");  // 스톰_가스트
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xbc\xc0\xce\xc6\xae\xbe\xd7\xbd\xba") {  // 세인트액스
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc7\xec\xba\xec\xbd\xba\x5f\xbe\xc6\xc4\xa1");  // 헤븐스_아치
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xba\xbc\xf6\xb0\xef") {  // 성수곤
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc1\xa4\xc8\xad\x28\xef\xe4\xfb\xf9\x29");  // 정화(淨化)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xf0\xb4\xd7\xbd\xba\xc5\xb8") {  // 모닝스타
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xc7\xef\xb8\xa7\x5f\xb5\xf0\xb9\xd9\xc0\xcc\xb5\xe5");  // 헬름_디바이드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xd7\xb7\xb9\xc0\xcc\xc6\xae\xba\xa3\xbe\xee") {  // 그레이트베어
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xba\xf2\x5f\xb5\xf0\xc6\xdb");  // 빅_디퍼
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xa6\xb8\xa3\xb4\xd2") {  // 묘르닐
        if (name == "maria" || name == "maria2" || name == "elluard" || name == "elluard2" || name == "kreutzer") {
            g_session.LearnSkill(charId, "\xbc\xb1\xb4\xf5\x5f\xc5\xa9\xb7\xce\xbd\xba");  // 선더_크로스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb6\xf3\xb8\xae\xbe\xee\xc6\xae") {  // 라리어트
        if (name == "elluard" || name == "elluard2") {
            g_session.LearnSkill(charId, "\xc6\xf7\xc8\xb9\x28\xf8\xda\xfc\xf2\x29");  // 포획(捕獲)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xb4\xb8\xde\xc6\xbc") {  // 슈메티
        if (name == "elluard" || name == "elluard2") {
            g_session.LearnSkill(charId, "\xbd\xba\xc6\xc4\xc0\xcc\xbe\xee\xb7\xb2\x5f\xbd\xba\xc5\xe8");  // 스파이어럴_스톰
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc1\xa6\xc7\xbb\xb7\xce\xbd\xba") {  // 제퓨로스
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xba\xed\xb8\xb4\xc3\xf7\x5f\xba\xf1\xc6\xae");  // 블릿츠_비트
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb0\xa1\xc0\xcc\xba\xea\xb7\xce\xb0\xa1") {  // 가이브로가
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xc2\xf7\xbf\xc3\xb8\xae\xb1\xe2");  // 차올리기
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xba\xb1\xd7\xb4\xcf\xb8\xa3") {  // 군그니르
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xc6\xf7\xbd\xba\xc6\xae\xb9\xe8\xc6\xb2");  // 포스트배틀
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc5\xb8\xb1\xb8\xba\xc0") {  // 타구봉
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xbf\xc0\xb1\xb8\xc5\xbb\xc0\xe5\x28\xe8\xa3\xcf\xa2\xf7\xac\xed\xe8\x29");  // 오구탈장(獒口奪杖)
            g_session.LearnSkill(charId, "\xba\xc0\xc5\xb8\xbd\xd6\xb0\xdf\x28\xdc\xe9\xf6\xe8\xe4\xaa\xcc\xb3\x29");  // 봉타쌍견(捧打雙犬)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbf\xa9\xc0\xc7\xba\xc0") {  // 여의봉
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xc0\xce\xb6\xf3\xc1\xf6\x5f\xbd\xba\xc5\xc7");  // 인라지_스탭
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbf\xc1\xc3\xdf\xba\xc0") {  // 옥추봉
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xbf\xc1\xc3\xdf\xbd\xc5\xb0\xad\xb8\xb2\x28\xe8\xac\xf5\xd2\xe3\xea\xcb\xbd\xd7\xfc\x29");  // 옥추신강림(玉樞神降臨)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xd2\xbf\xef\xc6\xfa") {  // 소울폴
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xc1\xd7\xc0\xbd\xc0\xc7\x5f\xbc\xb1\xb0\xed");  // 죽음의_선고
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xba\xea\xb7\xf9\xb3\xab") {  // 브류낙
        if (name == "tenzi") {
            g_session.LearnSkill(charId, "\xba\xea\xb7\xf9\xb3\xab");  // 브류낙
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xc4\xc6\xf7\xc1\xf6\xc6\xae\xba\xb8\xbf\xec") {  // 컴포지트보우
        if (name == "celine") {
            g_session.LearnSkill(charId, "\xbe\xd6\xb7\xce\xbf\xec\x5f\xbb\xfe\xbf\xf6");  // 애로우_샤워
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb4\xeb\xbf\xec\xc0\xfc") {  // 대우전
        if (name == "celine") {
            g_session.LearnSkill(charId, "\xb1\xea\xc5\xd0\x5f\xc8\xad\xbb\xec");  // 깃털_화살
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb0\xad\xb3\xeb") {  // 강노
        if (name == "celine") {
            g_session.LearnSkill(charId, "\xb4\xf5\xba\xed\x5f\xbd\xba\xc6\xae\xb7\xb9\xc0\xcc\xc7\xce");  // 더블_스트레이핑
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9") {  // 볼로그다
        if (name == "celine") {
            g_session.LearnSkill(charId, "\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9");  // 볼로그다
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb7\xe7\xb5\xe5\xb6\xf3\xc0\xc7\xc8\xb0") {  // 루드라의활
        if (name == "celine") {
            g_session.LearnSkill(charId, "\xb6\xf3\xc0\xcc\xc6\xae\xb4\xd7\x5f\xbe\xd6\xb7\xce");  // 라이트닝_애로
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xd9\xb1\xd7\xb3\xab") {  // 바그낙
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xab\xc0\xcc\xc0\xfa\xb3\xca\xc5\xac") {  // 카이저너클
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xba\xc8\xad\xb7\xc9") {  // 성화령
    } else if (g_itemTable.m_items[item]->m_key == "\xbb\xfe\xb8\xd5\xc0\xc7\xb9\xe6\xc6\xd0") {  // 샤먼의방패
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xbb\xfe\xb8\xd5\xc0\xc7\x5f\xb9\xe6\xc6\xd0");  // 샤먼의_방패
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbe\xc6\xc0\xcc\xb1\xe2\xbd\xba") {  // 아이기스
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xbe\xc6\xc0\xcc\xb1\xe2\xbd\xba");  // 아이기스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xa4\xb4\xeb\xbf\xca") {  // 광대옷
        if (g_session.m_chars[charId].m_usesMagic == 0 && g_session.HasEquipped(charId, "\xb1\xa4\xb4\xeb\xb8\xf0\xc0\xda")) {  // 광대모자
            g_session.LearnSkill(charId, "\xb9\xfa\xb7\xb9\xbd\xba\xc5\xa9");  // 벌레스크
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xa4\xb4\xeb\xb8\xf0\xc0\xda") {  // 광대모자
        if (g_session.m_chars[charId].m_usesMagic == 0 && g_session.HasEquipped(charId, "\xb1\xa4\xb4\xeb\xbf\xca")) {  // 광대옷
            g_session.LearnSkill(charId, "\xb9\xfa\xb7\xb9\xbd\xba\xc5\xa9");  // 벌레스크
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc\xc0\xe7\xc5\xb6") {  // 그라비티재킷
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xc1\xdf\xb7\xc2\xc1\xf5\xb0\xad");  // 중력증강
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc0\xa7\xbc\xb1\xc0\xc7\xb0\xa1\xb8\xe9") {  // 위선의가면
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xb8\xb6\xc0\xce\xb5\xe5\x5f\xc4\xc1\xc6\xae\xb7\xd1");  // 마인드_컨트롤
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xba\xc5\xe9\xbf\xf6\xc4\xa1") {  // 스톱워치
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xbd\xba\xc5\xe9\x5f\xbf\xf6\xc4\xa1");  // 스톱_워치
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xba\xb8\xb8\xa3\xc1\xf6\xbe\xc6\xb8\xb5") {  // 보르지아링
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xba\xb8\xb8\xa3\xc1\xf6\xbe\xc6\x5f\xb8\xb5");  // 보르지아_링
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xad\xb8\xd3\xb3\xca\xb8\xb5") {  // 서머너링
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xc0\xce\xb4\xab\xb0\xa1\xb0\xa9");  // 인눈가갑
            g_session.LearnSkill(charId, "\xb9\xab\xbd\xba\xc6\xe7");  // 무스펠
            g_session.LearnSkill(charId, "\xc6\xbc\xbe\xc6\xb8\xb6\xbd\xba");  // 티아마스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xd2\xbc\xad\xb7\xaf\xb8\xb5") {  // 소서러링
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xb9\xab\xbd\xba\xc6\xbc\xbd\xba");  // 무스티스
            g_session.LearnSkill(charId, "\xc5\xa9\xbd\xba\xb7\xe7");  // 크스루
            g_session.LearnSkill(charId, "\xba\xb8\xc8\xa3\xb7\xc9\x28\xdc\xc1\xfb\xde\xd6\xc4\x29");  // 보호령(保護靈)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xb6\xb3\xe0\xc0\xc7\xb9\xdd\xc1\xf6") {  // 마녀의반지
        if (g_session.m_chars[charId].m_usesMagic == 0) {
            g_session.LearnSkill(charId, "\xc0\xfa\xc1\xd6\x28\xee\xcc\xf1\xb1\x29");  // 저주(詛呪)
            g_session.LearnSkill(charId, "\xbc\xae\xc8\xad\x28\xe0\xb4\xfb\xf9\x29");  // 석화(石化)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xba\xc6\xae\xb7\xce\xc6\xc7\xb5\xe5") {  // 스트로판드
        if (g_itemTable.GetItem(g_session.m_chars[charId].GetAccessory1())->m_sprite == "null.ico" && g_itemTable.GetItem(g_session.m_chars[charId].GetAccessory2())->m_sprite == "null.ico") {
            g_session.SetStatus(&g_session.m_chars[charId], 1, 1);
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf") {  // 그레이스틸
        if (g_session.m_chars[charId].m_engName == "maria" || g_session.m_chars[charId].m_engName == "maria2") {
            g_session.LearnSkill(charId, "\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf");  // 그레이스틸
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xa7\xb1\xb8") {  // 침구
        if (name == "peach" || name == "carrot") {
            if (curLevel >= 15) {
                g_session.LearnSkill(charId, "\xc7\xd5\xb0\xee\xc7\xf7\x28\xf9\xea\xcd\xd8\xfa\xeb\x29");  // 합곡혈(合曲穴)
            }
            if (curLevel >= 25) {
                g_session.LearnSkill(charId, "\xb0\xc5\xb1\xc8\x5f\xbd\xc5\xb9\xae\xc7\xf7\x28\xcb\xdd\xcf\xf4\xe3\xea\xda\xa6\xfa\xeb\x29");  // 거궐_신문혈(巨闕神門穴)
            }
            if (curLevel >= 35) {
                g_session.LearnSkill(charId, "\xbe\xc6\xbd\xc3\x5f\xc7\xb3\xb9\xae\xc7\xf7\x28\xe4\xb9\xe3\xc0\xf9\xa6\xda\xa6\xfa\xeb\x29");  // 아시_풍문혈(阿是風門穴)
            }
            if (curLevel >= 45) {
                g_session.LearnSkill(charId, "\xbb\xe7\xc7\xf7\x5f\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa\x28\xde\xe1\xfa\xec\x5f\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa\x29");  // 사혈_삼릉침술(瀉血_三稜針術)
            }
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbe\xa6") {  // 쑥
        if ((name == "peach" || name == "carrot") && g_session.HasEquipped(charId, "\xbc\xba\xb3\xc9")) {  // 성냥
            if (curLevel >= 10) {
                g_session.LearnSkill(charId, "\xbe\xe7\xb8\xaa\xc3\xb5\x28\xe5\xd5\xd7\xd5\xf4\xbb\x29");  // 양릉천(陽陵泉)
            }
            if (curLevel >= 20) {
                g_session.LearnSkill(charId, "\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed\x28\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5\x29");  // 백회개명(百會開明)
            }
            if (curLevel >= 30) {
                g_session.LearnSkill(charId, "\xc3\xe6\xbe\xe7\x28\xf5\xf8\xe5\xd5\x29");  // 충양(沖陽)
            }
            if (curLevel >= 50) {
                g_session.LearnSkill(charId, "\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7\x28\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7\x29");  // 무극보양(無極保養)
            }
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xba\xb3\xc9") {  // 성냥
        if ((name == "peach" || name == "carrot") && g_session.HasEquipped(charId, "\xbe\xa6")) {  // 쑥
            if (curLevel >= 10) {
                g_session.LearnSkill(charId, "\xbe\xe7\xb8\xaa\xc3\xb5\x28\xe5\xd5\xd7\xd5\xf4\xbb\x29");  // 양릉천(陽陵泉)
            }
            if (curLevel >= 20) {
                g_session.LearnSkill(charId, "\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed\x28\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5\x29");  // 백회개명(百會開明)
            }
            if (curLevel >= 30) {
                g_session.LearnSkill(charId, "\xc3\xe6\xbe\xe7\x28\xf5\xf8\xe5\xd5\x29");  // 충양(沖陽)
            }
            if (curLevel >= 50) {
                g_session.LearnSkill(charId, "\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7\x28\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7\x29");  // 무극보양(無極保養)
            }
        }
    }
    if (g_itemTable.m_items[item]->m_type == 0) {
        int kind = g_itemTable.GetItem(g_session.m_chars[charId].GetWeapon())->Get(7);
        if (name == "maria" || name == "maria2") {
            if (kind == 4) {
                if (curLevel >= 18) {
                    g_session.LearnSkill(charId, "\xc7\xfc\xb6\xf3\xb9\xda\x28\xfb\xab\xd4\xfe\xda\xd0\x29");  // 형라박(螢羅拍)
                }
            } else if (kind == 2) {
                if (curLevel >= 8) {
                    g_session.LearnSkill(charId, "\xbd\xc2\xb9\xda\x28\xe3\xb0\xda\xd0\x29");  // 승박(昇拍)
                }
                if (curLevel >= 55) {
                    g_session.LearnSkill(charId, "\xc8\xab\xbe\xe0\xc0\xfa\x28\xfb\xf5\xe5\xb8\xee\xbd\x29");  // 홍약저(紅躍抵)
                }
            }
        } else if (name == "elluard" || name == "elluard2") {
            if (kind == 6) {
                if (curLevel >= 3) {
                    g_session.LearnSkill(charId, "\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2\x5f\xb9\xf6\xbd\xba\xc6\xae");  // 옥시피틀_버스트
                }
                if (curLevel >= 25) {
                    g_session.LearnSkill(charId, "\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\x5f\xbf\xfe\xc0\xcc\xba\xea");  // 라이어트_웨이브
                }
            }
        } else if (name == "tenzi") {
            if (kind == 7 || kind == 8 || kind == 9) {
                if (curLevel >= 5) {
                    g_session.LearnSkill(charId, "\xb5\xb5\xb8\xb3\xc3\xe0\x28\xd3\xee\xd8\xa1\xf5\xed\x29");  // 도립축(倒立蹴)
                }
                if (curLevel >= 34) {
                    g_session.LearnSkill(charId, "\xc0\xaf\xb0\xe8\xc0\xcd\x28\xea\xfc\xcd\xa2\xec\xcf\x29");  // 유계익(流溪翼)
                }
                if (curLevel >= 63) {
                    g_session.LearnSkill(charId, "\xbf\xaa\xc7\xb3\xc3\xe0\x28\xd5\xfa\xf9\xa6\xf5\xed\x29");  // 역풍축(靂風蹴)
                }
            }
        } else if (name == "peach") {
            if (kind == 1 && curLevel >= 1) {
                g_session.LearnSkill(charId, "\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5");  // 백플래셔
            }
        } else if (name == "carrot") {
            if (kind == 1) {
                if (curLevel >= 23) {
                    g_session.LearnSkill(charId, "\xbd\xba\xc7\xc3\xb8\xb4\x5f\xbe\xc6\xb8\xd3");  // 스플릿_아머
                }
                if (curLevel >= 1) {
                    g_session.LearnSkill(charId, "\xb6\xf3\xc0\xcc\xc2\xa1\x5f\xb9\xae");  // 라이징_문
                }
            }
        } else if (name == "kreutzer") {
            if (kind == 3) {
                if (curLevel >= 1) {
                    g_session.LearnSkill(charId, "\xbf\xac\xc8\xad\xbc\xb3\x28\xe6\xe6\xfc\xa4\xe0\xe4\x29");  // 연화설(連華雪)
                }
                if (curLevel >= 50) {
                    g_session.LearnSkill(charId, "\xbd\xc5\xb6\xf4\xba\xc0\x28\xe3\xea\xd5\xa5\xdc\xee\x29");  // 신락봉(神樂縫)
                }
            }
        }
    }
    CNameList learned;
    g_session.LevelSkills(&g_session.m_chars[charId], &learned, 0);
}

// Take the skills of item `item` away from character `charId`
// again. Called after the item came off; the slot already holds the new
// item, so HasEquipped tells whether another copy is still worn.
void CEquipSkill::OnUnequip(int charId, int item)
{
    std::string name = g_session.m_chars[charId].m_engName;
    int curLevel = g_session.m_chars[charId].m_level;

    if (g_itemTable.m_items[item]->m_key == "\xc4\xbf\xc6\xb2\xb7\xaf\xbd\xba") {  // 커틀러스
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc4\xbf\xc6\xb2\xb7\xaf\xbd\xba")) {  // 커틀러스
            g_session.ForgetSkill(charId, "\xb9\xf6\xc6\xbc\xc4\xc3\x5f\xb7\xb9\xc0\xcc");  // 버티컬_레이
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xd9\xb8\xae\xbb\xe7\xb4\xd9") {  // 바리사다
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb9\xd9\xb8\xae\xbb\xe7\xb4\xd9")) {  // 바리사다
            g_session.ForgetSkill(charId, "\xbc\xd2\xb4\xd0\x5f\xbf\xa7\xc1\xf6");  // 소닉_엣지
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xdd\xb6\xf3\xb4\xd9") {  // 콜라다
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc4\xdd\xb6\xf3\xb4\xd9")) {  // 콜라다
            g_session.ForgetSkill(charId, "\xc7\xc1\xb7\xb9\xc0\xd3\x5f\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5");  // 프레임_블레이드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc8\xad\xc0\xcc\xbe\xee\xba\xea\xb7\xa3\xb5\xe5") {  // 화이어브랜드
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc8\xad\xc0\xcc\xbe\xee\xba\xea\xb7\xa3\xb5\xe5")) {  // 화이어브랜드
            g_session.ForgetSkill(charId, "\xba\xed\xb7\xb9\xc0\xcc\xc1\xee\x5f\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5");  // 블레이즈_블레이드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbf\xc0\xb6\xdf\xc5\xac\xb7\xb9\xb8\xa3") {  // 오뜨클레르
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbf\xc0\xb6\xdf\xc5\xac\xb7\xb9\xb8\xa3")) {  // 오뜨클레르
            g_session.ForgetSkill(charId, "\xb6\xf3\xc0\xcc\xc6\xae\x5f\xba\xed\xb7\xb9\xbd\xba");  // 라이트_블레스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xcc\xb6\xf5\xb5\xb5\xb8\xae\xbb\xe7") {  // 미란도리사
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb9\xcc\xb6\xf5\xb5\xb5\xb8\xae\xbb\xe7")) {  // 미란도리사
            g_session.ForgetSkill(charId, "\xbb\xfe\xc0\xcc\xb4\xd7\x5f\xc7\xca\xb6\xf3");  // 샤이닝_필라
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5") {  // 바제랄드
        if (g_session.m_chars[charId].m_usesMagic != 0 && !g_session.HasEquipped(charId, "\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5")) {  // 바제랄드
            g_session.ForgetMagic(charId, "\xb9\xd9\xc1\xa6\xb6\xf6\xb5\xe5");  // 바제랄드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xba\xc5\xe6\xb4\xeb\xb0\xc5") {  // 스톤대거
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbd\xba\xc5\xe6\xb4\xeb\xb0\xc5")) {  // 스톤대거
            g_session.ForgetSkill(charId, "\xb1\xe6\xc6\xbc\x5f\xbb\xe7\xc5\xa9\xb8\xae\xc6\xc4\xc0\xcc\xbd\xba");  // 길티_사크리파이스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbe\xc6\xc1\xb6\xbd\xba") {  // 아조스
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbe\xc6\xc1\xb6\xbd\xba")) {  // 아조스
            g_session.ForgetSkill(charId, "\xb9\xed\xc5\xb8\xc0\xcc\xc1\xee");  // 뱁타이즈
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc5\xa9\xb7\xb9\xc0\xcc\xb8\xf0\xbe\xee") {  // 크레이모어
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc5\xa9\xb7\xb9\xc0\xcc\xb8\xf0\xbe\xee")) {  // 크레이모어
            g_session.ForgetSkill(charId, "\xbe\xc6\xb9\xd4\x5f\xc5\xa9\xb7\xa1\xbc\xc5");  // 아밋_크래셔
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xf0\xb1\xd7\xb7\xb9\xc0\xcc") {  // 모그레이
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb8\xf0\xb1\xd7\xb7\xb9\xc0\xcc")) {  // 모그레이
            g_session.ForgetSkill(charId, "\xc7\xc3\xb7\xa1\xbd\xac\x5f\xbe\xd6\xb7\xce\xbf\xec");  // 플래쉬_애로우
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc2\xea\xbf\xcd\xc0\xcc\xc7\xda\xb4\xf5") {  // 쯔와이핸더
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc2\xea\xbf\xcd\xc0\xcc\xc7\xda\xb4\xf5")) {  // 쯔와이핸더
            g_session.ForgetSkill(charId, "\xc5\xa9\xb7\xa1\xbd\xac\x5f\xbe\xc6\xb8\xd3");  // 크래쉬_아머
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xf3\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5") {  // 몬블레이드
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb8\xf3\xba\xed\xb7\xb9\xc0\xcc\xb5\xe5")) {  // 몬블레이드
            g_session.ForgetSkill(charId, "\xb5\xa5\xbd\xba\x5f\xc6\xe4\xb3\xce\xc6\xbc");  // 데스_페널티
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xab\xc5\xb8\xb3\xaa") {  // 카타나
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc4\xab\xc5\xb8\xb3\xaa")) {  // 카타나
            g_session.ForgetSkill(charId, "\xc3\xdf\xbb\xe7\xbf\xec\x28\xf5\xd5\xde\xde\xe9\xeb\x29");  // 추사우(秋沙雨)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xab\xc7\xfc\xb5\xb5") {  // 무형도
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb9\xab\xc7\xfc\xb5\xb5")) {  // 무형도
            g_session.ForgetSkill(charId, "\xb8\xf9\xb0\xdf\x28\xd9\xd3\xcc\xb8\x29");  // 몽견(夢見)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xa5\xc1\xf6\xb5\xb5") {  // 칠지도
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc4\xa5\xc1\xf6\xb5\xb5")) {  // 칠지도
            g_session.ForgetSkill(charId, "\xc8\xab\xb7\xc3\x28\xfb\xf5\xd6\xa5\x29");  // 홍련(紅蓮)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xb8\xc0\xda\xb0\xe2\xc1\xa4") {  // 구자겸정
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb1\xb8\xc0\xda\xb0\xe2\xc1\xa4")) {  // 구자겸정
            g_session.ForgetSkill(charId, "\xc3\xb5\xbd\xc5\xb6\xf4\x28\xf4\xb8\xe3\xea\xd5\xa5\x29");  // 천신락(天神樂)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xc7\xb9\xf6\xbe\xd7\xbd\xba") {  // 실버액스
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbd\xc7\xb9\xf6\xbe\xd7\xbd\xba")) {  // 실버액스
            g_session.ForgetSkill(charId, "\xbd\xba\xc5\xe8\x5f\xb0\xa1\xbd\xba\xc6\xae");  // 스톰_가스트
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xbc\xc0\xce\xc6\xae\xbe\xd7\xbd\xba") {  // 세인트액스
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbc\xbc\xc0\xce\xc6\xae\xbe\xd7\xbd\xba")) {  // 세인트액스
            g_session.ForgetSkill(charId, "\xc7\xec\xba\xec\xbd\xba\x5f\xbe\xc6\xc4\xa1");  // 헤븐스_아치
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xba\xbc\xf6\xb0\xef") {  // 성수곤
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbc\xba\xbc\xf6\xb0\xef")) {  // 성수곤
            g_session.ForgetSkill(charId, "\xc1\xa4\xc8\xad\x28\xef\xe4\xfb\xf9\x29");  // 정화(淨化)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xf0\xb4\xd7\xbd\xba\xc5\xb8") {  // 모닝스타
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb8\xf0\xb4\xd7\xbd\xba\xc5\xb8")) {  // 모닝스타
            g_session.ForgetSkill(charId, "\xc7\xef\xb8\xa7\x5f\xb5\xf0\xb9\xd9\xc0\xcc\xb5\xe5");  // 헬름_디바이드
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xd7\xb7\xb9\xc0\xcc\xc6\xae\xba\xa3\xbe\xee") {  // 그레이트베어
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb1\xd7\xb7\xb9\xc0\xcc\xc6\xae\xba\xa3\xbe\xee")) {  // 그레이트베어
            g_session.ForgetSkill(charId, "\xba\xf2\x5f\xb5\xf0\xc6\xdb");  // 빅_디퍼
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xa6\xb8\xa3\xb4\xd2") {  // 묘르닐
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb9\xa6\xb8\xa3\xb4\xd2")) {  // 묘르닐
            g_session.ForgetSkill(charId, "\xbc\xb1\xb4\xf5\x5f\xc5\xa9\xb7\xce\xbd\xba");  // 선더_크로스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb6\xf3\xb8\xae\xbe\xee\xc6\xae") {  // 라리어트
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb6\xf3\xb8\xae\xbe\xee\xc6\xae")) {  // 라리어트
            g_session.ForgetSkill(charId, "\xc6\xf7\xc8\xb9\x28\xf8\xda\xfc\xf2\x29");  // 포획(捕獲)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xb4\xb8\xde\xc6\xbc") {  // 슈메티
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbd\xb4\xb8\xde\xc6\xbc")) {  // 슈메티
            g_session.ForgetSkill(charId, "\xbd\xba\xc6\xc4\xc0\xcc\xbe\xee\xb7\xb2\x5f\xbd\xba\xc5\xe8");  // 스파이어럴_스톰
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc1\xa6\xc7\xbb\xb7\xce\xbd\xba") {  // 제퓨로스
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc1\xa6\xc7\xbb\xb7\xce\xbd\xba")) {  // 제퓨로스
            g_session.ForgetSkill(charId, "\xba\xed\xb8\xb4\xc3\xf7\x5f\xba\xf1\xc6\xae");  // 블릿츠_비트
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb0\xa1\xc0\xcc\xba\xea\xb7\xce\xb0\xa1") {  // 가이브로가
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb0\xa1\xc0\xcc\xba\xea\xb7\xce\xb0\xa1")) {  // 가이브로가
            g_session.ForgetSkill(charId, "\xc2\xf7\xbf\xc3\xb8\xae\xb1\xe2");  // 차올리기
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xba\xb1\xd7\xb4\xcf\xb8\xa3") {  // 군그니르
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb1\xba\xb1\xd7\xb4\xcf\xb8\xa3")) {  // 군그니르
            g_session.ForgetSkill(charId, "\xc6\xf7\xbd\xba\xc6\xae\xb9\xe8\xc6\xb2");  // 포스트배틀
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc5\xb8\xb1\xb8\xba\xc0") {  // 타구봉
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc5\xb8\xb1\xb8\xba\xc0")) {  // 타구봉
            g_session.ForgetSkill(charId, "\xbf\xc0\xb1\xb8\xc5\xbb\xc0\xe5\x28\xe8\xa3\xcf\xa2\xf7\xac\xed\xe8\x29");  // 오구탈장(獒口奪杖)
            g_session.ForgetSkill(charId, "\xba\xc0\xc5\xb8\xbd\xd6\xb0\xdf\x28\xdc\xe9\xf6\xe8\xe4\xaa\xcc\xb3\x29");  // 봉타쌍견(捧打雙犬)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbf\xa9\xc0\xc7\xba\xc0") {  // 여의봉
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbf\xa9\xc0\xc7\xba\xc0")) {  // 여의봉
            g_session.ForgetSkill(charId, "\xc0\xce\xb6\xf3\xc1\xf6\x5f\xbd\xba\xc5\xc7");  // 인라지_스탭
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbf\xc1\xc3\xdf\xba\xc0") {  // 옥추봉
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbf\xc1\xc3\xdf\xba\xc0")) {  // 옥추봉
            g_session.ForgetSkill(charId, "\xbf\xc1\xc3\xdf\xbd\xc5\xb0\xad\xb8\xb2\x28\xe8\xac\xf5\xd2\xe3\xea\xcb\xbd\xd7\xfc\x29");  // 옥추신강림(玉樞神降臨)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xd2\xbf\xef\xc6\xfa") {  // 소울폴
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbc\xd2\xbf\xef\xc6\xfa")) {  // 소울폴
            g_session.ForgetSkill(charId, "\xc1\xd7\xc0\xbd\xc0\xc7\x5f\xbc\xb1\xb0\xed");  // 죽음의_선고
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xba\xea\xb7\xf9\xb3\xab") {  // 브류낙
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xba\xea\xb7\xf9\xb3\xab")) {  // 브류낙
            g_session.ForgetSkill(charId, "\xba\xea\xb7\xf9\xb3\xab");  // 브류낙
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xc4\xc6\xf7\xc1\xf6\xc6\xae\xba\xb8\xbf\xec") {  // 컴포지트보우
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc4\xc4\xc6\xf7\xc1\xf6\xc6\xae\xba\xb8\xbf\xec")) {  // 컴포지트보우
            g_session.ForgetSkill(charId, "\xbe\xd6\xb7\xce\xbf\xec\x5f\xbb\xfe\xbf\xf6");  // 애로우_샤워
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb4\xeb\xbf\xec\xc0\xfc") {  // 대우전
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb4\xeb\xbf\xec\xc0\xfc")) {  // 대우전
            g_session.ForgetSkill(charId, "\xb1\xea\xc5\xd0\x5f\xc8\xad\xbb\xec");  // 깃털_화살
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb0\xad\xb3\xeb") {  // 강노
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb0\xad\xb3\xeb")) {  // 강노
            g_session.ForgetSkill(charId, "\xb4\xf5\xba\xed\x5f\xbd\xba\xc6\xae\xb7\xb9\xc0\xcc\xc7\xce");  // 더블_스트레이핑
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9") {  // 볼로그다
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9")) {  // 볼로그다
            g_session.ForgetSkill(charId, "\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9");  // 볼로그다
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb7\xe7\xb5\xe5\xb6\xf3\xc0\xc7\xc8\xb0") {  // 루드라의활
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb7\xe7\xb5\xe5\xb6\xf3\xc0\xc7\xc8\xb0")) {  // 루드라의활
            g_session.ForgetSkill(charId, "\xb6\xf3\xc0\xcc\xc6\xae\xb4\xd7\x5f\xbe\xd6\xb7\xce");  // 라이트닝_애로
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb9\xd9\xb1\xd7\xb3\xab") {  // 바그낙
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb9\xd9\xb1\xd7\xb3\xab")) {  // 바그낙
            g_session.ForgetSkill(charId, "\xb1\xcd\xb0\xee\xc7\xb3");  // 귀곡풍
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xab\xc0\xcc\xc0\xfa\xb3\xca\xc5\xac") {  // 카이저너클
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc4\xab\xc0\xcc\xc0\xfa\xb3\xca\xc5\xac")) {  // 카이저너클
            g_session.ForgetSkill(charId, "\xc3\xa2\xb1\xc3\xc3\xe0");  // 창궁축
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xba\xc8\xad\xb7\xc9") {  // 성화령
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbc\xba\xc8\xad\xb7\xc9")) {  // 성화령
            g_session.ForgetSkill(charId, "\xc3\xa2\xbf\xac\xb0\xe6");  // 창연경
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbb\xfe\xb8\xd5\xc0\xc7\xb9\xe6\xc6\xd0") {  // 샤먼의방패
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbb\xfe\xb8\xd5\xc0\xc7\xb9\xe6\xc6\xd0")) {  // 샤먼의방패
            g_session.ForgetSkill(charId, "\xbb\xfe\xb8\xd5\xc0\xc7\x5f\xb9\xe6\xc6\xd0");  // 샤먼의_방패
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbe\xc6\xc0\xcc\xb1\xe2\xbd\xba") {  // 아이기스
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbe\xc6\xc0\xcc\xb1\xe2\xbd\xba")) {  // 아이기스
            g_session.ForgetSkill(charId, "\xbe\xc6\xc0\xcc\xb1\xe2\xbd\xba");  // 아이기스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xa4\xb4\xeb\xbf\xca") {  // 광대옷
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb1\xa4\xb4\xeb\xbf\xca")) {  // 광대옷
            g_session.ForgetSkill(charId, "\xb9\xfa\xb7\xb9\xbd\xba\xc5\xa9");  // 벌레스크
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xa4\xb4\xeb\xb8\xf0\xc0\xda") {  // 광대모자
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb1\xa4\xb4\xeb\xb8\xf0\xc0\xda")) {  // 광대모자
            g_session.ForgetSkill(charId, "\xb9\xfa\xb7\xb9\xbd\xba\xc5\xa9");  // 벌레스크
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc\xc0\xe7\xc5\xb6") {  // 그라비티재킷
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb1\xd7\xb6\xf3\xba\xf1\xc6\xbc\xc0\xe7\xc5\xb6")) {  // 그라비티재킷
            g_session.ForgetSkill(charId, "\xc1\xdf\xb7\xc2\xc1\xf5\xb0\xad");  // 중력증강
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc0\xa7\xbc\xb1\xc0\xc7\xb0\xa1\xb8\xe9") {  // 위선의가면
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xc0\xa7\xbc\xb1\xc0\xc7\xb0\xa1\xb8\xe9")) {  // 위선의가면
            g_session.ForgetSkill(charId, "\xb8\xb6\xc0\xce\xb5\xe5\x5f\xc4\xc1\xc6\xae\xb7\xd1");  // 마인드_컨트롤
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbd\xba\xc5\xe9\xbf\xf6\xc4\xa1") {  // 스톱워치
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbd\xba\xc5\xe9\xbf\xf6\xc4\xa1")) {  // 스톱워치
            g_session.ForgetSkill(charId, "\xbd\xba\xc5\xe9\x5f\xbf\xf6\xc4\xa1");  // 스톱_워치
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xba\xb8\xb8\xa3\xc1\xf6\xbe\xc6\xb8\xb5") {  // 보르지아링
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xba\xb8\xb8\xa3\xc1\xf6\xbe\xc6\xb8\xb5")) {  // 보르지아링
            g_session.ForgetSkill(charId, "\xba\xb8\xb8\xa3\xc1\xf6\xbe\xc6\x5f\xb8\xb5");  // 보르지아_링
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xad\xb8\xd3\xb3\xca\xb8\xb5") {  // 서머너링
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbc\xad\xb8\xd3\xb3\xca\xb8\xb5")) {  // 서머너링
            g_session.ForgetSkill(charId, "\xc0\xce\xb4\xab\xb0\xa1\xb0\xa9");  // 인눈가갑
            g_session.ForgetSkill(charId, "\xb9\xab\xbd\xba\xc6\xe7");  // 무스펠
            g_session.ForgetSkill(charId, "\xc6\xbc\xbe\xc6\xb8\xb6\xbd\xba");  // 티아마스
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xd2\xbc\xad\xb7\xaf\xb8\xb5") {  // 소서러링
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xbc\xd2\xbc\xad\xb7\xaf\xb8\xb5")) {  // 소서러링
            g_session.ForgetSkill(charId, "\xb9\xab\xbd\xba\xc6\xbc\xbd\xba");  // 무스티스
            g_session.ForgetSkill(charId, "\xc5\xa9\xbd\xba\xb7\xe7");  // 크스루
            g_session.ForgetSkill(charId, "\xba\xb8\xc8\xa3\xb7\xc9\x28\xdc\xc1\xfb\xde\xd6\xc4\x29");  // 보호령(保護靈)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb8\xb6\xb3\xe0\xc0\xc7\xb9\xdd\xc1\xf6") {  // 마녀의반지
        if (g_session.m_chars[charId].m_usesMagic == 0 && !g_session.HasEquipped(charId, "\xb8\xb6\xb3\xe0\xc0\xc7\xb9\xdd\xc1\xf6")) {  // 마녀의반지
            g_session.ForgetSkill(charId, "\xc0\xfa\xc1\xd6\x28\xee\xcc\xf1\xb1\x29");  // 저주(詛呪)
            g_session.ForgetSkill(charId, "\xbc\xae\xc8\xad\x28\xe0\xb4\xfb\xf9\x29");  // 석화(石化)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf") {  // 그레이스틸
        if (g_session.m_chars[charId].m_engName == "maria" || g_session.m_chars[charId].m_engName == "maria2") {
            g_session.ForgetSkill(charId, "\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf");  // 그레이스틸
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xc4\xa7\xb1\xb8") {  // 침구
        if (name == "peach" || name == "carrot") {
            g_session.ForgetSkill(charId, "\xc7\xd5\xb0\xee\xc7\xf7\x28\xf9\xea\xcd\xd8\xfa\xeb\x29");  // 합곡혈(合曲穴)
            g_session.ForgetSkill(charId, "\xb0\xc5\xb1\xc8\x5f\xbd\xc5\xb9\xae\xc7\xf7\x28\xcb\xdd\xcf\xf4\xe3\xea\xda\xa6\xfa\xeb\x29");  // 거궐_신문혈(巨闕神門穴)
            g_session.ForgetSkill(charId, "\xbe\xc6\xbd\xc3\x5f\xc7\xb3\xb9\xae\xc7\xf7\x28\xe4\xb9\xe3\xc0\xf9\xa6\xda\xa6\xfa\xeb\x29");  // 아시_풍문혈(阿是風門穴)
            g_session.ForgetSkill(charId, "\xbb\xe7\xc7\xf7\x5f\xbb\xef\xb8\xaa\xc4\xa7\xbc\xfa\x28\xde\xe1\xfa\xec\x5f\xdf\xb2\xd7\xd2\xf6\xdc\xe2\xfa\x29");  // 사혈_삼릉침술(瀉血_三稜針術)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbe\xa6") {  // 쑥
        if ((name == "peach" || name == "carrot") && !g_session.HasEquipped(charId, "\xbe\xa6")) {  // 쑥
            g_session.ForgetSkill(charId, "\xbe\xe7\xb8\xaa\xc3\xb5\x28\xe5\xd5\xd7\xd5\xf4\xbb\x29");  // 양릉천(陽陵泉)
            g_session.ForgetSkill(charId, "\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed\x28\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5\x29");  // 백회개명(百會開明)
            g_session.ForgetSkill(charId, "\xc3\xe6\xbe\xe7\x28\xf5\xf8\xe5\xd5\x29");  // 충양(沖陽)
            g_session.ForgetSkill(charId, "\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7\x28\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7\x29");  // 무극보양(無極保養)
        }
    } else if (g_itemTable.m_items[item]->m_key == "\xbc\xba\xb3\xc9") {  // 성냥
        if ((name == "peach" || name == "carrot") && !g_session.HasEquipped(charId, "\xbc\xba\xb3\xc9")) {  // 성냥
            g_session.ForgetSkill(charId, "\xbe\xe7\xb8\xaa\xc3\xb5\x28\xe5\xd5\xd7\xd5\xf4\xbb\x29");  // 양릉천(陽陵泉)
            g_session.ForgetSkill(charId, "\xb9\xe9\xc8\xb8\xb0\xb3\xb8\xed\x28\xdb\xdd\xfc\xe5\xcb\xd2\xd9\xa5\x29");  // 백회개명(百會開明)
            g_session.ForgetSkill(charId, "\xc3\xe6\xbe\xe7\x28\xf5\xf8\xe5\xd5\x29");  // 충양(沖陽)
            g_session.ForgetSkill(charId, "\xb9\xab\xb1\xd8\xba\xb8\xbe\xe7\x28\xd9\xed\xd0\xbf\xdc\xc1\xe5\xd7\x29");  // 무극보양(無極保養)
        }
    }
    if (g_itemTable.m_items[item]->m_type == 0) {
        int kind = g_itemTable.GetItem(g_session.m_chars[charId].GetWeapon())->Get(7);
        if (name == "maria" || name == "maria2") {
            if (kind != 4) {
                g_session.ForgetSkill(charId, "\xc7\xfc\xb6\xf3\xb9\xda\x28\xfb\xab\xd4\xfe\xda\xd0\x29");  // 형라박(螢羅拍)
            }
            if (kind != 2) {
                g_session.ForgetSkill(charId, "\xbd\xc2\xb9\xda\x28\xe3\xb0\xda\xd0\x29");  // 승박(昇拍)
                g_session.ForgetSkill(charId, "\xc8\xab\xbe\xe0\xc0\xfa\x28\xfb\xf5\xe5\xb8\xee\xbd\x29");  // 홍약저(紅躍抵)
            }
        } else if (name == "elluard" || name == "elluard2") {
            if (kind != 6) {
                g_session.ForgetSkill(charId, "\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2\x5f\xb9\xf6\xbd\xba\xc6\xae");  // 옥시피틀_버스트
                g_session.ForgetSkill(charId, "\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\x5f\xbf\xfe\xc0\xcc\xba\xea");  // 라이어트_웨이브
            }
        } else if (name == "tenzi") {
            if (kind != 7 && kind != 8 && kind != 9) {
                g_session.ForgetSkill(charId, "\xb5\xb5\xb8\xb3\xc3\xe0\x28\xd3\xee\xd8\xa1\xf5\xed\x29");  // 도립축(倒立蹴)
                g_session.ForgetSkill(charId, "\xc0\xaf\xb0\xe8\xc0\xcd\x28\xea\xfc\xcd\xa2\xec\xcf\x29");  // 유계익(流溪翼)
                g_session.ForgetSkill(charId, "\xbf\xaa\xc7\xb3\xc3\xe0\x28\xd5\xfa\xf9\xa6\xf5\xed\x29");  // 역풍축(靂風蹴)
            }
        } else if (name == "peach") {
            if (kind != 1) {
                g_session.ForgetSkill(charId, "\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5");  // 백플래셔
            }
        } else if (name == "carrot") {
            if (kind != 1) {
                g_session.ForgetSkill(charId, "\xbd\xba\xc7\xc3\xb8\xb4\x5f\xbe\xc6\xb8\xd3");  // 스플릿_아머
                g_session.ForgetSkill(charId, "\xb6\xf3\xc0\xcc\xc2\xa1\x5f\xb9\xae");  // 라이징_문
            }
        } else if (name == "kreutzer") {
            if (kind != 3) {
                g_session.ForgetSkill(charId, "\xbf\xac\xc8\xad\xbc\xb3\x28\xe6\xe6\xfc\xa4\xe0\xe4\x29");  // 연화설(連華雪)
                g_session.ForgetSkill(charId, "\xbd\xc5\xb6\xf4\xba\xc0\x28\xe3\xea\xd5\xa5\xdc\xee\x29");  // 신락봉(神樂縫)
            }
        }
    }
    if (g_itemTable.GetItem(g_session.m_chars[charId].GetWeapon())->m_key == "\xbd\xba\xc6\xae\xb7\xce\xc6\xc7\xb5\xe5" && g_itemTable.GetItem(g_session.m_chars[charId].GetAccessory1())->m_sprite == "null.ico" && g_itemTable.GetItem(g_session.m_chars[charId].GetAccessory2())->m_sprite == "null.ico") {  // 스트로판드
        g_session.SetStatus(&g_session.m_chars[charId], 1, 1);
    }
    CNameList learned;
    g_session.LevelSkills(&g_session.m_chars[charId], &learned, 0);
}
