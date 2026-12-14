// stdafx.cpp - the object that adds no code and no data.

// build flags: /Ycstdafx.h /Fp..\..\build\jp-dvd\ArcExe\obj\stdafx.pch

// The Rich header of ArcExe.exe counts 103 objects from the VC6 SP5 C++
// compiler, but the code layout has only 102 files with code of their own.
// The 103rd left nothing in the image: no code, no data, no static
// initialiser and no <string> marker pair, so it did not include Common.h.
//
// The file the Visual C++ 6 "Win32 Application" wizard puts in every new
// project fits all of that: StdAfx.cpp, which only includes StdAfx.h to
// build the precompiled header. Its name and its place in the link order
// cannot be read from the binary; it is linked first here. It is built
// with /Yc like the wizard's project, though the object is the same
// without it. act_res uses a precompiled header of its own.

#include "stdafx.h"
