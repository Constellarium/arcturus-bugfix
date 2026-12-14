// BoundBox.h - CBoundBox, the volume box of an .rsm model.
//
// The RSM loader fills the size, position and rotation from the file
// record. The eight corner vectors are what the draw code projects.
#ifndef ARC_BOUNDBOX_H
#define ARC_BOUNDBOX_H

#include "Math3d.h"

class CBoundBox
{
public:
    CBoundBox();    // 00466870
    ~CBoundBox();   // 004668B1, empty

    CVector m_size;              // +0x00 size (the loader adds 3 to x and z when the flag is 0)
    CVector m_pos;               // +0x0C position
    CVector m_rot;               // +0x18 rotation
    CVector m_corner[8];         // +0x24 projected corners
    CMatrix m_matrix;            // +0x84 placement (rotate x, y, z, translate)
    CMatrix m_inverse;           // +0xB4 inverse of the 3x3 part of +0x84
    int     m_flag;              // +0xE4 file flag (0 or 1 in the shipped data)
};

#endif // ARC_BOUNDBOX_H
