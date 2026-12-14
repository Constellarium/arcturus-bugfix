// File.h - cFile, the stream base of the virtual file system.
//
// cFile and its subclasses (cFileDefault, cFileRaw, cFilePacked, cFileLZ)
// are named by RTTI.

#ifndef ARC_FILE_H
#define ARC_FILE_H

#include <io.h>
#include <string.h>

// The smaller and the larger of two values,
// compiled as separate __fastcall functions (copies in this TU only). They
// are templates: the original has them after all other inline
// functions, where the compiler puts template instances.
template<class T> inline T __fastcall Min(T a, T b) { return a > b ? b : a; }
template<class T> inline T __fastcall Max(T a, T b) { return a < b ? b : a; }

class cFile                             // vtable 0063B668
{
public:
    virtual ~cFile() {}                 // 00468530, slot 0
    // slot 1: copy up to count bytes into buffer; returns the count read.
    virtual int Read(void* buffer, int count) = 0;
    // slot 2: one byte, or -1 at the end.
    virtual int GetByte() = 0;
    // slot 3: move the read position (whence 0 = start, 1 = current,
    // 2 = end). No caller uses a result, and the buffered streams return
    // none.
    virtual void Seek(int offset, int whence) = 0;
    // slot 4: the read position.
    virtual int Tell() = 0;

    // The size of the file in bytes. The linker folded this getter with
    // the vector begin() of the same body.
    int GetSize() { return m_size; }

    int m_size;                         // +0x04
};

// One directory record of a PAK archive, as it is kept in memory.
struct PakEntry
{
    char type;                          // +0x00: 0 stored, 1 LZSS, 2 folder
    char unused;                        // +0x01
    unsigned short next;                // +0x02: next index in the bucket
    int offset;                         // +0x04: from the start of the PAK
    int stored;                         // +0x08: size in the PAK
    int size;                           // +0x0C: size after decoding
    char name[1];                       // +0x10: nameLength + 1 bytes
};

// A mounted PAK archive (0x214 bytes). The archives form a list from
// g_archives; the newest one is at the head.
struct PakArchive
{
    int count;                          // +0x000: number of entries
    cFile* file;                        // +0x004: the PAK file itself
    int pos;                            // +0x008: read position of file
    unsigned short bucket[256];         // +0x00C: hash chains (unused)
    PakEntry** entries;                 // +0x20C: entries[0] owns the block
    PakArchive* next;                   // +0x210
};

// An archive file opened from disk: unbuffered, straight to the CRT.
// All of its functions are inline.
class cFileDefault : public cFile       // vtable 0063B650
{
public:
    cFileDefault(int fd) { m_fd = fd; }
    virtual ~cFileDefault() { close(m_fd); }
    virtual int Read(void* buffer, int count)
    {
        return read(m_fd, buffer, count);
    }
    virtual int GetByte()
    {
#if defined(ARC_RELEASE_ROTP)
        // RotP 0x463FD0: a one-byte local at ebp-1, then one `and eax, 0xff`.
        unsigned char c;
        return Read(&c, 1) ? c : -1;
#else
        int c;
        return Read(&c, 1) ? (c & 0xFF) : -1;
#endif
    }
    virtual void Seek(int offset, int whence) { lseek(m_fd, offset, whence); }
    virtual int Tell() { return tell(m_fd); }

    int m_fd;                           // +0x08
};

// A loose file on disk, read through a buffer. The buffer is filled from
// its end, so m_bufPos == m_bufSize means "empty".
class cFileRaw : public cFile           // vtable 0063B6B0
{
public:
    cFileRaw(int fd, int bufferSize);
    virtual ~cFileRaw();
    virtual int Read(void* buffer, int count);
    virtual int GetByte();
    virtual void Seek(int offset, int whence);
    virtual int Tell();

    // Read the next part of the file into the end of the buffer.
    void Refill()
    {
        if (m_filePos < m_size) {
            int n = Min(m_size - m_filePos, m_bufSize);
            m_bufPos = m_bufSize - n;
            m_bufStart = m_filePos;
            m_filePos += read(m_fd, m_buffer + m_bufPos, n);
        } else {
            m_bufPos = m_bufSize;
        }
    }

