// memfile.cpp - CMemFile, a data file read completely into memory.
//
// The class name and the parameter names come from the game's own error
// strings, for example "Error 1 in CMemFile :: Read(void* lpBuf, UINT nCount)".

#include "Common.h"
#include "App.h"
#include "DataFile.h"
#include "MemFile.h"

CMemFile::CMemFile()
{
    m_data = 0;
    m_pos = 0;
    m_size = 0;
}

CMemFile::~CMemFile()
{
    Free();
}

// Copies the whole file into a new buffer. The file is rewound before and
// after the read, so the caller can still use it. A file opened for
// writing has no VFS stream, and the result is 0 without an error box.
int CMemFile::Load(CDataFile* file)
{
    m_name = file->m_path;
    if (file->m_packed)
    {
        m_data = new BYTE[file->Size()];
        file->Seek(0, 0);
        if (file->m_packed->Read(m_data, file->Size()))
        {
            m_size = file->Size();
            file->Seek(0, 0);
            return 1;
        }
        if (m_data)
        {
            delete[] m_data;
            m_data = 0;
        }
        file->Seek(0, 0);
        return 0;
    }
    return 0;
}

// BUG-RES-013: allow a 0-byte read when m_pos is at m_size.
int CMemFile::Read(void* lpBuf, UINT nCount)
{
    int begin = m_pos;
    int end = m_pos + nCount;
    if (nCount == 0)
    {
        if (begin < 0 || begin > m_size)
        {
            ShowError("Error 1 in CMemFile :: Read(void* lpBuf, UINT nCount)");
            ShowError(m_name.c_str());
            return 0;
        }
        return 1;
    }
    if (begin < 0 || begin >= m_size)
    {
        ShowError("Error 1 in CMemFile :: Read(void* lpBuf, UINT nCount)");
        ShowError(m_name.c_str());
        return 0;
    }
    if (end < 0 || end > m_size)
    {
        ShowError("Error 2 in CMemFile :: Read(void* lpBuf, UINT nCount)");
        ShowError(m_name.c_str());
        return 0;
    }
    memcpy(lpBuf, m_data + begin, nCount);
    m_pos = m_pos + nCount;
    return 1;
}

void CMemFile::Free()
{
    if (m_data)
    {
        delete[] m_data;
        m_data = 0;
        m_size = 0;
        m_pos = 0;
    }
}

// The new position is not range-checked here; Read rejects it later.
// An unknown nFrom shows two error boxes and leaves the position as it is.
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
void CMemFile::Seek(LONG lOff, UINT nFrom)
#else
LONG CMemFile::Seek(LONG lOff, UINT nFrom)
#endif
{
    if (nFrom == 0)
        m_pos = lOff;
    else if (nFrom == 2)
        m_pos = lOff + m_size;
    else if (nFrom == 1)
        m_pos = m_pos + lOff;
    else
    {
        ShowError("Error in void\tCMemFile :: Seek(LONG lOff, UINT nFrom)");
        ShowError(m_name.c_str());
    }
#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
    return m_pos;
#endif
}

int CMemFile::Size()
{
    return m_size;
}
