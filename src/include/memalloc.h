/* Memory pools (memalloc.c). Header name is ours. */
#ifndef MEMALLOC_H
#define MEMALLOC_H

typedef struct
{
	unsigned int magic : 4;
	unsigned int index : 12;
	unsigned int child : 1;
	unsigned int has_children : 1;
	unsigned int parent : 12;
	unsigned int tag : 2;
} MEMORY_POOL;

/* The value a pool handle has before its pool is created. */
#define NO_MEMORY_POOL { 0xf, 0xfff, 0, 0, 0xfff, 3 }

extern MEMORY_POOL create_memory_pool(const char *name);
extern MEMORY_POOL create_memory_sub_pool(MEMORY_POOL parent, const char *name);
extern MEMORY_POOL get_temporary_memory_pool(void);

#endif
