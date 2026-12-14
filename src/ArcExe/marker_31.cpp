// marker_31.cpp - a source file that compiles to nothing but the marker pair
// that <string> leaves at the end of every file including it.
//
// <xlocale>, pulled in by <string>, declares the template static
// std::ctype<unsigned short>::id. Including <string> instantiates it and
// emits a small initialiser plus an atexit stub. What else the original
// file held, if anything, cannot be told from the binary.

#include "Common.h"
