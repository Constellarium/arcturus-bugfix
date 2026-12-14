/*
 * sort.c - identify and file everything dropped into prerequisites\.
 *
 * Every file anywhere under prerequisites\ (any name, any sub-folder) is
 * identified by its SHA-1 against two committed lists (hashes and names
 * only, no file contents):
 *   exes.txt       the game executables (your own copies)
 *   toolchain.txt  the compiler, linker, SDK headers and libraries, with the
 *                  path each one must have under prerequisites\toolchain\ and the
 *                  releases that need it
 * A known Arcturus exe (build target or not) is moved to
 * prerequisites\exe\<release>\<version>\ (the folder column of exes.txt).
 * A toolchain file is moved to prerequisites\toolchain\<path>; when several
 * paths need the same bytes the other paths get copies. Nothing is deleted.
 * Unknown files, duplicates and other versions of toolchain files are moved
 * to prerequisites\safe-to-delete\, keeping their path relative to
 * prerequisites\ so names never collide; later runs do not look in there.
 * Conflicts, files that cannot be read or moved, and unknown files named like
 * an Arcturus exe stay where they are and are listed with the reason. A second
 * copy of a known Arcturus exe that is already filed also stays where it is:
 * Arcturus files never go to safe-to-delete\.
 * After the sort, every other folder directly under prerequisites\ (old kit
 * folders, release folders the sort emptied, folders holding only a kit
 * marker such as KIT-DRIVE.txt) is moved into safe-to-delete\ with its path
 * kept, so prerequisites\ ends with only README.md, exe\, toolchain\ and
 * safe-to-delete\. A folder that still holds a file left in place for a reason
 * above stays where it is.
 * C89, compiles with VC6.
 */
#include "kit.h"

/* first folder of a path relative to prerequisites\ (with its subfolders), or "" */
static char *top_dir(const char *rel)
{
    const char *b = strchr(rel, '\\');
    char *d;
    if (!b)
        return xstrdup("");
    d = (char *)xmalloc((size_t)(b - rel) + 2);
    memcpy(d, rel, (size_t)(b - rel));
    d[b - rel] = '\\';
    d[b - rel + 1] = 0;
    return d;
}

typedef struct {
    char sha1[41];
    unsigned long size;
    char *a, *b, *c, *d;  /* exes: release, name, target, description; tools: path, releases */
    int present;
} ent_t;

typedef struct {
    ent_t *v;
    int n, cap;
} cat_t;

static cat_t g_exes, g_tools;
static strlist_t g_tsprefix, g_tsid, g_tsdesc;
static char *g_pre, *g_tooldir, *g_trash;
static unsigned long *g_sizes;
static int g_nsizes;
static int g_moved, g_copied, g_aside, g_dirs;

typedef struct { char *path, *why; } left_t;
static left_t *g_left;
static int g_nleft, g_capleft;

static void left(const char *path, const char *why)
{
    if (g_nleft == g_capleft) {
        g_capleft = g_capleft ? g_capleft * 2 : 64;
        g_left = (left_t *)realloc(g_left, g_capleft * sizeof(left_t));
        if (!g_left)
            die("out of memory");
    }
    g_left[g_nleft].path = xstrdup(path);
    g_left[g_nleft].why = xstrdup(why);
    g_nleft++;
}

static char *field(char **s)
{
    char *p = *s, *t = strchr(p, '\t');
    if (t) {
        *t = 0;
        *s = t + 1;
    } else
        *s = p + strlen(p);
    return xstrdup(p);
}

static int ent_cmp(const void *x, const void *y)
{
    int r = strcmp(((const ent_t *)x)->sha1, ((const ent_t *)y)->sha1);
    if (r)
        return r;
    return strcmp(((const ent_t *)x)->a, ((const ent_t *)y)->a);
}

