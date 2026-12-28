/* psdread.c: reads Photoshop files: an image and its layers, 8 bits per channel, run length encoded or not. Header name is ours. */
#ifndef PSDREAD_H
#define PSDREAD_H

#include <memalloc.h>

extern void clear_psd_layers(void);
extern unsigned char *load_psd_file_from_memory(MEMORY_POOL pool, unsigned char *current_ptr, const char *filename, int *width_return,
	int *height_return, int *number_of_channels_return);

#endif
