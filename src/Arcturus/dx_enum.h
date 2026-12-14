#ifndef ARCTURUS_DX_ENUM_H
#define ARCTURUS_DX_ENUM_H
#pragma warning(disable: 4234)
/* DirectDrawEnumerateExA callback. Always returns 1 so enumeration continues. */

#if defined(_MSC_VER)
#define DXENUM_STDCALL __stdcall
#elif defined(__GNUC__) && defined(__i386__)
#define DXENUM_STDCALL __attribute__((stdcall))
#else
#define DXENUM_STDCALL
#endif

#ifdef __cplusplus
extern "C" {
#endif
int DXENUM_STDCALL Device_EnumEx(void *guid, char *description,
    char *driver_name, void *context, void *monitor);

/* IDirect3D7::EnumDevices callback. The first argument, the device
   description, is not read. The name strings come from the DirectDraw
   enumerate callback. */
int DXENUM_STDCALL Device_EnumDevices(char *description, char *name,
    void *desc, void *context);

/* Next pointer, then the name text. Filled by Device_EnumDevices.
   The dialog never frees this list. */
struct NameNode {
    struct NameNode *next;
    char name[1];
};

extern struct NameNode *g_driver_list;  // suggested rename: g_alpha_test_list, but changed the launcher

/* Set by Device_EnumEx. */
extern void *g_enum_guid;
extern char *g_enum_description;
#ifdef __cplusplus
}
#endif

#endif
