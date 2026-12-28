/* \modules5\misc\file_uni.c: tagged files in UTF-16 (the language data). Original range 0x42e8f0-0x42eba9.
   Names from FR2's modules4 file_uni.c stabs. */

#include <string.h>
#include <wchar.h>
#include <debug.h>
#include <safestr.h>
#include <file_tag.h>

#define ERROR1(msg, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg, a); }

#define UNICODE_TEXT_LENGTH 1024

// FUNCTION: 0x42e8f0
int get_next_unicode_file_string(wchar_t *buffer, int buffer_size, TAG_MEMORY_FILE *fp, int is_space_a_delimeter)
{
	wchar_t c;
	wchar_t *ptr = (wchar_t *)fp->file->file_current;
	int comment = 0;
	int count;

	if (ptr == (wchar_t *)fp->file->file_start) /* skip the byte order mark */
		ptr++;
	c = *ptr;
	count = 0;

	while (1)
	{
		if ((int)ptr - fp->file->file_start >= fp->file->length)
			break;
		if (c == ' ' && count > 0 && !is_space_a_delimeter)
		{
			c = *ptr++;
			buffer[count++] = c;
			c = *ptr;
		}
		else if (c == '\n' || c == '\r' || c == ' ')
		{
			if (comment && c != ' ')
			{
				comment = 0;
				count = 0;
				safe_wcscpy(buffer, buffer_size, L"");
			}
			c = *++ptr;
			if (c == '\n')
				c = *++ptr;
			if (count > 0 && !comment)
				break;
		}
		else
		{
			c = *ptr++;
			buffer[count++] = c;
			c = *ptr;
			if (count == 2 && buffer[0] == '/' && buffer[1] == '/')
				comment = 1;
		}
		if (count >= buffer_size)
#line 103 "\modules5\misc\file_uni.c"
			ERROR1("text string in language data file is too longer than %d", buffer_size);
	}

	buffer[count++] = '\0';
	fp->file->file_current = (int)ptr;
	if (count == 1)
		return 0;
	return count;
}

// FUNCTION: 0x42ea50
int get_next_unicode_file_tag(TAG_MEMORY_FILE *file_ptr, wchar_t **enum_strings, int max_enum)
{
	wchar_t text[UNICODE_TEXT_LENGTH];
	int enum_type = -1;

	if (get_next_unicode_file_string(text, UNICODE_TEXT_LENGTH, file_ptr, 1) > 0 && text[0] == ':')
	{
		int i;

		for (i = 1; i < UNICODE_TEXT_LENGTH; i++)
			text[i - 1] = text[i];

		enum_type = get_enum_from_unicode_string(text, enum_strings, max_enum);
	}
	return enum_type;
}

// FUNCTION: 0x42ead0
int get_next_unicode_file_enum(TAG_MEMORY_FILE *file_ptr, wchar_t **enum_strings, int max_enum)
{
	wchar_t text[UNICODE_TEXT_LENGTH];
	int enum_type = -1;

	get_next_unicode_file_string(text, UNICODE_TEXT_LENGTH, file_ptr, 1);
	if (wcslen(text) > 0)
		enum_type = get_enum_from_unicode_string(text, enum_strings, max_enum);
	return enum_type;
}

// FUNCTION: 0x42eb40
int get_enum_from_unicode_string(wchar_t *enum_str, wchar_t **enums_list, int max_enum)
{
	int i;

	for (i = 0; i < max_enum; i++)
		if (enums_list[i] && !wcscmp(enum_str, enums_list[i]))
			return i;

	return -1;
}

// FUNCTION: 0x42eb80
int check_next_unicode_file_tag(TAG_MEMORY_FILE *file_ptr, wchar_t **enum_strings, int max_enum)
{
	int file_offset = safe_memory_file_tell(file_ptr->file);
	int enum_type = get_next_unicode_file_tag(file_ptr, enum_strings, max_enum);

	safe_memory_file_seek(file_ptr->file, file_offset, 0);
	return enum_type;
}
