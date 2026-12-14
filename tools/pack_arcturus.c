/*
 * Post-build packer for the Arcturus launcher.
 *
 * Writes the container Pack_Catalog reads, the way Gravity's WestPak
 * library (base\Westpak.cpp) saves an archive: the entry data, then the
 * archive name, a NUL and the name's length byte, then one record per
 * entry, then the last 9 bytes (directory offset, count, and the
 * trailing 0x12). Flag 0 is stored, flag 1 is the launcher's LZ77,
 * flag 2 is an empty directory entry such as "images".
 *
 * One run is one library session: open the archive, append entries,
 * save. A file without a trailer is a new archive whose existing bytes
 * (the launcher PE) can be catalogued as a stored entry at offset 0.
 * A file that already has a trailer is reopened: every record is kept
 * with its offset, and writing resumes at the directory offset minus 2,
 * that is just past the old name text. The old name therefore stays in
 * the file as dead bytes in front of the next entry. The retail DVD,
 * CD and ROTP launchers show exactly that ("WESTPAK", the library's
 * default name, right after t0s0), as do the Ragnarok alpha's GRF files
 * from the same library. tools/Arcturus/link.sh runs the two sessions.
 *
 * LZ77: eight tokens per flag byte, low bit first. A clear bit is a
 * literal. A set bit is a little-endian word, distance in the low 12
 * bits and (length - 2) in the high 4. Length is 2..17 and never
 * greater than the distance, so the copy does not overlap.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int read_u16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static unsigned int read_u32(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) |
        ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

static void write_u32(unsigned char *p, unsigned int v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

static unsigned char *read_file(const char *path, int *out_n)
{
    FILE *fp;
    long n;
    unsigned char *buf;

    fp = fopen(path, "rb");
    if (fp == 0)
        return 0;
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    n = ftell(fp);
    if (n < 0) {
        fclose(fp);
        return 0;
    }
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }
    buf = (unsigned char *)malloc((size_t)n);
    if (buf == 0) {
        fclose(fp);
        return 0;
    }
    if (n > 0 && fread(buf, 1, (size_t)n, fp) != (size_t)n) {
        free(buf);
        fclose(fp);
        return 0;
    }
    fclose(fp);
    *out_n = (int)n;
    return buf;
}

static int pe_end(const unsigned char *b, int n)
{
    unsigned int pe;
    unsigned int num;
    unsigned int opt;
    unsigned int off;
    unsigned int i;
    unsigned int end;
    unsigned int raw;
    unsigned int size;

    if (n < 0x40 || b[0] != 'M' || b[1] != 'Z')
        return n;
    pe = read_u32(b + 0x3c);
    if (pe + 24 > (unsigned int)n)
        return n;
    if (b[pe] != 'P' || b[pe + 1] != 'E')
        return n;
    num = read_u16(b + pe + 6);
    opt = read_u16(b + pe + 20);
    off = pe + 24 + opt;
    end = 0;
    for (i = 0; i < num; i++) {
        if (off + 40 > (unsigned int)n)
            break;
        raw = read_u32(b + off + 20);
        size = read_u32(b + off + 16);
        if (raw + size > end)
            end = raw + size;
        off += 40;
    }
    if (end == 0 || end > (unsigned int)n)
        return n;
    return (int)end;
}

/* A trailer is: name, NUL, name length, records at dir, dir, count,
   0x12. The name length byte sits just before the records. */
static int looks_packed(const unsigned char *b, int n, int end)
{
    unsigned int dir;
    unsigned int count;
    unsigned int name_len;

    if (n < end + 16)
        return 0;
    if (b[n - 1] != 0x12)
        return 0;
    dir = read_u32(b + n - 9);
    count = read_u32(b + n - 5);
    if (count == 0 || count > 1000)
        return 0;
    if (dir < (unsigned int)end + 2 || dir + 9 > (unsigned int)n)
        return 0;
    name_len = b[dir - 1];
    if (b[dir - 2] != 0 || name_len == 0 || dir < (unsigned int)end + 2 + name_len)
        return 0;
    if (strlen((const char *)b + dir - 2 - name_len) != name_len)
        return 0;
    return 1;
}

