#include <string.h>
#include <windows.h>
#include <ddraw.h>
#include <objbase.h>
#pragma warning(disable: 4047 4133 4013 4234)

/* COM IID arguments: a pointer in C, a reference in C++. */
#ifdef __cplusplus
#define DX_IID(g) (g)
#else
#define DX_IID(g) (&(g))
#endif

#define WIN32_LEAN_AND_MEAN
#define NO_DINPUT
#define NO_DSOUND
#define NO_D3D

#include <windows.h>

/* Opaque stand-ins for the DirectX 8 types that MSVC 6.0's headers lack */
typedef void* LPDIRECTDRAWSURFACE4;

/* VC98's ddraw.h has no IDirectDraw7. Release is vtable slot 2. */
typedef struct DxDirectDraw7Vtbl DxDirectDraw7Vtbl;
typedef struct DxDirectDraw7 {
    DxDirectDraw7Vtbl *lpVtbl;
} DxDirectDraw7;
struct DxDirectDraw7Vtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(DxDirectDraw7 *self, const GUID *iid, void **out);
    ULONG (STDMETHODCALLTYPE *AddRef)(DxDirectDraw7 *self);
    ULONG (STDMETHODCALLTYPE *Release)(DxDirectDraw7 *self);
};
typedef DxDirectDraw7 *LPDIRECTDRAW7;

/* DDSURFACEDESC and IUnknown already exist in the stock headers.
   Only enough of them is declared for the size and field accesses the function uses. */
/*
 * DirectX probe. Caller is not reconstructed.
 *
 * Return codes, in check order:
 *   0x000  DDRAW.DLL missing, DirectDrawCreate missing or failed,
 *          SetCooperativeLevel failed, or CreateSurface failed
 *   0x100  IDirectDraw2 QueryInterface failed
 *   0x200  DINPUT.DLL missing, or DirectInputCreateA missing
 *   0x300  IDirectDrawSurface3 QueryInterface failed
 *   0x500  IDirectDrawSurface4 QueryInterface failed
 *   0x600  CoCreateInstance(CLSID_DirectMusic) failed
 *   0x601  DirectDrawCreateEx missing or failed
 *   0x700  D3D8.DLL missing
 *   0x800  every check passed
 * There is no 0x400 return.
 *
 * The GUIDs are the ones from dxguid.lib.
 */

/* dxguid.lib (DirectX 8.1 SDK). The original links the library's
   definitions: one copy of each IID, after the launcher's own .rdata. */
extern "C" const GUID IID_IDirectDraw2;
extern "C" const GUID IID_IDirectDrawSurface3;
extern "C" const GUID IID_IDirectDrawSurface4;
extern "C" const GUID IID_IDirectDraw7;
extern "C" const GUID CLSID_DirectMusic;
extern "C" const GUID IID_IDirectMusic;

typedef HRESULT (WINAPI *DxDirectDrawCreate)(GUID *, LPDIRECTDRAW *, IUnknown *);
typedef HRESULT (WINAPI *DxDirectDrawCreateEx)(GUID *, LPVOID *, const GUID *, IUnknown *);

typedef char dx_ddsd_size[(sizeof(DDSURFACEDESC) == 0x6c) ? 1 : -1];

