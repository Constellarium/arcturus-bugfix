/*
 * arckit.c - the small helper behind BUILD.bat and the makefiles.
 *
 * The compile and link commands are in tools\make\<release>.mak (NMAKE).
 * This program only does what cmd and NMAKE cannot:
 *   arckit prepare <root> <edition|target|all> [folder [version]]
 *        sort prerequisites\ by SHA-1 (leftover folders go to safe-to-delete\),
 *        copy what is still missing from mounted discs/ISOs (and [folder])
 *        (read-only on the source, copy only) and sort those in, check the
 *        release, map X: and T: (subst), write build\kit\drives.mak
 *   arckit sort <root>                   only the sort step
 *   arckit finish <root> <edition|target|all> [version]   results table (SHA-1), unmap drives
 *   arckit unmap <root>
 *   arckit scan <root> [folder]          sort prerequisites\, then copy what is
 *                                        still missing from discs/ISOs, then sort
 *   arckit status <root>                 the BUILD.bat menu lines (ready / missing per edition)
 *   arckit versions <root> <edition>     list the versions present; exit code = how many
 * Byte tools used by the makefiles:
 *   arckit rsrc2res <exe> <out.res>       resources of your exe -> .res
 *   arckit qsortlink <LINK.EXE> <LIBC.LIB> <out LINK.EXE>   the patched LINK
 *   arckit pack <launcher exe> <out folder>   the launcher's pack entries
 *   arckit stamp obj|lib <file>           zero the COFF time stamps
 *   arckit stamp pe <file> <hex>          set the PE time stamp
 *   arckit fstream <FSTREAM> <out>        the Dinkumware <fstream> fix
 *   arckit check <sha1> <file> [<sha1> <file>...]   stop unless they match
 *   arckit sha1 <file>...
 *   arckit run <program> <args>           run a compiler/linker in a clean environment
 * C89, compiles with VC6.
 */
#include "kit.h"

static char *ROOT, *PRE, *TOOLDIR, *OUTPUT, *BUILT, *LOGFILE, *RESULTS, *STATEF;
static char X = 0, T = 0;
static char SYSPATH[600];
static char TOKEN[64];

#define LAN_DVD_SHA1 "5aa84e6d6dda451837b1554a44b5de84ceee8f49"
#define LAN_CD_SHA1 "d860278381b342e2ed9ae413dc1a78ae38f93b24"
/* The compiler's temporary files go to %TEMP%, and the length of that path
   changes what the older compilers (Beta, 1999 trial) produce. This is as
   long as the reference build's C:\users\box\AppData\Local\Temp. The
   makefiles set TEMP to the same folder. */
#define TEMP_SUB "build\\tmp\\AppData\\Local\\Temp"

static char *xp(const char *rel)            /* X:\rel */
{
    return rel && *rel ? strf("%c:\\%s", X, rel) : strf("%c:", X);
}

static void base_env(void)
{
    char sr[300];
    if (!GetEnvironmentVariableA("SYSTEMROOT", sr, sizeof sr))
        strcpy(sr, "C:\\Windows");
    sprintf(SYSPATH, "%s\\system32;%s;%s\\System32\\Wbem", sr, sr, sr);
}

/* run a program, its output to build\kit\run-out.txt; returns the exit code */
static DWORD run_plain(const char *exe, const char *cmd, const char *cwd)
{
    char *of = strf("%s\\kit\\run-out.txt", BUILT), *cc = xstrdup(cmd);
    SECURITY_ATTRIBUTES sa;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    HANDLE h;
    DWORD rc = (DWORD)-1;
    sa.nLength = sizeof sa;
    sa.lpSecurityDescriptor = 0;
    sa.bInheritHandle = 1;
    h = CreateFileA(of, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = h;
    si.hStdError = h;
    if (h != INVALID_HANDLE_VALUE && CreateProcessA(exe, cc, 0, 0, 1, 0, 0, cwd, &si, &pi)) {
        CloseHandle(pi.hThread);
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &rc);
        CloseHandle(pi.hProcess);
    }
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
    logf_("run %s -> %ld", cmd, (long)rc);
    free(of);
    free(cc);
    return rc;
}

/* ------------------------------------------------------------------ drives */

static int token_ok(char letter, const char *rel)
{
    char p[MAX_PATH];
    blob_t b;
    int ok;
    sprintf(p, "%c:\\%s", letter, rel);
    if (!read_file(p, &b))
        return 0;
    ok = strcmp((char *)b.p, TOKEN) == 0;
    free(b.p);
    return ok;
}

static void record_state(char letter, int add)
{
    blob_t b;
    char cur[32], out[32];
    int i, n = 0;
    cur[0] = 0;
    if (read_file(STATEF, &b)) {
        for (i = 0; i < (int)b.n && i < 26; i++)
            if (b.p[i] >= 'A' && b.p[i] <= 'Z')
                cur[n++] = b.p[i];
        free(b.p);
    }
    cur[n] = 0;
    n = 0;
    for (i = 0; cur[i]; i++)
        if (cur[i] != letter)
            out[n++] = cur[i];
    if (add)
        out[n++] = letter;
    out[n] = 0;
    write_file(STATEF, out, n);
}

static DWORD subst(const char *args)
{
    char sr[300], *exe, *cmd, *cwd;
    DWORD rc;
    if (!GetEnvironmentVariableA("SYSTEMROOT", sr, sizeof sr))
        strcpy(sr, "C:\\Windows");
    exe = strf("%s\\system32\\subst.exe", sr);
    cmd = strf("subst %s", args);
    cwd = strf("%s\\system32", sr);
    rc = run_plain(exe, cmd, cwd);
    free(exe);
    free(cmd);
    free(cwd);
    return rc;
}

static char map_drive(char pref, const char *target, const char *tokenrel, const char *what)
{
    static const char *order = "XYWVUTSRQPONMLKJIHG";
    char cands[32];
    int i, n = 0;
    DWORD used = GetLogicalDrives();
    cands[n++] = pref;
    for (i = 0; order[i]; i++)
        if (order[i] != pref)
            cands[n++] = order[i];
    /* a letter that already shows this folder (an earlier run, or one made by hand) */
    for (i = 0; i < n; i++)
        if ((used >> (cands[i] - 'A')) & 1)
            if (token_ok(cands[i], tokenrel)) {
                logf_("drive %c: already shows %s", cands[i], what);
                return cands[i];
            }
    for (i = 0; i < n; i++) {
        char *a;
        DWORD rc;
        if ((used >> (cands[i] - 'A')) & 1)
            continue;
        a = strf("%c: \"%s\"", cands[i], target);
        rc = subst(a);
        free(a);
        if (rc == 0 && token_ok(cands[i], tokenrel)) {
            record_state(cands[i], 1);
            return cands[i];
        }
        if (rc == 0) {
            a = strf("%c: /D", cands[i]);
            subst(a);
            free(a);
        }
    }
    die("could not give %s a drive letter with subst (see BUILD-LOG.txt)", what);
    return 0;
}

