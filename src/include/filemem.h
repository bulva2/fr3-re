/* \modules5\system\pc\files.c: files read whole into memory. Header name is ours; mfile.c declares the first one as an int. */
#ifndef FILEMEM_H
#define FILEMEM_H

#include <mfile.h>

extern void *load_file_to_memory(MEMORY_POOL pool, const char *filename, MEMORY_FILE *mfp, int alignment, int use_static);
extern int free_file_memory(MEMORY_POOL pool, void *data);

#endif
