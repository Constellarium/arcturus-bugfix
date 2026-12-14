// animkeys.cpp - the key lists of an .rsm node (004119D0 (trial 004112F0)-00411F90 (trial 00411880)).
//
// CRotKey::Slerp (004119D0 (trial 004112F0)) and CPosKey::Lerp (00411AD0 (trial 004113F0)) are the later
// game's code, byte for byte (src/ArcExe/rsm_load.cpp) and so are not
// repeated here; what follows is the part that reads from a CFileStream.

#include "Common.h"
#include "RsmKeys.h"
#include "FileStream.h"

void CRotKeyList::Load(CFileStream* file)
{
    // 00411B20 (trial 00411440). The binary has one copy of this code and both lists call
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
    // 00411B20 (trial 00411440) (the same bytes as CRotKeyList::Load)
    int count;
    file->Read(&count, 4);
    for (int i = 0; i < count; i++)
    {
        CPosKey key;
        file->Read(&key, sizeof(CPosKey));
        push_back(key);
    }
}

// adapted from src/ArcExe rsm_load.cpp (evidence: 00411D70) CRotKeyList::Evaluate:
// the later body as it is (identity and return when both keys are w == 1; i == 0 reads the
// key before the array).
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
            // BUG-RES-011: when the first key is already later than the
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

void CPosKeyList::Evaluate(int frame, CMatrix* out)
{
    // 00411E80 (trial 004117A0). An empty list gives the identity. Otherwise the first key
    // after `frame` ends the search and the translation is interpolated
    // from the key before it (for a frame before the first key that is
    // the key before the array, the same bug as in CRotKeyList::Evaluate).
    // When no key is later than `frame` the matrix is not written at all.
    // (the empty test first and the key on the left, as the Beta bytes.)
    if (size() == 0)
    {
        out->SetIdentity();                         // trial 00412710
        return;
    }
    for (unsigned int i = 0; i < size(); i++)
    {
        if ((*this)[i].frame > frame)
        {
            const CPosKey* a = &(*this)[i - 1];
            const CPosKey* b = &(*this)[i];
            float t = (float)(frame - a->frame) / (float)(b->frame - a->frame);
            CPosKey key;
            key.Lerp(t, a, b);
            out->SetTranslation(key.x, key.y, key.z);   // trial 00412730: identity with the translation row set
            return;
        }
    }
}
