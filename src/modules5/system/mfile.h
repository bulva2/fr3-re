/* \modules5\system\mfile.c: files read whole into memory. Header name is ours; the type is FR2's. */
#ifndef MFILE_H
#define MFILE_H

/* FR2's MEMORY_FILE has `unsigned char *file_start, *file_current`; FR3 compares them signed, so ints here. */
typedef struct MEMORY_FILE
{
	int file_start;
	int file_current;
	int length;
} MEMORY_FILE, memory_file;

#endif