static void unmap_all(void)
{
    blob_t b;
    int i;
    if (!read_file(STATEF, &b))
        return;
    for (i = 0; i < (int)b.n; i++)
        if (b.p[i] >= 'A' && b.p[i] <= 'Z') {
            char a[8];
            sprintf(a, "%c: /D", b.p[i]);
            subst(a);
            record_state(b.p[i], 0);
        }
    free(b.p);
}

/* ------------------------------------------------- copy from discs / ISOs */
/* Mounted ISOs and discs (CD-ROM and removable drives, not the system drive
   and not this folder's drive) and an optional folder are searched for the
   files of tools\kit\toolchain.txt and exes.txt that prerequisites\ does not
   have yet. Only files whose size is a needed size are read (SHA-1); a match
   is copied straight to its place under prerequisites\. The source is only
   ever opened for reading. File names are not trusted: some files are
   renamed on the media (the SP5 back end is OS\SYSTEM\MSVCEP.DLL, not C2.DLL). */

typedef struct { char sha[41]; unsigned long size; char *dest; int have; } want_t;
static want_t *WANT = 0;
static int NWANT = 0, NCOPIED = 0, NHASHED = 0;

static unsigned long file_size(const char *p)
{
    WIN32_FIND_DATAA fd;
    HANDLE f = FindFirstFileA(p, &fd);
    if (f == INVALID_HANDLE_VALUE)
        return (unsigned long)-1;
    FindClose(f);
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        return (unsigned long)-1;
    return fd.nFileSizeLow;
}

static void load_wants(void)
{
    static const char *cats[2] = {"toolchain.txt", "exes.txt"};
    int c;
    NWANT = 0;
    for (c = 0; c < 2; c++) {
        char *p = strf("%s\\tools\\kit\\%s", ROOT, cats[c]), *line, *next;
        blob_t b;
        if (!read_file(p, &b))
            die("cannot read %s", p);
        free(p);
        for (line = (char *)b.p; line && *line; line = next) {
            char *f[5];
            int k;
            next = strchr(line, '\n');
            if (next)
                *next++ = 0;
            if (line[0] == '#' || strlen(line) < 44)
                continue;
            f[0] = line;
            for (k = 1; k < 5; k++) {
                f[k] = f[k - 1] ? strchr(f[k - 1], '\t') : 0;
                if (f[k])
                    *f[k]++ = 0;
            }
            if (!f[2] || strlen(f[0]) != 40)
                continue;
            if (c == 1 && (!f[4] || _strnicmp(f[4], "yes", 3) != 0))
                continue;   /* only the game executables that are build targets */
            if (f[c == 0 ? 2 : 3][0] && f[c == 0 ? 2 : 3][strlen(f[c == 0 ? 2 : 3]) - 1] == '\r')
                f[c == 0 ? 2 : 3][strlen(f[c == 0 ? 2 : 3]) - 1] = 0;
            WANT = (want_t *)realloc(WANT, (NWANT + 1) * sizeof(want_t));
            strcpy(WANT[NWANT].sha, f[0]);
            WANT[NWANT].size = strtoul(f[1], 0, 10);
            if (c == 0)
                WANT[NWANT].dest = strf("%s\\%s", TOOLDIR, f[2]);
            else
                WANT[NWANT].dest = strf("%s\\%s\\%s", PRE, f[2], f[3]);
            WANT[NWANT].have = file_size(WANT[NWANT].dest) == WANT[NWANT].size;
            NWANT++;
        }
        free(b.p);
    }
}

static void scan_file(const char *p, unsigned long size)
{
    int i, any = 0;
    char h[41];
    for (i = 0; i < NWANT && !any; i++)
        if (!WANT[i].have && WANT[i].size == size)
            any = 1;
    if (!any)
        return;
    NHASHED++;
    if (!sha1_file(p, h))
        return;
    for (i = 0; i < NWANT; i++)
        if (!WANT[i].have && strcmp(WANT[i].sha, h) == 0) {
            char *d = dir_name(WANT[i].dest);
            mkdirs(d);
            free(d);
            /* CopyFile only reads the source */
            if (CopyFileA(p, WANT[i].dest, FALSE)) {
                SetFileAttributesA(WANT[i].dest, FILE_ATTRIBUTE_NORMAL);   /* discs give read-only files */
                WANT[i].have = 1;
                NCOPIED++;
                logf_("copied %s -> %s", p, WANT[i].dest);
            } else
                logf_("cannot copy %s -> %s (error %lu)", p, WANT[i].dest, GetLastError());
        }
}

static void scan_dir(const char *dir, int depth)
{
    WIN32_FIND_DATAA fd;
    char *pat = strf("%s\\*", dir);
    HANDLE f = FindFirstFileA(pat, &fd);
    free(pat);
    if (f == INVALID_HANDLE_VALUE || depth > 24)
        return;
    do {
        char *p;
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
            continue;
        p = strf("%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                scan_dir(p, depth + 1);
        } else if (fd.nFileSizeHigh == 0)
            scan_file(p, fd.nFileSizeLow);
        free(p);
    } while (FindNextFileA(f, &fd));
    FindClose(f);
}

static int all_have(void)
{
    int i;
    for (i = 0; i < NWANT; i++)
        if (!WANT[i].have)
            return 0;
    return 1;
}

static void scan_one(const char *root, const char *what)
{
    int c0 = NCOPIED, h0 = NHASHED;
    char r[MAX_PATH];
    size_t n;
    sprintf(r, "%.250s", root);
    n = strlen(r);
    while (n > 0 && (r[n - 1] == '\\' || r[n - 1] == '/'))
        r[--n] = 0;
    scan_dir(r, 0);
    say("   %-28s %d file(s) checked, %d copied", what, NHASHED - h0, NCOPIED - c0);
}

