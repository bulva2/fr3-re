/* The Windows registry functions the game uses, declared as in the Windows SDK header of this name. Header name is ours. */
#ifndef WINREG_H
#define WINREG_H

#include <windows.h>

typedef void *HKEY;

#define HKEY_CLASSES_ROOT ((HKEY)0x80000000)
#define HKEY_CURRENT_USER ((HKEY)0x80000001)
#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002)

extern long WINAPI RegOpenKeyExA(HKEY key, const char *sub_key, DWORD options, DWORD access, HKEY *result);
#ifdef FR3_INT
extern long WINAPI RegOpenKeyA(HKEY key, const char *sub_key, HKEY *result);
extern long WINAPI RegQueryValueExA(HKEY key, const char *name, DWORD *reserved, DWORD *type, BYTE *data, DWORD *data_size);

#define LANG_GERMAN 0x07
#define LANG_ENGLISH 0x09
#define LANG_SPANISH 0x0a
#define LANG_FRENCH 0x0c
#define LANG_ITALIAN 0x10
#endif
extern long WINAPI RegCloseKey(HKEY key);
extern long WINAPI RegEnumValueA(HKEY key, DWORD index, char *name, DWORD *name_size, DWORD *reserved, DWORD *type, BYTE *data, DWORD *data_size);
extern long WINAPI RegFlushKey(HKEY key);

#endif
