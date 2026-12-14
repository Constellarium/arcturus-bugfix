#ifndef ARCTURUS_UI_H
#define ARCTURUS_UI_H
#pragma warning(disable: 4234)
/*
 * Launcher UI objects. The hierarchy comes from the original vtables.
 * UiObj's Blit, Hit and Click return 0. UnselObj uses ButtonObj's three
 * slots. WallpaperObj uses UiObj's Hit and Click.
 *
 * ~ButtonObj and ~WallpaperObj both finish by storing the UiObj vtable,
 * so both derive from the same base. The base holds only the vtable:
 * ButtonObj's left is +4, and so is WallpaperObj's pixels.
 *
 * The window procedure keeps up to 32 of these in g_controls and calls
 * Blit, Hit, Click and the scalar deleting destructor through the vtable.
 */

template<int N> class UiObjT {
public:
    UiObjT();
    virtual ~UiObjT();
    virtual int Blit(unsigned char *dest, int dest_stride, int extra,
        float dt);
    virtual unsigned char Hit(long x, long y);
    virtual int Click(void);
};
typedef UiObjT<0> UiObj;

/* UiObj is a class template only for placement: this compiler
   instantiates template members at the end of the translation unit, in
   the order ~UiObjT, Blit, Hit, Click, deleting destructor, and ini_ui
   ends with ButtonObj::Click. The bmp.c translation unit instantiates
   them again; the linker keeps ini_ui's copies. As plain inline
   functions the scalar deleting destructor always followed the first
   constructor or destructor definition. */
template<int N> inline int UiObjT<N>::Click(void)
{
    return 0;
}

template<int N> inline int UiObjT<N>::Blit(unsigned char *dest,
    int dest_stride, int extra, float dt)
{
    return 0;
}

template<int N> inline unsigned char UiObjT<N>::Hit(long x, long y)
{
    return 0;
}

template<int N> inline UiObjT<N>::~UiObjT()
{
}

template<int N> inline UiObjT<N>::UiObjT()
{
}

class ButtonObj : public UiObj {
public:
    ButtonObj(long a_left, long a_top, long a_right, long a_bottom,
        const char *a_keyword, unsigned long a_visible);
    virtual ~ButtonObj();
    void CacheBitmaps(const char *normal_path, const char *selected_path,
        const char *hide_path);
    /* Called only from Click. The body never reads this. */
    int Expand(const char *src, char *dst);
    virtual int Blit(unsigned char *dest, int dest_stride, int extra,
        float dt);
    virtual unsigned char Hit(long x, long y);
    virtual int Click(void);
    long left;               /* 0x04 */
    long right;              /* 0x08 */
    long top;                /* 0x0c */
    long bottom;             /* 0x10 */
    unsigned long visible;   /* 0x14 */
    char keyword[0x80];      /* 0x18 */
    float fade;              /* 0x98 */
    float fade_speed;        /* 0x9c */
};

/* The "unselect" entry of launcher.ini: an invisible button with an
   empty keyword. The constructor is inlined into the window procedure
   (ButtonObj's constructor call, then the UnselObj vtable store). */
class UnselObj : public ButtonObj {
public:
    UnselObj(long a_left, long a_top, long a_right, long a_bottom)
        : ButtonObj(a_left, a_top, a_right, a_bottom, "", 0)
    {
    }
};

/* width and height are not cleared; a failed load leaves them. */
class WallpaperObj : public UiObj {
public:
    WallpaperObj(const char *path);
    virtual ~WallpaperObj();
    virtual int Blit(unsigned char *dest, int dest_stride, int rows,
        float dt);
    unsigned char *pixels;   /* 0x04 */
    int width;               /* 0x08 */
    int height;              /* 0x0c */
    int stride;              /* 0x10 */
};

/* Cached 24-bit bitmaps, filled once by ButtonObj::CacheBitmaps.
   [0] DAT_00414430 images/normal.bmp
   [1] DAT_00414434 images/selected.bmp
   [2] DAT_00414438 images/hide.bmp
   g_button_stride (DAT_0041443c) is the last bitmap's width times 3. */
extern unsigned char *g_button_images[3];
extern int g_button_stride;

/* Only ButtonObj::Expand calls it. */
char Uninstall_Read(char *dst, unsigned long dst_size, const char *product);

#endif
