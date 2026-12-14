/* util.c - logging, strings, files and folders for arckit.exe (C89, VC6). */
#include "kit.h"

HANDLE g_log = 0;

static void out_raw(HANDLE h, const char *s)
{
    DWORD w;
    const char *p = s;
    char buf[2];
    /* the log and the console both get CRLF line ends */
    while (*p) {
        const char *q = strchr(p, '\n');
        if (!q) {
            WriteFile(h, p, (DWORD)strlen(p), &w, 0);
            break;
        }
        if (q > p)
            WriteFile(h, p, (DWORD)(q - p), &w, 0);
        buf[0] = '\r';
        buf[1] = '\n';
        WriteFile(h, buf, 2, &w, 0);
        p = q + 1;
    }
}

static char *vstrf(const char *fmt, va_list ap)
{
    size_t cap = 1024;
    for (;;) {
        char *b = (char *)xmalloc(cap);
        int r = _vsnprintf(b, cap - 1, fmt, ap);
        if (r >= 0 && (size_t)r < cap - 1) {
            b[r] = 0;
            return b;
        }
        free(b);
        cap *= 4;
    }
}

char *strf(const char *fmt, ...)
{
    va_list ap;
    char *s;
    va_start(ap, fmt);
    s = vstrf(fmt, ap);
    va_end(ap);
    return s;
}

void logf_(const char *fmt, ...)
{
    va_list ap;
    char *s;
    va_start(ap, fmt);
    s = vstrf(fmt, ap);
    va_end(ap);
    if (g_log) {
        out_raw(g_log, s);
        out_raw(g_log, "\n");
    }
    free(s);
}

int g_quiet;                                /* 1: say() writes only the log file */

void say(const char *fmt, ...)
{
    va_list ap;
    char *s;
    va_start(ap, fmt);
    s = vstrf(fmt, ap);
    va_end(ap);
    if (!g_quiet) {
        out_raw(GetStdHandle(STD_OUTPUT_HANDLE), s);
        out_raw(GetStdHandle(STD_OUTPUT_HANDLE), "\n");
    }
    if (g_log) {
        out_raw(g_log, s);
        out_raw(g_log, "\n");
    }
    free(s);
}

void die(const char *fmt, ...)
{
    va_list ap;
    char *s;
    va_start(ap, fmt);
    s = vstrf(fmt, ap);
    va_end(ap);
    say("FAILED: %s", s);
    exit(1);
}

void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) {
        out_raw(GetStdHandle(STD_OUTPUT_HANDLE), "FAILED: out of memory\n");
        exit(1);
    }
    return p;
}

char *xstrdup(const char *s)
{
    char *d = (char *)xmalloc(strlen(s) + 1);
    strcpy(d, s);
    return d;
}

int file_exists(const char *p)
{
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

int dir_exists(const char *p)
{
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

int read_file(const char *p, blob_t *b)
{
    HANDLE h;
    DWORD hi, got;
    int tries;
    b->p = 0;
    b->n = 0;
    for (tries = 0; tries < 20; tries++) {
        h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE)
            break;
        if (GetLastError() != 32) /* sharing violation: Defender may hold it */
            return 0;
        Sleep(500);
    }
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    b->n = GetFileSize(h, &hi);
    b->p = (unsigned char *)xmalloc(b->n + 1);
    if (b->n && (!ReadFile(h, b->p, b->n, &got, 0) || got != b->n)) {
        CloseHandle(h);
        free(b->p);
        b->p = 0;
        return 0;
    }
    b->p[b->n] = 0;
    CloseHandle(h);
    return 1;
}

int write_file(const char *p, const void *d, unsigned long n)
{
    HANDLE h;
    DWORD w;
    int tries;
    for (tries = 0; tries < 20; tries++) {
        h = CreateFileA(p, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE)
            break;
        Sleep(500);
    }
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    if (n && (!WriteFile(h, d, n, &w, 0) || w != n)) {
        CloseHandle(h);
        return 0;
    }
    CloseHandle(h);
    return 1;
}

int copy_file(const char *src, const char *dst)
{
    int tries;
    for (tries = 0; tries < 20; tries++) {
        if (CopyFileA(src, dst, 0)) {
            /* a read-only source (copied from a CD) must not make a read-only copy */
            DWORD a = GetFileAttributesA(dst);
            if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_READONLY))
                SetFileAttributesA(dst, a & ~FILE_ATTRIBUTE_READONLY);
            return 1;
        }
        Sleep(500);
    }
    return 0;
}

