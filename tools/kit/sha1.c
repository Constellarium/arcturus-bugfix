/* sha1.c - SHA-1 (FIPS 180-1) for identifying prerequisite files. C89, VC6. */
#include "kit.h"

typedef unsigned long u32;

#define ROL(x, n) (((x) << (n)) | (((x) & 0xFFFFFFFFUL) >> (32 - (n))))

static void block(u32 h[5], const unsigned char *p)
{
    u32 w[80], a, b, c, d, e, t;
    int i;
    for (i = 0; i < 16; i++)
        w[i] = ((u32)p[4 * i] << 24) | ((u32)p[4 * i + 1] << 16) | ((u32)p[4 * i + 2] << 8) | p[4 * i + 3];
    for (i = 16; i < 80; i++) {
        t = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16];
        w[i] = ROL(t, 1) & 0xFFFFFFFFUL;
    }
    a = h[0]; b = h[1]; c = h[2]; d = h[3]; e = h[4];
    for (i = 0; i < 80; i++) {
        if (i < 20)
            t = ((b & c) | (~b & d)) + 0x5A827999UL;
        else if (i < 40)
            t = (b ^ c ^ d) + 0x6ED9EBA1UL;
        else if (i < 60)
            t = ((b & c) | (b & d) | (c & d)) + 0x8F1BBCDCUL;
        else
            t = (b ^ c ^ d) + 0xCA62C1D6UL;
        t = (ROL(a, 5) + t + e + w[i]) & 0xFFFFFFFFUL;
        e = d;
        d = c;
        c = ROL(b, 30) & 0xFFFFFFFFUL;
        b = a;
        a = t;
    }
    h[0] = (h[0] + a) & 0xFFFFFFFFUL;
    h[1] = (h[1] + b) & 0xFFFFFFFFUL;
    h[2] = (h[2] + c) & 0xFFFFFFFFUL;
    h[3] = (h[3] + d) & 0xFFFFFFFFUL;
    h[4] = (h[4] + e) & 0xFFFFFFFFUL;
}

void sha1_buf(const unsigned char *d, unsigned long n, char hex[41])
{
    u32 h[5];
    unsigned char tail[128];
    unsigned long i, full = n & ~63UL, rest = n - full, tl;
    static const char *xd = "0123456789abcdef";
    h[0] = 0x67452301UL; h[1] = 0xEFCDAB89UL; h[2] = 0x98BADCFEUL; h[3] = 0x10325476UL; h[4] = 0xC3D2E1F0UL;
    for (i = 0; i < full; i += 64)
        block(h, d + i);
    memset(tail, 0, sizeof tail);
    memcpy(tail, d + full, rest);
    tail[rest] = 0x80;
    tl = rest + 1 + 8 <= 64 ? 64 : 128;
    tail[tl - 4] = (unsigned char)(n >> 21);
    tail[tl - 3] = (unsigned char)(n >> 13);
    tail[tl - 2] = (unsigned char)(n >> 5);
    tail[tl - 1] = (unsigned char)(n << 3);
    tail[tl - 5] = (unsigned char)(n >> 29);
    block(h, tail);
    if (tl == 128)
        block(h, tail + 64);
    for (i = 0; i < 20; i++) {
        unsigned char b = (unsigned char)(h[i / 4] >> (24 - 8 * (i % 4)));
        hex[2 * i] = xd[b >> 4];
        hex[2 * i + 1] = xd[b & 15];
    }
    hex[40] = 0;
}

int sha1_file(const char *p, char hex[41])
{
    blob_t b;
    if (!read_file(p, &b))
        return 0;
    sha1_buf(b.p, b.n, hex);
    free(b.p);
    return 1;
}
