// namemap.cpp - the name map.
//
// It links the names used in map and event scripts ("macroactor", "sound",
// the Korean monster names, ...) to the RTTI class name that the prototype
// map is keyed by. Registrars fill it before WinMain runs; the script
// loader reads it to create actors by name.

#include "Common.h"
#include "Object.h"

// A function-local static, so the map is built on first use: registrars in
// other files can run before this file's own static initialisers, and a
// local static avoids that order problem.
CNameMap* GetNameMap()
{
    static CNameMap s_nameMap;
    return &s_nameMap;
}

// Declared and defined out of line, so the destructor is part of this
// file's own code rather than a shared template copy.
CNameMap::~CNameMap()
{
}
