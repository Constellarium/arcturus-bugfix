// save_res.cpp - the compressed .sav streams.
//
// The save image is compressed with LZSS: groups of eight items, each
// group led by a flag byte (bit set = a match, two bytes: 12-bit
// distance, 4-bit length - 2; bit clear = one literal byte). The window
// is 4096 bytes and a match is 2 to 17 bytes long.
//
// The compressor finds matches through a hash of the next two bytes:
// buckets[hash] is the newest position with that pair, chain[] links each
// position to the next older one, and chainNext[] the other way, so that
// a position can be unlinked when it leaves the window.
//


#include "SaveStream.h"

CSaveReader::CSaveReader(const char* path)
{
    m_start = 0;
    m_pos = 0;
    m_read = 0;
    m_size = 0;
    // BUG-SAVE-011: the reader does not check that the file opened.
    m_file = fopen(path, "rb");
    if (m_file)
        fread(&m_size, 4, 1, m_file);
}

CSaveReader::~CSaveReader()
{
    // BUG-SAVE-011: the reader does not check that the file opened.
    if (m_file)
        fclose(m_file);
}

// Decodes one group (a flag byte and up to eight items) into the ring.
//
// A match is copied in pieces that do not cross the end of the ring,
// with memcpy. VC6's memcpy behaves like memmove, so a match
// whose distance is shorter than its length (an overlapping LZ77 repeat)
// copies the old ring bytes instead of repeating the new ones. The game's
// compressor never emits such a match (it only accepts j + length <= i),
// so its own saves always decode correctly.
void CSaveReader::Fill()
{
    WORD left;
    WORD bit;
    WORD from;
    WORD bitflags;
    WORD piece;

    m_start = m_pos;
    bitflags = fgetc(m_file);
    for (bit = 0; bit < 8; bit++, bitflags >>= 1)
    {
        if (bitflags & 1)
        {
            fread(&from, 2, 1, m_file);
            left = (from >> 12) + 2;
            from = m_pos - (from & 0xFFF);
            while (left > 0)
            {
                piece = min(min(left, 0x2000 - (m_pos & 0x1FFF)),
                            0x2000 - (from & 0x1FFF));
                memcpy(m_ring + (m_pos & 0x1FFF), m_ring + (from & 0x1FFF), piece);
                m_pos += piece;
                from += piece;
                left -= piece;
            }
        }
        else
        {
            m_ring[m_pos & 0x1FFF] = fgetc(m_file);
            m_pos++;
        }
    }
    if (m_pos > m_size)
        m_pos = m_size;
}

// Copies n bytes of the raw image to dst, decoding groups as needed.
void CSaveReader::Read(BYTE* dst, int n)
{
    int done;
    int piece;

    n = min(m_size - m_read, n);
    done = 0;
    while (done < n)
    {
        if (m_read >= m_pos)
            Fill();
        piece = min(min(n - done, m_pos - m_read), 0x2000 - (m_read & 0x1FFF));
        memcpy(dst + done, m_ring + (m_read & 0x1FFF), piece);
        m_read += piece;
        done += piece;
    }
}

// Bug: the fopen result is not checked. If the file cannot be
// created, m_file is NULL and the first fwrite in the destructor crashes.
CSaveWriter::CSaveWriter(const char* path)
{
    for (unsigned i = 0; i < 256; i++)
        m_blocks[i] = 0;
    m_size = 0;
    m_taken = 0;
    m_file = fopen(path, "wb");
}

CSaveWriter::~CSaveWriter()
{
    // BUG-SAVE-011: the writer does not check that the file opened.
    if (m_file)
    {
        fwrite(&m_size, 4, 1, m_file);
        Compress();
        fclose(m_file);
    }
    for (unsigned i = 0; i < 256; i++)
    {
        if (m_blocks[i])
        {
            delete[] m_blocks[i];
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            m_blocks[i] = 0;
#endif
        }
    }
}

// Appends n bytes to the image.
//
// Bug: the block index m_size / 5000 is not checked against the
// 256 entries of m_blocks. An image over 1 280 000 bytes would write past
// the table (into m_file first). The game's saves are far smaller.
void CSaveWriter::Write(const BYTE* src, int n)
{
    int done;
    int chunk;

    done = 0;
    while (n > 0)
    {
        // BUG-SAVE-012: the save writer indexes past its 256 blocks.
        int blk = m_size / 5000;
        if (blk >= 256)
            break;
        chunk = min(5000 - m_size % 5000, n);
        if (!m_blocks[blk])
            m_blocks[blk] = new BYTE[5000];
        memcpy(m_blocks[blk] + m_size % 5000, src + done, chunk);
        m_size += chunk;
        n -= chunk;
        done += chunk;
    }
}

