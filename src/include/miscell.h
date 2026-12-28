/* \fr3\source\misc\miscell.c: time as hours, minutes, seconds and hundredths, and as text. Header name is ours. */
#ifndef MISCELL_H
#define MISCELL_H

#include <stddef.h>

extern wchar_t *get_time_wstring(float source_time, wchar_t *buffer);

#endif
