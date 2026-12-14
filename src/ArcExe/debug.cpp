// debug.cpp - the assert back end of the developers' framework.
//
// A failed ASSERT would call AssertFailed(), which writes the report to
// the debugger output and shows a dialog with four buttons: debug,
// ignore once, ignore always and quit. The release build compiled the
// ASSERT macros out, so nothing calls this code; it is linked in but
// never runs.

#include "Common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Debug.h"
#include "App.h"

// What the dialog shows. AssertFailed() fills these before it opens it.
// Zero-initialised so VC6 keeps them in this declaration order, as in the
// original (uninitialised statics are placed by name hash instead).
static char        s_line[12] = { 0 }; // 00E45A50 line number as text
static const char* s_expr = 0;         // 00E45A5C
static const char* s_msg = 0;          // 00E45A60 may be NULL
static const char* s_file = 0;         // 00E45A64 file name without the path

BOOL CALLBACK AssertDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char    path[MAX_PATH];
    char    caption[MAX_PATH + 20];
    char*   program;
    char*   clip;
    char    reportText[1024];
    HGLOBAL memory;

    switch (msg) {
    case WM_INITDIALOG:
        SetWindowTextA(GetDlgItem(hDlg, IDC_ASSERT_FILE), s_file);
        SetWindowTextA(GetDlgItem(hDlg, IDC_ASSERT_LINE), s_line);
        SetWindowTextA(GetDlgItem(hDlg, IDC_ASSERT_EXPR), s_expr);
        SetWindowTextA(GetDlgItem(hDlg, IDC_ASSERT_MESSAGE), s_msg);

        GetModuleFileNameA(NULL, path, MAX_PATH);
        program = strrchr(path, '\\');
        program = program ? program + 1 : path;
        sprintf(caption, "Assert Failed: %s", program);
        SetWindowTextA(hDlg, caption);

        // Put the reportText on the clipboard so a tester can paste it.
        if (OpenClipboard(NULL)) {
            sprintf(reportText,
                    "Application: %s\r\nFilename: %s (%s)\r\n"
                    "Expression: %s\r\nMessage: %s\r\n",
                    program, s_file, s_line, s_expr, s_msg ? s_msg : "");
            memory = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE | GMEM_ZEROINIT,
                               strlen(reportText) + 1);
            if (memory) {
                clip = (char*)GlobalLock(memory);
                strcpy(clip, reportText);
                GlobalUnlock(memory);
                EmptyClipboard();
                SetClipboardData(CF_TEXT, memory);
            }
            CloseClipboard();
            // Bug: after SetClipboardData the clipboard owns the memory,
            // so it must not be freed here; when GlobalAlloc failed this
            // frees NULL. Kept as in the original (the code never runs).
            GlobalFree(memory);
        }
        break;

    case WM_COMMAND:
        // RotP 0x5F7E90 has two `and eax, 0xffff`: the February 2003 Platform
        // SDK LOWORD masks, then the switch promotes the WORD (VC98: one).
        switch (LOWORD(wParam)) {
        case IDC_ASSERT_DEBUG:
            EndDialog(hDlg, 1);
            return TRUE;
        case IDIGNORE:
            EndDialog(hDlg, 2);
            return TRUE;
        case IDYES:         // "ignore always"
            EndDialog(hDlg, 3);
            return TRUE;
        case IDNO:          // "quit"
            EndDialog(hDlg, 4);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

bool __fastcall AssertFailed(const char* expr, const char* msg,
                             const char* file, int line, bool* ignoreAlways)
{
    int   result;
    char  msgBuf[1024];
    DWORD lastError;

    lastError = GetLastError();

    if (g_backBufferLocked) {
        OutputDebugStringA("cannot display error message during lock\n");
        OutputDebugStringA(msg);
        return false;
    }

    s_expr = expr;
    s_msg = msg;

    // "file(line) :" lets a double click in the Visual C++ output window
    // jump to the line.
    sprintf(msgBuf, "%s(%i) : [Assert] (%s) %s\n", file, line, expr, msg ? msg : "");
    OutputDebugStringA(msgBuf);

    s_file = strrchr(file, '\\');
    s_file = s_file ? s_file + 1 : file;
    itoa(line, s_line, 10);

    result = DialogBoxParamA(g_hInstance, MAKEINTRESOURCE(IDD_ASSERT), NULL,
                             AssertDlgProc, 0);
    switch (result) {
    case 3:         // ignore always
        *ignoreAlways = true;
        // fall through
    case 2:         // ignore once
        return false;
    case 1:         // debug
        return true;
    case 4:         // quit
        exit(0);
    }
    SetLastError(lastError);
    return true;
}