// Hands up to n bytes of the image to the compressor; returns how many.
int CSaveWriter::Take(BYTE* dst, int n)
{
    int done;
    int chunk;

    done = 0;
    while (n > 0)
    {
        chunk = min(min(5000 - m_taken % 5000, n), m_size - m_taken);
        memcpy(dst + done, m_blocks[m_taken / 5000] + m_taken % 5000, chunk);
        n -= chunk;
        done += chunk;
        m_taken += chunk;
        if (m_taken == m_size)
            break;
    }
    return done;
}

struct SaveItem
{
    WORD code;      // the distance of a match, or the literal byte
    BYTE len;       // 1 for a literal, 2..17 for a match
};

// Compresses the image into m_file. buf holds 15 000 bytes of the image
// from position offset on; when the position gets more than 10 000 bytes
// in, the last 10 000 bytes move down and 5 000 more are taken.
//
// Not a fault in practice: at the last position of the image the hash
// reads buf[i + 1 - offset], one byte past the data. The hash entry it
// makes is never used for a match (i + length <= size fails), so the
// output does not depend on it.
void CSaveWriter::Compress()
{
    int idx;
    int size;
    int chain[4096];
    BYTE buf[15000];
    int dist;
    int offset;
    int bestLen;
    int i;
    int j;
    int buckets[65536];
    int cur;
    int hash;
    SaveItem block[8];
    int chainNext[4096];

    for (i = 0; i < 65536; i++)
        buckets[i] = -1;
    for (i = 0; i < 4096; i++)
        chain[i] = -1;

    size = Take(buf, 15000);
    i = 0;
    offset = 0;
    for (idx = 0; i < size; idx = (idx + 1) & 7)
    {
        if (i - offset > 10000)
        {
            offset += 5000;
            memcpy(buf, buf + 5000, 10000);
            size += Take(buf + 10000, 5000);
        }

        // Find the longest earlier match within the window.
        hash = buf[i - offset] | (buf[i + 1 - offset] << 8);
        j = buckets[hash];
        bestLen = 1;
        for (; j != -1; j = chain[j & 0xFFF])
        {
            if (i + bestLen <= size && j + bestLen <= i && j > i - 0x1000 &&
                memcmp(buf + i - offset, buf + j - offset, bestLen) == 0)
            {
                for (cur = bestLen;
                     i + cur < size && cur < 17 && j + cur < i &&
                     buf[i + cur - offset] == buf[j + cur - offset];
                     cur++)
                    ;
                if (cur > bestLen)
                {
                    dist = i - j;
                    bestLen = cur;
                    if (cur == 17)
                        break;
                }
            }
        }

        if (bestLen >= 2)
        {
            block[idx].code = dist;
            block[idx].len = bestLen;
        }
        else
        {
            block[idx].code = buf[i - offset];
            block[idx].len = 1;
        }

        // Advance over the item, updating the hash chains.
        for (j = 0; j < block[idx].len; j++, i++)
        {
            if (i >= 0x1000)
            {
                // Unlink the position that leaves the window.
                hash = buf[i - 0x1000 - offset] | (buf[i - 0xFFF - offset] << 8);
                bestLen = buckets[hash];
                if (bestLen == i - 0x1000)
                    buckets[hash] = -1;
                else
                    chain[chainNext[(i - 0x1000) & 0xFFF] & 0xFFF] = -1;
            }
            hash = buf[i - offset] | (buf[i + 1 - offset] << 8);
            if (buckets[hash] != -1)
                chainNext[buckets[hash] & 0xFFF] = i;
            chain[i & 0xFFF] = buckets[hash];
            buckets[hash] = i;
        }

        if (idx == 7)
        {
            for (j = 0, dist = 0; j < 8; j++)
                if (block[j].len > 1)
                    dist |= 1 << j;
            fwrite(&dist, 1, 1, m_file);
            for (j = 0; j < 8; j++)
            {
                if (block[j].len > 1)
                {
                    bestLen = block[j].code + ((block[j].len - 2) << 12);
                    fwrite(&bestLen, 2, 1, m_file);
                }
                else
                {
                    bestLen = block[j].code;
                    fwrite(&bestLen, 1, 1, m_file);
                }
            }
        }
    }

    // The last, partial group.
    if (idx > 0)
    {
        for (j = 0, dist = 0; j < idx; j++)
            if (block[j].len > 1)
                dist |= 1 << j;
        fwrite(&dist, 1, 1, m_file);
        for (j = 0; j < idx; j++)
        {
            if (block[j].len > 1)
            {
                bestLen = block[j].code + ((block[j].len - 2) << 12);
                fwrite(&bestLen, 2, 1, m_file);
            }
            else
            {
                bestLen = block[j].code;
                fwrite(&bestLen, 1, 1, m_file);
            }
        }
    }
}
