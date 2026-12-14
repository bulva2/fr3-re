/* \modules5\system\pc\files.c - the PC file layer: checked stdio wrappers that keep a table of open files, whole-file
   loads (plain and zlib-compressed) into memory pools, and read-only memory-mapped files.
   Original range 0x40b7e0-0x40c1b5. Names from FR2's PS2 files.c where it has them (initialise_file_system, safe_fopen,
   safe_fclose, safe_fread/fwrite/fseek/ftell/fgetc/fgets, safe_mopen_function); the rest are ours.
   Original bugs kept: CreateFileA failure is tested against 0, not INVALID_HANDLE_VALUE; safe_fopen registers the
   file even when fopen failed. */

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "../../../zlib/zlib.h"
#include "../memalloc.h"
#include "safemem.h"
#include "../mfile.h"
#include <debug.h>

HANDLE WINAPI CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, void *lpSecurityAttributes,
	DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);
HANDLE WINAPI CreateFileMappingA(HANDLE hFile, void *lpAttributes, DWORD flProtect, DWORD dwMaximumSizeHigh,
	DWORD dwMaximumSizeLow, LPCSTR lpName);
void *WINAPI MapViewOfFile(HANDLE hFileMappingObject, DWORD dwDesiredAccess, DWORD dwFileOffsetHigh,
	DWORD dwFileOffsetLow, DWORD dwNumberOfBytesToMap);
BOOL WINAPI UnmapViewOfFile(void *lpBaseAddress);
BOOL WINAPI CloseHandle(HANDLE hObject);
DWORD WINAPI GetFileAttributesA(LPCSTR lpFileName);
DWORD WINAPI timeGetTime(void);

extern void add_shutdown_function(void (*function)(void));
extern void initialise_find_files(void);
extern int get_movie_streaming_in_progress(void);

#define MAX_FILES 1024
#define COMPRESSED_BUFFER_SIZE 0x4000

typedef struct FILE_ENTRY
{
	int used;
	char name[256];
	HANDLE file;
	HANDLE mapping;
	FILE *fp;
	void *view;
} FILE_ENTRY;

int file_system_cd_status = 0;

unsigned char compressed_data_buffer[COMPRESSED_BUFFER_SIZE];
FILE_ENTRY *open_files;
FILE_ENTRY *file_mappings;
MEMORY_POOL filesys_memory_pool;

void deinitialise_file_system(void);
FILE *safe_fopen(const char *filename, const char *mode);
int safe_fclose(FILE *fp);
int safe_fread(void *data, int element_size, int number_of_elements, FILE *fp);
void *memory_map_file(const char *filename);
int unmap_memory_mapped_file(void *view);

// FUNCTION: 0x40b7e0
int initialise_file_system(void)
{
	int i;

	filesys_memory_pool = create_memory_pool("File System");
	file_mappings = safe_malloc_aligned_memory(filesys_memory_pool, MAX_FILES * sizeof(FILE_ENTRY), 0);
	for (i = 0; i < MAX_FILES; i++)
	{
		file_mappings[i].used = 0;
		file_mappings[i].file = 0;
		file_mappings[i].mapping = 0;
		file_mappings[i].fp = 0;
		file_mappings[i].view = 0;
	}
	open_files = safe_malloc_aligned_memory(filesys_memory_pool, MAX_FILES * sizeof(FILE_ENTRY), 0);
	for (i = 0; i < MAX_FILES; i++)
	{
		open_files[i].used = 0;
		open_files[i].fp = 0;
		open_files[i].file = 0;
		open_files[i].mapping = 0;
		open_files[i].view = 0;
	}
	add_shutdown_function(deinitialise_file_system);
	initialise_find_files();
	return 1;
}

// FUNCTION: 0x40b8a0
void deinitialise_file_system(void)
{
	int i;

	for (i = 0; i < MAX_FILES; i++)
	{
	}
}

// FUNCTION: 0x40b8b0
int file_exists(const char *filename)
{
	FILE *fp;

	fp = fopen(filename, "r");
	if (!fp)
		return 0;
	fclose(fp);
	return 1;
}

// FUNCTION: 0x40b8d0
int file_size(const char *filename)
{
	FILE *fp;
	int size = 0;

	fp = fopen(filename, "r");
	if (fp)
	{
		fseek(fp, 0, SEEK_END);
		size = ftell(fp);
		fclose(fp);
	}
	return size;
}

