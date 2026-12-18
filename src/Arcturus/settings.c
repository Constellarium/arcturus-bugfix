#include "settings.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

/*
 * Registry load/save for the launcher settings object.
 *
 * reg_path is a hive-prefixed path such as
 * "HKEY_LOCAL_MACHINE\\Software\\ProjectArcturus\\Arcturus"
 * The caller is the Hardware Config
 * dialog. The hive name is matched against the table below.
 * The subkey is everything after the first '\\', plus "\\Video Setup"
 * or "\\Sound Setup".
 *
 * These are member functions so MSVC 6 emits real thiscall (ECX, ret 4).
 * Compile with cl /nologo /c /O2 /MT /TP.
 *
 * A hive miss leaves root uninitialized and that stack value is passed
 * to RegOpenKeyExA. The index walks the table eight bytes at a time and
 * stops at 0x28, which is the unsigned compare in the binary. memcmp of
 * strlen(name) bytes is the inlined repe cmpsb; strncmp is a call.
 * One type/size pair is passed to every RegQueryValueExA in a run, and
 * the API writes both back.
 */

#if defined(_WIN32) || defined(__i386__)
typedef char settings_off_guid_driver[(offsetof(Settings, guidDriver) == 0x10) ? 1 : -1];
typedef char settings_off_device_name[(offsetof(Settings, deviceName) == 0x20) ? 1 : -1];
typedef char settings_off_fullscreen[(offsetof(Settings, isFullScreenMode) == 0x48) ? 1 : -1];
typedef char settings_off_filtering[(offsetof(Settings, Filtering) == 0x68) ? 1 : -1];
typedef char settings_off_use3d[(offsetof(Settings, Use3dSound) == 0x80) ? 1 : -1];
typedef char settings_off_usesound[(offsetof(Settings, UseSound) == 0x8c) ? 1 : -1];
typedef char settings_size[(sizeof(Settings) == 0x90) ? 1 : -1];
#endif

/* A later prefix match overwrites an earlier one. */
static struct {
    HKEY key;
    const char *name;
} g_settings_roots[] = {
    { HKEY_CLASSES_ROOT,   "HKEY_CLASSES_ROOT" },
    { HKEY_CURRENT_CONFIG, "HKEY_CURRENT_CONFIG" },
    { HKEY_CURRENT_USER,   "HKEY_CURRENT_USER" },
    { HKEY_LOCAL_MACHINE,  "HKEY_LOCAL_MACHINE" },
    { HKEY_USERS,          "HKEY_USERS" }
};

/*
 * Three memsets: 16 bytes at each GUID, then 0x28 bytes
 * of the device name. The DWORD fields are stores in the original
 * order, and SingleDecal is last so the constant 1 stays in ecx.
 * Build 8168 swaps the first three instructions against build 8047
 * (mov/xor/push versus xor/mov/store/push). The bytes from the lea
 * of the name onward match.
 */
void Settings::Reset(void)
{
    memset(guidDevice, 0, 16);
    memset(guidDriver, 0, 16);
    memset(deviceName, 0, 0x28);
    isLowResTexture = 0;
    isFullScreenMode = 1;
    isLowResSprite = 0;
    useCompressedTexture = 0;
    Width = 0x280;
    Height = 0x1e0;
    BitPerPixel = 0x10;
    FrameSkip = 1;
    Filtering = 1;
    SprFiltering = 0;
    zBufferSort = 0;
    wFogRender = 1;
    TexelShift = 1;
    Use3dSound = 1;
    SoundOutPut = 0;
    SoundDriver = 0;
    UseSound = 1;
    SingleDecal = 0;
}

void Settings::Load(char *reg_path)
{
    HKEY key;
    DWORD value_size;
    DWORD value_type;
    HKEY root;
    char subkey[128];
    unsigned int off;
#if defined(ARC_RELEASE_KOREAN)
    for (off = 0; off < 5; off++) {
        if (memcmp(reg_path, g_settings_roots[off].name,
                strlen(g_settings_roots[off].name)) == 0)
            root = g_settings_roots[off].key;
    }
#else

    off = 0;
    do {
        const char *name;

        name = *(const char **)((char *)g_settings_roots + off + 4);
        if (memcmp(reg_path, name, strlen(name)) == 0)
            root = *(HKEY *)((char *)g_settings_roots + off);
        off += 8;
    } while (off < 0x28);
#endif

    sprintf(subkey, "%s\\Video Setup", strchr(reg_path, '\\') + 1);
    if (RegOpenKeyExA(root, subkey, 0, 0x20019, &key) == 0) {
        value_type = 4;
        value_size = 4;
        RegQueryValueExA(key, "isFullScreenMode", 0, &value_type, (LPBYTE)&isFullScreenMode, &value_size);
        RegQueryValueExA(key, "isLowResTexture", 0, &value_type, (LPBYTE)&isLowResTexture, &value_size);
        RegQueryValueExA(key, "isLowResSprite", 0, &value_type, (LPBYTE)&isLowResSprite, &value_size);
        RegQueryValueExA(key, "useCompressedTexture", 0, &value_type, (LPBYTE)&useCompressedTexture, &value_size);
        RegQueryValueExA(key, "Width", 0, &value_type, (LPBYTE)&Width, &value_size);
        RegQueryValueExA(key, "Height", 0, &value_type, (LPBYTE)&Height, &value_size);
        RegQueryValueExA(key, "BitPerPixel", 0, &value_type, (LPBYTE)&BitPerPixel, &value_size);
        RegQueryValueExA(key, "FrameSkip", 0, &value_type, (LPBYTE)&FrameSkip, &value_size);
        RegQueryValueExA(key, "zBufferSort", 0, &value_type, (LPBYTE)&zBufferSort, &value_size);
        RegQueryValueExA(key, "wFogRender", 0, &value_type, (LPBYTE)&wFogRender, &value_size);
        RegQueryValueExA(key, "Filtering", 0, &value_type, (LPBYTE)&Filtering, &value_size);
        RegQueryValueExA(key, "SprFiltering", 0, &value_type, (LPBYTE)&SprFiltering, &value_size);
        RegQueryValueExA(key, "TexelShift", 0, &value_type, (LPBYTE)&TexelShift, &value_size);
        RegQueryValueExA(key, "SingleDecal", 0, &value_type, (LPBYTE)&SingleDecal, &value_size);
        value_type = 1;
        value_size = 0x28;
        RegQueryValueExA(key, "DeviceName", 0, &value_type, (LPBYTE)deviceName, &value_size);
        value_type = 3;
        value_size = 0x10;
        RegQueryValueExA(key, "GuidDevice", 0, &value_type, (LPBYTE)guidDevice, &value_size);
        RegQueryValueExA(key, "GuidDriver", 0, &value_type, (LPBYTE)guidDriver, &value_size);
        RegCloseKey(key);
    }

    sprintf(subkey, "%s\\Sound Setup", strchr(reg_path, '\\') + 1);
    if (RegOpenKeyExA(root, subkey, 0, 0x20019, &key) == 0) {
        value_type = 4;
        value_size = 4;
        RegQueryValueExA(key, "Use3dSound", 0, &value_type, (LPBYTE)&Use3dSound, &value_size);
        RegQueryValueExA(key, "SoundDriver", 0, &value_type, (LPBYTE)&SoundDriver, &value_size);
        RegQueryValueExA(key, "SoundOutPut", 0, &value_type, (LPBYTE)&SoundOutPut, &value_size);
        RegQueryValueExA(key, "UseSound", 0, &value_type, (LPBYTE)&UseSound, &value_size);
        RegCloseKey(key);
    }
}

