/* \fr3\source\game\gamepool.c: files loaded into one of the game's memory pools. Header name is ours. */
#ifndef GAMEFILE_H
#define GAMEFILE_H

#include <mfile.h>

extern MEMORY_FILE *game_memory_file_open(int pool, const char *name);
extern void game_memory_file_close(int pool, MEMORY_FILE *file);

#endif
