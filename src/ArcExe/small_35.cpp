// small_35.cpp - the out-of-line constructor and destructor of CBoundBox.

#include "Common.h"
#include "BoundBox.h"

// Empty on purpose: the member vectors construct themselves, and the
// callers fill the box in afterwards.
CBoundBox::CBoundBox()
{
}

CBoundBox::~CBoundBox()
{
}
