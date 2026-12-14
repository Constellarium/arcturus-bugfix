/* kit.h - shared declarations of the build kit helper (arckit.exe). */
#ifndef KIT_H
#define KIT_H
#include "kw.h"

typedef struct {        /* a whole file in memory */
    unsigned char *p;
    unsigned long n;
} blob_t;

/* util.c */
extern HANDLE g_log;
extern int g_quiet;
void logf_(const char *fmt, ...);          /* log file only */
void say(const char *fmt, ...);            /* screen and log */
void die(const char *fmt, ...);            /* say, then stop with an error */
void *xmalloc(size_t n);
char *xstrdup(const char *s);
char *strf(const char *fmt, ...);          /* malloc'ed formatted string */
int file_exists(const char *p);
int dir_exists(const char *p);
int read_file(const char *p, blob_t *b);   /* 1 on success */
int write_file(const char *p, const void *d, unsigned long n);
int copy_file(const char *src, const char *dst);
int unlink_retry(const char *p);           /* delete a file this kit wrote */
int move_retry(const char *src, const char *dst);
int mkdirs(const char *p);
char *path_join(const char *a, const char *b);
const char *base_name(const char *p);
char *dir_name(const char *p);
char *find_file(const char *dir, const char *name); /* case-insensitive */
typedef struct { int n, cap; char **v; } strlist_t;
void sl_add(strlist_t *l, const char *s);
void sl_sort(strlist_t *l);                /* byte order, like Python's sorted() */
int sl_has(const strlist_t *l, const char *s);
void list_dir(const char *dir, const char *suffix, int want_dirs, strlist_t *out);
int ends_with_i(const char *s, const char *suf);
unsigned long rd32(const unsigned char *p);
unsigned int rd16(const unsigned char *p);
void wr32(unsigned char *p, unsigned long v);

/* sha1.c */
void sha1_buf(const unsigned char *d, unsigned long n, char hex[41]);
int sha1_file(const char *p, char hex[41]);

/* pe.c */
int rsrc2res(const blob_t *exe, blob_t *res, char *err);
int zero_coff_stamp(const char *path);
int set_pe_stamp(const char *path, unsigned long v);
int zero_lib_stamps(const char *path);
int qsort_link(const char *link_in, const char *libc, const char *link_out, int *code_len, int *sites, char *err);
int extract_pack(const blob_t *exe, const char *dest_dir, int *count, char *err);

/* sort.c */
int sort_prerequisites(const char *root);  /* returns number of problems */
void load_catalogs(const char *root);
const char *exe_path(const char *rel, const char *name);
const char *exe_sha1(const char *rel, const char *name);
int exe_has_sha1(const char *sha1);         /* 1 if that retail exe is in prerequisites\ (a build target) */
int toolset_report(const char *rel, char *why, int whylen); /* 1 if all tool files present */

#endif
