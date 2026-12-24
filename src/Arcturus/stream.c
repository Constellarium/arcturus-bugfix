#include "stream.h"

#include <new.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The smaller and the larger of two values, as in the game's
   ArcExe/File.h: the same Gravity stream library (cFilePacked /
   cFileLZ there, PackStream / LzStream here, field for field). The
   game's older compiler kept them out of line; here they inline. */
template<class T> inline T __fastcall Min(T a, T b) { return a > b ? b : a; }
template<class T> inline T __fastcall Max(T a, T b) { return a < b ? b : a; }
#pragma warning(disable: 4234)
/*
 * stream.c - the launcher's streams: the raw module stream, Pack_Catalog,
 * Stream_Open, the memory, pack and LZ77 streams, and the buffered file
 * stream. Every stream derives from StreamBase.
 *
 * LZ77: the 0x2c-byte buffered pack reader, and the 0x2038-byte LZ77
 * stream on top of it: the same header, then a consumer cursor, a
 * produced cursor, a group mark, and an 8 KB ring.
 *
 * The compressed bytes sit at the end of a size_hint buffer. The cursor
 * walks toward the capacity. The refill reads from the pack's inner
 * stream when the cursor runs out and the file position is still inside
 * the entry span.
 *
 * A flag byte carries eight tokens, low bit first. A clear bit is a
 * literal. A set bit is a 16-bit token: the low 12 bits are the back
 * distance and the high 4 bits plus 2 are the length. Ring copies are
 * rep movsd then rep movsb, and each chunk ends at the ring boundary.
 * A distance of 1, 2, or 3 copies the dword the CPU read.
 */

/* MSVC CRT. Called by their OLDNAMES names (open, read, lseek, tell,
   close, stricmp): the original places these CRT objects late in .text,
   as the aliases resolve them, not right after _ftol. 0x8000 on _open
   is _O_BINARY; the mode argument is 0, so the open is read-only. */
extern "C" {
extern int open(const char *path, int oflag, int pmode);
extern int read(int handle, void *dst, unsigned int count);
extern long lseek(int handle, long offset, int whence);
extern long tell(int handle);
extern int close(int handle);
extern int stricmp(const char *left, const char *right);
}

/* Two unused 4-byte globals. No surviving code references them, but the
   original stream object's .bss holds 8 bytes in front of g_open_log.
   The names are chosen so the linker's name-hash order puts them there
   (instance/current; g_instance/g_current land elsewhere). */
void *instance;
#if !defined(ARC_RELEASE_KOREAN)
void *current;
#endif

/* The first byte is tested. Nothing writes it. 0x80 bytes: g_pack_list
   follows in the same object, and the CRT .bss starts right after it. */
char g_open_log[0x80];

typedef int MemStream_size_ok[(sizeof(MemStream) == 0x10) ? 1 : -1];

void close_stream(void *stream);

/*
 * 0x20-byte buffered reader.
 * Valid bytes sit at the end of the buffer: buf[cursor .. cap).
 * file_pos is the next file byte after the last _read. buf_pos is the
 * file position of buf[cursor], stored before that read. Tell is
 * file_pos - cap + cursor.
 */

struct BufFile : StreamBase {
    int length;          /* 0x04 */
    int cursor;          /* 0x08 */
    int file_pos;        /* 0x0c */
    int buf_pos;         /* 0x10 */
    int cap;             /* 0x14 */
    unsigned char *buf;  /* 0x18 */
    int handle;          /* 0x1c */
    BufFile(int handle, int cap);
    ~BufFile();
    /* Next part of the file into the end of the buffer; at the end of the
       file the cursor goes to the capacity. cFileRaw::Refill from the
       game's File.h, written in the class; every use is in line (the
       launcher has no out-of-line copy). */
    void Refill()
    {
        if (file_pos < length) {
            int n = Min(length - file_pos, cap);
            cursor = cap - n;
            buf_pos = file_pos;
            file_pos += read(handle, buf + cursor, n);
        } else {
            cursor = cap;
        }
    }
    virtual int Read(void *dst, int count);
    virtual int ReadByte();
    virtual int Seek(int offset, int whence);
    virtual int Tell();
};