/* Reproduce one match the way LzStream::Read does: memcpy, which this
   compiler lowers to rep movsd / rep movsb. A 4-byte read happens
   before the write, so distances under 4 are not a byte-wise repeat. */
static void copy_movs(unsigned char *dst, const unsigned char *src, int n)
{
    unsigned char tmp[4];
    int chunks;
    int tail;

    chunks = n >> 2;
    while (chunks != 0) {
        memcpy(tmp, src, 4);
        memcpy(dst, tmp, 4);
        src += 4;
        dst += 4;
        chunks--;
    }
    tail = n & 3;
    while (tail != 0) {
        *dst++ = *src++;
        tail--;
    }
}

static int lz_decode(const unsigned char *in, int in_n, unsigned char *out,
    int out_n)
{
    unsigned char window[0x2000];
    int cursor;
    int produced;
    int pos;

    cursor = 0;
    produced = 0;
    pos = 0;
    while (pos < out_n) {
        unsigned int flag;
        int bit;
        int raw;

        if (pos < produced) {
            int n;
            int off;

            n = out_n - pos;
            if (n > produced - pos)
                n = produced - pos;
            off = pos & 0x1fff;
            if (n > 0x2000 - off)
                n = 0x2000 - off;
            memcpy(out + pos, window + off, (size_t)n);
            pos += n;
            continue;
        }
        if (cursor >= in_n)
            raw = -1;
        else
            raw = in[cursor++];
        flag = (unsigned int)(raw & 0xff);
        if (raw < 0)
            flag = 0xff;
        for (bit = 0; bit < 8; bit++) {
            if ((flag & 1) != 0) {
                unsigned int token;
                unsigned int dist;
                unsigned int len;
                unsigned int back;

                if (cursor + 2 <= in_n) {
                    token = (unsigned int)in[cursor] |
                        ((unsigned int)in[cursor + 1] << 8);
                    cursor += 2;
                } else {
                    token = 0;
                    cursor = in_n;
                }
                dist = token & 0xfff;
                len = (token >> 12) + 2;
                back = ((unsigned int)produced - dist) & 0xffff;
                while (len != 0) {
                    unsigned int dest;
                    unsigned int src;
                    unsigned int n;

                    dest = (unsigned int)produced & 0x1fff;
                    src = back & 0x1fff;
                    n = len;
                    if (n > 0x2000 - dest)
                        n = 0x2000 - dest;
                    if (n > 0x2000 - src)
                        n = 0x2000 - src;
                    copy_movs(window + dest, window + src, (int)n);
                    produced += (int)n;
                    back = (back + n) & 0xffff;
                    len -= n;
                }
            } else {
                if (cursor >= in_n)
                    raw = 0xff;
                else
                    raw = in[cursor++];
                window[produced & 0x1fff] = (unsigned char)raw;
                produced++;
            }
            flag >>= 1;
        }
        if (produced > out_n)
            produced = out_n;
    }
    while (pos < produced && pos < out_n) {
        out[pos] = window[pos & 0x1fff];
        pos++;
    }
    return pos == out_n;
}

struct Tok {
    unsigned char is_match;
    unsigned short dist;
    unsigned char len;
    unsigned char lit;
};