static void load(const char *path, cat_t *c, int nf)
{
    blob_t b;
    char *line, *next;
    if (!read_file(path, &b))
        die("cannot read %s (re-extract the zip)", path);
    for (line = (char *)b.p; line && *line; line = next) {
        char *s, *h;
        ent_t *e;
        next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        if (strchr(line, '\r'))
            *strchr(line, '\r') = 0;
        if (!*line || *line == '#')
            continue;
        if (c->n == c->cap) {
            c->cap = c->cap ? c->cap * 2 : 256;
            c->v = (ent_t *)realloc(c->v, c->cap * sizeof(ent_t));
            if (!c->v)
                die("out of memory");
        }
        e = &c->v[c->n++];
        memset(e, 0, sizeof *e);
        s = line;
        h = field(&s);
        if (strlen(h) != 40)
            die("%s: bad line: %s", path, line);
        strcpy(e->sha1, h);
        free(h);
        h = field(&s);
        e->size = (unsigned long)atoi(h);
        free(h);
        e->a = field(&s);
        e->b = field(&s);
        e->c = nf > 2 ? field(&s) : xstrdup("");
        e->d = nf > 3 ? field(&s) : xstrdup("");
    }
    free(b.p);
    qsort(c->v, c->n, sizeof(ent_t), ent_cmp);
}

static void load_toolsets(const char *path)
{
    blob_t b;
    char *line, *next;
    if (!read_file(path, &b))
        die("cannot read %s (re-extract the zip)", path);
    for (line = (char *)b.p; line && *line; line = next) {
        char *s, *f;
        next = strchr(line, '\n');
        if (next)
            *next++ = 0;
        if (strchr(line, '\r'))
            *strchr(line, '\r') = 0;
        if (!*line || *line == '#')
            continue;
        s = line;
        f = field(&s);
        sl_add(&g_tsprefix, f);
        free(f);
        f = field(&s);
        sl_add(&g_tsid, f);
        free(f);
        f = field(&s);
        sl_add(&g_tsdesc, f);
        free(f);
    }
    free(b.p);
}

static int toolset_of(const char *relpath)
{
    int i, best = -1;
    size_t bl = 0;
    for (i = 0; i < g_tsprefix.n; i++) {
        size_t l = strlen(g_tsprefix.v[i]);
        if (l > bl && _strnicmp(relpath, g_tsprefix.v[i], l) == 0 && (relpath[l] == '\\' || relpath[l] == 0)) {
            best = i;
            bl = l;
        }
    }
    return best;
}

static int ul_cmp(const void *x, const void *y)
{
    unsigned long a = *(const unsigned long *)x, b = *(const unsigned long *)y;
    return a < b ? -1 : a > b;
}

static int size_known(unsigned long s)
{
    int lo = 0, hi = g_nsizes - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (g_sizes[m] == s)
            return 1;
        if (g_sizes[m] < s)
            lo = m + 1;
        else
            hi = m - 1;
    }
    return 0;
}

/* first index of sha1 in c, or -1 */
static int find_sha1(const cat_t *c, const char *h)
{
    int lo = 0, hi = c->n - 1, r = -1;
    while (lo <= hi) {
        int m = (lo + hi) / 2, k = strcmp(c->v[m].sha1, h);
        if (k == 0) {
            r = m;
            hi = m - 1;
        } else if (k < 0)
            lo = m + 1;
        else
            hi = m - 1;
    }
    return r;
}

static int name_in_tools(const char *name)
{
    int i;
    for (i = 0; i < g_tools.n; i++)
        if (_stricmp(base_name(g_tools.v[i].a), name) == 0)
            return i;
    return -1;
}

static const char *rel_to_pre(const char *p)
{
    size_t l = strlen(g_pre);
    if (_strnicmp(p, g_pre, l) == 0 && p[l] == '\\')
        return p + l + 1;
    return p;
}

/* a file that matches no list but has the name of a known Arcturus exe stays
   where it was dropped, with a warning (it may be a version nobody listed yet) */
static int unknown_exe_name(const char *p)
{
    int i;
    char h[41];
    for (i = 0; i < g_exes.n; i++)
        if (_stricmp(g_exes.v[i].b, base_name(p)) == 0)
            break;
    if (i == g_exes.n)
        return 0;
    if (!sha1_file(p, h)) {
        left(p, "could not be read (locked or no permission)");
        return 1;
    }
    {
        char *w = strf("Unknown %s with checksum %s in prerequisites folder, not a build target", base_name(p), h);
        left(p, w);
        free(w);
    }
    return 1;
}

/* move a file nothing needs to safe-to-delete\<its path under prerequisites\>;
   if that cannot be done it stays where it is */