    int m_bufPos;                       // +0x08: next byte in the buffer
    int m_filePos;                      // +0x0C: file position after it
    int m_bufStart;                     // +0x10: file position of the data
    int m_bufSize;                      // +0x14
    char* m_buffer;                     // +0x18
    int m_fd;                           // +0x1C
};

// A stored (type 0) PAK entry, read through a buffer from the shared
// archive stream.
class cFilePacked : public cFile        // vtable 0063B680
{
public:
    cFilePacked(PakArchive* archive, PakEntry* entry, int bufferSize);
    virtual ~cFilePacked();
    virtual int Read(void* buffer, int count);
    virtual int GetByte();
    virtual void Seek(int offset, int whence);
    virtual int Tell();

    // Read the next part of the entry. The archive stream is
    // shared by all entries, so it is moved only if another entry has
    // used it since.
    void Refill()
    {
        if (m_filePos < m_start + m_stored) {
            if (m_archive->pos != m_filePos)
                m_archive->file->Seek(m_filePos, 0);
            int n = Min(m_bufSize, m_stored - (m_filePos - m_start));
            m_bufPos = m_bufSize - n;
            m_bufStart = m_filePos;
            m_filePos += m_archive->file->Read(m_buffer + m_bufPos, n);
            m_archive->pos = m_filePos;
        } else {
            m_bufPos = m_bufSize;
        }
    }

    char* m_buffer;                     // +0x08
    int m_bufPos;                       // +0x0C
    int m_start;                        // +0x10: entry offset in the PAK
    int m_bufStart;                     // +0x14
    int m_stored;                       // +0x18
    int m_filePos;                      // +0x1C: PAK position after buffer
    int m_bufSize;                      // +0x20
    PakArchive* m_archive;              // +0x24
    PakEntry* m_entry;                  // +0x28
};

// A compressed (type 1) PAK entry. cFilePacked delivers the compressed
// bytes; Decode turns them into an 8 KB ring window.
class cFileLZ : public cFilePacked      // vtable 0063B698
{
public:
    cFileLZ(PakArchive* archive, PakEntry* entry, int bufferSize);
    // No destructor is declared: the generated one does not
    // store the vtable pointer.
    virtual int Read(void* buffer, int count);
    virtual int GetByte();
    virtual void Seek(int offset, int whence);
    virtual int Tell();

    // Decode one group of eight literals or copies.
    void Decode()
    {
        // All locals at the top: VC6 places them by name (size, flag,
        // from, bit, left from the top down).
        unsigned short size;
        unsigned short flag;
        unsigned short from;
        unsigned short left;
        unsigned short bit;
        m_prevEnd = m_end;
        flag = (unsigned short)cFilePacked::GetByte();
        for (bit = 0; bit < 8; bit++, flag >>= 1) {
            if (flag & 1) {
                // The token is reused as the copy source.
                cFilePacked::Read(&from, 2);
                left = (from >> 12) + 2;
                from = m_end - (from & 0xFFF);
                while (left > 0) {
                    // Chunks stop at the end of the ring only; an
                    // overlapping copy is not split.
                    size = Min(Min((int)left, 0x2000 - (m_end & 0x1FFF)),
                               0x2000 - (from & 0x1FFF));
                    memcpy(m_window + (m_end & 0x1FFF),
                           m_window + (from & 0x1FFF), size);
                    m_end += size;
                    from += size;
                    left -= size;
                }
            } else {
                m_window[m_end & 0x1FFF] = (char)cFilePacked::GetByte();
                m_end++;
            }
        }
        if (m_end > m_size)
            m_end = m_size;
    }

    int m_pos;                          // +0x2C: read position
    int m_end;                          // +0x30: decoded end
    int m_prevEnd;                      // +0x34: decoded end before the
                                        //        last Decode
    char m_window[0x2000];              // +0x38
};

// Open a file from disk or from a mounted PAK archive. Returns
// 0 when it is found in neither.
// VfsOpen and VfsClose are __cdecl (callers push the arguments and pop
// them), unlike the /Gr default of the project.
cFile* __cdecl VfsOpen(const char* path, int bufferSize);
// Delete a stream (does nothing for 0).
void __cdecl VfsClose(cFile* file);

#endif // ARC_FILE_H