static void scan_sources(const char *from)
{
    DWORD used = GetLogicalDrives();
    char sysdir[MAX_PATH], sysd, rootd, label[64];
    int i, any = 0, alld;
    char ev[8];
    /* ARCKIT_SCAN_ALL_DRIVES=1: also other fixed drives (e.g. a data drive with
       extracted discs); never the system drive or this folder's drive */
    alld = GetEnvironmentVariableA("ARCKIT_SCAN_ALL_DRIVES", ev, sizeof ev) && ev[0] == '1';
    if (!GetSystemDirectoryA(sysdir, sizeof sysdir))
        strcpy(sysdir, "C:\\");
    sysd = (char)toupper((unsigned char)sysdir[0]);
    rootd = (char)toupper((unsigned char)ROOT[0]);
    /* the drive-letter token (as the mapping step uses it), so this kit's own
       X: and T: from an earlier run are recognised and skipped below */
    {
        char *tok1 = strf("%s\\KIT-DRIVE.txt", BUILT), *tok2 = strf("%s\\KIT-DRIVE.txt", TOOLDIR);
        blob_t tb;
        if (read_file(tok1, &tb))
            free(tb.p);
        else {
            sprintf(TOKEN, "arckit %lu %lu", GetCurrentProcessId(), GetTickCount());
            write_file(tok1, TOKEN, (unsigned long)strlen(TOKEN));
            mkdirs(TOOLDIR);
            write_file(tok2, TOKEN, (unsigned long)strlen(TOKEN));
        }
        free(tok1);
        free(tok2);
    }
    load_wants();
    if (all_have()) {
        say("   prerequisites\\ already has every file; nothing to copy");
        return;
    }
    if (from && *from) {
        char *full = strf("%s", from);
        if (dir_exists(full)) {
            char *w = strf("folder %.60s", from);
            scan_one(full, w);
            free(w);
            any = 1;
        } else
            say("   folder not found: %s", from);
        free(full);
    }
    for (i = 0; i < 26; i++) {
        char d = (char)('A' + i), rt[4], tk[MAX_PATH];
        UINT ty;
        char *w;
        if (!((used >> i) & 1) || d == sysd || d == rootd)
            continue;
        sprintf(rt, "%c:\\", d);
        ty = GetDriveTypeA(rt);
        logf_("scan: drive %c: type %u", d, ty);
        if (ty != DRIVE_CDROM && ty != DRIVE_REMOVABLE && !(alld && ty == DRIVE_FIXED))
            continue;
        /* never one of this kit's own subst drives */
        sprintf(tk, "%c:\\build\\KIT-DRIVE.txt", d);
        if (file_exists(tk))
            continue;
        sprintf(tk, "%c:\\KIT-DRIVE.txt", d);
        if (file_exists(tk))
            continue;
        label[0] = 0;
        if (!GetVolumeInformationA(rt, label, sizeof label, 0, 0, 0, 0, 0)) {
            logf_("scan: drive %c: no volume (error %lu)", d, GetLastError());
            continue;   /* empty drive */
        }
        w = strf("%c: %s(%s)", d, ty == DRIVE_CDROM ? "disc/ISO " : ty == DRIVE_REMOVABLE ? "removable " : "drive ", label[0] ? label : "no label");
        scan_one(rt, w);
        free(w);
        any = 1;
        if (all_have())
            break;
    }
    if (!any)
        say("   no mounted disc or ISO found (and no folder given)");
}

/* ---------------------------------------------------- per-release state */

static void set_state(const char *id, const char *txt)
{
    char *p = strf("%s\\kit\\state-%s.txt", BUILT, id);
    write_file(p, txt, (unsigned long)strlen(txt));
    free(p);
    if (strcmp(txt, "ready") == 0)
        p = strf("%s\\kit\\ready-%s.txt", BUILT, id), write_file(p, "ready", 5), free(p);
    else
        p = strf("%s\\kit\\ready-%s.txt", BUILT, id), unlink_retry(p), free(p);
}

static char *get_state(const char *id)
{
    char *p = strf("%s\\kit\\state-%s.txt", BUILT, id);
    blob_t b;
    char *r;
    if (read_file(p, &b))
        r = (char *)b.p;
    else
        r = xstrdup("not prepared");
    free(p);
    return r;
}

typedef struct {
    const char *id, *label, *exerel, *exename;
    int buildable;      /* 0: listed, but there is no build recipe yet (e3) */
} release_t;

static const release_t RELEASES[] = {
    {"jp-dvd-launcher", "Japan DVD launcher", "exe\\jp-dvd\\1.13", "Arcturus.exe", 1},
    {"jp-dvd", "Japan DVD game", "exe\\jp-dvd\\1.13", "ArcExe.exe", 1},
    {"jp-cd-launcher", "Japan CD launcher", "exe\\jp-cd\\1.13", "Arcturus.exe", 1},
    {"jp-cd", "Japan CD game", "exe\\jp-cd\\1.13", "ArcExe.exe", 1},
    {"rotp-launcher", "Romance of the Package launcher", "exe\\rotp\\1.13", "Arcturus.exe", 1},
    {"rotp", "Romance of the Package game", "exe\\rotp\\1.13", "ArcExe.exe", 1},
    {"jewel-launcher", "Korean Jewel Case launcher", "exe\\jewel\\1.13", "arcturus.exe", 1},
    {"jewel", "Korean Aug 2001 game (Jewel Case / Limited Edition folders)", "exe\\jewel\\1.13", "ArcExe.exe", 1},
    {"china-launcher", "China launcher", "exe\\china\\1.13", "Arcturus.exe", 1},
    {"china", "China game", "exe\\china\\1.13", "ArcExe.exe", 1},
    {"limited-launcher", "Korean Limited Edition launcher", "exe\\limited\\1.13", "arcturus.exe", 1},
    {"limited", "Korean Jan 2001 game (Limited Edition 6CD)", "exe\\limited\\1.13", "ArcExe.exe", 1},
    {"beta-setup", "Korean Beta SetUp.exe", "exe\\beta", "SetUp.exe", 1},
    {"beta", "Korean Beta game (Feb 2000)", "exe\\beta", "ArcturusDx.exe", 1},
    {"trial1999", "Korean trial game (Dec 1999)", "exe\\trial1999", "ArcturusDx.exe", 1},
    {"e3-launcher", "E3 2001 English demo launcher", "exe\\e3", "Launcher.exe", 1},
    {"e3", "E3 2001 English demo game", "exe\\e3", "ArcExe.exe", 1},
    {0, 0, 0, 0, 0}};

/* ------------------------------------------- editions and versions (catalogs) */

/* tools\kit\editions.txt: menu key, edition, label, game target, launcher target (- = none) */
typedef struct { char key, id[24], label[64], game[24], launcher[24]; } edition_t;
/* tools\kit\versions.txt: edition, folder under prerequisites\, version label, retail SHA-1, note */
typedef struct { char ed[24], folder[48], label[24], sha[41], note[100]; } version_t;
static edition_t ED[16];
static version_t VER[48];
static int NED = 0, NVER = 0;
static int g_ver = 0;      /* version picked from the menu among those present (1-based); 0 = the newest present */

static int split_tabs(char *line, char **f, int max)
{
    int n = 0;
    f[n++] = line;
    while (n < max && (line = strchr(line, '\t')) != 0) {
        *line++ = 0;
        f[n++] = line;
    }
    return n;
}