static void set_aside(const char *p, const char *why)
{
    char *dest = path_join(g_trash, rel_to_pre(p)), *dd = dir_name(dest);
    mkdirs(dd);
    free(dd);
    if (!file_exists(dest) && move_retry(p, dest)) {
        left(p, why);
        g_aside++;
    } else {
        char *w = strf("could not be moved to safe-to-delete\\ (%s)", why);
        left(p, w);
        free(w);
    }
    free(dest);
}

static void handle_file(const char *p, unsigned long size)
{
    char h[41];
    int i, j;
    if (_stricmp(base_name(p), "KIT-DRIVE.txt") == 0 || _stricmp(base_name(p), "README.md") == 0)
        return;
    if (!size_known(size)) {
        if (unknown_exe_name(p))
            return;
        if (name_in_tools(base_name(p)) >= 0) {
            char *w = strf("a different version of %s, not used", base_name(p));
            set_aside(p, w);
            free(w);
        } else
            set_aside(p, "unknown file, not used by any build");
        return;
    }
    if (!sha1_file(p, h)) {
        left(p, "could not be read (locked or no permission)");
        return;
    }
    i = find_sha1(&g_exes, h);
    if (i >= 0) {
        ent_t *e = &g_exes.v[i];
        char *dest, *dd;
        int target = _stricmp(e->c, "yes") == 0;
        dd = path_join(g_pre, e->a);
        dest = path_join(dd, e->b);
        free(dd);
        if (_stricmp(dest, p) == 0) {
            e->present = 1;
        } else if (file_exists(dest)) {
            char h2[41];
            if (sha1_file(dest, h2) && strcmp(h2, h) == 0) {
                /* an Arcturus file: never set aside, even as a second copy */
                char *w = strf("kept here: same file as %s (a known Arcturus file, never put in safe-to-delete\\)",
                               rel_to_pre(dest));
                left(p, w);
                free(w);
                e->present = 1;
            } else {
                char *w = strf("conflict: %s already holds a different file", rel_to_pre(dest));
                left(p, w);
                free(w);
            }
        } else if ((dd = dir_name(dest), mkdirs(dd), free(dd), move_retry(p, dest))) {
            say("   sorted   %-18s %-15s %s%s  (from %s)", e->a, e->b, e->d, target ? "" : " [not a build target]", rel_to_pre(p));
            e->present = 1;
            g_moved++;
        } else {
            left(p, "could not be moved (locked?)");
        }
        free(dest);
        return;
    }
    i = find_sha1(&g_tools, h);
    if (i >= 0) {
        int placed = 0, first_missing = -1, conflict = 0;
        char *src = xstrdup(p);
        for (j = i; j < g_tools.n && strcmp(g_tools.v[j].sha1, h) == 0; j++) {
            char *dest = path_join(g_tooldir, g_tools.v[j].a);
            if (_stricmp(dest, p) == 0) {
                g_tools.v[j].present = 1;
                placed = 1;
            } else if (file_exists(dest)) {
                char h2[41];
                if (g_tools.v[j].present || (sha1_file(dest, h2) && strcmp(h2, h) == 0))
                    g_tools.v[j].present = 1;
                else {
                    char *w = strf("conflict: toolchain\\%s already holds a different file", g_tools.v[j].a);
                    left(p, w);
                    free(w);
                    conflict = 1;
                }
            } else if (first_missing < 0)
                first_missing = j;
            free(dest);
        }
        if (first_missing >= 0 && !placed) {
            /* move this file to the first place that needs it */
            char *dest = path_join(g_tooldir, g_tools.v[first_missing].a);
            char *dd = dir_name(dest);
            mkdirs(dd);
            free(dd);
            if (move_retry(p, dest)) {
                g_tools.v[first_missing].present = 1;
                free(src);
                src = dest;
                placed = 1;
                g_moved++;
                logf_("  filed  toolchain\\%s  (from %s)", g_tools.v[first_missing].a, rel_to_pre(p));
            } else {
                left(p, "could not be moved (locked?)");
                free(dest);
            }
        }
        if (placed || !conflict) {
            /* copies for the other places that need the same bytes */
            const char *from = placed ? src : p;
            for (j = i; j < g_tools.n && strcmp(g_tools.v[j].sha1, h) == 0; j++) {
                char *dest;
                if (g_tools.v[j].present)
                    continue;
                dest = path_join(g_tooldir, g_tools.v[j].a);
                if (!file_exists(dest)) {
                    char *dd = dir_name(dest);
                    mkdirs(dd);
                    free(dd);
                    if (copy_file(from, dest)) {
                        g_tools.v[j].present = 1;
                        g_copied++;
                        logf_("  copied toolchain\\%s  (same bytes as %s)", g_tools.v[j].a, rel_to_pre(from));
                    }
                }
                free(dest);
            }
            if (!placed && !conflict)
                set_aside(p, "duplicate of a toolchain file already in toolchain\\");
        }
        free(src);
        return;
    }
    if (unknown_exe_name(p))
        return;
    j = name_in_tools(base_name(p));
    if (j >= 0) {
        char *w = strf("a different version of %s, not used", base_name(p));
        set_aside(p, w);
        free(w);
        return;
    }
    set_aside(p, "unknown file, not used by any build");
}

