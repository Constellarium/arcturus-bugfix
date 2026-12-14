// FileStream.h - CFileStream, the small file wrapper that every loader in
// the trial uses (name is a placeholder; the binary has no symbol).
//
// 8 bytes: +0 a Win32 file handle, +4 a VFS file (cFile*). A file opened
// for reading goes through VfsOpen and so comes out of data.pak or the
// disk (see vfs.cpp, shared with src/ArcExe). A file opened for writing
// is a plain Win32 handle. Code: 00403150 (trial 00403120)-004033C0 (trial 00403390).

#ifndef TRIAL_FILESTREAM_H
#define TRIAL_FILESTREAM_H

#include "Common.h"

class cFile;

class CFileStream
{
public:
    // Both out of line in filestream.cpp: every loader calls 00403150 (trial 00403120) and the
    // empty destructor (trial 00467B70, the linker's one copy of the empty
    // functions) instead of inlining them.
    CFileStream();                              // 00403150 (trial 00403120) (handle stays unset)
    ~CFileStream();                             // trial 00467B70: empty (callers call Close themselves)
    // 00403160 (trial 00403130). mode 0: open for reading through the VFS, true when the
    // file was found. mode 1 (bit 0): create a disk file for writing. The
    // name is prefixed with the base path (SetBasePath) unless it already
    // contains it, and every '\\' becomes '/' before VfsOpen.
    int  Open(const char* name, unsigned int mode);     // int: callers test eax,eax
    DWORD GetSize();                            // 004033A0 (trial 00403370)
    unsigned int Read(void* buffer, int bytes); // 004032F0 (trial 004032C0)
    void Write(const void* buffer, DWORD bytes);// 00403320 (trial 004032F0)
    void Close();                               // 00403340 (trial 00403310)
    void Seek(int offset, int origin);          // 00403360 (trial 00403330) (0 start, 1 current, 2 end)

    HANDLE m_handle;    // +0x00 write handle
    cFile* m_file;      // +0x04 read side
};

// 004033C0 (trial 00403390): copy a string into the base path buffer (004950C4).
void SetBasePath(const char* path);

#endif // TRIAL_FILESTREAM_H