// FUNCTION: 0x40b910
int file_is_writable(const char *filename)
{
	DWORD attributes;

	attributes = GetFileAttributesA(filename);
	if (attributes == (DWORD)-1 || attributes & FILE_ATTRIBUTE_READONLY || attributes & FILE_ATTRIBUTE_DIRECTORY ||
		attributes & FILE_ATTRIBUTE_OFFLINE)
		return 0;
	return 1;
}

// FUNCTION: 0x40b940
void reset_file_system_cd_status(void)
{
	file_system_cd_status = 0;
}

// FUNCTION: 0x40b950
void file_system_cd_error_check(void)
{
}

// FUNCTION: 0x40b960
void *load_file_to_memory(MEMORY_POOL pool, const char *filename, MEMORY_FILE *mfp, int alignment, int use_static)
{
	if (get_movie_streaming_in_progress())
	{
#line 252 "\modules5\system\pc\files.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("safe_mopen Error (%s) - Movie Streaming Currently In Progress", filename);
	}
	if (file_exists(filename))
	{
		void *data;
		int size;
		FILE *fp;

		size = file_size(filename);
		data = safe_malloc_aligned_memory(pool, size, 0);
		fp = safe_fopen(filename, "rb");
		fread(data, 1, size, fp);
		if (mfp)
		{
			mfp->length = size;
			mfp->file_current = (int)data;
			mfp->file_start = (int)data;
		}
		safe_fclose(fp);
		return data;
	}
#line 292
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to read in file %s", filename);
	return 0;
}

// FUNCTION: 0x40ba30
void *safe_mopen_function(MEMORY_POOL pool, const char *filename, MEMORY_FILE *mfp, int alignment, int use_static)
{
	z_stream stream;
	unsigned char *data;
	int size, total, length, uncompressed;
	FILE *fp;

	if (get_movie_streaming_in_progress())
	{
#line 308
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("safe_compressed_mopen Error (%s) - Movie Streaming Currently In Progress", filename);
	}
	if (file_exists(filename))
	{
		inflateInit(&stream);
		total = 0;
		uncompressed = 0;
		size = file_size(filename);
		data = 0;
		fp = safe_fopen(filename, "rb");
		while (total < size)
		{
			length = safe_fread(compressed_data_buffer, 1, COMPRESSED_BUFFER_SIZE, fp);
			if (!total)
			{
				uncompressed = *(int *)compressed_data_buffer;
				data = safe_malloc_aligned_memory(pool, uncompressed, alignment);
				stream.avail_in = length - 4;
				stream.next_in = compressed_data_buffer + 4;
				stream.next_out = data;
				stream.avail_out = uncompressed;
				inflate(&stream, Z_NO_FLUSH);
			}
			else
			{
				stream.avail_in = length;
				stream.next_in = compressed_data_buffer;
				inflate(&stream, Z_NO_FLUSH);
			}
			total += length;
		}
		inflate(&stream, Z_FINISH);
		inflateEnd(&stream);
		if (mfp)
		{
			mfp->length = uncompressed;
			mfp->file_current = (int)data;
			mfp->file_start = (int)data;
		}
		safe_fclose(fp);
		return data;
	}
#line 406
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to read in file %s", filename);
	return 0;
}

// FUNCTION: 0x40bba0
int free_file_memory(MEMORY_POOL pool, void *data)
{
	safe_free(pool, data);
	return 1;
}

// FUNCTION: 0x40bbb0
void *safe_readonly_mopen(const char *filename)
{
	if (get_movie_streaming_in_progress())
	{
#line 438
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("safe_readonly_mopen Error (%s) - Movie Streaming Currently In Progress", filename);
	}
	return memory_map_file(filename);
}

// FUNCTION: 0x40bc00
int safe_readonly_mclose(void *data)
{
	unmap_memory_mapped_file(data);
	return 1;
}

