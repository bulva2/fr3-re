/* Directory search: a FindFirstFile/FindNextFile handle with its pattern, allocated from its own memory pool.
   Original range 0x409ef0-0x40a06b; file name unknown. All names are ours. */

#include <ctype.h>
#include <string.h>
#include <windows.h>
#include "../modules5/system/memalloc.h"
#include "../modules5/system/pc/safemem.h"

typedef struct
{
	HANDLE handle;
	char pattern[256];
	WIN32_FIND_DATAA data;
} FIND_FILE;

extern void safe_strcpy(char *dst, int size, const char *src);

MEMORY_POOL find_file_pool = NO_MEMORY_POOL;

// FUNCTION: 0x409ef0
void initialise_find_files(void)
{
	find_file_pool = create_memory_pool("File Directory System");
}

// FUNCTION: 0x409f00
FIND_FILE *find_first_file(const char *pattern)
{
	FIND_FILE *find;

	find = safe_malloc_aligned_memory(find_file_pool, sizeof(FIND_FILE), 0);
	if (find)
	{
		safe_strcpy(find->pattern, sizeof(find->pattern), pattern);
		find->handle = FindFirstFileA(find->pattern, &find->data);
		if (find->handle != INVALID_HANDLE_VALUE)
			return find;
		safe_free(find_file_pool, find);
		return NULL;
	}
	safe_free(find_file_pool, find);
	return NULL;
}

// FUNCTION: 0x409f60
int find_next_file(FIND_FILE *find)
{
	return FindNextFileA(find->handle, &find->data);
}

// FUNCTION: 0x409f80
char *find_file_pattern(FIND_FILE *find)
{
	return find->pattern;
}

// FUNCTION: 0x409f90
char *find_file_name(FIND_FILE *find)
{
	return find->data.cFileName;
}

// FUNCTION: 0x409fa0
FILETIME *find_file_time(FIND_FILE *find)
{
	return &find->data.ftLastWriteTime;
}

// FUNCTION: 0x409fb0
void close_find_file(FIND_FILE *find)
{
	FindClose(find->handle);
	safe_free(find_file_pool, find);
}

// FUNCTION: 0x409fd0
int find_file_type(FIND_FILE *find)
{
	return ((find->data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) + 1;
}

// FUNCTION: 0x409ff0
int find_file_hidden(FIND_FILE *find)
{
	return (find->data.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) != 0;
}

// FUNCTION: 0x40a000
int file_extension_is(char *name, char *extension)
{
	char *p;
	char *c;

	p = name;
	while (*p && *p != '.')
		p++;
	if (*p == '.')
		p++;
	for (c = p; *c; c++)
		*c = toupper(*c);
	for (c = extension; *c; c++)
		*c = toupper(*c);
	return strcmp(p, extension) == 0;
}
