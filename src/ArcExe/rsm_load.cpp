// rsm_load.cpp - the rotation and position keys of .rsm model nodes.
//
// An animated .rsm node has a list of rotation keys (frame, quaternion);
// the root node can also have position keys (frame, x, y, z). To pose a
// node at a frame, Evaluate finds the first key later than the frame and
// interpolates between it and the key before: spherically for rotations
// (CRotKey::Slerp), linearly for positions (CPosKey::Lerp). The file also
// has readers for both lists and helpers that build them in code; only
// the readers from memory are called (by the RSM loader).

#include "Common.h"
#include <math.h>
#include "DataFile.h"
#include "MemFile.h"
#include "RsmKeys.h"

void CRotKey::Slerp(float t, const CRotKey* a, const CRotKey* b, int spin)
{
    // The local names fix the stack layout.
    float sinAngle;
    bool  flipped;
    float dot;
    float phi;
    float s0;
    float theta;

    dot = a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
    // Take the shorter arc.
    if (dot < 0.0)
    {
        dot = -dot;
        flipped = true;
    }
    else
    {
        flipped = false;
    }

    // Bug: the threshold is 0.0, so two equal keys (dot = 1) take
    // the slerp path below and divide 0 by sin(0) = 0.
#if defined(ARC_RELEASE_CHINA)
    // China compares with its own double 2033296148.0, read nowhere else,
    // so it always takes the linear path and the bug cannot happen.
    if (1.0 - dot < 2033296148.0)
#else
    if (1.0 - dot < 0.0)
#endif
    {
        // Linear weights; the second weight is t itself.
        s0 = 1.0 - t;
    }
    else
    {
        theta = acos(dot);
        // A constant of its own: a bare 3.141592f would be folded into
        // the copy that DegToRad uses.
        static const float kPi = 3.141592f;
        phi = theta + spin * kPi;
        sinAngle = sin(theta);
        s0 = sin(theta - t * phi) / sinAngle;
        // The argument t is reused for the second weight.
        t = sin(t * phi) / sinAngle;
    }
    if (flipped)
        t = -t;

    // The frame is not written.
    x = s0 * a->x + t * b->x;
    y = s0 * a->y + t * b->y;
    z = s0 * a->z + t * b->z;
    w = s0 * a->w + t * b->w;
}

void CPosKey::Lerp(float t, const CPosKey* a, const CPosKey* b)
{
    float s;

    s = 1.0 - t;
    x = s * a->x + t * b->x;
    y = s * a->y + t * b->y;
    z = s * a->z + t * b->z;
}

// The file format of both lists: an i32 count, then count keys of 0x14
// bytes each.
void CRotKeyList::Load(CDataFile* file)
{
    int count;
    int i;

    file->Read(&count, 4);
    for (i = 0; i < count; i++)
    {
        CRotKey key;
        file->Read(&key, 0x14);
        push_back(key);
    }
}

void CRotKeyList::Load(CMemFile* file)
{
    int count;
    int i;

    file->Read(&count, 4);
    for (i = 0; i < count; i++)
    {
        CRotKey key;
        file->Read(&key, 0x14);
        push_back(key);
    }
}

// Append a rotation of `angle` radians about the axis (x, y, z). The axis
// is not normalised, so it must already have length 1.
void CRotKeyList::Add(int frame, float x, float y, float z, float angle)
{
    float half_angle;
    float vz;
    float vy;
    float sinAngle;
    float vx;
    float cosHalf;

    sinAngle = sin(half_angle = angle / 2.0f);
    vx = x * sinAngle;
    vy = y * sinAngle;
    vz = z * sinAngle;
    cosHalf = cos(half_angle);
    push_back(CRotKey(frame, vx, vy, vz, cosHalf));
}

void CRotKeyList::Clear()
{
    erase(begin(), end());
}

// Set *out to the rotation at `frame`. At or after the last key nothing
// is written, so the matrix keeps its previous value.
void CRotKeyList::Evaluate(int frame, CMatrix3* out)
{
    int     to;
    CRotKey key;
    float   t;
    int     i;
    int     from;

    for (i = 0; i < size(); i++)
    {
        if ((*this)[i].frame > frame)
        {
            // Bug: when the first key is already later than the
            // frame (i = 0), this test reads the w of the element before
            // the array before the i == 0 case below is reached.
            if ((*this)[i - 1].w == 1.0f && (*this)[i].w == 1.0f)
            {
                // Both keys are "no rotation".
                out->SetIdentity();
            }
            else if (i == 0 && size() > 1)
            {
                // Before the first key: the first key's rotation.
                key.Slerp(0.0f, &(*this)[0], &(*this)[1], 0);
                out->FromQuat(key);
            }
            else
            {
                from = (*this)[i - 1].frame;
                to = (*this)[i].frame;
                t = (float)(frame - from) / (to - from);
                key.Slerp(t, &(*this)[i - 1], &(*this)[i], 0);
                out->FromQuat(key);
            }
            break;
        }
    }
}

void CPosKeyList::Add(int frame, float x, float y, float z)
{
    push_back(CPosKey(frame, x, y, z));
}

void CPosKeyList::Clear()
{
    erase(begin(), end());
}

// Set the translation row of *out to the position at `frame`. With no keys
// the whole matrix becomes the identity; at or after the last key nothing
// is written.
void CPosKeyList::Evaluate(int frame, CMatrix* out)
{
    int     to;
    CPosKey key;
    float   t;
    int     i;
    int     from;

    if (size() == 0)
    {
        out->SetIdentity();
        return;
    }
    for (i = 0; i < size(); i++)
    {
        if ((*this)[i].frame > frame)
        {
            // Bug: there is no case for i == 0, so a frame before
            // the first key interpolates with the element before the array.
            from = (*this)[i - 1].frame;
            to = (*this)[i].frame;
            t = (float)(frame - from) / (to - from);
            key.Lerp(t, &(*this)[i - 1], &(*this)[i]);
            out->SetTranslation(key.x, key.y, key.z);
            break;
        }
    }
}

void CPosKeyList::Load(CDataFile* file)
{
    int count;
    int i;

    file->Read(&count, 4);
    for (i = 0; i < count; i++)
    {
        CPosKey key;
        file->Read(&key, 0x14);
        push_back(key);
    }
}

void CPosKeyList::Load(CMemFile* file)
{
    int count;
    int i;

    file->Read(&count, 4);
    for (i = 0; i < count; i++)
    {
        CPosKey key;
        file->Read(&key, 0x14);
        push_back(key);
    }
}
