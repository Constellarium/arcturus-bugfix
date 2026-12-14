/*
 * pe.c - the byte-level steps of the build, ported from the repo's Python:
 *   rsrc2res        .res file from the resource section of your own exe
 *                   (kit scripts/rsrc2res.py; no RC.EXE, no .rc text)
 *   zero_coff_stamp / set_pe_stamp / zero_lib_stamps   timestamps
 *   qsort_link      copy of LINK.EXE that sorts with VC6's own qsort
 *                   (tools/ArcExe/make_native_qsort_link.py)
 *   extract_pack    the launcher's appended images, from your own launcher
 *                   (tools/extract_assets.py: westpak_entries, lz_decode)
 * C89, compiles with VC6.
 */
#include "kit.h"

/* ------------------------------------------------------------ PE parsing */

typedef struct {
    const unsigned char *d;
    unsigned long n;
    unsigned long rsrc_rva, end;
    int nsec;
    unsigned long va[96], vs[96], rp[96], rs[96];
} pe_t;

static int pe_open(pe_t *pe, const unsigned char *d, unsigned long n, char *err)
{
    unsigned long lf, opt, sh;
    unsigned int optsz;
    int i;
    pe->d = d;
    pe->n = n;
    if (n < 0x40 || d[0] != 'M' || d[1] != 'Z') {
        strcpy(err, "not an MZ executable");
        return 0;
    }
    lf = rd32(d + 0x3C);
    if (lf + 248 > n || memcmp(d + lf, "PE\0\0", 4) != 0) {
        strcpy(err, "no PE header");
        return 0;
    }
    pe->nsec = rd16(d + lf + 6);
    optsz = rd16(d + lf + 20);
    opt = lf + 24;
    if (rd16(d + opt) != 0x10B || pe->nsec > 96) {
        strcpy(err, "not a PE32 image");
        return 0;
    }
    pe->rsrc_rva = rd32(d + opt + 96 + 16);
    sh = opt + optsz;
    pe->end = 0;
    for (i = 0; i < pe->nsec; i++) {
        const unsigned char *s = d + sh + 40 * i;
        pe->vs[i] = rd32(s + 8);
        pe->va[i] = rd32(s + 12);
        pe->rs[i] = rd32(s + 16);
        pe->rp[i] = rd32(s + 20);
        if (pe->rp[i] + pe->rs[i] > pe->end)
            pe->end = pe->rp[i] + pe->rs[i];
    }
    return 1;
}

static long pe_off(const pe_t *pe, unsigned long rva)
{
    int i;
    for (i = 0; i < pe->nsec; i++) {
        unsigned long m = pe->vs[i] > pe->rs[i] ? pe->vs[i] : pe->rs[i];
        if (pe->va[i] <= rva && rva < pe->va[i] + m)
            return (long)(pe->rp[i] + (rva - pe->va[i]));
    }
    return -1;
}

/* -------------------------------------------------------------- rsrc2res */

typedef struct {
    unsigned long tid, nid, lid;          /* ids; 0xFFFFFFFF = named */
    unsigned long tname, nname;           /* offsets of the names in .rsrc */
    unsigned long rva, size, order;
} leaf_t;

static int leaf_cmp(const void *a, const void *b)
{
    const leaf_t *x = (const leaf_t *)a, *y = (const leaf_t *)b;
    if (x->rva != y->rva)
        return x->rva < y->rva ? -1 : 1;
    return x->order < y->order ? -1 : (x->order > y->order);
}

typedef struct {
    unsigned char *p;
    unsigned long n, cap;
} buf_t;

static void put(buf_t *b, const void *d, unsigned long n)
{
    if (b->n + n > b->cap) {
        b->cap = (b->n + n) * 2 + 4096;
        b->p = (unsigned char *)realloc(b->p, b->cap);
        if (!b->p)
            die("out of memory");
    }
    memcpy(b->p + b->n, d, n);
    b->n += n;
}

static void put16(buf_t *b, unsigned int v)
{
    unsigned char t[2];
    t[0] = (unsigned char)v;
    t[1] = (unsigned char)(v >> 8);
    put(b, t, 2);
}

static void put32(buf_t *b, unsigned long v)
{
    unsigned char t[4];
    wr32(t, v);
    put(b, t, 4);
}

static void pad4(buf_t *b)
{
    while (b->n & 3)
        put(b, "\0", 1);
}