typedef struct { char *name; unsigned long size; } fent_t;

static int fent_cmp(const void *x, const void *y)
{
    return strcmp(((const fent_t *)x)->name, ((const fent_t *)y)->name);
}

static void walk(const char *dir, int depth)
{
    char *pat = path_join(dir, "*");
    HANDLE h;
    WIN32_FIND_DATAA fd;
    strlist_t dirs;
    fent_t *files = 0;
    int nf = 0, capf = 0, i;
    memset(&dirs, 0, sizeof dirs);
    h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
            continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            sl_add(&dirs, fd.cFileName);
        else {
            if (nf == capf) {
                capf = capf ? capf * 2 : 64;
                files = (fent_t *)realloc(files, capf * sizeof(fent_t));
                if (!files)
                    die("out of memory");
            }
            files[nf].name = xstrdup(fd.cFileName);
            /* files of 4 GB and more (disc images) are never on the lists */
            files[nf].size = fd.nFileSizeHigh ? 0xFFFFFFFFUL : fd.nFileSizeLow;
            nf++;
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    if (nf > 1)
        qsort(files, nf, sizeof(fent_t), fent_cmp);
    sl_sort(&dirs);
    for (i = 0; i < nf; i++) {
        char *p;
        if (!(depth == 0 && (_stricmp(files[i].name, "PUT-YOUR-FILES-HERE.txt") == 0 ||
                             _stricmp(files[i].name, "REQUIRED.txt") == 0))) {
            p = path_join(dir, files[i].name);
            handle_file(p, files[i].size);
            free(p);
        }
        free(files[i].name);
    }
    free(files);
    for (i = 0; i < dirs.n; i++) {
        char *p = path_join(dir, dirs.v[i]);
        if (depth == 0 && _stricmp(dirs.v[i], "safe-to-delete") == 0) {
            free(p);
            continue;           /* what earlier runs set aside */
        }
        if (depth < 40)
            walk(p, depth + 1);
        free(p);
    }
}

/* files a kit wrote or shipped that no build reads; they do not keep a
   leftover folder in prerequisites\ */
static int kit_marker(const char *name)
{
    return _stricmp(name, "KIT-DRIVE.txt") == 0 || _stricmp(name, "KIT-TOOLS.txt") == 0 ||
           _stricmp(name, "README.md") == 0 || _stricmp(name, "PUT-YOUR-FILES-HERE.txt") == 0 ||
           _stricmp(name, "REQUIRED.txt") == 0;
}

/* 1 if every file under dir is a kit marker, i.e. the sort left nothing there
   on purpose (conflicts, unknown files named like an Arcturus exe, ...) */
static int only_markers(const char *dir, int depth)
{
    char *pat = path_join(dir, "*");
    HANDLE h;
    WIN32_FIND_DATAA fd;
    int ok = 1;
    h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h == INVALID_HANDLE_VALUE)
        return 1;
    do {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
            continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            char *p = path_join(dir, fd.cFileName);
            ok = depth < 40 && only_markers(p, depth + 1);
            free(p);
        } else
            ok = kit_marker(fd.cFileName);
    } while (ok && FindNextFileA(h, &fd));
    FindClose(h);
    return ok;
}

