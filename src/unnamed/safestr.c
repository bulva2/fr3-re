/* Object 6 (0x401ae0-0x401be7): size-checked string functions. On PC the sizes are ignored except when printing.
   File name unknown (the PS2 build has a wstring.c).
   The buffers are declared in this order for the original BSS layout (symbol-table blocks, see CLAUDE.md). */

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>

static wchar_t safe_swprintf_internal_buffer[0x2000];
static char safe_sprintf_internal_buffer[0x2000];

// FUNCTION: 0x401ae0
int safe_sprintf(char *dst, int size, const char *fmt, ...)
{
	va_list args;
	int len;

	va_start(args, fmt);
	len = vsprintf(safe_sprintf_internal_buffer, fmt, args);
	va_end(args);
	strncpy(dst, safe_sprintf_internal_buffer, size);
	return len;
}

// FUNCTION: 0x401b20
char *safe_strcpy(char *dst, int size, const char *src)
{
	return strcpy(dst, src);
}

// FUNCTION: 0x401b50
char *safe_strcat(char *dst, int size, const char *src)
{
	return strcat(dst, src);
}

// FUNCTION: 0x401b80
int safe_swprintf(wchar_t *dst, int size, const wchar_t *fmt, ...)
{
	va_list args;
	int len;

	va_start(args, fmt);
	len = vswprintf(safe_swprintf_internal_buffer, size, fmt, args);
	va_end(args);
	wcsncpy(dst, safe_swprintf_internal_buffer, size);
	return len;
}

// FUNCTION: 0x401bd0
wchar_t *safe_wcscpy(wchar_t *dst, int size, const wchar_t *src)
{
	return wcscpy(dst, src);
}

// FUNCTION: 0x401be0
wchar_t *safe_wcscat(wchar_t *dst, int size, const wchar_t *src)
{
	return wcscat(dst, src);
}