/* an id: FFFF + number, or the name in upper case, UTF-16, NUL-terminated */
static void put_id(buf_t *b, const unsigned char *base, unsigned long id, unsigned long name_off)
{
    if (id != 0xFFFFFFFFUL) {
        put16(b, 0xFFFF);
        put16(b, (unsigned int)id);
    } else {
        unsigned int i, len = rd16(base + name_off);
        for (i = 0; i < len; i++) {
            unsigned int c = rd16(base + name_off + 2 + 2 * i);
            if (c >= 'a' && c <= 'z')
                c -= 32;
            put16(b, c);
        }
        put16(b, 0);
    }
}

int rsrc2res(const blob_t *exe, blob_t *res, char *err)
{
    pe_t pe;
    long base;
    const unsigned char *d = exe->p;
    leaf_t *lv = 0;
    unsigned long nl = 0, capl = 0, i, j, k;
    buf_t out;
    if (!pe_open(&pe, exe->p, exe->n, err))
        return 0;
    if (!pe.rsrc_rva || (base = pe_off(&pe, pe.rsrc_rva)) < 0) {
        strcpy(err, "no resource section");
        return 0;
    }
#define NENT(off) (rd16(d + base + (off) + 12) + rd16(d + base + (off) + 14))
#define ENAME(off, i) rd32(d + base + (off) + 16 + 8 * (i))
#define ETGT(off, i) rd32(d + base + (off) + 16 + 8 * (i) + 4)
    for (i = 0; i < NENT(0); i++) {
        unsigned long tn = ENAME(0, i), t = ETGT(0, i) & 0x7FFFFFFFUL;
        for (j = 0; j < NENT(t); j++) {
            unsigned long nn = ENAME(t, j), n = ETGT(t, j) & 0x7FFFFFFFUL;
            for (k = 0; k < NENT(n); k++) {
                unsigned long ln = ENAME(n, k), l = ETGT(n, k);
                leaf_t *f;
                if (nl == capl) {
                    capl = capl ? capl * 2 : 64;
                    lv = (leaf_t *)realloc(lv, capl * sizeof(leaf_t));
                    if (!lv)
                        die("out of memory");
                }
                f = &lv[nl];
                f->tid = (tn & 0x80000000UL) ? 0xFFFFFFFFUL : tn;
                f->tname = tn & 0x7FFFFFFFUL;
                f->nid = (nn & 0x80000000UL) ? 0xFFFFFFFFUL : nn;
                f->nname = nn & 0x7FFFFFFFUL;
                f->lid = ln;
                f->rva = rd32(d + base + l);
                f->size = rd32(d + base + l + 4);
                f->order = nl;
                nl++;
            }
        }
    }
    qsort(lv, nl, sizeof(leaf_t), leaf_cmp);
    memset(&out, 0, sizeof out);
    put32(&out, 0);
    put32(&out, 32);
    put16(&out, 0xFFFF);
    put16(&out, 0);
    put16(&out, 0xFFFF);
    put16(&out, 0);
    put32(&out, 0);
    put16(&out, 0);
    put16(&out, 0);
    put32(&out, 0);
    put32(&out, 0);
    for (i = 0; i < nl; i++) {
        buf_t body;
        long p = pe_off(&pe, lv[i].rva);
        unsigned int flags = (lv[i].tid == 16) ? 0x30 : 0x1030;
        if (p < 0 || (unsigned long)p + lv[i].size > exe->n) {
            strcpy(err, "resource data outside the file");
            return 0;
        }
        memset(&body, 0, sizeof body);
        put_id(&body, d + base, lv[i].tid, lv[i].tname);
        put_id(&body, d + base, lv[i].nid, lv[i].nname);
        pad4(&body);
        put32(&out, lv[i].size);
        put32(&out, 8 + body.n + 16);
        put(&out, body.p, body.n);
        put32(&out, 0);
        put16(&out, flags);
        put16(&out, (unsigned int)lv[i].lid);
        put32(&out, 0);
        put32(&out, 0);
        put(&out, d + p, lv[i].size);
        pad4(&out);
        free(body.p);
    }
    free(lv);
    res->p = out.p;
    res->n = out.n;
    return 1;
}

/* ------------------------------------------------------------ timestamps */