typedef int BufFile_size_ok[(sizeof(struct BufFile) == 0x20) ? 1 : -1];

struct PackEntry {
    signed char flag;         /* 0x00, Stream_Open switches on it signed */
    unsigned char unused;     /* 0x01 */
    unsigned short hash_slot; /* 0x02, catalog only */
    int offset;               /* 0x04 file position of the payload */
    int span;                 /* 0x08 compressed byte count */
    int length;               /* 0x0c uncompressed length */
    char name[1];             /* 0x10 */
};

struct PackFile {
    int count;                  /* 0x00 */
    void *inner;                /* 0x04 */
    int cached_pos;             /* 0x08 */
    unsigned short hash[0x100]; /* 0x0c, 0x80 dwords, init 0xffff */
    int pad;                    /* 0x20c, set to 0 */
    struct PackEntry **entries; /* 0x210 */
    struct PackFile *next;      /* 0x214 */
};

class PackStream : public StreamBase {
public:
    int length;                  /* 0x04 */
    unsigned char *buf;          /* 0x08 */
    int cursor;                  /* 0x0c */
    int range_start;             /* 0x10 */
    int buf_pos;                 /* 0x14 file position of the fill */
    int span;                    /* 0x18 */
    int file_pos;                /* 0x1c next file byte */
    int cap;                     /* 0x20 */
    struct PackFile *pack;       /* 0x24 */
    struct PackEntry *entry;     /* 0x28 */
    PackStream(struct PackFile *pack, struct PackEntry *entry,
        unsigned int cap);
    virtual ~PackStream();
    virtual int Read(void *dst, int count);
    virtual int ReadByte();
    virtual int Seek(int offset, int whence);
    virtual int Tell();
    /* Next compressed chunk; a finished span sets the
       cursor to the capacity. Written in the class, as cFilePacked::
       Refill in File.h. PackStream::ReadByte, Read and Seek and the
       literal path of LzStream::ReadByte inline it; the out-of-line copy
       lands right after LzStream::Read, the first function
       that calls it instead (the flag byte and the token refill). */
    void Refill()
    {
        if (file_pos < range_start + span) {
            if (pack->cached_pos != file_pos)
                ((StreamBase *)pack->inner)->Seek(file_pos, 0);
            int n = Min(cap, span - (file_pos - range_start));
            cursor = cap - n;
            buf_pos = file_pos;
            file_pos += ((StreamBase *)pack->inner)->Read(buf + cursor, n);
            pack->cached_pos = file_pos;
        } else {
            cursor = cap;
        }
    }
};

/* ~LzStream is a jump to ~PackStream. */
class LzStream : public PackStream {
public:
    int pos;                     /* 0x2c bytes already returned */
    int produced;                /* 0x30 bytes written into the ring */
    int mark;                    /* 0x34 produced at the last flag byte */
    unsigned char window[0x2000];/* 0x38 */
    /* One group of eight literals or copies into the ring: cFileLZ::
       Decode from File.h, locals and statement order as there. Read,
       ReadByte and Seek each inline it, which is why the three share
       the same code (the spilled chunk size, the second ring clamp in
       ebx). A missing flag byte is -1 (all copies), a missing literal
       is stored as 0xff. */
    void Decode()
    {
        unsigned short size;
        unsigned short flag;
        unsigned short from;
        unsigned short left;
        unsigned short bit;
        mark = produced;
        flag = (unsigned short)PackStream::ReadByte();
        for (bit = 0; bit < 8; bit++, flag >>= 1) {
            if (flag & 1) {
                /* The token is reused as the copy source. */
                PackStream::Read(&from, 2);
                left = (from >> 12) + 2;
                from = produced - (from & 0xFFF);
                while (left > 0) {
                    size = Min(Min((int)left, 0x2000 - (produced & 0x1FFF)),
                               0x2000 - (from & 0x1FFF));
                    memcpy(window + (produced & 0x1FFF),
                           window + (from & 0x1FFF), size);
                    produced += size;
                    from += size;
                    left -= size;
                }
            } else {
                window[produced & 0x1FFF] = (unsigned char)PackStream::ReadByte();
                produced++;
            }
        }
        if (produced > length)
            produced = length;
    }
    LzStream(struct PackFile *pack, struct PackEntry *entry,
        unsigned int cap);
    virtual int Read(void *dst, int count);
    virtual int ReadByte();
    virtual int Seek(int offset, int whence);
    virtual int Tell();
};

