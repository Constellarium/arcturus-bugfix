// PlaneConsts.h - the projection depth-range constants, without pulling in
// CRC or CDepthSprite.
//
// Same three floats as RC.h. DepthFromRhw is here because its presence makes
// the unoptimised compiler emit these constants even when nothing uses them.
// Files that need those copies, but must not pull in CRC's template code,
// include this header. The original executable has 58 copies.

#ifndef ARC_PLANE_CONSTS_H
#define ARC_PLANE_CONSTS_H

const float FAR_PLANE  = 1000.0f;
const float CLIP_NEAR  = 10.0f;
const float NEAR_PLANE = 9.9999f;

inline float __stdcall DepthFromRhw(float rhw)
{
    if (1.0f / rhw < NEAR_PLANE)
        return CLIP_NEAR;
    if (1.0f / rhw > FAR_PLANE)
        return FAR_PLANE;
    return FAR_PLANE / (FAR_PLANE - NEAR_PLANE) * (1.0f - NEAR_PLANE * rhw);
}

#endif
