// SaveStream.h - the compressed .sav file streams.
//
// A .sav file is a 4-byte raw size followed by an LZSS stream. CSaveWriter
// collects the raw save image in memory and compresses it when it is
// destroyed; CSaveReader decompresses it on demand while the loader reads.

#ifndef ARC_SAVESTREAM_H
#define ARC_SAVESTREAM_H

#include "Common.h"
#include <stdio.h>

// The decompressing input. Decoded bytes go into an 8 KB ring that
// doubles as the LZSS window; positions are counted from the start of
// the raw image and masked with 0x1FFF to index the ring.
class CSaveReader
{
public:
    CSaveReader(const char* path);          // 00577950
    ~CSaveReader();                         // 005779C1

    void Fill();                            // 005779DE
    void Read(BYTE* dst, int n);            // 00577C64
    int  GetSize() { return m_size; }       // inline COMDAT 005DAA90

    BYTE  m_ring[0x2000];   // +0x0000  decoded bytes, also the window
    int   m_size;           // +0x2000  raw size, from the file header
    int   m_read;           // +0x2004  bytes handed to the caller
    int   m_pos;            // +0x2008  bytes decoded so far
    int   m_start;          // +0x200C  m_pos at the start of the last group
    FILE* m_file;           // +0x2010
};

// The compressing output. The writer appends the raw image in pieces;
// the destructor writes the size, compresses the whole image into the
// file and frees the blocks.
class CSaveWriter
{
public:
    CSaveWriter(const char* path);          // 00577DE1
    ~CSaveWriter();                         // 00577E4B

    void Write(const BYTE* src, int n);     // 00577EDD
    int  Take(BYTE* dst, int n);            // 00577FD8
    void Compress();                        // 0057810D

    int   m_size;           // +0x000  bytes written
    int   m_taken;          // +0x004  bytes handed to the compressor
    BYTE* m_blocks[256];    // +0x008  5000-byte blocks, allocated on demand
    FILE* m_file;           // +0x408
};

#endif