typedef int PackFile_size_ok[(sizeof(struct PackFile) == 0x218) ? 1 : -1];
typedef int PackStream_size_ok[(sizeof(PackStream) == 0x2c) ? 1 : -1];
typedef int LzStream_size_ok[(sizeof(LzStream) == 0x2038) ? 1 : -1];

struct PackFile *g_pack_list = 0;

/*
 * The raw file stream, 0x0c bytes.
 * +0x04 is never written. The handle is +0x08.
 *
 * Virtuals make these thiscall and give the compiler vtables. Slot 0 of
 * each vtable is the scalar deleting destructor (the vector one is a
 * weak alias of it). The base vtable's other four slots are __purecall.
 * ~RawFile stores its own vtable, closes the handle, then stores the
 * base vtable. ReadByte calls Read through the vtable into the slot
 * that the prologue's push ecx allocated. A zero read is -1.
 */

class RawFile : public StreamBase {
public:
    int unused; /* 0x04 */
    int handle; /* 0x08 */
    RawFile(int h);
    virtual ~RawFile();
    virtual int Read(void *dst, int count);
    virtual int ReadByte();
    virtual int Seek(int offset, int whence);
    virtual int Tell();
};

typedef int RawFile_size_ok[(sizeof(RawFile) == 0x0c) ? 1 : -1];

/* The path is not slash-converted. operator new failure
   still passes NULL and leaks the handle. +4 of the raw stream is left
   untouched. The null allocation and a successful allocation share
   Pack_Catalog(stream), so the null tail is xor eax, eax. A direct
   Pack_Catalog(0) hoists pop edi above the null test and stores an
   immediate 0. Stream_Open catalogs only a non-null result. */
void Launcher_MountPack(const char *path)
{
    int handle = open(path, 0x8000, 0);
    if (handle != -1) {
        Pack_Catalog(new RawFile(handle));
        return;
    }
    void *stream = Stream_Open(path, 0x8000);
    if (stream != 0)
        Pack_Catalog(stream);
}

int RawFile::Read(void *dst, int count)
{
    return read(handle, dst, (unsigned int)count);
}

int RawFile::ReadByte()
{
    int byte;
    int n;

    n = Read(&byte, 1);
    if (n != 0)
        return byte & 0xFF;
    return -1;
}

int RawFile::Seek(int offset, int whence)
{
    return (int)lseek(handle, offset, whence);
}

int RawFile::Tell()
{
    return (int)tell(handle);
}
#if defined(ARC_RELEASE_E3)
inline RawFile::RawFile(int h)
{
    handle = h;
}
#else

/* Inlined into Launcher_MountPack. Defined here, after Tell, because
   this compiler emits the scalar deleting destructor where the inline
   constructor is defined: the original has ??_GRawFile between Tell and
   ~RawFile. */
inline RawFile::RawFile(int h) : handle(h)
{
}
#endif

RawFile::~RawFile()
{
    close(handle);
}

/* cdecl. NULL returns immediately. None of the three
   allocations is checked. They are operator new, and a non-positive
   count is operator delete. The hash is 0x80 dwords of 0xffffffff.
   The slot is ((strlen & 0xf) << 4) + (name[0] & 0xf). The previous
   head is stored at entry +2 and the head becomes this index.
   The directory is the last 9 bytes. The arena size is
   tell + count * 6 - dir_off - 8. Each record advances the cursor
   by name_len + 0x15. name_len is the push ecx slot, zeroed before
   the null test, so the one-byte read leaves the high bytes clear.
   Written as MountArchive in the game's vfs.cpp (same library): offset
   holds the directory offset and then the record cursor; the compiler
   puts it in the dead argument slot. */
