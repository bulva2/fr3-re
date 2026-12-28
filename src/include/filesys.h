/* files.c: setting up the file system, and opening read-only files. Header name is ours. */
#ifndef FILESYS_H
#define FILESYS_H

#include <memalloc.h>
#include <mfile.h>

extern int initialise_file_system(void);
extern void reset_file_system_cd_status(void);
extern void *safe_readonly_mopen(const char *filename);
extern int safe_readonly_mclose(void *data);
extern void *uncompress_preloaded_filedata(MEMORY_POOL pool, int *src, int srcSize, int align, int unused);
extern void initialise_find_files(void);
extern void *safe_mopen_function(MEMORY_POOL pool, const char *filename, MEMORY_FILE *mfp, int alignment, int use_static);

#endif
