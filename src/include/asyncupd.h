/* \modules5\system\asyncfc.c: functions called while files are loaded in the background. Header name is ours. */
#ifndef ASYNCUPD_H
#define ASYNCUPD_H

typedef void (*ASYNC_UPDATE_FUNCTION)(void *data);

extern void add_asynchronous_file_update(ASYNC_UPDATE_FUNCTION fn, void *data);
extern void remove_asynchronous_file_update(ASYNC_UPDATE_FUNCTION fn);

#endif
