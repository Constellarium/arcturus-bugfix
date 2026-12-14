#ifndef ARCTURUS_SETTINGS_H
#define ARCTURUS_SETTINGS_H
#pragma warning(disable: 4234)
/*
 * Launcher settings object shared by load and save. deviceName occupies
 * the 0x28 bytes between the driver GUID and isFullScreenMode; the load
 * path queries 40 bytes.
 *
 * Load, Save and Reset are member functions, because that is what puts
 * the object pointer in ECX. MSVC 6 ignores __thiscall on a free function.
 */

#if defined(_MSC_VER)
#define SETTINGS_THISCALL __thiscall
#elif defined(__GNUC__) && defined(__i386__)
#define SETTINGS_THISCALL __attribute__((thiscall))
#else
#define SETTINGS_THISCALL
#endif

typedef struct Settings {
    unsigned char guidDevice[16];     /* 0x00 */
    unsigned char guidDriver[16];     /* 0x10 */
    char deviceName[0x28];            /* 0x20 */
    unsigned long isFullScreenMode;   /* 0x48 */
    unsigned long isLowResTexture;    /* 0x4c */
    unsigned long isLowResSprite;     /* 0x50 */
    unsigned long useCompressedTexture; /* 0x54 */
    unsigned long Width;              /* 0x58 */
    unsigned long Height;             /* 0x5c */
    unsigned long BitPerPixel;        /* 0x60 */
    unsigned long FrameSkip;          /* 0x64 */
    unsigned long Filtering;          /* 0x68 */
    unsigned long SprFiltering;       /* 0x6c */
    unsigned long zBufferSort;        /* 0x70 */
    unsigned long wFogRender;         /* 0x74 */
    unsigned long TexelShift;         /* 0x78 */
    unsigned long SingleDecal;        /* 0x7c */
    unsigned long Use3dSound;         /* 0x80 */
    unsigned long SoundOutPut;        /* 0x84 */
    unsigned long SoundDriver;        /* 0x88 */
    unsigned long UseSound;           /* 0x8c */
#ifdef __cplusplus
    void Reset(void);
    void Load(char *reg_path);
    void Save(char *reg_path);
#endif
} Settings;

#endif
