#ifndef ARCTURUS_VIDEOMODE_H
#define ARCTURUS_VIDEOMODE_H

struct VideoMode {
    unsigned char guidDevice[16]; /* 0x00 */
    unsigned char guidDriver[16]; /* 0x10 */
    char *name;                   /* 0x20 */
    char *description;            /* 0x24 */
    char *mode;                   /* 0x28 */
    struct VideoMode *next;       /* 0x2c */
};

#ifdef __cplusplus
extern "C" {
#endif

extern struct VideoMode *g_modes;

/* A null driver id stores zeros in guidDriver. videomode.c is compiled
   with /TP. */
void VideoMode_Add(const char *name, const unsigned char *guid_driver,
    const char *description, const unsigned char *guid_device,
    const char *mode);

#ifdef __cplusplus
}
#endif

#endif
