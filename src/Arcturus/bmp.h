#ifndef ARCTURUS_BMP_H
#define ARCTURUS_BMP_H
#pragma warning(disable: 4234)
/*
 * Loads a BMP and returns a tightly packed top-down buffer of
 * width * height * 3 bytes, in the file's BGR order. out_width and
 * out_height receive the bitmap size. A failed open returns 0 and
 * leaves the sizes untouched.
 *
 * Bug: the signature check compares the literals "header" and "bm",
 * which never match, so the reject path never runs and the file's own
 * signature is not tested.
 */

void *Bmp_Load(const char *path, int *out_width, int *out_height);

#endif