static unsigned char *lz_encode(const unsigned char *data, int n, int *out_n)
{
    struct Tok *toks;
    int ntok;
    int i;
    int *head;
    int *prev;
    unsigned char *out;
    int cap;
    int at;
    int g;

    toks = (struct Tok *)malloc((size_t)(n + 8) * sizeof(struct Tok));
    head = (int *)malloc(65536 * sizeof(int));
    prev = (int *)malloc((size_t)n * sizeof(int));
    if (toks == 0 || head == 0 || prev == 0) {
        free(toks);
        free(head);
        free(prev);
        return 0;
    }
    for (i = 0; i < 65536; i++)
        head[i] = -1;
    ntok = 0;
    i = 0;
    while (i < n) {
        int best_len;
        int best_dist;
        int key;
        int j;
        int dist;
        int maxl;
        int len;

        best_len = 1;
        best_dist = 0;
        if (i + 1 < n) {
            key = (int)data[i] | ((int)data[i + 1] << 8);

            /* Every earlier position in the 4095-byte window is tried
               (the chain only skips positions whose first two bytes
               differ), nearest first; a farther match must be strictly
               longer to win. This greedy, unbounded search reproduces
               the retail streams token for token. */
            for (j = head[key]; j >= 0; j = prev[j]) {
                dist = i - j;
                if (dist <= 0)
                    break;
                if (dist > 4095)
                    break;
                maxl = 17;
                if (maxl > dist)
                    maxl = dist;
                if (maxl > n - i)
                    maxl = n - i;
                len = 0;
                while (len < maxl && data[j + len] == data[i + len])
                    len++;
                if (len > best_len) {
                    best_len = len;
                    best_dist = dist;
                    if (len == 17)
                        break;
                }
            }
        }
        if (best_len >= 2) {
            toks[ntok].is_match = 1;
            toks[ntok].dist = (unsigned short)best_dist;
            toks[ntok].len = (unsigned char)best_len;
            toks[ntok].lit = 0;
            ntok++;
            while (best_len != 0) {
                if (i + 1 < n) {
                    key = (int)data[i] | ((int)data[i + 1] << 8);
                    prev[i] = head[key];
                    head[key] = i;
                }
                i++;
                best_len--;
            }
        } else {
            toks[ntok].is_match = 0;
            toks[ntok].dist = 0;
            toks[ntok].len = 1;
            toks[ntok].lit = data[i];
            ntok++;
            if (i + 1 < n) {
                key = (int)data[i] | ((int)data[i + 1] << 8);
                prev[i] = head[key];
                head[key] = i;
            }
            i++;
        }
    }
    /* A match token is two bytes, plus one flag byte per eight tokens. */
    cap = ntok * 2 + (ntok / 8) + 16;
    out = (unsigned char *)malloc((size_t)cap);
    if (out == 0) {
        free(toks);
        free(head);
        free(prev);
        return 0;
    }
    at = 0;
    for (g = 0; g < ntok; g += 8) {
        int flag_at;
        unsigned int flag;
        int b;

        if (at + 1 + 16 > cap) {
            free(out);
            free(toks);
            free(head);
            free(prev);
            return 0;
        }
        flag_at = at++;
        flag = 0;
        /* The last group is not padded: its flag byte simply has
           fewer tokens behind it (retail launcher.ini ends that way). */
        for (b = 0; b < 8 && g + b < ntok; b++) {
            struct Tok *t;

            t = &toks[g + b];
            if (t->is_match) {
                unsigned int word;

                flag |= (unsigned int)(1u << b);
                word = (unsigned int)(t->dist & 0xfff) |
                    ((unsigned int)(t->len - 2) << 12);
                out[at++] = (unsigned char)word;
                out[at++] = (unsigned char)(word >> 8);
            } else {
                out[at++] = t->lit;
            }
        }
        out[flag_at] = (unsigned char)flag;
    }
    free(toks);
    free(head);
    free(prev);
    *out_n = at;
    return out;
}

struct Piece {
    char name[64];
    unsigned char flag;
    unsigned char *data;
    int span;
    int length;
    unsigned int offset;
};

static int add_lz(struct Piece *p, const char *name, const char *path)
{
    unsigned char *raw;
    unsigned char *decoded;
    int n;
    int span;

    memset(p, 0, sizeof(*p));
    strncpy(p->name, name, sizeof(p->name) - 1);
    p->flag = 1;
    raw = read_file(path, &n);
    if (raw == 0)
        return 0;
    p->length = n;
    p->data = lz_encode(raw, n, &span);
    if (p->data == 0) {
        free(raw);
        return 0;
    }
    p->span = span;
    decoded = (unsigned char *)malloc((size_t)n);
    if (decoded == 0 || lz_decode(p->data, span, decoded, n) == 0 ||
        memcmp(decoded, raw, (size_t)n) != 0) {
        fprintf(stderr, "lz round-trip failed: %s\n", name);
        free(decoded);
        free(raw);
        return 0;
    }
    free(decoded);
    free(raw);
    return 1;
}

/* The library's archive name when the caller sets none. */
#define WESTPAK_DEFAULT_NAME "WESTPAK"

#define MAX_PIECES 64

/* One session: open (new or reopened), append entries, save under name.
   Entry arguments: "@name" catalogues the archive's existing bytes as a
   stored entry at offset 0 (new archive only), "dir/" is an empty
   directory entry, anything else is a file under assets packed with LZ77. */
