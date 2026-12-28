/* The memory status of the Win32 API. */
#ifndef _WINBASE_H
#define _WINBASE_H

#include <windows.h>

typedef struct
{
	DWORD dwLength;
	DWORD dwMemoryLoad;
	DWORD dwTotalPhys;
	DWORD dwAvailPhys;
	DWORD dwTotalPageFile;
	DWORD dwAvailPageFile;
	DWORD dwTotalVirtual;
	DWORD dwAvailVirtual;
} MEMORYSTATUS;

void WINAPI GlobalMemoryStatus(MEMORYSTATUS *lpBuffer);

extern DWORD WINAPI FormatMessageA(DWORD flags, const void *source, DWORD message, DWORD language, char *buffer, DWORD size, void *arguments);

#endif