void Pack_Catalog(void *stream)
{
    StreamBase *s;
    struct PackFile *pack;
    int name_len;
    int index;
    int slot;
    int offset;

    name_len = 0;
    s = (StreamBase *)stream;
    if (s == 0)
        return;
    pack = (struct PackFile *)::operator new(0x218);
    pack->pad = 0;
    memset(pack->hash, 0xFF, sizeof(pack->hash));
    s->Seek(-9, 2);
    s->Read(&offset, 4);
    s->Read(&pack->count, 4);
    if (pack->count <= 0) {
        ::operator delete(pack);
        return;
    }
    pack->entries = (struct PackEntry **)::operator new(
        (unsigned int)pack->count << 2);
    pack->entries[0] = (struct PackEntry *)::operator new(
        (unsigned int)(s->Tell() + pack->count * 6 - offset - 8));
    s->Seek(offset, 0);
    for (offset = 0, index = 0; index < pack->count; index++) {
        pack->entries[index] = (struct PackEntry *)(
            (unsigned char *)pack->entries[0] + offset);
        s->Read(&name_len, 1);
        s->Read(&pack->entries[index]->flag, 1);
        s->Read(&pack->entries[index]->offset, 4);
        s->Read(&pack->entries[index]->span, 4);
        s->Read(&pack->entries[index]->length, 4);
        s->Read(pack->entries[index]->name, name_len + 1);
        slot = ((strlen(pack->entries[index]->name) & 0xf) << 4)
            + ((unsigned char)pack->entries[index]->name[0] & 0xf);
        pack->entries[index]->hash_slot = pack->hash[slot];
        pack->hash[slot] = (unsigned short)index;
        offset += 0x15 + name_len;
    }
    pack->cached_pos = s->Tell();
    pack->next = g_pack_list;
    pack->inner = s;
    g_pack_list = pack;
}
#if defined(ARC_RELEASE_KOREAN)
void Pack_Free(struct PackFile *pack);

void Pack_UnmountAll(void)
{
    Pack_Free(g_pack_list);
    g_pack_list = 0;
}

void Pack_Free(struct PackFile *pack)
{
    if (pack == 0)
        return;
    if (pack->next != 0)
        Pack_Free(pack->next);
    ::operator delete(pack->entries[0]);
    ::operator delete(pack->entries);
    close_stream(pack->inner);
    ::operator delete(pack);
}
#endif

/* Negative size_hint copies the file into a memory stream.
   Otherwise the path is copied through the terminating NUL, '/' becomes
   '\\', and _open builds a BufFile. A missing file walks g_pack_list.
   A null operator new leaves the handle or the pack in place. */
void *Stream_Open(const char *path, int size_hint)
{
    /* BUG-LNCH-004: the launcher path can be 0x104 bytes. */
    char local[0x104];

    if (size_hint < 0) {
        BufFile *inner;

        inner = (BufFile *)Stream_Open(path, 0x8000);
        /* A conditional, not an early return 0. The null arm stays
           xor edi, edi and is not threaded into the shared return. */
        return inner ? new MemStream(inner) : 0;
    }
    if (g_open_log[0] != 0) {
        FILE *log;

        log = fopen(g_open_log, "at");
        fprintf(log, "%s\n", path);
        fclose(log);
    }
#if defined(ARC_RELEASE_KOREAN)
    strncpy(local, path, sizeof(local) - 1);
    local[sizeof(local) - 1] = 0;
#else
    {
        const char *src;
        char *dst;
        char c;

        src = path;
        dst = local;
        do {
            c = *src;
            if (dst == local + sizeof(local) - 1)
                c = 0;
            *dst = c;
            src++;
            dst++;
        } while (c != 0);
    }
#endif
    if (local[0] != 0) {
        char *slash;

        slash = local;
        do {
            if (*slash == '/')
                *slash = '\\';
            slash++;
        } while (*slash != 0);
    }
    {
        int handle;

        handle = open(local, 0x8000, 0);
        if (handle != -1) {
            return new BufFile(handle, size_hint);
        }
    }
    {
        struct PackFile *pack;
        int i;

        for (pack = g_pack_list; pack != 0; pack = pack->next) {
            for (i = 0; i < pack->count; i++) {
                if (stricmp(path, pack->entries[i]->name) != 0)
                    continue;
                switch (pack->entries[i]->flag) {
                case 0:
                    return new PackStream(pack, pack->entries[i],
                        (unsigned int)size_hint);
                case 1:
                    return new LzStream(pack, pack->entries[i],
                        (unsigned int)size_hint);
                }
            }
        }
    }
    return 0;
}

