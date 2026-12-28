/* files.c: setting up the file system, and opening read-only files. Header name is ours. */
#ifndef FILESYS_H
#define FILESYS_H

#include <memalloc.h>

extern int initialise_file_system(void);
extern void reset_file_system_cd_status(void);
extern void *safe_readonly_mopen(const char *filename);
extern int safe_readonly_mclose(void *data);
extern void *uncompress_preloaded_filedata(MEMORY_POOL pool, int *src, int srcSize, int align, int unused);

#endif
