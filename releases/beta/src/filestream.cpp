// filestream.cpp - CFileStream (00403150 (trial 00403120)-004033C0 (trial 00403390)). See FileStream.h.

#include "Common.h"
#include "FileStream.h"
#include "File.h"           // cFile, VfsOpen, VfsClose (src/ArcExe, shared)

// 004950C4: the directory the current resource kind lives in, set by
// SetBasePath before a lookup. 004A2168: the data root it is relative to.
char g_basePath[0x100];
char g_dataRoot[0x100];


// 00403150 (trial 00403120)
CFileStream::CFileStream()
{
    m_file = 0;
}

// empty (folded into trial 00467B70)
CFileStream::~CFileStream()
{
}

int CFileStream::Open(const char* name, unsigned int mode)
{
    if (mode != 0)
    {
        if (mode & 1)
            m_handle = CreateFile(name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
                                  NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        return m_handle != INVALID_HANDLE_VALUE;
    }

    // Build "data\<subdirectory><name>" and open it in the VFS.
    char path[80];
    strcpy(path, "data\\");
    if (strcmp(g_basePath, g_dataRoot) != 0)
        strcat(path, strstr(g_basePath, g_dataRoot) + strlen(g_dataRoot));
    strcat(path, name);

    char* slash;
    while ((slash = strrchr(path, '\\')) != NULL)
        *slash = '/';

    m_file = VfsOpen(path, 0x20000);
    return m_file != NULL;
}


unsigned int CFileStream::Read(void* buffer, int bytes)
{
    if (m_file == NULL || bytes == 0)
        return 0;
    return m_file->Read(buffer, bytes);
}

void CFileStream::Write(const void* buffer, DWORD bytes)
{
    WriteFile(m_handle, buffer, bytes, &bytes, NULL);
}

void CFileStream::Close()
{
    if (m_file != NULL)
    {
        VfsClose(m_file);
        m_file = NULL;
    }
}

void CFileStream::Seek(int offset, int origin)
{
    if (m_file == NULL)
        return;
    m_file->Seek(offset, origin == 0 ? 0 : (origin == 2 ? 2 : 1));
}

DWORD CFileStream::GetSize()
{
    if (m_file != NULL)
        return m_file->GetSize();
    return GetFileSize(m_handle, NULL);
}

void SetBasePath(const char* path)
{
    strcpy(g_basePath, path);
}
