// arcexe_pch.h - stand-in precompiled header for the ArcExe build (b66).
//
// Built with /Yc from arcexe_pch.cpp and force-included with /FI + /Yu
// into every ArcExe TU that has no "// build flags:" line of its own.
// It is empty on purpose: what the original's precompiled header held is
// not known, and the only effect we can measure does not depend on it.
// When VC6 SP5 compiles a TU against any precompiled header, the
// uninitialised part of the TU's .bss comes out in reverse declaration
// order instead of name-hash order; zero-initialised data keeps its
// declaration order. The original shows that layout (for example every
// TU with several class registrars has them in exact reverse source
// order). An empty header changes nothing else in any object: code,
// .data, .rdata and section order are byte-identical with and without
// it. See notes/toolchain/ArcExe/batch66-pch-bss-order.md.
//
// STAND-IN (adopted on master b70; first tried on branch exp/b67-pch-amstream).
// The header holds
// <windows.h> and <amstream.h>. Measured: these add no code and no data to
// any object, but VC6's label counter counts their declarations, so
// session.cpp's $SG labels after CMagicTable::GetCount pass 100000
// ($SG105169), its COMDAT checksum becomes deviant and LINK keeps a
// separate copy, as the original does at 005DAAB0 (.text -0x30 -> -0x20).
// <amstream.h> is a header the game uses (cmovieframe). That the original
// PCH held exactly these two is NOT known; any header set with about
// 10 000+ more declarations and no inline C++ gives the same image.
// b70 measurement on top of the exact .rdata: every section's
// same-position diff against the DVD drops (.text 2 197 882 -> 2 197 636,
// .rdata 17 534 -> 17 492, .data 949 -> 948, .reloc 98 138 -> 97 604),
// .text 0x23914E -> 0x23915E (DVD 0x23917E). The content is unowned: only
// the label count (9 949..46 620 more) is evidenced by the DVD.
#include <windows.h>
#include <amstream.h>