static void load_editions(void)
{
    int pass;
    if (NED)
        return;
    for (pass = 0; pass < 2; pass++) {
        char *p = strf("%s\\tools\\kit\\%s", ROOT, pass ? "versions.txt" : "editions.txt");
        blob_t b;
        char *s, *nl;
        if (!read_file(p, &b))
            die("cannot read %s", p);
        free(p);
        s = (char *)xmalloc(b.n + 1);
        memcpy(s, b.p, b.n);
        s[b.n] = 0;
        free(b.p);
        for (p = s; p && *p; p = nl ? nl + 1 : 0) {
            char *f[6];
            int n;
            nl = strchr(p, '\n');
            if (nl)
                *nl = 0;
            if (*p && p[strlen(p) - 1] == '\r')
                p[strlen(p) - 1] = 0;
            if (!*p || *p == '#')
                continue;
            n = split_tabs(p, f, 6);
            if (pass == 0 && n >= 5 && NED < 15) {
                edition_t *e = &ED[NED++];
                e->key = f[0][0];
                sprintf(e->id, "%.23s", f[1]);
                sprintf(e->label, "%.63s", f[2]);
                sprintf(e->game, "%.23s", f[3]);
                sprintf(e->launcher, "%.23s", strcmp(f[4], "-") ? f[4] : "");
            } else if (pass == 1 && n >= 4 && NVER < 47) {
                version_t *v = &VER[NVER++];
                sprintf(v->ed, "%.23s", f[0]);
                sprintf(v->folder, "%.47s", f[1]);
                sprintf(v->label, "%.23s", f[2]);
                sprintf(v->sha, "%.40s", f[3]);
                sprintf(v->note, "%.99s", n >= 5 ? f[4] : "");
            }
        }
        free(s);
    }
}

static const edition_t *find_edition(const char *id)
{
    int i;
    for (i = 0; i < NED; i++)
        if (strcmp(ED[i].id, id) == 0)
            return &ED[i];
    return 0;
}

static const release_t *find_release(const char *id)
{
    int i;
    for (i = 0; RELEASES[i].id; i++)
        if (strcmp(RELEASES[i].id, id) == 0)
            return &RELEASES[i];
    return 0;
}

/* the VER rows of an edition whose retail exe is in prerequisites\ (newest first) */
static int versions_present(const char *edition, int *rows, int max)
{
    const edition_t *e = find_edition(edition);
    const release_t *g = e ? find_release(e->game) : 0;
    int i, n = 0;
    if (!g)
        return 0;
    for (i = 0; i < NVER; i++)
        if (strcmp(VER[i].ed, edition) == 0 && exe_path(VER[i].folder, g->exename) &&
            _stricmp(exe_sha1(VER[i].folder, g->exename), VER[i].sha) == 0) {
            if (n < max)
                rows[n] = i;
            n++;
        }
    return n;
}

/* the prerequisites\ folder of the retail game exe to build from: the picked
   version (g_ver), else the newest one present, else the edition's own folder */
static const char *game_folder(const release_t *r)
{
    const edition_t *e = 0;
    int i, rows[48], n;
    for (i = 0; i < NED; i++)
        if (strcmp(ED[i].game, r->id) == 0)
            e = &ED[i];
    if (e && (n = versions_present(e->id, rows, 48)) > 0) {
        i = g_ver >= 1 && g_ver <= n ? g_ver - 1 : 0;
        return VER[rows[i]].folder;
    }
    return r->exerel;
}

/* is release r part of what was asked for (all, an edition, a target, <edition>-game)? */
static int is_selected(const char *sel, const release_t *r)
{
    const edition_t *e;
    size_t n = strlen(sel);
    if (strcmp(sel, "all") == 0)
        return 1;
    if ((e = find_edition(sel)) != 0)
        return strcmp(e->game, r->id) == 0 || (e->launcher[0] && strcmp(e->launcher, r->id) == 0);
    if (n > 5 && strcmp(sel + n - 5, "-game") == 0 && strlen(r->id) == n - 5 && strncmp(sel, r->id, n - 5) == 0)
        return 1;
    return strcmp(sel, r->id) == 0;
}

/* the launcher target of an edition (it is built with the game) */
static int is_launcher(const release_t *r)
{
    int i;
    for (i = 0; i < NED; i++)
        if (ED[i].launcher[0] && strcmp(ED[i].launcher, r->id) == 0)
            return 1;
    return 0;
}

typedef struct { char name[40], got[48], target[48], result[200]; } row_t;
static row_t ROWS[32];
static int NROWS = 0;

static void add_row(const char *name, const char *got, const char *target, const char *result)
{
    row_t *r = &ROWS[NROWS++];
    sprintf(r->name, "%.39s", name);
    sprintf(r->got, "%.47s", got);
    sprintf(r->target, "%.47s", target);
    sprintf(r->result, "%.199s", result);
}

static void out_file(const char *reldir, const char *src, const char *fname, const char *rowname, const char *target, const char *note)
{
    char *d = path_join(OUTPUT, reldir), *dst = path_join(d, fname), h[41], *res;
    mkdirs(d);
    if (!copy_file(src, dst))
        die("cannot write %s", dst);
    sha1_file(dst, h);
    res = strf("%s%s", strcmp(h, target) == 0 ? "IDENTICAL" : "differs", note);
    add_row(rowname, h, target, res);
    free(res);
    free(d);
    free(dst);
}


static void print_table(void)
{
    int i, w = 7;
    char *head, line[400], *all;
    SYSTEMTIME st;
    for (i = 0; i < NROWS; i++)
        if ((int)strlen(ROWS[i].name) > w)
            w = (int)strlen(ROWS[i].name);
    head = strf("%-*s  %-40s  %-40s  %s", w, "release", "built SHA1", "retail SHA1", "result");
    say("");
    say("%s", head);
    memset(line, '-', strlen(head));
    line[strlen(head)] = 0;
    say("%s", line);
    GetLocalTime(&st);
    all = strf("Arcturus decomp Windows build, %04d-%02d-%02d %02d:%02d:%02d\r\n\r\n%s\r\n%s\r\n", st.wYear, st.wMonth, st.wDay,
               st.wHour, st.wMinute, st.wSecond, head, line);
    for (i = 0; i < NROWS; i++) {
        char *l = strf("%-*s  %-40s  %-40s  %s", w, ROWS[i].name, ROWS[i].got, ROWS[i].target, ROWS[i].result), *t;
        say("%s", l);
        t = strf("%s%s\r\n", all, l);
        free(all);
        all = t;
        free(l);
    }
    write_file(RESULTS, all, (unsigned long)strlen(all));
    free(all);
    free(head);
}