void Settings::Save(char *reg_path)
{
    HKEY key;
    HKEY root;
    char subkey[128];
    unsigned int off;
#if defined(ARC_RELEASE_KOREAN)
    for (off = 0; off < 5; off++) {
        if (memcmp(reg_path, g_settings_roots[off].name,
                strlen(g_settings_roots[off].name)) == 0)
            root = g_settings_roots[off].key;
    }
#else

    off = 0;
    do {
        const char *name;

        name = *(const char **)((char *)g_settings_roots + off + 4);
        if (memcmp(reg_path, name, strlen(name)) == 0)
            root = *(HKEY *)((char *)g_settings_roots + off);
        off += 8;
    } while (off < 0x28);
#endif

    sprintf(subkey, "%s\\Video Setup", strchr(reg_path, '\\') + 1);
    if (RegOpenKeyExA(root, subkey, 0, 0x20006, &key) != 0)
        RegCreateKeyA(root, subkey, &key);
    RegSetValueExA(key, "isFullScreenMode", 0, 4, (BYTE *)&isFullScreenMode, 4);
    RegSetValueExA(key, "isLowResTexture", 0, 4, (BYTE *)&isLowResTexture, 4);
    RegSetValueExA(key, "isLowResSprite", 0, 4, (BYTE *)&isLowResSprite, 4);
    RegSetValueExA(key, "useCompressedTexture", 0, 4, (BYTE *)&useCompressedTexture, 4);
    RegSetValueExA(key, "Width", 0, 4, (BYTE *)&Width, 4);
    RegSetValueExA(key, "Height", 0, 4, (BYTE *)&Height, 4);
    RegSetValueExA(key, "BitPerPixel", 0, 4, (BYTE *)&BitPerPixel, 4);
    RegSetValueExA(key, "FrameSkip", 0, 4, (BYTE *)&FrameSkip, 4);
    RegSetValueExA(key, "zBufferSort", 0, 4, (BYTE *)&zBufferSort, 4);
    RegSetValueExA(key, "wFogRender", 0, 4, (BYTE *)&wFogRender, 4);
    RegSetValueExA(key, "Filtering", 0, 4, (BYTE *)&Filtering, 4);
    RegSetValueExA(key, "SprFiltering", 0, 4, (BYTE *)&SprFiltering, 4);
    RegSetValueExA(key, "TexelShift", 0, 4, (BYTE *)&TexelShift, 4);
    RegSetValueExA(key, "SingleDecal", 0, 4, (BYTE *)&SingleDecal, 4);
    RegSetValueExA(key, "DeviceName", 0, 1, (BYTE *)deviceName, (DWORD)(strlen(deviceName) + 1));
    RegSetValueExA(key, "GuidDevice", 0, 3, guidDevice, 0x10);
    RegSetValueExA(key, "GuidDriver", 0, 3, guidDriver, 0x10);
    RegCloseKey(key);

    sprintf(subkey, "%s\\Sound Setup", strchr(reg_path, '\\') + 1);
    if (RegOpenKeyExA(root, subkey, 0, 0x20006, &key) != 0)
        RegCreateKeyA(root, subkey, &key);
    RegSetValueExA(key, "Use3dSound", 0, 4, (BYTE *)&Use3dSound, 4);
    RegSetValueExA(key, "SoundDriver", 0, 4, (BYTE *)&SoundDriver, 4);
    RegSetValueExA(key, "SoundOutPut", 0, 4, (BYTE *)&SoundOutPut, 4);
    RegSetValueExA(key, "UseSound", 0, 4, (BYTE *)&UseSound, 4);
    RegCloseKey(key);
}
