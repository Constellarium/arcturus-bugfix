#ifndef ARCTURUS_STREAM_H
#define ARCTURUS_STREAM_H
#pragma warning(disable: 4234)
/*
 * Stream objects returned by Stream_Open.
 *
 * A negative size hint builds a memory stream that holds the whole file.
 * Its Seek does not clamp, and any whence other than the three usual
 * ones does nothing. A successful _open otherwise builds a buffered file
 * stream, whose Tell is the number of bytes already consumed. The raw
 * file stream is built when the module path itself opens; it leaves its
 * length uninitialized.
 *
 * Readers of one byte go through the read-byte slot, so a memory stream
 * uses its own byte reader rather than the file one.
 *
 * The LZ77 stream and the pack buffer it reads are in stream.c too.
 */

#if defined(_MSC_VER)
#define STREAM_THISCALL __thiscall
#elif defined(__GNUC__) && defined(__i386__)
#define STREAM_THISCALL __attribute__((thiscall))
#else
#define STREAM_THISCALL
#endif

typedef struct Stream Stream;

typedef struct StreamVtable {
    void *scalar_dtor; /* +0x00 */
    int (STREAM_THISCALL *read)(Stream *self, void *dst, int count); /* +0x04 */
    int (STREAM_THISCALL *read_byte)(Stream *self); /* +0x08, byte or -1 */
} StreamVtable;

struct Stream {
    const StreamVtable *vtable;
};

#ifdef __cplusplus
/* The one stream base: a scalar deleting destructor, then four pure
   virtual slots. Its empty destructor stores the base vtable and is what
   the unwind funclets call. Every stream in stream.c derives from it. */
class StreamBase {
public:
    virtual ~StreamBase() {}
    virtual int Read(void *dst, int count) = 0;
    virtual int ReadByte() = 0;
    virtual int Seek(int offset, int whence) = 0;
    virtual int Tell() = 0;
};

struct BufFile;
class MemStream : public StreamBase {
public:
    int length;             /* 0x04 */
    unsigned char *data;    /* 0x08 */
    int pos;                /* 0x0c */
    /* Inlined into Stream_Open. The body allocates, so the new-expression
       keeps states 0 and 1 and still stores the vtable itself. */
    MemStream(BufFile *inner);
    virtual ~MemStream();
    virtual int Read(void *dst, int count);
    virtual int ReadByte();
    virtual int Seek(int offset, int whence);
    virtual int Tell();
};
#else
typedef struct MemStream {
    const struct StreamVtable *vtable; /* 0x00 */
    int length;                        /* 0x04 */
    unsigned char *data;               /* 0x08 */
    int pos;                           /* 0x0c */
} MemStream;
#endif

#ifdef __cplusplus
/* C linkage suppresses the new-expression SEH frame on this compiler.
   Stream_Open has that frame. */
void *Stream_Open(const char *path, int size_hint);
extern "C" {
#else
void *Stream_Open(const char *path, int size_hint);
#endif

/*
 * A negative size_hint reopens with 0x8000 and copies the bytes into a
 * memory stream. Otherwise the path is copied through the terminating
 * NUL, '/' becomes '\\', and the file is opened in binary mode. 0x8000
 * on the original _open call is _O_BINARY.
 *
 * A null operator new returns 0 and leaves the handle open.
 *
 * A failed _open walks g_pack_list. Pack_Catalog fills that list.
 */

/* Pack_Catalog fills it; Stream_Open walks it. */
struct PackFile;
extern struct PackFile *g_pack_list;

/*
 * NULL returns at once. Reads the pack directory and pushes a node onto
 * g_pack_list. The source stream is kept as the node's inner stream.
 * A count of 0 or less frees the node and does not close the stream.
 */
void Pack_Catalog(void *stream);

/*
 * Opens the module path with _open(path, 0x8000, 0) and no slash
 * conversion. A successful open builds a raw file stream and passes it
 * to Pack_Catalog. A failed operator new still calls Pack_Catalog(NULL)
 * and leaks the handle. A failed open tries Stream_Open and, when that
 * returns a stream, passes that instead.
 */
#ifdef __cplusplus
}
/* C++ linkage. An extern "C" caller is nothrow under /GX, and the
   compiler then keeps the RawFile constructor out of line instead of
   inlining its vtable store. */
#endif
void Launcher_MountPack(const char *path);
#if defined(ARC_RELEASE_KOREAN)
void Pack_UnmountAll(void);

#endif
#endif
