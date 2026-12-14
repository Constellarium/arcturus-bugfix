// animkeys.cpp - the key lists of an .rsm node (004112F0-00411880).
//
// CRotKey::Slerp (004112F0) and CPosKey::Lerp (004113F0) are the later
// game's code, byte for byte (src/ArcExe/rsm_load.cpp) and so are not
// repeated here; what follows is the part that reads from a CFileStream.

#include "Common.h"
#include "RsmKeys.h"
#include "FileStream.h"

void CRotKeyList::Load(CFileStream* file)
{
    // 00411440. The binary has one copy of this code and both lists call
    // it (the node's rotation list at +0x98 and the root's position list
    // at +0xA8 have the same 0x14-byte records, so the compiler merged
    // the two instantiations). Each record is pushed back one by one.
    int count;
    file->Read(&count, 4);
    for (int i = 0; i < count; i++)
    {
        CRotKey key;
        file->Read(&key, sizeof(CRotKey));
        push_back(key);
    }
}

void CPosKeyList::Load(CFileStream* file)
{
    // 00411440 (the same bytes as CRotKeyList::Load)
    int count;
    file->Read(&count, 4);
    for (int i = 0; i < count; i++)
    {
        CPosKey key;
        file->Read(&key, sizeof(CPosKey));
        push_back(key);
    }
}

void CRotKeyList::Evaluate(int frame, CMatrix3* out)
{
    // 00411690. Find the first key after `frame` and interpolate between it
    // and the key before it.
    //
    // Two things here look like bugs and are kept as they are:
    //  - when both keys of the pair are identity rotations (w == 1) the
    //    matrix is set to identity but the loop does not return; it goes on
    //    to the next key and does the same test again, so the result is
    //    whatever the last pass leaves;
    //  - for a frame before the first key and a list with a single key
    //    the code reads the key before the array.
    for (unsigned int i = 0; ; i++)
    {
        if (&(*this)[0] == 0 || size() == 0)
            return;
        if (size() <= i)
            return;

        if (frame < (*this)[i].frame)
        {
            if ((*this)[i - 1].w != 1.0f || (*this)[i].w != 1.0f)
            {
                CRotKey q;
                if (i == 0 && size() > 1)
                {
                    // Before the first key: the first key itself.
                    q.Slerp(0.0f, &(*this)[0], &(*this)[1], 0);
                    out->FromQuat(q);
                    return;
                }
                const CRotKey* a = &(*this)[i - 1];
                const CRotKey* b = &(*this)[i];
                float t = (float)(frame - a->frame) / (float)(b->frame - a->frame);
                q.Slerp(t, a, b, 0);
                out->FromQuat(q);
                return;
            }
            out->SetIdentity();
        }
    }
}

void CPosKeyList::Evaluate(int frame, CMatrix* out)
{
    // 004117A0. An empty list gives the identity. Otherwise the first key
    // after `frame` ends the search and the translation is interpolated
    // from the key before it (for a frame before the first key that is
    // the key before the array, the same bug as in CRotKeyList::Evaluate).
    // When no key is later than `frame` the matrix is not written at all.
    if (size() != 0)
    {
        for (unsigned int i = 0; i < size(); i++)
        {
            if (frame < (*this)[i].frame)
            {
                const CPosKey* a = &(*this)[i - 1];
                const CPosKey* b = &(*this)[i];
                float t = (float)(frame - a->frame) / (float)(b->frame - a->frame);
                CPosKey key;
                key.Lerp(t, a, b);
                out->SetTranslation(key.x, key.y, key.z);   // 00412730: identity with the translation row set
                return;
            }
        }
        return;
    }
    out->SetIdentity();                             // 00412710
}
