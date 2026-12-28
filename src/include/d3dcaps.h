/* d3dcaps.c (file name ours): the names of the display formats. Header name is ours. */
#ifndef D3DCAPS_H
#define D3DCAPS_H

typedef struct
{
	int format;
	char *name;
} FORMAT_NAME;

extern FORMAT_NAME display_format_names[];

#endif
