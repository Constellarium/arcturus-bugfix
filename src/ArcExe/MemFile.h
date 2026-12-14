// MemFile.h - CMemFile, a file read into memory.
//
// The parameter names are the original ones, from the error strings in
// Read and Seek. Several resource loaders read the whole file with Load
// and then parse it with Read and Seek.

#ifndef ARC_MEMFILE_H
#define ARC_MEMFILE_H

#include "Common.h"

class CDataFile;

class CMemFile                          // 0x1C bytes
{
public:
    CMemFile();                         // 00441410
    ~CMemFile();                        // 0044144A
    // Read the whole of an open data file into memory. Only a file opened
    // for reading through the VFS can be loaded; otherwise the result is 0.
    int  Load(CDataFile* file);
    // Copy nCount bytes from the read position. Out of range: an error
    // box, then a second box with the file name, and 0.
    int  Read(void* lpBuf, UINT nCount);
    void Free();
    // Move the read position and return it. nFrom: 0 from the start,
    // 1 from the current position, 2 from the end.
    // RotP, China and the 2001 family return nothing, as RotP's own error
    // string says: "Error in void CMemFile :: Seek".
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    void Seek(LONG lOff, UINT nFrom);
#else
    LONG Seek(LONG lOff, UINT nFrom);
#endif
    int  Size();

    std::string m_name;     // +0x00 the data file's path
    BYTE*       m_data;     // +0x10
    int         m_size;     // +0x14
    int         m_pos;      // +0x18
};

#endif // ARC_MEMFILE_H
