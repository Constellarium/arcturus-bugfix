// Common.h - included first by every source file of the 1999 trial
// (ArcturusDx.exe, CD bundle trial). VC6, no C++11.
//
// The include path for this release is
//     releases/trial1999/src ; src/ArcExe
// so a header that is identical in the later game (Object.h, Math3d.h,
// File.h, ...) is taken from src/ArcExe and is not copied here. See
// notes/releases/trial1999.md for which parts are shared.

#ifndef ARC_TRIAL_COMMON_H
#define ARC_TRIAL_COMMON_H

#pragma warning(disable : 4786)

#include <windows.h>
#include <mmsystem.h>
#include <string>
#include <map>
#include <list>
#include <vector>
#include <typeinfo.h>

// Inferred (from the npos loads): the Beta's common header held an inline,
// non-template std::string assignment. VC6 then compiles basic_string::operator=(const
// string&) for the whole unit with npos loaded from memory (the Beta's [00488028]) even
// inside vector<string> template code (CTextRes::Unload 00427E20); in a unit without one
// it folds npos to -1. The Beta folds only in the tokenize unit (Tokenize 0040AB40 and the
// vector<string>::insert copy 0040B2C0), which did not include this header. The helper's
// name and purpose are invented; it is never called, so no code is emitted for it.
inline void CopyString(std::string& to, const std::string& from)
{
    to = from;
}

#endif // ARC_TRIAL_COMMON_H