/* C linkage: wndproc.c declares it extern "C". */
#ifdef __cplusplus
extern "C"
#endif
unsigned long DxCheck(void)
{
    HMODULE ddraw_lib;
    HMODULE dinput_lib;
    HMODULE d3d8_lib;
    FARPROC proc;
    HRESULT hr;
    /* Stack image after the four saved registers. A struct keeps the
       slots when a separate local would be reassigned. */
    struct {
        LPDIRECTDRAW dd;
        LPDIRECTDRAWSURFACE surface;
        IUnknown *music;
        LPDIRECTDRAW2 dd2;
        LPDIRECTDRAWSURFACE4 surface4;
        LPDIRECTDRAW7 dd7;
        LPDIRECTDRAWSURFACE3 surface3;
        DDSURFACEDESC desc;
    } s;
    DxDirectDrawCreate create;
    DxDirectDrawCreateEx create_ex;

    /* Five interface pointers start out NULL, plausibly in the original
       locals' declaration order. The struct keeps each pointer in the
       stack slot the original uses. */
    s.dd = NULL;
    s.dd2 = NULL;
    s.surface = NULL;
    s.surface3 = NULL;
    s.surface4 = NULL;
    ddraw_lib = LoadLibraryA("DDRAW.DLL");
    if (ddraw_lib == NULL) {
        return 0;
    }

    proc = GetProcAddress(ddraw_lib, "DirectDrawCreate");
    if (proc == NULL) {
        FreeLibrary(ddraw_lib);
        OutputDebugStringA("Couldn't LoadLibrary DDraw\r\n");
        return 0;
    }

    create = (DxDirectDrawCreate)proc;
    hr = create(NULL, &s.dd, NULL);
    if (hr < 0) {
        FreeLibrary(ddraw_lib);
        OutputDebugStringA("Couldn't create DDraw\r\n");
        return 0;
    }

    hr = IDirectDraw_QueryInterface(s.dd, DX_IID(IID_IDirectDraw2), (void **)&s.dd2);
    if (hr < 0) {
        IDirectDraw_Release(s.dd);
        FreeLibrary(ddraw_lib);
        OutputDebugStringA("Couldn't QI DDraw2\r\n");
        return 0x100;
    }
    IDirectDraw2_Release(s.dd2);

    dinput_lib = LoadLibraryA("DINPUT.DLL");
    if (dinput_lib == NULL) {
        OutputDebugStringA("Couldn't LoadLibrary DInput\r\n");
        IDirectDraw_Release(s.dd);
        /* DDRAW.DLL stays loaded on this path. */
        return 0x200;
    }

    proc = GetProcAddress(dinput_lib, "DirectInputCreateA");
    if (proc == NULL) {
        FreeLibrary(dinput_lib);
        FreeLibrary(ddraw_lib);
        IDirectDraw_Release(s.dd);
        OutputDebugStringA("Couldn't GetProcAddress DInputCreate\r\n");
        return 0x200;
    }
    /* Export presence only. DirectInputCreateA is not called. */
    FreeLibrary(dinput_lib);

    memset(&s.desc, 0, 0x6c);
    s.desc.dwSize = 0x6c;
    s.desc.dwFlags = DDSD_CAPS;
    s.desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    hr = IDirectDraw_SetCooperativeLevel(s.dd, NULL, DDSCL_NORMAL);
    if (hr < 0) {
        IDirectDraw_Release(s.dd);
        FreeLibrary(ddraw_lib);
        OutputDebugStringA("Couldn't Set coop level\r\n");
        return 0;
    }

    hr = IDirectDraw_CreateSurface(s.dd, &s.desc, &s.surface, NULL);
    if (hr < 0) {
        IDirectDraw_Release(s.dd);
        FreeLibrary(ddraw_lib);
        OutputDebugStringA("Couldn't CreateSurface\r\n");
        return 0;
    }

    hr = IDirectDrawSurface_QueryInterface(s.surface, DX_IID(IID_IDirectDrawSurface3), (void **)&s.surface3);
    if (hr < 0) {
        IDirectDraw_Release(s.dd);
        FreeLibrary(ddraw_lib);
        return 0x300;
    }

    hr = IDirectDrawSurface_QueryInterface(s.surface, DX_IID(IID_IDirectDrawSurface4), (void **)&s.surface4);
    if (hr < 0) {
        IDirectDraw_Release(s.dd);
        FreeLibrary(ddraw_lib);
        return 0x500;
    }

    /* surface3 and surface4 are left outstanding, matching the binary. */
    IDirectDrawSurface_Release(s.surface);
    IDirectDraw_Release(s.dd);

    s.music = NULL;
    CoInitialize(NULL);
    hr = CoCreateInstance(DX_IID(CLSID_DirectMusic), NULL, CLSCTX_INPROC_SERVER,
                          DX_IID(IID_IDirectMusic), (void **)&s.music);
    if (hr < 0) {
        OutputDebugStringA("Couldn't create CLSID_DirectMusic\r\n");
        FreeLibrary(ddraw_lib);
        return 0x600;
    }
#ifdef __cplusplus
    s.music->Release();
#else
    s.music->lpVtbl->Release(s.music);
#endif
    CoUninitialize();

    proc = GetProcAddress(ddraw_lib, "DirectDrawCreateEx");
    if (proc == NULL) {
        FreeLibrary(ddraw_lib);
        return 0x601;
    }

    create_ex = (DxDirectDrawCreateEx)proc;
    hr = create_ex(NULL, (void **)&s.dd7, &IID_IDirectDraw7, NULL);
    if (hr < 0) {
        FreeLibrary(ddraw_lib);
        return 0x601;
    }
    s.dd7->lpVtbl->Release(s.dd7);

    d3d8_lib = LoadLibraryA("D3D8.DLL");
#if defined(ARC_RELEASE_KOREAN)
    if (d3d8_lib == NULL) {
        FreeLibrary(ddraw_lib);
        return 0x700;
    }
    FreeLibrary(ddraw_lib);
#else
    FreeLibrary(ddraw_lib);
    if (d3d8_lib == NULL) {
        return 0x700;
    }
#endif
    FreeLibrary(d3d8_lib);
    return 0x800;
}