static int pack(const char *exe_path, const char *assets, const char *name,
    int nentries, char **entries)
{
    unsigned char *old;
    int old_n;
    struct Piece pieces[MAX_PIECES];
    int count;
    int i;
    unsigned int pos;
    unsigned int dir_off;
    unsigned char *out;
    int out_n;
    int rec;
    unsigned int name_len;
    FILE *fp;

    old = read_file(exe_path, &old_n);
    if (old == 0) {
        fprintf(stderr, "cannot read %s\n", exe_path);
        return 1;
    }
    count = 0;
    if (looks_packed(old, old_n, pe_end(old, old_n))) {
        /* Reopen: keep every record, resume just past the old name. */
        unsigned int p;
        unsigned int old_count;

        dir_off = read_u32(old + old_n - 9);
        old_count = read_u32(old + old_n - 5);
        if (old_count > MAX_PIECES) {
            free(old);
            return 1;
        }
        p = dir_off;
        for (i = 0; i < (int)old_count; i++) {
            unsigned int nl;

            memset(&pieces[count], 0, sizeof(pieces[count]));
            nl = old[p++];
            pieces[count].flag = old[p++];
            pieces[count].offset = read_u32(old + p);
            p += 4;
            pieces[count].span = (int)read_u32(old + p);
            p += 4;
            pieces[count].length = (int)read_u32(old + p);
            p += 4;
            if (nl >= sizeof(pieces[count].name)) {
                free(old);
                return 1;
            }
            memcpy(pieces[count].name, old + p, nl);
            pieces[count].name[nl] = 0;
            p += nl + 1;
            count++;
        }
        pos = dir_off - 2;
    } else {
        pos = (unsigned int)old_n;
    }

    for (i = 0; i < nentries; i++) {
        const char *e;
        size_t elen;
        struct Piece *pc;

        e = entries[i];
        elen = strlen(e);
        if (count >= MAX_PIECES || elen == 0 || elen >= sizeof(pieces[0].name) + 1) {
            free(old);
            return 1;
        }
        pc = &pieces[count];
        memset(pc, 0, sizeof(*pc));
        if (e[0] == '@') {
            /* The archive's own bytes so far (the launcher PE). */
            strcpy(pc->name, e + 1);
            pc->flag = 0;
            pc->offset = 0;
            pc->span = (int)pos;
            pc->length = (int)pos;
        } else if (e[elen - 1] == '/') {
            /* A directory takes the offset where the next data goes. */
            memcpy(pc->name, e, elen - 1);
            pc->name[elen - 1] = 0;
            pc->flag = 2;
            pc->offset = pos;
        } else {
            char path[512];
            char *slash;

            sprintf(path, "%s\\%s", assets, e);
            for (slash = path; *slash != 0; slash++) {
                if (*slash == '/')
                    *slash = '\\';
            }
            if (!add_lz(pc, e, path)) {
                fprintf(stderr, "cannot pack %s\n", path);
                free(old);
                return 1;
            }
            pc->offset = pos;
            pos += (unsigned int)pc->span;
        }
        count++;
    }

    /* Save: data up to pos, then name, NUL, length, records, trailer. */
    name_len = (unsigned int)strlen(name);
    dir_off = pos + name_len + 2;
    out_n = (int)dir_off;
    for (i = 0; i < count; i++)
        out_n += 14 + (int)strlen(pieces[i].name) + 1;
    out_n += 9;
    out = (unsigned char *)malloc((size_t)out_n);
    if (out == 0 || name_len == 0 || name_len > 255) {
        free(out);
        free(old);
        return 1;
    }
    memcpy(out, old, (size_t)(pos < (unsigned int)old_n ? pos : (unsigned int)old_n));
    for (i = 0; i < count; i++) {
        if (pieces[i].data != 0)
            memcpy(out + pieces[i].offset, pieces[i].data, (size_t)pieces[i].span);
    }
    rec = (int)pos;
    memcpy(out + rec, name, name_len);
    rec += (int)name_len;
    out[rec++] = 0;
    out[rec++] = (unsigned char)name_len;
    for (i = 0; i < count; i++) {
        unsigned int nl;

        nl = (unsigned int)strlen(pieces[i].name);
        out[rec++] = (unsigned char)nl;
        out[rec++] = pieces[i].flag;
        write_u32(out + rec, pieces[i].offset);
        rec += 4;
        write_u32(out + rec, (unsigned int)pieces[i].span);
        rec += 4;
        write_u32(out + rec, (unsigned int)pieces[i].length);
        rec += 4;
        memcpy(out + rec, pieces[i].name, nl + 1);
        rec += (int)nl + 1;
    }
    write_u32(out + rec, dir_off);
    rec += 4;
    write_u32(out + rec, (unsigned int)count);
    rec += 4;
    out[rec++] = 0x12;
    if (rec != out_n) {
        fprintf(stderr, "size mismatch %d != %d\n", rec, out_n);
        free(out);
        free(old);
        return 1;
    }

    fp = fopen(exe_path, "wb");
    if (fp == 0) {
        fprintf(stderr, "cannot write %s\n", exe_path);
        free(out);
        free(old);
        return 1;
    }
    if (fwrite(out, 1, (size_t)out_n, fp) != (size_t)out_n) {
        fprintf(stderr, "short write\n");
        fclose(fp);
        free(out);
        free(old);
        return 1;
    }
    fclose(fp);
    printf("%d\n", out_n);
    for (i = 0; i < count; i++)
        free(pieces[i].data);
    free(out);
    free(old);
    return 0;
}