static void open_log(int fresh)
{
    HANDLE h;
    if (fresh) {
        h = CreateFileA(LOGFILE, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
    }
    /* append-only, so the per-release processes and this one never overwrite each other */
    g_log = CreateFileA(LOGFILE, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (g_log == INVALID_HANDLE_VALUE)
        g_log = 0;
}

static void set_root(const char *arg)
{
    char full[MAX_PATH];
    size_t n;
    GetFullPathNameA(arg, sizeof full, full, 0);
    n = strlen(full);
    while (n > 3 && (full[n - 1] == '\\' || full[n - 1] == '/'))
        full[--n] = 0;
    ROOT = xstrdup(full);
    PRE = path_join(ROOT, "prerequisites");
    TOOLDIR = path_join(PRE, "toolchain");
    OUTPUT = path_join(ROOT, "output");
    BUILT = path_join(ROOT, "build");
    LOGFILE = path_join(ROOT, "BUILD-LOG.txt");
    RESULTS = path_join(ROOT, "RESULTS.txt");
    STATEF = path_join(BUILT, "subst-created.txt");
    mkdirs(BUILT);
}

/* ------------------------------------------------- prepare / unmap / table */

static int known_selection(const char *sel)
{
    int i;
    size_t n = strlen(sel);
    load_editions();
    if (strcmp(sel, "all") == 0 || find_edition(sel))
        return 1;
    for (i = 0; RELEASES[i].id; i++)
        if (strcmp(RELEASES[i].id, sel) == 0 ||
            (n > 5 && strcmp(sel + n - 5, "-game") == 0 && strlen(RELEASES[i].id) == n - 5 && strncmp(sel, RELEASES[i].id, n - 5) == 0))
            return 1;
    return 0;
}

/* print tools\kit\needs\<file> to the screen */
static void show_needs(const char *file)
{
    char *p = strf("%s\\tools\\kit\\needs\\%s", ROOT, file);
    blob_t b;
    if (read_file(p, &b)) {
        unsigned long i, start = 0;
        for (i = 0; i <= b.n; i++) {
            if (i == b.n || b.p[i] == '\n') {
                unsigned long e = i;
                char *line;
                if (e > start && b.p[e - 1] == '\r')
                    e--;
                line = (char *)xmalloc(e - start + 1);
                memcpy(line, b.p + start, e - start);
                line[e - start] = 0;
                if (i < b.n || e > start)
                    say("%s", line);
                free(line);
                start = i + 1;
            }
        }
        free(b.p);
    }
    free(p);
}

/* "1 from vc6-sp5, 3 from dx81-sdk" -> "vc6-sp5, dx81-sdk", for the short menu line */
static void missing_tool_ids(const char *why, char *out, size_t n)
{
    const char *p = why;
    out[0] = 0;
    while ((p = strstr(p, " from ")) != 0) {
        size_t k;
        p += 6;
        for (k = 0; p[k] && p[k] != ','; k++)
            ;
        if (strlen(out) + k + 3 < n) {
            if (out[0])
                strcat(out, ", ");
            strncat(out, p, k);
        }
    }
}

static int cmd_prepare(const char *sel, const char *from)
{
    int i, ready, any = 0, nsel = 0, game_missing = 0;
    char why[400], tw[260], gfile[64] = "";
    load_editions();
    say("Arcturus decomp - preparing prerequisites for: %s", sel);
    say("");
    /* files already in prerequisites\ are filed first; a disc is only read for
       what is still missing after that */
    say("1. Sorting prerequisites by SHA-1 ...");
    sort_prerequisites(ROOT);
    say("");
    say("2. Copying still missing files from discs/ISOs (read-only, copy only) ...");
    scan_sources(from);
    say("");
    if (NCOPIED) {
        say("   Sorting the copied files into place ...");
        sort_prerequisites(ROOT);
        say("");
    }
    load_catalogs(ROOT);
    say("   Releases:");
    for (i = 0; RELEASES[i].id; i++) {
        const release_t *r = &RELEASES[i];
        const char *p, *folder = game_folder(r);
        int tools_ok, selected = is_selected(sel, r);
        if (!r->buildable) {
            if (selected)
                say("   not buildable yet: %-10s %s (no build recipe yet)", r->id, r->label);
            set_state(r->id, selected ? "not buildable yet" : "not selected");
            continue;
        }
        p = exe_path(folder, r->exename);
        tools_ok = toolset_report(r->id, tw, sizeof tw);
        ready = p && tools_ok;
        why[0] = 0;
        if (!p)
            sprintf(why, "missing your %s\\%s (SHA1 %s)", folder, r->exename, exe_sha1(folder, r->exename));
        if (!tools_ok)
            sprintf(why + strlen(why), "%smissing toolchain files: %.200s", p ? "" : "; ", tw);
        set_state(r->id, selected && ready ? "ready" : (selected ? why : "not selected"));
        if (!selected)
            continue;
        nsel++;
        if (ready) {
            say("   ready    %-16s %s", r->id, r->label);
            any = 1;
        } else if (is_launcher(r) && (strcmp(sel, "all") == 0 || find_edition(sel))) {
            /* the launcher is optional: one line, and the game is built without it */
            say("   SKIPPED  %-16s %s", r->id, why);
            say("            (the launcher is optional: the game is built without it)");
        } else {
            say("   MISSING  %-16s %s", r->id, why);
            if (strcmp(sel, "all") != 0) {
                game_missing = 1;
                sprintf(gfile, "%s.txt", r->id);
            }
        }
    }
    if (nsel && !any && strcmp(sel, "all") == 0) {
        say("");
        say("None of the releases can be built yet:");
        show_needs("all.txt");
    }
    if (nsel && game_missing) {
        /* the long list of what is missing: only for what was chosen */
        say("");
        show_needs(gfile);
    }
    if (nsel && any && game_missing) {
        say("");
        say("The game cannot be built yet, so only the rest of %s is built.", sel);
    }
    if (nsel && !any && strcmp(sel, "all") != 0) {
        say("");
        say("Stopping: %s cannot be built until these files are in prerequisites\\.", sel);
        return 2;
    }
    if (nsel && !any)
        return 2;
    if (!nsel) {
        /* only e3 was chosen: it has no build recipe yet */
        say("");
        say("Nothing to build: this edition is not buildable yet.");
        return 0;
    }
    say("");
    say("3. Mapping fixed drives (subst) ...");
    {
        char *tok1 = strf("%s\\KIT-DRIVE.txt", BUILT), *tok2 = strf("%s\\KIT-DRIVE.txt", TOOLDIR);
        blob_t tb;
        int reused = 0;
        if (read_file(tok1, &tb)) {
            if (tb.n && tb.n < sizeof TOKEN) {
                memcpy(TOKEN, tb.p, tb.n);
                TOKEN[tb.n] = 0;
                reused = 1;
            }
            free(tb.p);
        }
        if (!reused) {
            sprintf(TOKEN, "arckit %lu %lu", GetCurrentProcessId(), GetTickCount());
            write_file(tok1, TOKEN, (unsigned long)strlen(TOKEN));
        }
        write_file(tok2, TOKEN, (unsigned long)strlen(TOKEN));
        X = map_drive('X', ROOT, "build\\KIT-DRIVE.txt", "the source tree");
        T = map_drive('T', TOOLDIR, "KIT-DRIVE.txt", "prerequisites\\toolchain");
        free(tok1);
        free(tok2);
    }
    {
        char *t = xp(TEMP_SUB), *d = strf("%s\\kit\\drives.txt", BUILT), txt[16];
        mkdirs(t);
        sprintf(txt, "%c %c\r\n", X, T);
        write_file(d, txt, (unsigned long)strlen(txt));
        free(d);
        /* read by the per-release makefiles in tools\make\ */
        d = strf("%s\\kit\\drives.mak", BUILT);
        {
            char *mk = strf("# written by arckit prepare\r\nX = %c\r\nT = %c\r\nSYSPATH = %s\r\n", X, T, SYSPATH), *t2;
            int k;
            /* EXEREL_<release>: the prerequisites\ folder of the retail exe each makefile reads */
            for (k = 0; RELEASES[k].id; k++) {
                char nm[40], *q;
                sprintf(nm, "%s", RELEASES[k].id);
                for (q = nm; *q; q++)
                    if (*q == '-')
                        *q = '_';
                t2 = strf("%sEXEREL_%s = %s\r\n", mk, nm, game_folder(&RELEASES[k]));
                free(mk);
                mk = t2;
            }
            write_file(d, mk, (unsigned long)strlen(mk));
            free(mk);
        }
        say("   source tree = %c:\\   tools = %c:\\   TEMP = %s", X, T, t);
        free(t);
        free(d);
    }
    return 0;
}

static int getenv_set(const char *name)
{
    char v[8];
    return GetEnvironmentVariableA(name, v, sizeof v) != 0;
}

/* the results table; the per-release makefile writes build\kit\done-<id>.txt last */
static int cmd_finish(const char *sel)
{
    int i, bad = 0;
    load_editions();
    for (i = 0; RELEASES[i].id; i++) {
        const release_t *r = &RELEASES[i];
        const char *folder = game_folder(r);
        char *st, *done;
        if (!is_selected(sel, r))
            continue;
        if (!r->buildable) {
            add_row(r->id, "-", "-", "not buildable yet (source skeleton only)");
            continue;
        }
        st = get_state(r->id);
        if (strcmp(st, "ready") != 0) {
            char res[400];
            sprintf(res, "SKIPPED (%.180s)", st);
            add_row(r->id, "-", "-", res);
            free(st);
            continue;
        }
        free(st);
        if (getenv_set("ARCKIT_DRYRUN")) {
            add_row(r->id, "-", "-", "dry run: would be built");
            continue;
        }
        done = strf("%s\\kit\\done-%s.txt", BUILT, r->id);
        if (!file_exists(done)) {
            add_row(r->id, "-", "-", "FAILED (see the NMAKE output)");
            bad = 1;
        } else if (strcmp(r->id, "jp-dvd-launcher") == 0) {
            char *a = strf("%s\\jp-dvd\\Arcturus\\Arcturus.exe", BUILT), *l = strf("%s\\jp-dvd\\Arcturus\\lan_dvd.exe", BUILT);
            out_file("jp-dvd", a, "Arcturus.exe", "jp-dvd-launcher", exe_sha1("exe\\jp-dvd\\1.13", "Arcturus.exe"), "");
            out_file("jp-dvd", l, "lan_dvd.exe", "jp-dvd lan_dvd", LAN_DVD_SHA1, "");
            free(a);
            free(l);
        } else if (strcmp(r->id, "jp-cd-launcher") == 0) {
            char *a = strf("%s\\jp-cd\\Arcturus\\Arcturus.exe", BUILT), *l = strf("%s\\jp-cd\\Arcturus\\lan_cd.exe", BUILT);
            out_file("jp-cd", a, "Arcturus.exe", "jp-cd-launcher", exe_sha1("exe\\jp-cd\\1.13", "Arcturus.exe"), "");
            out_file("jp-cd", l, "lan_cd.exe", "jp-cd lan_cd", LAN_CD_SHA1, "");
            free(a);
            free(l);
        } else if (strcmp(r->id, "e3-launcher") == 0) {
            char *a = strf("%s\\e3\\Arcturus\\Launcher.exe", BUILT);
            out_file("e3", a, "Launcher.exe", "e3-launcher", exe_sha1("exe\\e3", "Launcher.exe"), "");
            free(a);
        } else if (strcmp(r->id, "limited-launcher") == 0) {
            char *a = strf("%s\\limited\\Arcturus\\arcturus.exe", BUILT);
            out_file("limited", a, "arcturus.exe", "limited-launcher", exe_sha1("exe\\limited\\1.13", "arcturus.exe"), "");
            free(a);
        } else if (strcmp(r->id, "jewel-launcher") == 0) {
            char *a = strf("%s\\jewel\\Arcturus\\arcturus.exe", BUILT);
            out_file("jewel", a, "arcturus.exe", "jewel-launcher", exe_sha1("exe\\jewel\\1.13", "arcturus.exe"), "");
            free(a);
        } else if (strcmp(r->id, "china-launcher") == 0) {
            char *a = strf("%s\\china\\Arcturus\\Arcturus.exe", BUILT);
            out_file("china", a, "Arcturus.exe", "china-launcher", exe_sha1("exe\\china\\1.13", "Arcturus.exe"), "");
            free(a);
        } else if (strcmp(r->id, "rotp-launcher") == 0) {
            char *a = strf("%s\\rotp\\Arcturus\\Arcturus.exe", BUILT);
            out_file("rotp", a, "Arcturus.exe", "rotp-launcher", exe_sha1("exe\\rotp\\1.13", "Arcturus.exe"), "");
            free(a);
        } else if (strcmp(r->id, "beta-setup") == 0) {
            char *a = strf("%s\\beta\\SetUp\\SetUp.exe", BUILT);
            out_file("beta", a, "SetUp.exe", "beta-setup", exe_sha1("exe\\beta", "SetUp.exe"), "");
            free(a);
        } else {
            /* with exes of several versions present, each version gets its own output folder */
            int rows[48], nv;
            const edition_t *e = find_edition(r->id);
            char *od;
            nv = e ? versions_present(e->id, rows, 48) : 0;
            od = nv > 1 ? strf("%s\\v%s", r->id, VER[rows[g_ver >= 1 && g_ver <= nv ? g_ver - 1 : 0]].label) : xstrdup(r->id);
            if (strcmp(r->id, "beta") == 0 || strcmp(r->id, "trial1999") == 0) {
                char *x = strf("%s\\%s\\real\\ArcturusDx.exe", BUILT, r->id);
                out_file(od, x, "ArcturusDx.exe", r->id, exe_sha1(folder, "ArcturusDx.exe"), "");
                free(x);
            } else {
                char *x = strf("%s\\%s\\ArcExe\\link\\ArcExe.exe", BUILT, r->id);
                out_file(od, x, "ArcExe.exe", r->id, exe_sha1(folder, "ArcExe.exe"), "");
                free(x);
            }
            free(od);
        }
        free(done);
    }
    unmap_all();
    print_table();
    say("");
    say("Built files: %s", OUTPUT);
    say("Table: %s", RESULTS);
    return bad;
}

/* Dinkumware <fstream> fix (tools/ArcExe/build.sh does it with sed) */
static void fstream_fix(const char *in, const char *out)
{
    const char *from = "if (_Fp != 0 && !_Closef && sizeof (_E) == 1)";
    const char *to = "if (_Fp != 0 && sizeof (_E) == 1)";
    blob_t b;
    char *s, *hit, *res;
    size_t n = 0;
    if (!read_file(in, &b))
        die("cannot read %s", in);
    s = (char *)b.p;
    res = (char *)xmalloc(strlen(s) + 1);
    res[0] = 0;
    while ((hit = strstr(s, from)) != 0) {
        memcpy(res + n, s, hit - s);
        n += hit - s;
        memcpy(res + n, to, strlen(to));
        n += strlen(to);
        s = hit + strlen(from);
    }
    strcpy(res + n, s);
    if (!strstr(res, "_Fp != 0 && sizeof (_E) == 1"))
        die("FSTREAM fix not applied");
    if (!write_file(out, res, (unsigned long)strlen(res)))
        die("cannot write %s", out);
    free(b.p);
    free(res);
}

/* ----------------------------------------------------------------- run */

/* "arckit run <program> <arguments>": runs the program the way the first kits
   did - found on PATH, started directly (no cmd in between) with a clean
   environment (the Windows basics plus TEMP, TMP, PATH, INCLUDE and LIB as the
   makefile set them; no CL, _CL_, LINK or anything from your own setup) and its
   output going to a file that is then shown. The VC6 compiler's code
   generation is not completely stable: with your whole environment and the
   console attached, one real Windows PC produced a different RotP ArcExe.exe
   (one fimul instruction). This keeps every compiler run in the same
   conditions on every PC. */
static const char *KEEP[] = {"SYSTEMROOT", "WINDIR", "SYSTEMDRIVE", "COMSPEC", "NUMBER_OF_PROCESSORS",
                             "PROCESSOR_ARCHITECTURE", "PROCESSOR_ARCHITEW6432", "PROCESSOR_IDENTIFIER",
                             "PROCESSOR_LEVEL", "PROCESSOR_REVISION", "OS", "USERPROFILE", "USERNAME",
                             "COMPUTERNAME", "HOMEDRIVE", "HOMEPATH", "APPDATA", "LOCALAPPDATA", "PATHEXT",
                             "PROGRAMDATA", "PROGRAMFILES", "PROGRAMFILES(X86)", "PUBLIC", "ALLUSERSPROFILE",
                             "TEMP", "TMP", "PATH", "INCLUDE", "LIB", 0};

static int env_cmp(const void *a, const void *b)
{
    return _stricmp(*(char *const *)a, *(char *const *)b);
}

static int cmd_run(void)
{
    char *cl = GetCommandLineA(), *rest, *prog, *path, *e, *p, *block, *bp, *of, *exe = 0, *dirs, *d, *next;
    char **ev;
    int n = 0, i, quoted = 0;
    size_t total = 1, len;
    SECURITY_ATTRIBUTES sa;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    HANDLE h;
    DWORD rc = (DWORD)-1, got;
    blob_t b;
    char tmp[MAX_PATH], one[MAX_PATH + 40];
    /* the command line after "arckit.exe run " */
    rest = cl;
    if (*rest == '"') { rest = strchr(rest + 1, '"'); rest = rest ? rest + 1 : cl + strlen(cl); }
    else while (*rest && *rest != ' ') rest++;
    while (*rest == ' ') rest++;
    rest += 3;                                   /* run */
    while (*rest == ' ') rest++;
    if (!*rest)
        die("arckit run <program> <arguments>");
    prog = xstrdup(rest);
    if (*prog == '"') { quoted = 1; memmove(prog, prog + 1, strlen(prog)); }
    for (p = prog; *p && (quoted ? *p != '"' : *p != ' '); p++) ;
    *p = 0;
    /* where it is: as typed (.exe added), else the current folder, else PATH */
    dirs = (char *)xmalloc(32768);
    if (!GetEnvironmentVariableA("PATH", dirs, 32768)) dirs[0] = 0;
    {
        const char *base = strrchr(prog, '\\') ? strrchr(prog, '\\') : prog;
        const char *ext = strchr(base, '.') ? "" : ".exe";
        path = strf("%s%s", prog, ext);
        if (file_size(path) != (unsigned long)-1) exe = path; else free(path);
        if (!exe && !strchr(prog, '\\') && !strchr(prog, ':'))
            for (d = dirs; d && *d && !exe; d = next) {
                next = strchr(d, ';');
                len = next ? (size_t)(next - d) : strlen(d);
                if (next) next++;
                if (!len || len >= MAX_PATH) continue;
                memcpy(one, d, len);
                one[len] = 0;
                path = strf("%s\\%s%s", one, prog, ext);
                if (file_size(path) != (unsigned long)-1) exe = path; else free(path);
            }
    }
    if (!exe)
        die("arckit run: %s not found (PATH=%s)", prog, dirs);
    /* the clean, sorted environment */
    e = GetEnvironmentStrings();
    ev = (char **)xmalloc(sizeof(char *) * 4096);
    for (p = e; *p && n < 4000; p += strlen(p) + 1) {
        const char *eq = strchr(p + 1, '=');
        if (!eq || p[0] == '=')
            continue;
        for (i = 0; KEEP[i]; i++)
            if ((size_t)(eq - p) == strlen(KEEP[i]) && _strnicmp(p, KEEP[i], eq - p) == 0)
                break;
        if (KEEP[i] || _strnicmp(p, "WINE", 4) == 0) {
            ev[n++] = xstrdup(p);
            total += strlen(p) + 1;
        }
    }
    FreeEnvironmentStringsA(e);
    qsort(ev, n, sizeof(char *), env_cmp);
    block = (char *)xmalloc(total);
    for (bp = block, i = 0; i < n; i++) {
        strcpy(bp, ev[i]);
        bp += strlen(ev[i]) + 1;
    }
    *bp = 0;
    /* output goes to a file in TEMP, as it did in the first kits, and is shown afterwards */
    if (!GetEnvironmentVariableA("TEMP", tmp, sizeof tmp)) strcpy(tmp, ".");
    of = strf("%s\\arckit-run.txt", tmp);
    sa.nLength = sizeof sa;
    sa.lpSecurityDescriptor = 0;
    sa.bInheritHandle = 1;
    h = CreateFileA(of, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &sa, CREATE_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL, 0);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = h;
    si.hStdError = h;
    if (h == INVALID_HANDLE_VALUE || !CreateProcessA(exe, xstrdup(rest), 0, 0, 1, 0, block, 0, &si, &pi))
        die("arckit run: cannot start %s", exe);
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hProcess);
    CloseHandle(h);
    if (read_file(of, &b) && b.n)
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), b.p, b.n, &got, 0);
    return (int)rc;
}

