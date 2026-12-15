/* kernel32's event objects, kept out of windows.h (its declarations decide other files' BSS layout). */
#ifndef WINEVENT_H
#define WINEVENT_H

#include <windows.h>

HANDLE WINAPI CreateEventA(void *lpEventAttributes, BOOL bManualReset, BOOL bInitialState, LPCSTR lpName);
BOOL WINAPI CloseHandle(HANDLE hObject);

#endif
