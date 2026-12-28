/* \modules5\system\pc\asyncf.c: loading files in the background. Header name is ours. */
#ifndef ASYNCSYS_H
#define ASYNCSYS_H

#include <memalloc.h>

typedef struct ASYNC_FILE async_file;

extern void set_asynchronous_file_mode(void (*mode)(float time));
extern async_file *add_asynchronous_file_load(MEMORY_POOL pool, const char *filename, int memory_file, void *location);
extern int all_asynchronous_file_loading_finished(void);
extern int is_asynchronous_file_load_finished(void *void_file);
extern void *get_asynchronous_file_data(async_file *file);
extern void cancel_asynchronous_file_load(void *void_file);
extern void update_asynchronous_file_system(int allow_new_file_load);

#endif
