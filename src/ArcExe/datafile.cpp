// datafile.cpp - CDataFile, the file object every loader opens its data
// through, and SetCurrentDir.
//
// How a read works: Open(name, 0) turns a name such as "monster.txt"
// into a path below "data/" and the current resource folder, with every
// backslash turned into a slash, and asks the virtual file system for a
// stream. The VFS looks for a loose file first and then in the mounted
// PAK archives. Writing (mode bit 0) bypasses the VFS and creates a plain
// file on disk with CreateFileA; only the screenshot writers use it.

#include "Common.h"
#include "App.h"
#include "DataFile.h"

// The current resource folder, relative to g_basePath. The next data
// item starts 40 bytes later, so the size is 40.
char g_currentDir[40] = "\\";

// BUG-RES-010: initialize m_handle and close write handles in destructor and Close().
CDataFile::CDataFile()
{
    m_handle = INVALID_HANDLE_VALUE;
    m_packed = 0;
}

CDataFile::~CDataFile()
{
    Close();
}

int CDataFile::Open(const char* name, int mode)
{
    // The path is kept for the error box, with a line break after it.
    m_path = name;
    m_path += "\n";

    if (mode == 0) {
        char path[80];
        strcpy(path, "data\\");

        // Inside a sub-folder of the base folder, put the part of the
        // current folder after the base in front of the name (unless the
        // name is already absolute, starting with a backslash).
        if (strcmp(g_currentDir, g_basePath)) {
            if (*name != '\\') {
                char* sub = strstr(g_currentDir, g_basePath);
                strcat(path, sub + strlen(g_basePath));
            }
            strcat(path, name);
        } else
            strcat(path, name);

        // The PAK archives store their names with '/', so convert every
        // '\' ...
        while (strrchr(path, '\\'))
            memcpy(strrchr(path, '\\'), "/", 1);

        // ... and collapse each "//" into "/" (copy the text before it,
        // then the text after its first slash, into a shorter path).
        while (strstr(path, "//")) {
            char shorter[80];
            int n = strstr(path, "//") - path;
            memcpy(shorter, path, n);
            strcpy(shorter + n, path + n + 1);
            strcpy(path, shorter);
        }

        m_packed = VfsOpen(path, 0x20000);
        if (m_packed)
            return 1;
        return 0;
    } else {
        if (mode & 1)
            m_handle = CreateFileA(name, GENERIC_READ | GENERIC_WRITE,
                                   FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, NULL);
        // A non-zero mode without bit 0 tests the handle the constructor
        // never set. No caller passes such a mode.
        if (m_handle != INVALID_HANDLE_VALUE)
            return 1;
        ShowError(m_path.c_str());
        return 0;
    }
}

int CDataFile::Read(void* buffer, int count)
{
    if (m_packed && count)
        return m_packed->Read(buffer, count);
    return 0;
}

void CDataFile::Write(const void* buffer, DWORD count)
{
    DWORD written;
    WriteFile(m_handle, buffer, count, &written, NULL);
}

// BUG-RES-010: close the Windows write handle when closing the file.
void CDataFile::Close()
{
    if (m_packed) {
        VfsClose(m_packed);
        m_packed = 0;
    }
    if (m_handle != INVALID_HANDLE_VALUE) {
        CloseHandle(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
    }
}

// Maps the fseek-style whence to the stream's: anything other than 0
// or 2 becomes 1, from the current position.
void CDataFile::Seek(int offset, int whence)
{
    if (m_packed)
        m_packed->Seek(offset, whence == 0 ? 0 : (whence == 2 ? 2 : 1));
}

// BUG-RES-009: return 0 when neither a VFS stream nor a valid write handle is open.
int CDataFile::Size()
{
    if (m_packed)
        return m_packed->GetSize();
    else if (m_handle != INVALID_HANDLE_VALUE)
        return GetFileSize(m_handle, NULL);
    else
        return 0;
}

// Drops a leading ".\" or "\.\" so that the folder always
// starts with a single backslash.
void __fastcall SetCurrentDir(const char* folder)
{
    if (folder[0] == '.' && folder[1] == '\\')
        strcpy(g_currentDir, folder + 1);
    else if (folder[0] == '\\' && folder[1] == '.' && folder[2] == '\\')
        strcpy(g_currentDir, folder + 2);
    else
        strcpy(g_currentDir, folder);
}
