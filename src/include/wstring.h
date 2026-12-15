/* Wide string helpers (src/unnamed/wstring.c). Header name is ours. */
#ifndef WSTRING_H
#define WSTRING_H

#include <stddef.h>

extern wchar_t *char_to_wchar(wchar_t *wstring, unsigned char *string);
extern char *wchar_to_char(char *string, wchar_t *wstring);

#endif