/* Decode every flag-1 entry of an existing pack and, when assets_dir
   is non-empty, compare those bytes to the loose files. */
static int check_pack(const char *exe_path, const char *assets)
{
    unsigned char *b;
    int n;
    unsigned int dir;
    unsigned int count;
    unsigned int p;
    unsigned int i;
    int failed;

    b = read_file(exe_path, &n);
    if (b == 0)
        return 1;
    dir = read_u32(b + n - 9);
    count = read_u32(b + n - 5);
    printf("size=%d dir=%u count=%u tail=%u\n", n, dir, count,
        (unsigned int)b[n - 1]);
    p = dir;
    failed = 0;
    for (i = 0; i < count; i++) {
        unsigned int name_len;
        unsigned int flag;
        unsigned int off;
        unsigned int span;
        unsigned int len;
        char name[128];

        name_len = b[p++];
        flag = b[p++];
        off = read_u32(b + p);
        p += 4;
        span = read_u32(b + p);
        p += 4;
        len = read_u32(b + p);
        p += 4;
        memcpy(name, b + p, name_len + 1);
        p += name_len + 1;
        printf("%u flag=%u off=%u span=%u len=%u %s\n", i, flag, off, span,
            len, name);
        if (flag == 1) {
            unsigned char *out;
            int ok;

            out = (unsigned char *)malloc(len);
            ok = out != 0 && lz_decode(b + off, (int)span, out, (int)len);
            if (!ok)
                failed = 1;
            if (ok && assets != 0 && assets[0] != 0) {
                char path[512];
                unsigned char *raw;
                int raw_n;
                char *slash;

                sprintf(path, "%s\\%s", assets, name);
                for (slash = path; *slash != 0; slash++) {
                    if (*slash == '/')
                        *slash = '\\';
                }
                raw = read_file(path, &raw_n);
                if (raw == 0 || raw_n != (int)len ||
                    memcmp(raw, out, len) != 0) {
                    printf("  mismatch %s\n", path);
                    failed = 1;
                } else {
                    printf("  match\n");
                }
                free(raw);
            }
            free(out);
        }
    }
    free(b);
    return failed;
}

int main(int argc, char **argv)
{
    const char *name;
    int a;

    if (argc == 4 && strcmp(argv[1], "--check") == 0)
        return check_pack(argv[2], argv[3]);
    name = WESTPAK_DEFAULT_NAME;
    a = 1;
    if (argc > 2 && strcmp(argv[1], "--name") == 0) {
        name = argv[2];
        a = 3;
    }
    if (argc - a < 3) {
        fprintf(stderr, "usage: pack_arcturus [--name NAME] <archive> "
            "<assets_dir> <entry>...\n"
            "       pack_arcturus --check <archive> <assets_dir>\n");
        return 1;
    }
    return pack(argv[a], argv[a + 1], name, argc - a - 2, argv + a + 2);
}