// FUNCTION: 0x40bc10
void *memory_map_file(const char *filename)
{
	char mapping_name[256];
	HANDLE file, mapping;
	void *view;
	int i;

	for (i = 0; i < MAX_FILES && file_mappings[i].used; i++)
		;
	if (i == MAX_FILES)
	{
#line 486
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create a file mapping - maximum files already mapped");
		return 0;
	}
	file = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
	if (!file)
	{
#line 496
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to memory map file %s", filename);
		return 0;
	}
	sprintf(mapping_name, "%08x%04dFileMapping", timeGetTime(), i);
	mapping = CreateFileMappingA(file, 0, PAGE_READONLY, 0, 0, mapping_name);
	if (!mapping)
	{
		CloseHandle(file);
#line 509
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create memory mapped file %s", filename);
		return 0;
	}
	view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
	if (!view)
	{
		CloseHandle(mapping);
		CloseHandle(file);
#line 522
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create file mapping for memory mapped file %s", filename);
		return 0;
	}
	file_mappings[i].file = file;
	file_mappings[i].mapping = mapping;
	file_mappings[i].view = view;
	strcpy(file_mappings[i].name, filename);
	file_mappings[i].used = 1;
	return view;
}

// FUNCTION: 0x40bde0
int unmap_memory_mapped_file(void *view)
{
	int i;

	for (i = 0; i < MAX_FILES && view != file_mappings[i].view; i++)
		;
	if (i == MAX_FILES)
	{
#line 558
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to locate memory mapped file to unmap file.");
		return 0;
	}
	UnmapViewOfFile(file_mappings[i].view);
	CloseHandle(file_mappings[i].mapping);
	CloseHandle(file_mappings[i].file);
	file_mappings[i].view = 0;
	file_mappings[i].mapping = 0;
	file_mappings[i].file = 0;
	file_mappings[i].used = 0;
	return 1;
}

// FUNCTION: 0x40bed0
FILE *safe_fopen(const char *filename, const char *mode)
{
	FILE *fp;
	FILE_ENTRY *entry;
	int i;

	for (i = 0; i < MAX_FILES && open_files[i].used; i++)
		;
	if (i == MAX_FILES)
		return 0;
	if (get_movie_streaming_in_progress())
	{
#line 605
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("safe_fopen Error (%s) - Movie Streaming Currently In Progress", filename);
	}
	fp = fopen(filename, mode);
	if (!fp)
	{
		if (mode[0] == 'r' || mode[0] == 'R')
		{
#line 614
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Error opening file for reading: %s", filename);
		}
		else if (mode[0] == 'w' || mode[0] == 'W')
		{
#line 618
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Error opening file for writing: %s", filename);
		}
		else
		{
#line 622
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Error opening file %s", filename);
		}
	}
	entry = &open_files[i];
	entry->used = 1;
	entry->fp = fp;
	strcpy(entry->name, filename);
	return fp;
}

// FUNCTION: 0x40c000
int safe_fclose(FILE *fp)
{
	FILE_ENTRY *entry;
	int i, result;

	for (i = 0; i < MAX_FILES; i++)
	{
		if (open_files[i].used && open_files[i].fp == fp)
			break;
	}
	if (i == MAX_FILES)
	{
#line 663
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to locate file to close.");
		return 0;
	}
	result = fclose(fp);
	if (result)
	{
#line 672
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Error closing file (error = %d)", result);
	}
	entry = &open_files[i];
	entry->used = 0;
	entry->fp = 0;
	strcpy(entry->name, "ILLEGAL FILE");
	return result;
}

// FUNCTION: 0x40c100
int safe_fread(void *data, int element_size, int number_of_elements, FILE *fp)
{
	return fread(data, element_size, number_of_elements, fp);
}

// FUNCTION: 0x40c110
int safe_fwrite(void *data, int element_size, int number_of_elements, FILE *fp)
{
	int count;

	count = fwrite(data, element_size, number_of_elements, fp);
	if (feof(fp))
	{
#line 715
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Read past end of file");
	}
	if (ferror(fp))
	{
#line 720
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Error reading file");
	}
	return count;
}

// FUNCTION: 0x40c180
int safe_fseek(FILE *fp, int offset, int where)
{
	return fseek(fp, offset, where);
}

// FUNCTION: 0x40c190
int safe_ftell(FILE *fp)
{
	return ftell(fp);
}

// FUNCTION: 0x40c1a0
int safe_fgetc(FILE *fp)
{
	return fgetc(fp);
}

// FUNCTION: 0x40c1b0
char *safe_fgets(char *buf, int n, FILE *fp)
{
	return fgets(buf, n, fp);
}