/* "arckit status <root>": sort prerequisites\, copy what is missing from mounted discs, then print the menu
   lines (key, edition, one short status each). Quiet about the copying and sorting. */
static int cmd_status(void)
{
    int i;
    load_editions();
    say("Checking prerequisites\\ and mounted discs ...");
    g_quiet = 1;
    sort_prerequisites(ROOT);       /* dropped files first, discs only for what is missing */
    scan_sources(0);
    if (NCOPIED)
        sort_prerequisites(ROOT);
    g_quiet = 0;
    load_catalogs(ROOT);
    say("");
    for (i = 0; i < NED; i++) {
        const edition_t *e = &ED[i];
        const release_t *g = find_release(e->game), *l = e->launcher[0] ? find_release(e->launcher) : 0;
        char tw[260], txt[200];
        const char *p;
        int nv, rows[48];
        txt[0] = 0;
        if (!g || !g->buildable)
            strcpy(txt, "not buildable yet");
        else {
            const char *folder = game_folder(g);
            int tools_ok = toolset_report(g->id, tw, sizeof tw);
            p = exe_path(folder, g->exename);
            if (p && tools_ok) {
                nv = versions_present(e->id, rows, 48);
                if (nv > 1)
                    sprintf(txt, "ready (%d versions)", nv);
                else
                    strcpy(txt, "ready");
            } else {
                strcpy(txt, "missing:");
                if (!p)
                    sprintf(txt + strlen(txt), " your %s", g->exename);
                if (!tools_ok) {
                    char ids[120];
                    missing_tool_ids(tw, ids, sizeof ids);
                    sprintf(txt + strlen(txt), "%s toolchain %s", p ? "" : ";", ids);
                }
            }
            if (l) {
                const char *lf = game_folder(l);
                char lw[260];
                int lready = exe_path(lf, l->exename) != 0 && toolset_report(l->id, lw, sizeof lw);
                if (lready && !(p && tools_ok))
                    strcat(txt, "; launcher ready");
                else if (!lready && p && tools_ok)
                    strcat(txt, "; launcher will be skipped");
            }
        }
        say("  %c  %-34s %s", e->key, e->label, txt);
    }
    say("  A  All editions that are ready");
    return 0;
}

