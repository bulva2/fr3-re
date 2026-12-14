/* \modules5\system\pc\safemem.c: allocation through memory pools. Header name is ours; function names from FR2. */
#ifndef SAFEMEM_H
#define SAFEMEM_H

#include <memalloc.h>

extern void *safe_malloc_aligned_memory(MEMORY_POOL pool, int size, int align);
extern void safe_free(MEMORY_POOL pool, void *ptr);

#endif
