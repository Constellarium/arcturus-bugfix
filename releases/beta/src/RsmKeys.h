// RsmKeys.h - the rotation and position keys of an .rsm model node and
// the lists that hold them (1999 trial, code 004119D0 (trial 004112F0)-00411F90 (trial 00411880)).
//
// CRotKey::Slerp (004119D0 (trial 004112F0)) and CPosKey::Lerp (00411AD0 (trial 004113F0)) are byte for byte
// the later game's (src/ArcExe/rsm_load.cpp) and are shared; the lists are
// the trial's own because they read from a CFileStream (the later game
// reads a CDataFile or CMemFile). This header hides the same-named one in
// src/ArcExe.

#ifndef TRIAL_RSMKEYS_H
#define TRIAL_RSMKEYS_H

#include "Common.h"
#include "Math3d.h"

class CFileStream;

// A rotation key, 0x14 bytes: a frame and a unit quaternion.
class CRotKey
{
public:
    CRotKey() {}
    // this = the spherical interpolation from a to b at t (shared code).
    void Slerp(float t, const CRotKey* a, const CRotKey* b, int spin);

    int   frame;    // +0x00
    float x;        // +0x04
    float y;        // +0x08
    float z;        // +0x0C
    float w;        // +0x10
};

// A position key, 0x14 bytes. The last word is read from the file but
// never used.
class CPosKey
{
public:
    CPosKey() {}
    // this = the linear interpolation from a to b at t (shared code).
    void Lerp(float t, const CPosKey* a, const CPosKey* b);

    int   frame;    // +0x00
    float x;        // +0x04
    float y;        // +0x08
    float z;        // +0x0C
    float unused;   // +0x10
};

// The rotation keys of a node (node +0x98).
class CRotKeyList : public std::vector<CRotKey>
{
public:
    // 00411B20 (trial 00411440) (one copy of the code serves both lists): a count, then
    // that many 0x14-byte keys.
    void Load(CFileStream* file);
    // 00411D70 (trial 00411690): the node's rotation at `frame`.
    void Evaluate(int frame, CMatrix3* out);
};

// The position keys of the root node (node +0xA8).
class CPosKeyList : public std::vector<CPosKey>
{
public:
    void Load(CFileStream* file);               // 00411B20 (trial 00411440), the same code as above
    // 00411E80 (trial 004117A0): the root's translation at `frame`.
    void Evaluate(int frame, CMatrix* out);
};

#endif // TRIAL_RSMKEYS_H
