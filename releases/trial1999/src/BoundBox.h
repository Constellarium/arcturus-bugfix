// BoundBox.h - CBoundBox, a volume box of an .rsm model (1999 trial).
//
// In the trial the box is just the file record: 0x28 bytes, read straight
// into the object by C3dModelRes::Load (the later game's box, src/ArcExe/
// BoundBox.h, is 0xE8 bytes with eight projected corners and two matrices
// added; this header hides it). The constructor 0041BCE0 does nothing
// (3 bytes, `mov eax, ecx; ret`) and so does the destructor.

#ifndef TRIAL_BOUNDBOX_H
#define TRIAL_BOUNDBOX_H

#include "Math3d.h"

class CBoundBox
{
public:
    CBoundBox();        // 0041BCE0; out of line: retail calls it (C3dModelRes::Load 0041F4AB, 0041F572)
    ~CBoundBox() {}     // 00467B70, the shared empty destructor

    CVector m_size;     // +0x00 size (the loader adds 3 to x and z when the flag is 0)
    CVector m_pos;      // +0x0C position
    CVector m_rot;      // +0x18 rotation
    int     m_flag;     // +0x24 file flag
};

#endif // TRIAL_BOUNDBOX_H