int zero_coff_stamp(const char *path)
{
    blob_t b;
    int ok;
    if (!read_file(path, &b))
        return 0;
    if (b.n < 20 || rd16(b.p) != 0x14C) {
        free(b.p);
        return 0;
    }
    wr32(b.p + 4, 0);
    ok = write_file(path, b.p, b.n);
    free(b.p);
    return ok;
}

int set_pe_stamp(const char *path, unsigned long v)
{
    blob_t b;
    unsigned long lf;
    int ok;
    if (!read_file(path, &b))
        return 0;
    lf = b.n > 0x40 ? rd32(b.p + 0x3C) : 0;
    if (!lf || lf + 12 > b.n || memcmp(b.p + lf, "PE\0\0", 4) != 0) {
        free(b.p);
        return 0;
    }
    wr32(b.p + lf + 8, v);
    ok = write_file(path, b.p, b.n);
    free(b.p);
    return ok;
}

/* releases/beta/tools/zero_lib_stamps.py */
int zero_lib_stamps(const char *path)
{
    blob_t b;
    unsigned long pos = 8;
    int ok;
    if (!read_file(path, &b))
        return 0;
    if (b.n < 8 || memcmp(b.p, "!<arch>\n", 8) != 0) {
        free(b.p);
        return 0;
    }
    while (pos + 60 <= b.n) {
        unsigned char *hdr = b.p + pos;
        char sz[11], nm[17];
        unsigned long size, body = pos + 60;
        int i;
        memcpy(sz, hdr + 48, 10);
        sz[10] = 0;
        size = (unsigned long)atoi(sz);
        memcpy(hdr + 16, "0           ", 12);
        memcpy(nm, hdr, 16);
        nm[16] = 0;
        for (i = 15; i >= 0 && (nm[i] == ' ' || nm[i] == 0); i--)
            nm[i] = 0;
        if (strcmp(nm, "/") != 0 && strcmp(nm, "//") != 0 && body + 12 <= b.n) {
            unsigned int s1 = rd16(b.p + body), s2 = rd16(b.p + body + 2);
            if (s1 == 0 && s2 == 0xFFFF)
                wr32(b.p + body + 8, 0);
            else if (s1 == 0x14C)
                wr32(b.p + body + 4, 0);
        }
        pos = body + size + (size & 1);
    }
    ok = write_file(path, b.p, b.n);
    free(b.p);
    return ok;
}

/* ------------------------------------------------- LINK with VC6's qsort */

static const char QSORT_MEMBER[] = "build\\intel\\st_obj\\qsort.obj";

static int lib_member(const blob_t *lib, const char *want, const unsigned char **mp, unsigned long *mn)
{
    unsigned long pos = 8;
    const unsigned char *longnames = 0;
    unsigned long nlong = 0;
    if (lib->n < 8 || memcmp(lib->p, "!<arch>\n", 8) != 0)
        return 0;
    while (pos + 60 <= lib->n) {
        const unsigned char *hdr = lib->p + pos;
        char nm[17], sz[11];
        unsigned long size;
        int i;
        memcpy(nm, hdr, 16);
        nm[16] = 0;
        for (i = 15; i >= 0 && nm[i] == ' '; i--)
            nm[i] = 0;
        memcpy(sz, hdr + 48, 10);
        sz[10] = 0;
        size = (unsigned long)atoi(sz);
        if (strcmp(nm, "//") == 0) {
            longnames = hdr + 60;
            nlong = size;
        } else if (nm[0] == '/' && nm[1] >= '0' && nm[1] <= '9') {
            unsigned long off = (unsigned long)atoi(nm + 1);
            if (longnames && off < nlong && strcmp((const char *)longnames + off, want) == 0) {
                *mp = hdr + 60;
                *mn = size;
                return 1;
            }
        } else {
            size_t l = strlen(nm);
            while (l && nm[l - 1] == '/')
                nm[--l] = 0;
            if (strcmp(nm, want) == 0) {
                *mp = hdr + 60;
                *mn = size;
                return 1;
            }
        }
        pos += 60 + size + (size & 1);
    }
    return 0;
}

