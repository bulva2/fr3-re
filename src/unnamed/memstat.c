/* Memory diagnostics: the memory in use at startup (physical plus page file, from GlobalMemoryStatus) and a dump of
   the C heap to heap.log (the Watcom _heapwalk example, plus a total of the used blocks).
   Original range 0x40c790-0x40c8e8; file and function names are ours. */

#include <stdio.h>
#include <malloc.h>
#include <windows.h>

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

int startup_memory_in_use;

// FUNCTION: 0x40c790
void deinitialise_memory_status(void)
{
}

// FUNCTION: 0x40c7a0
void initialise_memory_status(void)
{
	MEMORYSTATUS status;

	status.dwLength = sizeof(status);
	GlobalMemoryStatus(&status);
	startup_memory_in_use = (status.dwTotalPhys - status.dwAvailPhys) + (status.dwTotalPageFile - status.dwAvailPageFile);
}

// FUNCTION: 0x40c7e0
void update_memory_status(void)
{
	MEMORYSTATUS status;

	status.dwLength = sizeof(status);
	GlobalMemoryStatus(&status);
}

// FUNCTION: 0x40c820
void dump_heap_to_log(void)
{
	FILE *fp;
	struct _heapinfo h_info;
	int heap_status;
	int total;

	fp = fopen("heap.log", "w");
	total = 0;
	if (fp)
	{
		h_info._pentry = NULL;
		for (;;)
		{
			heap_status = _heapwalk(&h_info);
			if (heap_status != _HEAPOK)
				break;
			fprintf(fp, "%s block at %Fp of size %d\n", (h_info._useflag == _USEDENTRY ? "USED" : "FREE"),
				h_info._pentry, h_info._size);
			if (h_info._useflag == _USEDENTRY)
				total += h_info._size;
		}
		switch (heap_status)
		{
			case _HEAPEND:
				fprintf(fp, "OK - end of heap\n");
				break;
			case _HEAPEMPTY:
				fprintf(fp, "OK - heap is empty\n");
				break;
			case _HEAPBADBEGIN:
				fprintf(fp, "ERROR - heap is damaged\n");
				break;
			case _HEAPBADPTR:
				fprintf(fp, "ERROR - bad pointer to heap\n");
				break;
			case _HEAPBADNODE:
				fprintf(fp, "ERROR - bad node in heap\n");
				break;
		}
		fprintf(fp, "Total memory_allocated = %d", total);
		fclose(fp);
	}
}