/* a name in dir that is not taken: name, else name.2, name.3, ... */
static char *free_name(const char *dir, const char *name)
{
    char *p = path_join(dir, name);
    int i;
    for (i = 2; i < 1000 && GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; i++) {
        char *n = strf("%s.%d", name, i);
        free(p);
        p = path_join(dir, n);
        free(n);
    }
    return p;
}

/* move folder src to dst; when dst is already there (files set aside from it
   earlier), merge src into it. 1 when src is gone. */
static int move_dir(const char *src, const char *dst, int depth)
{
    char *pat;
    HANDLE h;
    WIN32_FIND_DATAA fd;
    int ok = 1;
    if (!dir_exists(dst)) {
        char *dd = dir_name(dst);
        mkdirs(dd);
        free(dd);
        if (move_retry(src, dst))
            return 1;
    }
    mkdirs(dst);
    pat = path_join(src, "*");
    h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            char *s, *d;
            if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
                continue;
            s = path_join(src, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                d = path_join(dst, fd.cFileName);
                if (depth >= 40 || (file_exists(d) && !dir_exists(d)) || !move_dir(s, d, depth + 1))
                    ok = 0;
            } else {
                d = free_name(dst, fd.cFileName);
                if (!move_retry(s, d))
                    ok = 0;
            }
            free(s);
            free(d);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    /* only removes src once it is empty: everything in it was moved above */
    return ok && RemoveDirectoryA(src);
}

/* move what is left directly under prerequisites\ besides README.md, exe\,
   toolchain\ and safe-to-delete\ into safe-to-delete\ */
static void tidy(void)
{
    strlist_t dirs, files;
    int i;
    memset(&dirs, 0, sizeof dirs);
    memset(&files, 0, sizeof files);
    list_dir(g_pre, 0, 1, &dirs);
    list_dir(g_pre, 0, 0, &files);
    sl_sort(&dirs);
    sl_sort(&files);
    for (i = 0; i < dirs.n; i++) {
        char *p, *d;
        if (_stricmp(dirs.v[i], "exe") == 0 || _stricmp(dirs.v[i], "toolchain") == 0 ||
            _stricmp(dirs.v[i], "safe-to-delete") == 0)
            continue;
        p = path_join(g_pre, dirs.v[i]);
        d = path_join(g_trash, dirs.v[i]);
        if (!only_markers(p, 0))
            logf_("   kept     %s\\  (still holds a file listed above)", dirs.v[i]);
        else if (move_dir(p, d, 0)) {
            logf_("   folder   %s\\ moved to safe-to-delete\\", dirs.v[i]);
            g_dirs++;
        } else
            left(p, "could not be moved to safe-to-delete\\ (a leftover folder, locked?)");
        free(p);
        free(d);
    }
    for (i = 0; i < files.n; i++) {
        char *p, *d;
        if (_stricmp(files.v[i], "README.md") == 0 || !kit_marker(files.v[i]))
            continue;           /* anything else here was left above for a reason */
        p = path_join(g_pre, files.v[i]);
        mkdirs(g_trash);
        d = free_name(g_trash, files.v[i]);
        if (move_retry(p, d)) {
            logf_("   file     %s moved to safe-to-delete\\", files.v[i]);
            g_aside++;
        }
        free(p);
        free(d);
    }
}

static void load_all(const char *root)
{
    char *kd = path_join(root, "tools\\kit");
    char *p;
    int i;
    if (g_exes.n)
        return;
    p = path_join(kd, "exes.txt");
    load(p, &g_exes, 4);
    free(p);
    p = path_join(kd, "toolchain.txt");
    load(p, &g_tools, 2);
    free(p);
    p = path_join(kd, "toolsets.txt");
    load_toolsets(p);
    free(p);
    free(kd);
    g_sizes = (unsigned long *)xmalloc((g_exes.n + g_tools.n) * sizeof(unsigned long));
    for (i = 0; i < g_exes.n; i++)
        g_sizes[g_nsizes++] = g_exes.v[i].size;
    for (i = 0; i < g_tools.n; i++)
        g_sizes[g_nsizes++] = g_tools.v[i].size;
    qsort(g_sizes, g_nsizes, sizeof(unsigned long), ul_cmp);
    g_pre = path_join(root, "prerequisites");
    g_tooldir = path_join(g_pre, "toolchain");
    g_trash = path_join(g_pre, "safe-to-delete");
}

