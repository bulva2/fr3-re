/* The Windows registry functions the game uses, declared as in the Windows SDK header of this name. Header name is ours. */
#ifndef WINREG_H
#define WINREG_H

#include <windows.h>

typedef void *HKEY;

#define HKEY_CLASSES_ROOT ((HKEY)0x80000000)
#define HKEY_CURRENT_USER ((HKEY)0x80000001)
#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002)

extern long WINAPI RegOpenKeyExA(HKEY key, const char *sub_key, DWORD options, DWORD access, HKEY *result);
extern long WINAPI RegCloseKey(HKEY key);
extern long WINAPI RegEnumValueA(HKEY key, DWORD index, char *name, DWORD *name_size, DWORD *reserved, DWORD *type, BYTE *data, DWORD *data_size);
extern long WINAPI RegFlushKey(HKEY key);

#endif
