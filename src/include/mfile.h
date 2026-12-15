/* \modules5\system\mfile.c: files read whole into memory. Header name is ours; the type is FR2's. */
#ifndef MFILE_H
#define MFILE_H

#include <memalloc.h>

/* FR2's MEMORY_FILE has `unsigned char *file_start, *file_current`; FR3 compares them signed, so ints here. */
typedef struct MEMORY_FILE
{
	int file_start;
	int file_current;
	int length;
} MEMORY_FILE, memory_file;

extern MEMORY_FILE *safe_memory_file_open(MEMORY_POOL pool, const char *name);
extern void safe_memory_file_close(MEMORY_POOL pool, MEMORY_FILE *file);
extern int safe_memory_file_seek(MEMORY_FILE *file, int offset, unsigned int origin);
extern int safe_memory_file_tell(MEMORY_FILE *file);
extern int sgets(char *buf, int size, MEMORY_FILE *file);

#endif
