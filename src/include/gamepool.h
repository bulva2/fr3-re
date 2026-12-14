/* The game's memory pools, by number. Header name is ours. */
#ifndef GAMEPOOL_H
#define GAMEPOOL_H

#include <memalloc.h>

extern MEMORY_POOL get_game_memory_pool(int pool);

#endif