/* the .text sections of qsort.obj as one blob, qsort first */
static int qsort_layout(const unsigned char *d, unsigned long dn, buf_t *blob, char *err)
{
    unsigned int nsec = rd16(d + 2);
    unsigned long symp = rd32(d + 8), nsym = rd32(d + 12), i, k;
    long *symval, *symsec;
    long base[64];
    if (nsec > 63) {
        strcpy(err, "qsort.obj: too many sections");
        return 0;
    }
    symval = (long *)xmalloc((nsym + 1) * sizeof(long));
    symsec = (long *)xmalloc((nsym + 1) * sizeof(long));
    for (i = 0; i < nsym;) {
        const unsigned char *e = d + symp + 18 * i;
        unsigned int aux = e[17], a;
        symval[i] = (long)rd32(e + 8);
        symsec[i] = (short)rd16(e + 12);
        for (a = 1; a <= aux; a++) {
            symval[i + a] = 0;
            symsec[i + a] = -99;
        }
        i += 1 + aux;
    }
    for (k = 0; k < 64; k++)
        base[k] = -1;
    for (k = 0; k < nsec; k++) {
        const unsigned char *s = d + 20 + 40 * k;
        if (memcmp(s, ".text\0\0\0", 8) == 0) {
            while (blob->n % 16)
                put(blob, "\xCC", 1);
            base[k + 1] = (long)blob->n;
            put(blob, d + rd32(s + 20), rd32(s + 16));
        }
    }
    for (k = 0; k < nsec; k++) {
        const unsigned char *s = d + 20 + 40 * k;
        unsigned long rp = rd32(s + 24), nr = rd16(s + 32), r;
        if (memcmp(s, ".text\0\0\0", 8) != 0)
            continue;
        for (r = 0; r < nr; r++) {
            unsigned long va = rd32(d + rp + 10 * r), si = rd32(d + rp + 10 * r + 4);
            unsigned int ty = rd16(d + rp + 10 * r + 8);
            long at, add, sec;
            if (ty != 0x14 || si >= nsym) {
                strcpy(err, "qsort.obj: unexpected relocation");
                return 0;
            }
            sec = symsec[si];
            if (sec < 1 || sec > 63 || base[sec] < 0) {
                strcpy(err, "qsort.obj: relocation to a non-code section");
                return 0;
            }
            at = base[k + 1] + (long)va;
            add = (long)rd32(blob->p + at);
            wr32(blob->p + at, (unsigned long)(base[sec] + symval[si] + add - (at + 4)));
        }
    }
    free(symval);
    free(symsec);
    (void)dn;
    return 1;
}

static long rva2off_raw(const unsigned char *d, unsigned long rva)
{
    unsigned long pe = rd32(d + 0x3C), nsec = rd16(d + pe + 6), optsz = rd16(d + pe + 20), sh = pe + 24 + optsz, i;
    for (i = 0; i < nsec; i++) {
        const unsigned char *s = d + sh + 40 * i;
        unsigned long vs = rd32(s + 8), va = rd32(s + 12), rs = rd32(s + 16), rp = rd32(s + 20);
        unsigned long m = vs > rs ? vs : rs;
        if (va <= rva && rva < va + m)
            return (long)(rp + rva - va);
    }
    return -1;
}

static unsigned long qsort_iat_va(const unsigned char *d)
{
    unsigned long pe = rd32(d + 0x3C), opt = pe + 24, base = rd32(d + opt + 28), imp = rd32(d + opt + 104);
    long p = rva2off_raw(d, imp);
    if (p < 0)
        return 0;
    for (;; p += 20) {
        unsigned long oft = rd32(d + p), name = rd32(d + p + 12), ft = rd32(d + p + 16);
        long q;
        if (!oft && !name && !ft)
            break;
        q = rva2off_raw(d, name);
        if (q >= 0 && _stricmp((const char *)d + q, "msvcrt.dll") == 0) {
            long t = rva2off_raw(d, oft ? oft : ft);
            unsigned long i;
            for (i = 0;; i++) {
                unsigned long ent = rd32(d + t + 4 * i);
                if (!ent)
                    break;
                if (!(ent & 0x80000000UL)) {
                    long h = rva2off_raw(d, ent);
                    if (h >= 0 && strcmp((const char *)d + h + 2, "qsort") == 0)
                        return base + ft + 4 * i;
                }
            }
        }
    }
    return 0;
}

