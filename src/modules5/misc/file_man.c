/* \modules5\misc\file_man.c: opening and closing tag files. Original range 0x42e7a0-0x42e8e9. Names from FR2. */

#include <string.h>
#include <debug.h>
#include <safemem.h>
#include <safestr.h>
#include <file_tag.h>

#define ERROR1(msg, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg, a); }

// FUNCTION: 0x42e7b0
TAG_MEMORY_FILE *load_tag_memory_file(MEMORY_POOL pool, const char *filename, int file_type, char **application_enums,
	int number_of_application_enums)
{
	TAG_MEMORY_FILE *tag_file_ptr = safe_malloc_aligned_memory(pool, sizeof(TAG_MEMORY_FILE), 0);
	char filename_with_extension[256];

	memset(tag_file_ptr, 0, sizeof(TAG_MEMORY_FILE));
	memset(filename_with_extension, 0, sizeof(filename_with_extension));
	switch (file_type)
	{
		case TAG_FILE_ASCII:
			tag_file_ptr->type = TAG_FILE_ASCII;
			safe_sprintf(filename_with_extension, sizeof(filename_with_extension), "data\\ascii\\%s.dat", filename);
			break;
		case TAG_FILE_SCRIPT:
			tag_file_ptr->type = TAG_FILE_SCRIPT;
			safe_sprintf(filename_with_extension, sizeof(filename_with_extension), "data\\scripts\\%s", filename);
			break;
		case TAG_FILE_BIN:
			tag_file_ptr->type = TAG_FILE_BIN;
			safe_sprintf(filename_with_extension, sizeof(filename_with_extension), "data\\binary\\%s.bin", filename);
			break;
		case TAG_FILE_SOURCE:
#line 141 "\modules5\misc\file_man.c"
			ERROR1("FILE_TAG: Load Of source file \"%s\" not permitted", filename);
			break;
	}

	tag_file_ptr->file = safe_memory_file_open(pool, filename_with_extension);
	if (!tag_file_ptr->file)
#line 158 "\modules5\misc\file_man.c"
		ERROR1("FILE_MAN: Failed to open file %s", filename_with_extension);
	return tag_file_ptr;
}

// FUNCTION: 0x42e8d0
void close_tag_memory_file(MEMORY_POOL pool, TAG_MEMORY_FILE *file_ptr)
{
	safe_memory_file_close(pool, file_ptr->file);
	safe_free(pool, file_ptr);
}