/* thiscall.
   n == 0 jumps to the shared return. A negative n is still the count
   for rep movs. */
int MemStream::Read(void *dst, int count)
{
    int n;

    n = count;
    if (pos + n > length)
        n = length - pos;
    if (n != 0) {
        memcpy(dst, data + pos, (size_t)n);
        pos = pos + n;
    }
    return n;
}

/* pos is copied first so the byte load keeps it in edx
   and the post-increment is inc edx. The fail path is the jge. */
int MemStream::ReadByte()
{
    int i;

    i = pos;
    if (i < length) {
        int byte = data[i++];
        pos = i;
        return byte;
    }
    return -1;
}

/* Whence 0 stores the offset, 1 adds the
   position to it and falls into case 0, and 2 stores length + offset.
   There is no clamp. Any other whence leaves the position alone and
   returns nothing (the switch subtraction leaves whence - 2 in eax).
   Case 1 is its own block in retail (offset in edx, pos in eax). */
#pragma warning(push)
#pragma warning(disable: 4715)
int MemStream::Seek(int offset, int whence)
{
    switch (whence) {
    case 1: {
        int p;
        /* The volatile read makes the offset load first into edx and the
           sum build in eax (mov edx,[esp+4] / mov eax,[ecx+0Ch] / add
           eax,edx); offset += pos swaps the two registers. */
        int o = *(volatile int *)&offset;

        p = pos;
        p += o;
        pos = p;
        return p;
    }
    case 0:
        pos = offset;
        return pos;
    case 2:
        pos = length;
        pos = pos + offset;
        return pos;
    }
}
#pragma warning(pop)

int MemStream::Tell()
{
    return pos;
}

/* Inlined at Stream_Open's negative size_hint path. Defined after Tell
   because the scalar deleting destructor is emitted where the inline
   constructor is defined: ??_GMemStream is before ~MemStream in the
   original. Three loads of length, then
   the virtual read, then the close. n is unsigned so the second load
   is eax and the push is push eax. */
inline MemStream::MemStream(BufFile *inner)
{
    length = inner->length;
    unsigned int n = (unsigned int)inner->length;
    data = (unsigned char *)::operator new(n);
    inner->Read(data, inner->length);
    pos = 0;
    close_stream(inner);
}

MemStream::~MemStream()
{
    ::operator delete(data);
}


/* The cast makes the call a virtual destructor with
   flag 1. The pointer is not a MemStream; slot 0 of whatever vtable
   is installed does the delete. Public: bmp.c calls this C++ symbol
   and wndproc.c calls the C spelling of the same body. */
void close_stream(void *stream)
{
    if (stream != 0)
        delete (MemStream *)stream;
}

/* PackStream::Seek returns nothing on its refill path (C4715). */
#pragma warning(push)
#pragma warning(disable: 4715)
/* Length is assigned before the
   cursor is cleared, so the zero lands between that load and its
   store. The buffer is operator new. The refill is in line: a full
   span sets the cursor to the capacity, otherwise the inner stream
   is seeked and read. file_pos is copied into pos and left into
   room, so the reload is edi and the min is mov edx, ecx.
   /GX is what emits the SEH frame. */
PackStream::PackStream(struct PackFile *pack, struct PackEntry *entry,
    unsigned int cap)
{

    this->pack = pack;
    this->entry = entry;
    length = this->entry->length;
    cursor = 0;
    buf_pos = this->entry->offset;
    range_start = this->entry->offset;
    file_pos = this->entry->offset;
    span = this->entry->span;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_RELEASE_ROTP)
    this->cap = this->entry->span < (int)cap ? this->entry->span : (int)cap;
    buf = new unsigned char[this->cap];