int qsort_link(const char *link_in, const char *libc, const char *link_out, int *code_len, int *sites, char *err)
{
    blob_t lib, link;
    const unsigned char *mp;
    unsigned long mn, pe, nsec, optsz, opt, sa, fa, sh, vs, va, nva, nrp, nrs, end, base, iat, tgt, t_va, t_rs, t_rp, i;
    buf_t code, d;
    unsigned char *text;
    int n = 0, ok;
    if (!read_file(libc, &lib)) {
        sprintf(err, "cannot read %s", libc);
        return 0;
    }
    if (!lib_member(&lib, QSORT_MEMBER, &mp, &mn)) {
        sprintf(err, "%s has no %s", libc, QSORT_MEMBER);
        return 0;
    }
    memset(&code, 0, sizeof code);
    if (!qsort_layout(mp, mn, &code, err))
        return 0;
    free(lib.p);
    if (!read_file(link_in, &link)) {
        sprintf(err, "cannot read %s", link_in);
        return 0;
    }
    memset(&d, 0, sizeof d);
    put(&d, link.p, link.n);
    free(link.p);
    pe = rd32(d.p + 0x3C);
    nsec = rd16(d.p + pe + 6);
    optsz = rd16(d.p + pe + 20);
    opt = pe + 24;
    sa = rd32(d.p + opt + 32);
    fa = rd32(d.p + opt + 36);
    sh = opt + optsz;
    vs = rd32(d.p + sh + 40 * (nsec - 1) + 8);
    va = rd32(d.p + sh + 40 * (nsec - 1) + 12);
    nva = (va + vs + sa - 1) / sa * sa;
    nrp = (d.n + fa - 1) / fa * fa;
    nrs = (code.n + fa - 1) / fa * fa;
    while (d.n < nrp)
        put(&d, "\0", 1);
    put(&d, code.p, code.n);
    for (i = code.n; i < nrs; i++)
        put(&d, "\0", 1);
    end = sh + 40 * nsec;
    memcpy(d.p + end, ".qsort\0\0", 8);
    wr32(d.p + end + 8, code.n);
    wr32(d.p + end + 12, nva);
    wr32(d.p + end + 16, nrs);
    wr32(d.p + end + 20, nrp);
    memset(d.p + end + 24, 0, 12);
    wr32(d.p + end + 36, 0x60000020UL);
    d.p[pe + 6] = (unsigned char)(nsec + 1);
    d.p[pe + 7] = (unsigned char)((nsec + 1) >> 8);
    wr32(d.p + opt + 56, (nva + code.n + sa - 1) / sa * sa);
    base = rd32(d.p + opt + 28);
    iat = qsort_iat_va(d.p);
    if (!iat) {
        strcpy(err, "msvcrt.dll!qsort import not found");
        return 0;
    }
    tgt = base + nva;
    t_va = rd32(d.p + sh + 12);
    t_rs = rd32(d.p + sh + 16);
    t_rp = rd32(d.p + sh + 20);
    text = (unsigned char *)xmalloc(t_rs);
    memcpy(text, d.p + t_rp, t_rs);
    for (i = 0; i + 6 <= t_rs;) {
        if (text[i] == 0xFF && text[i + 1] == 0x15 && rd32(text + i + 2) == iat) {
            unsigned long fo = t_rp + i, at = base + t_va + i;
            d.p[fo] = 0xE8;
            wr32(d.p + fo + 1, tgt - (at + 5));
            d.p[fo + 5] = 0x90;
            n++;
            i += 6;
        } else
            i++;
    }
    for (i = 0; i + 6 <= t_rs;) {
        if (text[i] == 0x8B && text[i + 1] == 0x35 && rd32(text + i + 2) == iat) {
            unsigned long fo = t_rp + i;
            d.p[fo] = 0xBE;
            wr32(d.p + fo + 1, tgt);
            d.p[fo + 5] = 0x90;
            n++;
            i += 6;
        } else
            i++;
    }
    free(text);
    wr32(d.p + opt + 64, 0);
    ok = write_file(link_out, d.p, d.n);
    *code_len = (int)code.n;
    *sites = n;
    free(code.p);
    free(d.p);
    if (!ok)
        sprintf(err, "cannot write %s", link_out);
    return ok;
}

/* ------------------------------------------------ launcher pack entries */

