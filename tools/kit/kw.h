/*
 * kw.h - the few C runtime and Win32 declarations the build kit uses.
 *
 * The kit's helper is compiled by BUILD.bat before any toolchain file has
 * been sorted, so it must not depend on a particular set of headers. This
 * file declares exactly what the helper calls. Everything links against
 * LIBC.LIB, OLDNAMES.LIB and KERNEL32.LIB from any Visual C++ 6.0 copy.
 * Plain C89; compiles with VC6 CL.EXE.
 */
#ifndef KW_H
#define KW_H

typedef unsigned int size_t;
typedef char *va_list;
#define KW_INTSIZEOF(n) ((sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define va_start(ap, v) (ap = (va_list)&v + KW_INTSIZEOF(v))
#define va_end(ap) (ap = (va_list)0)
#define NULL ((void *)0)

#ifdef __cplusplus
extern "C" {
#endif

/* C runtime (LIBC.LIB) */
void *malloc(size_t);
void *realloc(void *, size_t);
void free(void *);
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
int memcmp(const void *, const void *, size_t);
size_t strlen(const char *);
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
int _stricmp(const char *, const char *);
int _strnicmp(const char *, const char *, size_t);
char *strchr(const char *, int);
char *strncat(char *, const char *, size_t);
char *strrchr(const char *, int);
char *strstr(const char *, const char *);
int sprintf(char *, const char *, ...);
int _vsnprintf(char *, size_t, const char *, va_list);
int atoi(const char *);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
void exit(int);
int tolower(int);
int toupper(int);
unsigned long strtoul(const char *, char **, int);

/* Win32 (KERNEL32.LIB) */
typedef void *HANDLE;
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef int BOOL;
#define WINAPI __stdcall
#define KWAPI __declspec(dllimport)
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFUL
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_READONLY 0x01
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_ATTRIBUTE_REPARSE_POINT 0x400
#define DRIVE_REMOVABLE 2
#define DRIVE_FIXED 3
#define DRIVE_CDROM 5
#define FALSE 0
typedef unsigned int UINT;
#define GENERIC_READ 0x80000000UL
#define GENERIC_WRITE 0x40000000UL
#define FILE_APPEND_DATA 0x0004
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define FILE_SHARE_DELETE 4
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_END 2
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define STARTF_USESTDHANDLES 0x100
#define INFINITE 0xFFFFFFFFUL
#define WAIT_OBJECT_0 0
#define MAX_PATH 260

typedef struct { DWORD lo, hi; } KW_FILETIME;
typedef struct {
    DWORD dwFileAttributes;
    KW_FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
    char cFileName[MAX_PATH];
    char cAlternateFileName[14];
} WIN32_FIND_DATAA;
typedef struct {
    DWORD nLength;
    void *lpSecurityDescriptor;
    BOOL bInheritHandle;
} SECURITY_ATTRIBUTES;
typedef struct {
    DWORD cb;
    char *lpReserved, *lpDesktop, *lpTitle;
    DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
    WORD wShowWindow, cbReserved2;
    unsigned char *lpReserved2;
    HANDLE hStdInput, hStdOutput, hStdError;
} STARTUPINFOA;
typedef struct {
    HANDLE hProcess, hThread;
    DWORD dwProcessId, dwThreadId;
} PROCESS_INFORMATION;
typedef struct {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME;

KWAPI HANDLE WINAPI GetStdHandle(DWORD);
KWAPI BOOL WINAPI WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
KWAPI BOOL WINAPI ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
#define HANDLE_FLAG_INHERIT 1
KWAPI BOOL WINAPI SetHandleInformation(HANDLE, DWORD, DWORD);
KWAPI HANDLE WINAPI CreateFileA(const char *, DWORD, DWORD, SECURITY_ATTRIBUTES *, DWORD, DWORD, HANDLE);
KWAPI BOOL WINAPI CloseHandle(HANDLE);
KWAPI DWORD WINAPI GetFileSize(HANDLE, DWORD *);
KWAPI DWORD WINAPI SetFilePointer(HANDLE, long, long *, DWORD);
KWAPI BOOL WINAPI DeleteFileA(const char *);
KWAPI BOOL WINAPI MoveFileA(const char *, const char *);
KWAPI BOOL WINAPI CopyFileA(const char *, const char *, BOOL);
KWAPI BOOL WINAPI CreateDirectoryA(const char *, SECURITY_ATTRIBUTES *);
KWAPI BOOL WINAPI RemoveDirectoryA(const char *);
KWAPI DWORD WINAPI GetFileAttributesA(const char *);
KWAPI BOOL WINAPI SetFileAttributesA(const char *, DWORD);
KWAPI HANDLE WINAPI FindFirstFileA(const char *, WIN32_FIND_DATAA *);
KWAPI BOOL WINAPI FindNextFileA(HANDLE, WIN32_FIND_DATAA *);
KWAPI BOOL WINAPI FindClose(HANDLE);
KWAPI BOOL WINAPI CreateProcessA(const char *, char *, SECURITY_ATTRIBUTES *, SECURITY_ATTRIBUTES *, BOOL, DWORD,
                                 void *, const char *, STARTUPINFOA *, PROCESS_INFORMATION *);
KWAPI DWORD WINAPI WaitForSingleObject(HANDLE, DWORD);
KWAPI DWORD WINAPI WaitForMultipleObjects(DWORD, const HANDLE *, BOOL, DWORD);
KWAPI BOOL WINAPI GetExitCodeProcess(HANDLE, DWORD *);
KWAPI DWORD WINAPI GetEnvironmentVariableA(const char *, char *, DWORD);
KWAPI char *WINAPI GetEnvironmentStrings(void);
KWAPI char *WINAPI GetCommandLineA(void);
KWAPI BOOL WINAPI FreeEnvironmentStringsA(char *);
KWAPI DWORD WINAPI GetFullPathNameA(const char *, DWORD, char *, char **);
KWAPI DWORD WINAPI GetLogicalDrives(void);
KWAPI void WINAPI Sleep(DWORD);
KWAPI DWORD WINAPI GetTickCount(void);
KWAPI DWORD WINAPI GetLastError(void);
KWAPI void WINAPI GetLocalTime(SYSTEMTIME *);
KWAPI DWORD WINAPI GetCurrentProcessId(void);
KWAPI DWORD WINAPI GetModuleFileNameA(HANDLE, char *, DWORD);
KWAPI UINT WINAPI GetDriveTypeA(const char *);
KWAPI UINT WINAPI GetSystemDirectoryA(char *, UINT);
KWAPI BOOL WINAPI GetVolumeInformationA(const char *, char *, DWORD, DWORD *, DWORD *, DWORD *, char *, DWORD);

#ifdef __cplusplus
}
#endif

#endif
