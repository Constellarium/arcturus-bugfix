#ifndef ARCTURUS_HWCONFIG_H
#define ARCTURUS_HWCONFIG_H
#pragma warning(disable: 4234)
/* Hardware Config dialog procedure. Resource id 0x67. */

#if defined(_MSC_VER)
#define HWCONFIG_STDCALL __stdcall
#elif defined(__GNUC__) && defined(__i386__)
#define HWCONFIG_STDCALL __attribute__((stdcall))
#else
#define HWCONFIG_STDCALL
#endif

#ifdef __cplusplus
extern "C" {
#endif
int HWCONFIG_STDCALL HwConfig_DlgProc(void *hwnd, unsigned int msg,
    unsigned long wp, long lp);
#ifdef __cplusplus
}
#endif

#endif