void load_catalogs(const char *root)
{
    load_all(root);
}

int sort_prerequisites(const char *root)
{
    int i, j, problems = 0, nunk = 0;
    load_all(root);
    for (i = 0; i < g_nleft; i++) {     /* a second run (after a disc copy) reports afresh */
        free(g_left[i].path);
        free(g_left[i].why);
    }
    g_nleft = g_moved = g_copied = g_aside = g_dirs = 0;
    mkdirs(g_pre);
    mkdirs(g_tooldir);
    walk(g_pre, 0);
    tidy();
    say("   %d file(s) filed, %d extra copies made, %d moved to safe-to-delete\\, %d leftover folder(s) moved there"
        " (details in BUILD-LOG.txt)", g_moved, g_copied, g_aside, g_dirs);
    /* left behind: every file and why. Serious reasons are always shown one by
       one; when a whole CD was copied in, the harmless ones (unknown, duplicate,
       another version) are counted per folder on screen and listed in the log. */
    {
        static const char *order[] = {"conflict", "could not", "Unknown ", "duplicate", "a different version",
                                      "unknown", "kept here", 0};
        int k, many = g_nleft > 150;
        for (k = 0; order[k]; k++) {
            int harmless = k >= 3;
            strlist_t dirs;
            memset(&dirs, 0, sizeof dirs);
            for (i = 0; i < g_nleft; i++) {
                if (strncmp(g_left[i].why, order[k], strlen(order[k])) != 0)
                    continue;
                if (k < 2)
                    problems++;
                else
                    nunk++;
                if (many && harmless) {
                    char *d = top_dir(rel_to_pre(g_left[i].path));
                    if (!sl_has(&dirs, d))
                        sl_add(&dirs, d);
                    free(d);
                    logf_("   aside    %s  (%s)", rel_to_pre(g_left[i].path), g_left[i].why);
                } else if (k == 2) {
                    int q = g_quiet;    /* shown on the edition menu too */
                    g_quiet = 0;
                    say("   WARNING  %s: %s.", rel_to_pre(g_left[i].path), g_left[i].why);
                    g_quiet = q;
                }
                else
                    say("   %s %s  (%s)", harmless && k != 6 ? "aside   " : "left    ", rel_to_pre(g_left[i].path), g_left[i].why);
            }
            for (j = 0; j < dirs.n; j++) {
                int c = 0;
                for (i = 0; i < g_nleft; i++)
                    if (strncmp(g_left[i].why, order[k], strlen(order[k])) == 0) {
                        char *d = top_dir(rel_to_pre(g_left[i].path));
                        if (strcmp(d, dirs.v[j]) == 0)
                            c++;
                        free(d);
                    }
                say("   aside    %5d file(s) from %s  (%s; each one is listed in BUILD-LOG.txt)", c,
                    dirs.v[j][0] ? dirs.v[j] : "prerequisites\\ itself",
                    k == 3 ? "duplicates" : k == 4 ? "other versions of needed files, not used" :
                    k == 6 ? "second copies of known Arcturus files, left in place" : "unknown, not used");
            }
        }
    }
    /* game exes */
    for (i = 0; i < g_exes.n; i++) {
        ent_t *e = &g_exes.v[i];
        if (_stricmp(e->c, "yes") == 0 && !e->present) {
            char *dd = path_join(g_pre, e->a), *dest = path_join(dd, e->b);
            char h[41];
            if (file_exists(dest) && sha1_file(dest, h) && strcmp(h, e->sha1) == 0)
                e->present = 1;
            free(dd);
            free(dest);
        }
    }
    /* toolchain files already in place that the walk did not reach */
    for (i = 0; i < g_tools.n; i++) {
        if (!g_tools.v[i].present) {
            char *dest = path_join(g_tooldir, g_tools.v[i].a);
            char h[41];
            if (file_exists(dest) && sha1_file(dest, h) && strcmp(h, g_tools.v[i].sha1) == 0)
                g_tools.v[i].present = 1;
            free(dest);
        }
    }
    say("");
    say("   Toolchain files in prerequisites\\toolchain:");
    for (j = 0; j < g_tsid.n; j++) {
        int need = 0, have = 0, shown = 0, k, seen = 0;
        char ex[400];
        for (k = 0; k < j; k++)
            if (strcmp(g_tsid.v[k], g_tsid.v[j]) == 0)
                seen = 1;
        if (seen)
            continue;           /* one line per toolset, however many folders it has */
        ex[0] = 0;
        for (i = 0; i < g_tools.n; i++) {
            int ts = toolset_of(g_tools.v[i].a);
            if (ts < 0 || strcmp(g_tsid.v[ts], g_tsid.v[j]) != 0 || strcmp(g_tools.v[i].b, "-") == 0)
                continue;           /* "-": filed, but no build needs this copy (NMAKE) */
            need++;
            if (g_tools.v[i].present)
                have++;
            else {
                logf_("   missing toolchain\\%s  (SHA1 %s, %lu bytes)", g_tools.v[i].a, g_tools.v[i].sha1, g_tools.v[i].size);
                if (shown < 3 && strlen(ex) + strlen(g_tools.v[i].a) < 300) {
                    strcat(ex, shown ? ", " : "");
                    strcat(ex, base_name(g_tools.v[i].a));
                    shown++;
                }
            }
        }
        if (!need)
            continue;
        if (have == need)
            say("   ok       %-20s %4d of %4d  %s", g_tsid.v[j], have, need, g_tsdesc.v[j]);
        else
            say("   MISSING  %-20s %4d of %4d  %s\n            missing e.g. %s%s", g_tsid.v[j], have, need, g_tsdesc.v[j], ex,
                need - have > shown ? " ... (each one is listed in BUILD-LOG.txt)" : "");
    }
    return problems;
}

