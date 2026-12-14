// SprMgr.h - CSprMgr, the cache of sprite sheets and animations that every
// frame shares (object g_sprMgr at 004A6A18, code 004227E0 (trial 004221E0)-00423110 (trial 00422B40)).
// Both kinds are read from the sprite folder (g_spriteDir) and kept for the
// life of the program, by file name.

#ifndef TRIAL_SPRMGR_H
#define TRIAL_SPRMGR_H

#include "Common.h"
#include "ResSpr.h"
#include "ActRes.h"

class CSprMgr
{
public:
    CSprMgr() {}                            // 004227E0 (trial 004221E0) (builds the two maps)
    ~CSprMgr() { Clear(); }                 // 00422970 (trial 00422370)
    void Clear();                           // 00422AB0 (trial 004224B0) delete everything
    // 00422B40 (trial 00422540): the sprite sheet of a .spr file; "Sprite Not found" boxes
    // and 0 when the file cannot be read.
    CSprRes* GetSprite(std::string name);
    // 00422D00 (trial 00422700): the same for an .act file ("Actite Not found").
    CActRes* GetAct(std::string name);

    std::map<std::string, CSprRes*> m_sprites;  // +0x00
    std::map<std::string, CActRes*> m_acts;     // +0x10
};
extern CSprMgr g_sprMgr;                    // 004A6A18

#endif