/* "arckit versions <root> <edition>": when exes of more than one version are in
   prerequisites\, print a numbered list; the exit code is how many versions there are */
static int cmd_versions(const char *ed)
{
    int rows[48], n, i, rows_for = 0;
    load_editions();
    for (i = 0; i < NVER; i++)
        if (strcmp(VER[i].ed, ed) == 0)
            rows_for++;
    if (rows_for < 2 || !find_edition(ed))
        return rows_for ? 1 : 0;       /* a single known version: nothing to ask */
    g_quiet = 1;
    sort_prerequisites(ROOT);
    g_quiet = 0;
    load_catalogs(ROOT);
    n = versions_present(ed, rows, 48);
    if (n > 1) {
        say("");
        say("Which version of %s?", find_edition(ed)->label);
        for (i = 0; i < n && i < 9; i++)
            say("  %d  %-10s %s", i + 1, VER[rows[i]].label, VER[rows[i]].note);
        say("");
    }
    return n;
}

int main(int argc, char **argv)
{
    char err[400], h[41];
    int i;
    base_env();
    if (argc >= 4 && argc <= 6 && strcmp(argv[1], "prepare") == 0) {
        set_root(argv[2]);
        open_log(1);
        if (!known_selection(argv[3])) {
            say("unknown release: %s", argv[3]);
            return 1;
        }
        g_ver = argc == 6 ? atoi(argv[5]) : 0;
        return cmd_prepare(argv[3], argc >= 5 ? argv[4] : 0);
    }
    if (argc >= 4 && argc <= 5 && strcmp(argv[1], "finish") == 0) {
        set_root(argv[2]);
        open_log(0);
        load_catalogs(ROOT);
        g_ver = argc == 5 ? atoi(argv[4]) : 0;
        return cmd_finish(argv[3]);
    }
    if (argc == 3 && strcmp(argv[1], "status") == 0) {
        set_root(argv[2]);
        open_log(0);
        return cmd_status();
    }
    if (argc == 4 && strcmp(argv[1], "versions") == 0) {
        set_root(argv[2]);
        open_log(0);
        return cmd_versions(argv[3]);
    }
    if (argc >= 3 && strcmp(argv[1], "run") == 0)
        return cmd_run();
    /* "arckit sort <root>": only file prerequisites\ (build.sh runs it before its disc copy) */
    if (argc == 3 && strcmp(argv[1], "sort") == 0) {
        set_root(argv[2]);
        open_log(0);
        return sort_prerequisites(ROOT) ? 1 : 0;
    }
    if (argc >= 3 && argc <= 4 && strcmp(argv[1], "scan") == 0) {
        set_root(argv[2]);
        open_log(0);
        /* same order as prepare: file what is already in prerequisites\ first,
           then copy from discs only what is still missing, then file the copies */
        sort_prerequisites(ROOT);
        scan_sources(argc == 4 ? argv[3] : 0);
        if (NCOPIED)
            sort_prerequisites(ROOT);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "unmap") == 0) {
        set_root(argv[2]);
        open_log(0);
        unmap_all();
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "rsrc2res") == 0) {
        blob_t e, r;
        if (!read_file(argv[2], &e) || !rsrc2res(&e, &r, err) || !write_file(argv[3], r.p, r.n))
            die("rsrc2res %s: %s", argv[2], err);
        sha1_buf(r.p, r.n, h);
        say("%s  %s (resources of %s)", h, argv[3], argv[2]);
        return 0;
    }
    if (argc == 5 && strcmp(argv[1], "qsortlink") == 0) {
        int len, sites;
        if (!qsort_link(argv[2], argv[3], argv[4], &len, &sites, err))
            die("qsortlink: %s", err);
        say("patched LINK: qsort %d bytes, %d call sites", len, sites);
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "pack") == 0) {
        blob_t e;
        int cnt;
        mkdirs(argv[3]);
        if (!read_file(argv[2], &e) || !extract_pack(&e, argv[3], &cnt, err))
            die("pack %s: %s", argv[2], err);
        say("%d pack entries from %s", cnt, argv[2]);
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "stamp") == 0) {
        int ok;
        if (strcmp(argv[2], "obj") == 0)
            ok = file_exists(argv[3]) && zero_coff_stamp(argv[3]);
        else if (strcmp(argv[2], "lib") == 0)
            ok = file_exists(argv[3]) && zero_lib_stamps(argv[3]);
        else if (strcmp(argv[2], "pe") == 0 && argc == 5)
            ok = file_exists(argv[3]) && set_pe_stamp(argv[3], strtoul(argv[4], 0, 16));
        else
            ok = 0;
        if (!ok)
            die("stamp %s %s failed", argv[2], argv[3]);
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "fstream") == 0) {
        fstream_fix(argv[2], argv[3]);
        return 0;
    }
    if (argc >= 4 && argc % 2 == 0 && strcmp(argv[1], "check") == 0) {
        for (i = 2; i + 1 < argc; i += 2)
            if (!sha1_file(argv[i + 1], h) || _stricmp(h, argv[i]) != 0)
                die("%s is not the expected file (SHA1 %s)", argv[i + 1], argv[i]);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "sha1") == 0) {
        for (i = 2; i < argc; i++)
            if (sha1_file(argv[i], h))
                say("%s  %s", h, argv[i]);
        return 0;
    }
    say("usage: arckit prepare <repo folder> <release|all> [folder to copy from]");
    say("       arckit finish <repo folder> <release|all>");
    say("       arckit scan <repo folder> [folder]");
    say("       arckit unmap <repo folder>");
    say("       (byte tools: rsrc2res qsortlink pack stamp fstream check sha1)");
    return 1;
}
