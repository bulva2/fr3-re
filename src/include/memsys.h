/* memalloc.c: the memory pools as the memory system itself uses them. Header name is ours. */
#ifndef MEMSYS_H
#define MEMSYS_H

#include <memalloc.h>

extern void initialise_memory_pools(void);
extern int is_valid_memory_pool(MEMORY_POOL handle);
extern void add_memory_pool_allocation(MEMORY_POOL handle, int size);
extern void remove_memory_pool_allocation(MEMORY_POOL handle, int size);

#endif
