/* \modules5\system\mfile.c - files read whole into memory, then read like a stdio stream.
   Original range 0x401810-0x401adb. Names from FR2's mfile.c. */

#include <string.h>
#include "../../zlib/zlib.h"
#include "pc/safemem.h"
#include "mfile.h"
#include <debug.h>

#define ERROR1(msg, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg, a); }

extern int file_exists(const char *name);
extern int load_file_to_memory(MEMORY_POOL pool, const char *name, MEMORY_FILE *file, int align, int flags);
extern int free_file_memory(MEMORY_POOL pool, void *data);

// FUNCTION: 0x401810
MEMORY_FILE *safe_memory_file_open_aligned(MEMORY_POOL pool, const char *name, int align)
{
	MEMORY_FILE *file;

	if (!file_exists(name))
		return 0;
	file = safe_malloc_aligned_memory(pool, sizeof(MEMORY_FILE), 0);
	if (!load_file_to_memory(pool, name, file, align, 1))
	{
		safe_free(pool, file);
		return 0;
	}
	return file;
}

// FUNCTION: 0x401880
MEMORY_FILE *safe_memory_file_open(MEMORY_POOL pool, const char *name)
{
	return safe_memory_file_open_aligned(pool, name, 0);
}

// FUNCTION: 0x401890
void safe_memory_file_close(MEMORY_POOL pool, MEMORY_FILE *file)
{
	free_file_memory(pool, (void *)file->file_start);
	file->file_start = 0;
	file->file_current = 0;
	file->length = 0;
	safe_free(pool, file);
}

// FUNCTION: 0x4018c0
int safe_memory_file_read(void *dst, int size, int count, MEMORY_FILE *file)
{
	if (file->file_current + size * count > file->file_start + file->length)
		return 0;
	memcpy(dst, (void *)file->file_current, size * count);
	file->file_current += size * count;
	return 1;
}

// FUNCTION: 0x401910
int safe_memory_file_getc(MEMORY_FILE *file)
{
	int c;

	if (file->file_start + file->length <= file->file_current)
		c = -1;
	else
	{
		c = *(unsigned char *)file->file_current;
		file->file_current++;
	}
	return c;
}

// FUNCTION: 0x401940
int safe_memory_file_seek(MEMORY_FILE *file, int offset, unsigned int origin)
{
	switch (origin)
	{
		case 0:
			file->file_current = file->file_start + offset;
			break;
		case 1:
			file->file_current += offset;
			break;
		case 2:
			file->file_current = file->file_start + file->length - offset;
			break;
		default:
#line 148 "\modules5\system\mfile.c"
			ERROR1("Invalid Seek Origin (%d)", origin);
			break;
	}
	return 0;
}

// FUNCTION: 0x4019a0
int safe_memory_file_tell(MEMORY_FILE *file)
{
	return file->file_current - file->file_start;
}

// FUNCTION: 0x4019b0
int sgets(char *buf, int size, MEMORY_FILE *file)
{
	int i;
	char *p;

	i = 0;
	p = (char *)file->file_current;
	while ((int)p - file->file_start < file->length && i < size - 1 && *p != '\n' && *p != '\r')
		buf[i++] = *p++;
	if ((int)p - file->file_start < file->length && i < size - 1 && (*p == '\n' || *p == '\r'))
	{
		if (p[1] == '\n')
		{
			buf[i++] = p[1];
			p += 2;
		}
		else
			buf[i++] = *p++;
	}
	buf[i++] = '\0';
	file->file_current = (int)p;
	if (i == 1)
		return 0;
	return i;
}

// FUNCTION: 0x401a70
void *uncompress_preloaded_filedata(MEMORY_POOL pool, int *src, int srcSize, int align, int unused)
{
	z_stream strm;
	void *dst;
	int size;

	size = *src;
	dst = safe_malloc_aligned_memory(pool, size, align);
	src++;
	srcSize -= 4;
	inflateInit(&strm);
	strm.next_out = dst;
	strm.next_in = (unsigned char *)src;
	strm.avail_out = size;
	strm.avail_in = srcSize;
	inflate(&strm, Z_NO_FLUSH);
	inflate(&strm, Z_FINISH);
	inflateEnd(&strm);
	return dst;
}