#else
    this->cap = (int)cap;
    buf = new unsigned char[this->cap];
#endif
    Refill();
}

/* operator delete of the buffer, then the base vtable.
   State 0 is set for that call. */
PackStream::~PackStream()
{
    ::operator delete(buf);
}

/* One compressed byte, or -1 at the end of the span.
   cFilePacked::GetByte from File.h. Inline: Decode inlines it (the
   flag byte with a call to Refill, the literal with Refill in line);
   the out-of-line copy for the vtable has Refill in line. */
inline int PackStream::ReadByte()
{
    if (cursor >= cap) {
        if (file_pos >= span + range_start)
            return -1;
        Refill();
    }
    return buf[cursor++];
}

/* Copies compressed bytes.
   cFilePacked::Read from File.h. Inline: LzStream::ReadByte and Seek
   inline it for the two-byte token; LzStream::Read calls it. */
inline int PackStream::Read(void *dst, int count)
{
    count = Min(range_start + span - file_pos + (cap - cursor), count);
    int amount;
    int done = 0;
    while (done < count) {
        if (cursor >= cap)
            Refill();
        amount = Min(count - done, cap - cursor);
        memcpy((unsigned char *)dst + done, buf + cursor, amount);
        cursor += amount;
        done += amount;
    }
    return done;
}

/* cFilePacked::Seek from File.h/vfs.cpp:
   whence 0 is the start of the entry plus the offset, 1 the current
   compressed position, 2 the end of the span (the switch is what emits
   sub eax, 0 / dec / dec). Any other whence uses the uninitialized pos.
   A target inside the current fill only moves the cursor and returns
   it; otherwise Refill is in line and eax is left as it is (C4715). */
int PackStream::Seek(int offset, int whence)
{
    int pos;
    switch (whence) {
    case 0:
        pos = range_start + offset;
        break;
    case 2:
        pos = range_start + span + offset;
        break;
    case 1:
        pos = file_pos - (cap - cursor) + offset;
        break;
    }
    pos = Max(range_start, Min(pos, range_start + span));
    if (pos >= buf_pos && pos < file_pos) {
        cursor = cap - (file_pos - pos);
        return pos;
    } else {
        file_pos = pos;
        buf_pos = pos;
        Refill();
    }
}

/* Bytes consumed from the start of the
   entry: file position, less the fill, less the entry start, plus
   the cursor. */
int PackStream::Tell()
{
    return (file_pos - cap - range_start) + cursor;
}

/* The window is left uninitialized.
   The pack constructor stores its vtable; this one stores the LZ one.
   The three zeros share one xor. */
LzStream::LzStream(struct PackFile *pack, struct PackEntry *entry,
    unsigned int cap)
    : PackStream(pack, entry, cap)
{
    pos = 0;
    produced = 0;
    mark = 0;
}

/* cFileLZ::Read from the game's
   vfs.cpp, with Decode in line. */
int LzStream::Read(void *dst, int count)
{
    count = Min(length - pos, count);
    int done = 0;
    int amount;
    while (done < count) {
        if (pos >= produced)
            Decode();
        amount = Min(Min(count - done, produced - pos),
                    0x2000 - (pos & 0x1FFF));
        memcpy((unsigned char *)dst + done, window + (pos & 0x1FFF), amount);
        pos += amount;
        done += amount;
    }
    return done;
}

/* -1 when pos is already at the length.
   cFileLZ::GetByte from vfs.cpp, with Decode in line. The Ragnarok
   alpha's cFileLZ is byte-identical. */
int LzStream::ReadByte()
{
    if (pos >= produced) {
        if (pos >= length)
            return -1;
        Decode();
    }
    return window[pos++ & 0x1FFF];
}

/* cFileLZ::Seek from vfs.cpp, with
   Decode in line. Any other whence reads the uninitialized target.
   A target below the group mark rewinds the ring and the compressed
   input. The return is the decoded end, still in eax from the loop
   test on both exits (no reload before either ret 8). */
