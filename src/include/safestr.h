/* Bounded string helpers (src/unnamed/safestr.c). Header name is ours; function names from FR2. */
#ifndef SAFESTR_H
#define SAFESTR_H

#include <stddef.h>

extern int safe_sprintf(char *dst, int size, const char *fmt, ...);
extern char *safe_strcpy(char *dst, int size, const char *src);
extern char *safe_strcat(char *dst, int size, const char *src);
extern int safe_swprintf(wchar_t *dst, int size, const wchar_t *fmt, ...);
extern wchar_t *safe_wcscpy(wchar_t *dst, int size, const wchar_t *src);
extern wchar_t *safe_wcscat(wchar_t *dst, int size, const wchar_t *src);

#endif