int unlink_retry(const char *p)
{
    int tries;
    for (tries = 0; tries < 20; tries++) {
        if (!file_exists(p))
            return 1;
        if (DeleteFileA(p))
            return 1;
        Sleep(500);
    }
    return !file_exists(p);
}

int move_retry(const char *src, const char *dst)
{
    int tries;
    for (tries = 0; tries < 20; tries++) {
        DWORD a = GetFileAttributesA(src);
        if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_READONLY))
            SetFileAttributesA(src, a & ~FILE_ATTRIBUTE_READONLY);
        if (MoveFileA(src, dst))
            return 1;
        Sleep(500);
    }
    return 0;
}

int mkdirs(const char *p)
{
    char buf[1024];
    size_t i, n = strlen(p);
    if (n >= sizeof buf)
        return 0;
    strcpy(buf, p);
    for (i = 3; i <= n; i++) {
        if (buf[i] == '\\' || buf[i] == '/' || buf[i] == 0) {
            char c = buf[i];
            buf[i] = 0;
            if (!dir_exists(buf))
                CreateDirectoryA(buf, 0);
            buf[i] = c;
        }
    }
    return dir_exists(p);
}

char *path_join(const char *a, const char *b)
{
    size_t n = strlen(a);
    if (n && (a[n - 1] == '\\' || a[n - 1] == '/'))
        return strf("%s%s", a, b);
    return strf("%s\\%s", a, b);
}

const char *base_name(const char *p)
{
    const char *a = strrchr(p, '\\'), *b = strrchr(p, '/');
    if (b > a)
        a = b;
    return a ? a + 1 : p;
}

char *dir_name(const char *p)
{
    char *d = xstrdup(p);
    char *s = (char *)base_name(d);
    if (s > d)
        s[-1] = 0;
    else
        d[0] = 0;
    return d;
}

char *find_file(const char *dir, const char *name)
{
    char *p = path_join(dir, name);
    char *pat;
    HANDLE h;
    WIN32_FIND_DATAA fd;
    if (file_exists(p))
        return p;
    free(p);
    pat = path_join(dir, "*");
    h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    do {
        if (_stricmp(fd.cFileName, name) == 0) {
            FindClose(h);
            return path_join(dir, fd.cFileName);
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return 0;
}

void sl_add(strlist_t *l, const char *s)
{
    if (l->n == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 64;
        l->v = (char **)realloc(l->v, l->cap * sizeof(char *));
        if (!l->v)
            die("out of memory");
    }
    l->v[l->n++] = xstrdup(s);
}

static int cmp_str(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

void sl_sort(strlist_t *l)
{
    if (l->n > 1)
        qsort(l->v, l->n, sizeof(char *), cmp_str);
}

int sl_has(const strlist_t *l, const char *s)
{
    int i;
    for (i = 0; i < l->n; i++)
        if (strcmp(l->v[i], s) == 0)
            return 1;
    return 0;
}

int ends_with_i(const char *s, const char *suf)
{
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && _stricmp(s + a - b, suf) == 0;
}

void list_dir(const char *dir, const char *suffix, int want_dirs, strlist_t *out)
{
    char *pat = path_join(dir, "*");
    HANDLE h;
    WIN32_FIND_DATAA fd;
    h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do {
        int isdir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
            continue;
        if (isdir != want_dirs)
            continue;
        /* case-sensitive suffix, as Python's str.endswith in the Linux scripts */
        if (suffix && (strlen(fd.cFileName) < strlen(suffix) ||
                       strcmp(fd.cFileName + strlen(fd.cFileName) - strlen(suffix), suffix) != 0))
            continue;
        sl_add(out, fd.cFileName);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

unsigned long rd32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

unsigned int rd16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

void wr32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}
