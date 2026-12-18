#include "path.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>
#pragma warning(disable: 4234)
/*
 * Install-path helpers and button-path expansion.
 *
 * A missing disc inf goes through _access, which returns -1 on failure.
 * Disc_Find treats 0 as found.
 */

/* The window procedure fills this in. */
extern HWND g_hwnd;

/* MSVC __strcmpi, called by its OLDNAMES name: the original links
   stricmp.obj near the end of .text, where a library alias resolved in
   a later pass puts it, not after sprintf. */
extern int stricmp(const char *left, const char *right);

EXTERN_C int _access(const char *path, int mode);

int Html_HandlerExists(void)
{
    HKEY key;
    LONG status;

    status = RegOpenKeyExA(HKEY_CLASSES_ROOT,
        "htmlfile\\shell\\open\\command", 0, 0x20019, &key);
    /* Success falls through on the original compiler. This one
       puts the failure first unless the close is the true branch. */
    if (status == 0) {
        RegCloseKey(key);
        return 1;
    }
    return 0;
}

/* The value type is set to 1 (REG_SZ) before the query. A failed open or
   query leaves dst untouched. */
int InstallPath_Read(char *dst, unsigned long dst_size)
{
    HKEY key;
    LONG status;
    DWORD size;
    DWORD type;

    status = RegOpenKeyExA(HKEY_LOCAL_MACHINE,
        "Software\\ProjectArcturus\\Arcturus", 0, 0x20019, &key);
    if (status == 0) {
        size = dst_size;
        type = 1;
        status = RegQueryValueExA(key, "Path", NULL, &type, (LPBYTE)dst, &size);
        if (status == 0) {
            RegCloseKey(key);
            return 1;
        }
        RegCloseKey(key);
    }
    return 0;
}

/* An empty install path, or one that already ends in '\\', is joined with
   "arcturus.exe". Any other path is joined with "\\arcturus.exe".
   The join is an unbounded copy into the 0x104 buffer. */
int Check_Install(void)
{
    char path[0x104];
    const char *suffix;
    FILE *file;

    /* Both failures share one xor eax, eax. An early return keeps
       eax and jumps the other way on this compiler. */
    if (InstallPath_Read(path, 0x104) != 0) {
        if (path[0] == '\0' || path[strlen(path) - 1] == '\\')
            suffix = "arcturus.exe";
        else
            suffix = "\\arcturus.exe";
        strcat(path, suffix);
        file = fopen(path, "rb");
        if (file != 0) {
            fclose(file);
            return 1;
        }
    }
    return 0;
}
#if defined(ARC_RELEASE_KOREAN)
int Disc_Find(int disc_number)
{
    char drives[0x100];
    char arc_name[0x50];
    char volume[0x50];
    char *roots[30];
    int length;
    int nroots;
    int index;
    DWORD component;
    DWORD flags;
    char drive;

    wsprintfA(arc_name, "ARC_DISC%d", disc_number);
    length = GetLogicalDriveStringsA(0xFF, drives);
    nroots = 0;
    roots[nroots++] = drives;
    for (index = 1; index < length - 1; index++) {
        if (drives[index] == '\0') {
            roots[nroots] = drives + index + 1;
            nroots++;
        }
    }
    for (index = 0; index < nroots; index++) {
        if (GetDriveTypeA(roots[index]) == 5) {
            GetVolumeInformationA(roots[index], volume, 0x50, NULL,
                &component, &flags, NULL, 0);
            if (stricmp(volume, "ARC_DVD") == 0) {
                drive = roots[index][0];
                goto found;
            }
            if (stricmp(arc_name, volume) == 0) {
                drive = roots[index][0];
                goto found;
            }
        }
    }
    return -1;
found:
    return drive;
}
#else

/* Walks GetLogicalDriveStringsA. Drive type 5 is DRIVE_CDROM. A match is
   a volume label "ARC_DVD" (case-insensitive) or a readable
   "<root>disk1\\ARC_DVD.inf". The return is the drive letter, sign-extended
   from the first byte of that root ("D:\\" yields 'D').

   disc_number is pushed by both callers and never loaded. The %DISK digit
   is used only in the prompt text, not here. */
int Disc_Find(int disc_number)
{
    char drives[0x200];
    char arc_name[0x50];
    char volume[0x50];
    char inf[0x104];
    char *roots[64];
    DWORD length;
    int nroots;
    int index;
    DWORD component;
    DWORD flags;
    char drive;

    (void)disc_number;
#if defined(ARC_RELEASE_JPCD)
    wsprintfA(arc_name, "ARC_GAME");
#else

    /* The original wsprintfA's the literal into arc_name and compares that.
       A failed drive-list call still probes roots[0]. The 64 pointer slots
       are not tested, so a longer list spills into the inf buffer. */
    wsprintfA(arc_name, "ARC_DVD");
#endif
    length = GetLogicalDriveStringsA(0x200, drives);
    roots[0] = drives;
    nroots = 1;
    /* index is 1 before the test, so the copy into the loop register
       sits in front of the jle instead of being sunk into the body. */
    index = 1;
    if (index < (int)length - 1) {
        do {
            if (drives[index] == '\0') {
                roots[nroots] = drives + index + 1;
                nroots = nroots + 1;
            }
            index = index + 1;
        } while (index < (int)length - 1);
    }

    index = 0;
    while (index < nroots) {
        if (GetDriveTypeA(roots[index]) == 5) {
            memset(volume, 0, 0x50);
            GetVolumeInformationA(roots[index], volume, 0x50, NULL,
                &component, &flags, NULL, 0);
            if (stricmp(volume, arc_name) == 0) {
                drive = roots[index][0];
                goto found;
            }
            sprintf(inf, "%sdisk1\\%s.inf", roots[index], arc_name);
            if (_access(inf, 0) == 0) {
                drive = roots[index][0];
                goto found;
            }
        }
        index = index + 1;
    }
    return -1;
    /* One exit for both matches, with the letter in a char: the compiler
       copies this return into both paths, loading the byte into al
       before the pops and widening it after. */
found:
    return drive;
}
#endif