int LzStream::Seek(int offset, int whence)
{
    int target;
    switch (whence) {
    case 0:
        target = offset;
        break;
    case 2:
        target = length + offset;
        break;
    case 1:
        target = pos + offset;
        break;
    }
    target = Max(0, Min(target, length));
    if (target < mark) {
        pos = 0;
        produced = 0;
        PackStream::Seek(0, 0);
    }
    int got;
    while ((got = produced) < target)
        Decode();
    pos = target;
    return got;
}

int LzStream::Tell()
{
    return pos;
}

#pragma warning(pop)

/* cFileRaw::cFileRaw from the game's
   vfs.cpp (BufFile is cFileRaw field for field). operator new of the
   buffer is not checked; Refill is in line. /GX emits the SEH frame. */
BufFile::BufFile(int handle, int cap)
{
    this->handle = handle;
    length = (int)lseek(this->handle, 0, 2);
    cursor = 0;
    file_pos = 0;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_RELEASE_ROTP)
    this->cap = length > cap ? cap : length;
#else
    this->cap = cap;
#endif
    buf = new unsigned char[this->cap];
    lseek(this->handle, 0, 0);
    Refill();
}

BufFile::~BufFile()
{
    ::operator delete(buf);
    close(handle);
}

/* cFileRaw::GetByte: at the end of the
   file the cursor is left unchanged and the result is -1. */
int BufFile::ReadByte()
{
    if (cursor >= cap) {
        if (file_pos >= length)
            return -1;
        Refill();
    }
    return buf[cursor++];
}
#if defined(ARC_RELEASE_KOREAN)
int BufFile::Read(void *dst, int count)
{
    count = Min(length - file_pos + (cap - cursor), count);
    int amount;
    int done = 0;
    while (done < count) {
        if (cursor >= cap)
            Refill();
        amount = Min(count - done, cap - cursor);
        memcpy((unsigned char *)dst + done, buf + cursor, amount);
        done += amount;
        cursor += amount;
    }
    return done;
}
#else

/* cFileRaw::Read: the count is clamped
   to what is left in the buffer and the file; Refill is in line. */
int BufFile::Read(void *dst, int count)
{
    count = Min(length - file_pos + (cap - cursor), count);
    int amount;
    int done = 0;
    while (done < count) {
        if (cursor >= cap)
            Refill();
        amount = Min(count - done, cap - cursor);
        memcpy((unsigned char *)dst + done, buf + cursor, amount);
        cursor += amount;
        done += amount;
    }
    return done;
}
#endif

#pragma warning(push)
#pragma warning(disable: 4715)
/* cFileRaw::Seek. Any other whence uses
   the uninitialized pos. A target inside the current fill only moves
   the cursor and returns it; otherwise the file is seeked, Refill is in
   line and eax is left as it is (C4715). */
int BufFile::Seek(int offset, int whence)
{
    int pos;
    switch (whence) {
    case 0:
        pos = offset;
        break;
    case 2:
        pos = length + offset;
        break;
    case 1:
        pos = file_pos - (cap - cursor) + offset;
        break;
    }
    pos = Max(0, Min(pos, length));
    if (pos >= buf_pos && pos < file_pos) {
        cursor = cap - (file_pos - pos);
        return pos;
    } else {
        lseek(handle, pos, 0);
        file_pos = tell(handle);
        buf_pos = file_pos;
        Refill();
    }
}
#pragma warning(pop)

int BufFile::Tell()
{
    return (file_pos - cap) + cursor;
}


/* Nothing in the launcher calls this; /OPT:REF drops it (/O2 implies /Gy),
   as it dropped the original. Its atof/atoi references are still resolved
   from LIBC first, which is what the retail link shows: Rich counts 86 C
   CRT objects (atof.obj, cfin.obj and atox.obj on top of the 83 in this build), cfin's
   pointer to its static result sits in .data, and isctype.obj,
   llmul.obj, ctype.obj and nlsdata1.obj are
   pulled right after fprintf's _sftbuf, before wincrt0's dependencies. The
   references must follow stream.c's fprintf, atof before atoi. */
int Stream_ParseNumber(const char *text, float *out)
{
    *out = (float)atof(text);
    return atoi(text);
}
