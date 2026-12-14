/* \modules5\system\memalloc.c - named memory memory_pools that count allocations and bytes, and a log of them.
   Original range 0x4012a0-0x40180a. The PC build has no __FILE__ reference; the name comes from the PS2 build, where
   memalloc.c follows asyncfc.c too. Function names are ours. */

#define MAX_MEMORY_POOLS 256
#define POOL_MAGIC 9
#define POOL_TAG 2

#include "memalloc.h"

typedef struct
{
	MEMORY_POOL handle;
	int number_of_allocations;
	unsigned int bytes;
	char name[60];
} MEMORY_POOL_DETAILS;

extern void safe_strcpy(char *dst, int size, const char *src);
extern void reset_log_file(const char *path);
extern void log_printf(const char *file, const char *fmt, ...);

/* Initialised, so in _DATA (0x582ab4-0x582abc); memory_pools and memory_pools_total are in _BSS (0x59c090, 0x5a0890). */
MEMORY_POOL temporary_memory_pool = NO_MEMORY_POOL; /* 0xfffcffff */
int number_of_memory_pools = 0;
int memory_pools_enabled = 0;
static MEMORY_POOL_DETAILS memory_pools[MAX_MEMORY_POOLS];
unsigned int memory_pools_total;

MEMORY_POOL create_memory_pool(const char *name);
void log_memory_pool_children(int parent);

// FUNCTION: 0x4012a0
void initialise_memory_pools(void)
{
	memory_pools_enabled = 1;
	number_of_memory_pools = 0;
	temporary_memory_pool = create_memory_pool("Temporary");
	reset_log_file("logfile\\memory.log");
}

// FUNCTION: 0x4012e0
MEMORY_POOL create_memory_pool(const char *name)
{
	MEMORY_POOL handle;

	memory_pools[number_of_memory_pools].handle.magic = POOL_MAGIC;
	memory_pools[number_of_memory_pools].handle.index = number_of_memory_pools;
	memory_pools[number_of_memory_pools].handle.tag = POOL_TAG;
	memory_pools[number_of_memory_pools].number_of_allocations = 0;
	memory_pools[number_of_memory_pools].handle.child = 0;
	memory_pools[number_of_memory_pools].bytes = 0;
	memory_pools[number_of_memory_pools].handle.has_children = 0;
	memory_pools[number_of_memory_pools].handle.parent = 0;
	safe_strcpy(memory_pools[number_of_memory_pools].name, sizeof(memory_pools[number_of_memory_pools].name), name);
	handle = memory_pools[number_of_memory_pools].handle;
	number_of_memory_pools++;
	return handle;
}

// FUNCTION: 0x401390
MEMORY_POOL create_memory_sub_pool(MEMORY_POOL parent, const char *name)
{
	MEMORY_POOL handle;

	memory_pools[number_of_memory_pools].handle.magic = POOL_MAGIC;
	memory_pools[number_of_memory_pools].handle.index = number_of_memory_pools;
	memory_pools[number_of_memory_pools].handle.child = 1;
	memory_pools[number_of_memory_pools].handle.tag = POOL_TAG;
	memory_pools[number_of_memory_pools].handle.has_children = 0;
	memory_pools[number_of_memory_pools].handle.parent = parent.index;
	memory_pools[number_of_memory_pools].number_of_allocations = 0;
	memory_pools[number_of_memory_pools].bytes = 0;
	safe_strcpy(memory_pools[number_of_memory_pools].name, sizeof(memory_pools[number_of_memory_pools].name), name);
	handle = memory_pools[number_of_memory_pools].handle;
	number_of_memory_pools++;
	memory_pools[handle.parent].handle.has_children = 1;
	return handle;
}

// FUNCTION: 0x4014a0
MEMORY_POOL get_temporary_memory_pool(void)
{
	return temporary_memory_pool;
}

// FUNCTION: 0x4014b0
int is_valid_memory_pool(MEMORY_POOL handle)
{
	if (handle.magic != POOL_MAGIC || handle.tag != POOL_TAG || handle.index >= MAX_MEMORY_POOLS
		|| handle.parent >= MAX_MEMORY_POOLS)
		return 0;
	return 1;
}

// FUNCTION: 0x401500
void add_memory_pool_allocation(MEMORY_POOL handle, int size)
{
	memory_pools[handle.index].number_of_allocations++;
	memory_pools[handle.index].bytes += size;
	while (handle.child)
	{
		handle = memory_pools[handle.parent].handle;
		memory_pools[handle.index].number_of_allocations++;
		memory_pools[handle.index].bytes += size;
	}
}

// FUNCTION: 0x401590
void remove_memory_pool_allocation(MEMORY_POOL handle, int size)
{
	memory_pools[handle.index].number_of_allocations--;
	memory_pools[handle.index].bytes -= size;
	while (handle.child)
	{
		handle = memory_pools[handle.parent].handle;
		memory_pools[handle.index].number_of_allocations--;
		memory_pools[handle.index].bytes -= size;
	}
}

// FUNCTION: 0x401620
int get_memory_pool_allocation_count(MEMORY_POOL handle)
{
	return memory_pools[handle.index].number_of_allocations;
}

// FUNCTION: 0x401640
unsigned int get_memory_pool_allocated_bytes(MEMORY_POOL handle)
{
	return memory_pools[handle.index].bytes;
}

// FUNCTION: 0x401660
void log_memory_pools(int children)
{
	int i;

	memory_pools_total = 0;
	log_printf("memory.log", "Number_of_allocations\tTotal_amount_of_memory_allocated(kb)\tName");
	for (i = 0; i < number_of_memory_pools; i++)
	{
		if (!memory_pools[i].handle.child)
		{
			log_printf("memory.log", "%03d\t%5.1f\t\"%s\"", memory_pools[i].number_of_allocations, memory_pools[i].bytes / 1024.0f, memory_pools[i].name);
			memory_pools_total += memory_pools[i].bytes;
			if (children && memory_pools[i].handle.has_children)
				log_memory_pool_children(i);
		}
	}
	log_printf("memory.log", "Total memory allocated: %u", memory_pools_total);
}

// FUNCTION: 0x401740
void log_memory_pool_children(int parent)
{
	int i;

	for (i = parent + 1; i < number_of_memory_pools; i++)
	{
		if (memory_pools[i].handle.child && memory_pools[i].handle.parent == parent)
		{
			log_printf("memory.log", "%03d\t%5.1f\t\"%s\"", memory_pools[i].number_of_allocations, memory_pools[i].bytes / 1024.0f, memory_pools[i].name);
			memory_pools_total += memory_pools[i].bytes;
			if (memory_pools[i].handle.has_children)
				log_memory_pool_children(i);
		}
	}
}