static unsigned char *lz_decode(const unsigned char *src, unsigned long n_in, unsigned long out_n)
{
    unsigned char window[0x2000];
    unsigned long cap = out_n + 8 * 17 + 64, produced = 0, cursor = 0;
    unsigned char *out = (unsigned char *)xmalloc(cap);
    memset(window, 0, sizeof window);
    while (produced < out_n) {
        unsigned int flag, t;
        if (cursor >= n_in)
            flag = 0xFF;
        else
            flag = src[cursor++];
        for (t = 0; t < 8; t++) {
            if (produced + 32 > cap) {
                cap = cap * 2;
                out = (unsigned char *)realloc(out, cap);
                if (!out)
                    die("out of memory");
            }
            if (flag & 1) {
                unsigned int token, dist, ln, back;
                if (cursor + 2 <= n_in) {
                    token = src[cursor] | (src[cursor + 1] << 8);
                    cursor += 2;
                } else {
                    token = 0;
                    cursor = n_in;
                }
                dist = token & 0xFFF;
                ln = (token >> 12) + 2;
                back = (unsigned int)((produced - dist) & 0xFFFF);
                while (ln) {
                    unsigned int dest = (unsigned int)(produced & 0x1FFF), s = back & 0x1FFF, n = ln, c;
                    unsigned char chunk[4];
                    if (n > 0x2000 - dest)
                        n = 0x2000 - dest;
                    if (n > 0x2000 - s)
                        n = 0x2000 - s;
                    for (c = 0; c < (n >> 2); c++) {
                        memcpy(chunk, window + s + 4 * c, 4);
                        memcpy(window + dest + 4 * c, chunk, 4);
                    }
                    for (c = (n >> 2) * 4; c < n; c++)
                        window[dest + c] = window[s + c];
                    if (produced + n + 32 > cap) {
                        cap = (produced + n) * 2 + 64;
                        out = (unsigned char *)realloc(out, cap);
                        if (!out)
                            die("out of memory");
                    }
                    for (c = 0; c < n; c++)
                        out[produced + c] = window[dest + c];
                    produced += n;
                    back = (back + n) & 0xFFFF;
                    ln -= n;
                }
            } else {
                unsigned char b = cursor < n_in ? src[cursor] : 0xFF;
                if (cursor < n_in)
                    cursor++;
                window[produced & 0x1FFF] = b;
                out[produced++] = b;
            }
            flag >>= 1;
        }
    }
    return out;
}

int extract_pack(const blob_t *exe, const char *dest_dir, int *count, char *err)
{
    pe_t pe;
    const unsigned char *d = exe->p;
    unsigned long n = exe->n, doff, cnt, p, e;
    unsigned int name_len;
    *count = 0;
    if (!pe_open(&pe, d, n, err))
        return 0;
    if (n < pe.end + 16 || d[n - 1] != 0x12) {
        strcpy(err, "no WestPak overlay");
        return 0;
    }
    doff = rd32(d + n - 9);
    cnt = rd32(d + n - 5);
    if (cnt == 0 || cnt > 10000 || doff < pe.end + 2 || doff + 9 > n) {
        strcpy(err, "no WestPak overlay");
        return 0;
    }
    name_len = d[doff - 1];
    if (d[doff - 2] != 0 || name_len == 0) {
        strcpy(err, "no WestPak overlay");
        return 0;
    }
    p = doff;
    for (e = 0; e < cnt; e++) {
        unsigned int ln = d[p], flag = d[p + 1];
        unsigned long off = rd32(d + p + 2), span = rd32(d + p + 6), size = rd32(d + p + 10);
        char nm[300], *full, *k;
        if (ln >= sizeof nm || p + 14 + ln >= n) {
            strcpy(err, "damaged WestPak catalog");
            return 0;
        }
        memcpy(nm, d + p + 14, ln);
        nm[ln] = 0;
        for (k = nm; *k; k++)
            if (*k == '/')
                *k = '\\';
        p += 14 + ln + 1;
        full = path_join(dest_dir, nm);
        if (flag == 2) {
            mkdirs(full);
        } else if (flag == 1 || (flag == 0 && off != 0)) {
            char *pd = dir_name(full);
            int ok;
            mkdirs(pd);
            free(pd);
            if (off + (flag == 1 ? span : size) > n) {
                strcpy(err, "WestPak entry outside the file");
                return 0;
            }
            if (flag == 1) {
                unsigned char *dec = lz_decode(d + off, span, size);
                ok = write_file(full, dec, size);
                free(dec);
            } else
                ok = write_file(full, d + off, size);
            if (!ok) {
                sprintf(err, "cannot write %s", full);
                return 0;
            }
            (*count)++;
        }
        free(full);
    }
    return 1;
}
