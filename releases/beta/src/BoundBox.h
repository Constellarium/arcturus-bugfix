// BoundBox.h - CBoundBox, a volume box of an .rsm model (1999 trial).
//
// In the trial the box is just the file record: 0x28 bytes, read straight
// into the object by C3dModelRes::Load. The Beta's is already the later game's
// box (src/ArcExe/BoundBox.h): 0xE8 bytes with eight projected corners and two
// matrices before the flag. The constructor 004196D0 (trial 0041BCE0) does nothing
// (3 bytes, `mov eax, ecx; ret`) and so does the destructor.

#ifndef TRIAL_BOUNDBOX_H
#define TRIAL_BOUNDBOX_H

#include "Math3d.h"

class CBoundBox
{
public:
    CBoundBox();        // 004196D0 (trial 0041BCE0); out of line: retail calls it (C3dModelRes::Load 0041F4AB, 0041F572)
    // Empty, and out of line in the Beta: C3dActor::Free (0040FCB0) calls it before the
    // delete (retail keeps one copy of the empty bodies). Inline in the trial.
    ~CBoundBox();

    CVector m_size;     // +0x00 size (the loader adds 3 to x and z when the flag is 0)
    CVector m_pos;      // +0x0C position
    CVector m_rot;      // +0x18 rotation
    // from the Beta bytes (new CBoundBox is 0xE8 in C3dModelRes::Load and the flag
    // is at +0xE4): the later game's layout (src/ArcExe BoundBox.h), labelled "adapted".
    CVector m_corner[8];        // +0x24 projected corners
    CMatrix m_matrix;           // +0x84 placement
    CMatrix m_inverse;          // +0xB4 inverse of the 3x3 part of +0x84
    int     m_flag;     // +0xE4 file flag
};

#endif // TRIAL_BOUNDBOX_H
