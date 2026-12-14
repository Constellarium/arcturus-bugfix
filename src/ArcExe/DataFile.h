// DataFile.h - CDataFile, a file opened from disk or from the game's
// packed data. Resource loaders such as CWave::LoadFile use it on the stack.

#ifndef ARC_DATAFILE_H
#define ARC_DATAFILE_H

#include "Common.h"

#include "File.h"

// The current resource folder, relative to the base folder g_basePath.
// Starts as "\\".
extern char g_currentDir[40];

// Make this folder (under data\) the current resource folder.
void __fastcall SetCurrentDir(const char* folder);

class CDataFile                         // 0x18 bytes
{
public:
    CDataFile();                        // 0043A2D0
    ~CDataFile();                       // 0043A2F6

    // Mode 0 reads through the VFS (loose file or PAK); mode bit 0 creates
    // a file on disk for writing. Returns 0 when the file cannot be opened.
    int  Open(const char* name, int mode);
    int  Read(void* buffer, int count);
    void Write(const void* buffer, DWORD count);
    void Close();
    // whence is as for fseek.
    void Seek(int offset, int whence);
    int  Size();

    std::string m_path;     // +0x00
    HANDLE      m_handle;   // +0x10
    cFile*      m_packed;   // +0x14
};

#endif // ARC_DATAFILE_H