const char *exe_path(const char *rel, const char *name)
{
    int i;
    static char buf[MAX_PATH * 2];
    for (i = 0; i < g_exes.n; i++)
        if (strcmp(g_exes.v[i].a, rel) == 0 && _stricmp(g_exes.v[i].b, name) == 0 && g_exes.v[i].present &&
            _stricmp(g_exes.v[i].c, "yes") == 0) {
            sprintf(buf, "%s\\%s\\%s", g_pre, rel, g_exes.v[i].b);
            return buf;
        }
    return 0;
}

const char *exe_sha1(const char *rel, const char *name)
{
    int i;
    for (i = 0; i < g_exes.n; i++)
        if (strcmp(g_exes.v[i].a, rel) == 0 && _stricmp(g_exes.v[i].b, name) == 0 && _stricmp(g_exes.v[i].c, "yes") == 0)
            return g_exes.v[i].sha1;
    return "?";
}

int exe_has_sha1(const char *sha1)
{
    int i;
    for (i = 0; i < g_exes.n; i++)
        if (_stricmp(g_exes.v[i].sha1, sha1) == 0 && g_exes.v[i].present && _stricmp(g_exes.v[i].c, "yes") == 0)
            return 1;
    return 0;
}

static int has_rel(const char *list, const char *rel)
{
    size_t l = strlen(rel);
    const char *p = list;
    while (*p) {
        if (strncmp(p, rel, l) == 0 && (p[l] == ',' || p[l] == 0))
            return 1;
        p = strchr(p, ',');
        if (!p)
            break;
        p++;
    }
    return 0;
}

int toolset_report(const char *rel, char *why, int whylen)
{
    int i, j, k, ok = 1;
    why[0] = 0;
    for (j = 0; j < g_tsid.n; j++) {
        int miss = 0, seen = 0;
        for (k = 0; k < j; k++)
            if (strcmp(g_tsid.v[k], g_tsid.v[j]) == 0)
                seen = 1;
        if (seen)
            continue;
        for (i = 0; i < g_tools.n; i++) {
            int ts = toolset_of(g_tools.v[i].a);
            if (!g_tools.v[i].present && ts >= 0 && strcmp(g_tsid.v[ts], g_tsid.v[j]) == 0 && has_rel(g_tools.v[i].b, rel))
                miss++;
        }
        if (miss) {
            char t[200];
            sprintf(t, "%s%d from %s", ok ? "" : ", ", miss, g_tsid.v[j]);
            if ((int)(strlen(why) + strlen(t)) < whylen - 1)
                strcat(why, t);
            ok = 0;
        }
    }
    return ok;
}
