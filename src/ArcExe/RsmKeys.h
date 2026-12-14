// RsmKeys.h - the rotation and position keys of an .rsm model node and
// the lists that hold them.

#ifndef ARC_RSMKEYS_H
#define ARC_RSMKEYS_H

#include <vector>
#include "Math3d.h"

class CDataFile;
class CMemFile;

// A rotation key: a frame and a unit quaternion.
class CRotKey
{
public:
    CRotKey() {}                                        // 0040C7D0
    CRotKey(int f, float ax, float ay, float az, float aw)  // 0040C7E0
    {
        frame = f;
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }

    void Slerp(float t, const CRotKey* a, const CRotKey* b, int spin);

    int   frame;    // +0x00
    float x;        // +0x04
    float y;        // +0x08
    float z;        // +0x0C
    float w;        // +0x10
};

// A position key. The last word is read from the file but never used.
class CPosKey
{
public:
    // The empty constructor has the same bytes as CVector's, so the
    // linker kept only one copy.
    CPosKey() {}
    CPosKey(int f, float ax, float ay, float az)        // 0040C840
    {
        frame = f;
        x = ax;
        y = ay;
        z = az;
    }

    void Lerp(float t, const CPosKey* a, const CPosKey* b);

    int   frame;    // +0x00
    float x;        // +0x04
    float y;        // +0x08
    float z;        // +0x0C
    float unused;   // +0x10
};

// The rotation keys of a node.
class CRotKeyList : public std::vector<CRotKey>
{
public:
    void Load(CDataFile* file);
    void Load(CMemFile* file);
    void Add(int frame, float x, float y, float z, float angle);
    void Clear();
    void Evaluate(int frame, CMatrix3* out);
};

// The position keys of the root node.
class CPosKeyList : public std::vector<CPosKey>
{
public:
    void Add(int frame, float x, float y, float z);
    void Clear();
    void Evaluate(int frame, CMatrix* out);
    void Load(CDataFile* file);
    void Load(CMemFile* file);
};

#endif // ARC_RSMKEYS_H
