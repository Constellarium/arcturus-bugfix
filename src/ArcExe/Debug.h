// Debug.h - the assert reporter.

#ifndef ARC_DEBUG_H
#define ARC_DEBUG_H

#include <windows.h>

// The control and button IDs of the assert dialog (resource 0x66).
#define IDD_ASSERT          0x66
#define IDC_ASSERT_FILE     1000
#define IDC_ASSERT_EXPR     1001
#define IDC_ASSERT_MESSAGE  1002
#define IDC_ASSERT_LINE     1003
#define IDC_ASSERT_DEBUG    1004

// Reports a failed assert. Returns true when the caller should break into
// the debugger, and sets *ignoreAlways when the user chose "ignore always".
// No code in the shipped game calls it.
bool __fastcall AssertFailed(const char* expr, const char* msg,
                             const char* file, int line, bool* ignoreAlways);

#endif // ARC_DEBUG_H
