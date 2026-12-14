/* \modules5\system\pc\safemem.c - allocation through memory pools, counted and filled with 0xdd.
   Original range 0x40b6b0-0x40b7d1. Names from FR2 (modules4 safemem: total_memory_count, total_memory_allocated,
   memory_track_active, initialise_safe_memory_system, debug_mallinfo, report_total_allocated_memory,
   set_memory_tracking); peak_memory_allocated is ours. */

#include <string.h>
#include <windows.h>
#include "../memalloc.h"
#include <debug.h>

typedef struct
{
	DWORD dwLength;
	DWORD dwMemoryLoad;
	DWORD dwTotalPhys;
	DWORD dwAvailPhys;
	DWORD dwTotalPageFile;
	DWORD dwAvailPageFile;
	DWORD dwTotalVirtual;
	DWORD dwAvailVirtual;
} MEMORYSTATUS;

void WINAPI GlobalMemoryStatus(MEMORYSTATUS *lpBuffer);

extern void add_memory_pool_allocation(MEMORY_POOL handle, int size);
extern void remove_memory_pool_allocation(MEMORY_POOL handle, int size);
extern void *aligned_malloc(int size, unsigned int align);
extern void aligned_free(void *p);
extern int aligned_size(void *p);

int total_memory_count = 0;
int memory_track_active = 1;
int total_memory_allocated = 0;
int peak_memory_allocated = 0;

// FUNCTION: 0x40b6b0
void set_memory_tracking(int flag)
{
	memory_track_active = flag;
}

// FUNCTION: 0x40b6c0
void initialise_safe_memory_system(void)
{
	total_memory_count = 0;
}

// FUNCTION: 0x40b6d0
void debug_mallinfo(void)
{
}

// FUNCTION: 0x40b6e0
void *safe_malloc_aligned_memory(MEMORY_POOL pool, int size, int align)
{
	void *ptr;
	MEMORYSTATUS status;

	add_memory_pool_allocation(pool, size);
	ptr = aligned_malloc(size, align);
	if (!ptr)
	{
		int used;
		status.dwLength = sizeof(status);
		GlobalMemoryStatus(&status);
		used = (status.dwTotalPhys - status.dwAvailPhys) + (status.dwTotalPageFile - status.dwAvailPageFile);
#line 360 "\modules5\system\pc\safemem.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to allocate memory size %d - Windows reports there is only %d memory available", size, used);
	}
	total_memory_count++;
	memset(ptr, 0xdd, size);
	total_memory_allocated += aligned_size(ptr);
	if (total_memory_allocated > peak_memory_allocated)
		peak_memory_allocated = total_memory_allocated;
	return ptr;
}

// FUNCTION: 0x40b7a0
void safe_free(MEMORY_POOL pool, void *ptr)
{
	int size;

	size = aligned_size(ptr);
	total_memory_allocated -= size;
	remove_memory_pool_allocation(pool, size);
	aligned_free(ptr);
	total_memory_count--;
}

// FUNCTION: 0x40b7d0
void report_total_allocated_memory(char *string)
{
}
