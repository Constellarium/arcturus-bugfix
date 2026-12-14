// GameData.h - the start-up data tables and loaders that WinMain's
// RunGame calls.
//
// Each table is one global object. Only the members RunGame calls are
// declared.

#ifndef ARC_GAMEDATA_H
#define ARC_GAMEDATA_H

#include <string>

// The spell table, diary/magic.txt.
#include "Magic.h"

// The skill table, diary/skill.txt.
#include "Skill.h"

// The monster table, diary/monster.txt.
#include "Monster.h"

// The battle menu table.
#include "MenuTable.h"

// The world map: load the locations from worldmap.txt, empty the list
// of visible points, and make one location visible by name.
bool __fastcall LoadWorldMap(const char* name);     // 0060BBDC, always true
void ClearWorldMapPoints();                         // 0060BF34
void __fastcall AddWorldMapPoint(std::string name); // 0060BF43

// The file name of the map the party is on.
extern std::string g_mapName;

// The party position. The same floats hold where the party will appear
// on the next map while a map change is under way. A y of -1.0 means
// put the party on the ground.
extern float g_partyX;              // 00E0F618
extern float g_partyY;              // 00E0F614
extern float g_partyZ;              // 00E0F610
extern float g_arrivalFacing;       // 00E0F630, setplayerangle
extern float g_nextCameraAngle;     // 00E0F634, nextangle

// The time-attack clock of begintimeattack / endtimeattack: on/off and
// the start and end in seconds of play time. The title screen clears all three.
extern int g_timeAttackOn;          // 00E0F624
extern int g_timeAttackStart;       // 00E0F628
extern int g_timeAttackEnd;         // 00E0F62C

// The two bitmap fonts.
void __fastcall LoadDoubleByteFont(const char* name);   // 0044B1A5
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// Open the file with no check and read the Hanja glyphs from arcfonth.dat.
void __fastcall LoadHanjaFont(const char* name);
#endif
void __fastcall LoadSingleByteFont(const char* name);   // 0044B260

// Open a .pak archive and add its files to the virtual file system.
void __fastcall MountPak(const char* path);
#if defined(ARC_RELEASE_E3)
// The folder of the "-out" switch.
void __fastcall SetOutDir(const char* dir);
#endif

#endif // ARC_GAMEDATA_H
