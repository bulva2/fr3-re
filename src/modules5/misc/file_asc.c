/* \modules5\misc\file_asc.c: tagged data files in text form (data\ascii\*.dat).
   Original range 0x42ce50-0x42d8df. Names from FR2's modules4 file_asc.c stabs; the first two are named after their
   twins in file_bin.c. */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <debug.h>
#include <file_tag.h>

#define ERROR(msg) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg); }
#define ERROR1(msg, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg, a); }

// FUNCTION: 0x42ce50
void read_in_white_spaces_between_text_file_tag_value(TAG_MEMORY_FILE *file_ptr)
{
	char c[4];

	sgets(c, 2, file_ptr->file);

	while (1)
	{
		switch (c[0])
		{
			case ' ':
			case '\t':
			case '\n':
			case '\r':
			case '(':
			case ')':
			case ',':
			case ';':
			case '{':
				sgets(c, 2, file_ptr->file);
				break;
			default:
				safe_memory_file_seek(file_ptr->file, -1, 1);
				return;
		}
	}
}

// FUNCTION: 0x42ced0
int check_end_of_raw_text_file_tag_value(int char_val)
{
	switch (char_val)
	{
		case ' ':
		case '\t':
		case '\n':
		case '\r':
		case ')':
		case ',':
		case '.':
		case ':':
		case ';':
		case '[':
		case ']':
		case -1:
			return 1;
	}

	return 0;
}

// FUNCTION: 0x42cf30
int get_next_text_file_tag(TAG_MEMORY_FILE *file_ptr, int file_tag_database)
{
	int file_pos;
	unsigned int c_count;
	int last_c;
	char c[4];
	char line[260];
	int current_tag;
	int return_current_tag;

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	memset(line, 0, sizeof(line));
	last_c = 0;
	return_current_tag = FILE_TAG_END;
	file_pos = 0;

	while (sgets(c, 2, file_ptr->file))
	{
		if (c[0] == '/' && last_c == '/')
		{
			sgets(line, 256, file_ptr->file);
			memset(line, 0, sizeof(line));
		}
		else if ((isalpha(c[0]) || c[0] == '!') && last_c != '\\')
		{
			return_current_tag = FILE_TAG_UNKNOWN_ALPHA;
			file_pos = safe_memory_file_tell(file_ptr->file) - 1;
			break;
		}
		else if ((isalnum(c[0]) || c[0] == '-' || c[0] == '+') && last_c != '\\')
		{
			safe_memory_file_seek(file_ptr->file, -1, 1);
			return FILE_TAG_UNKNOWN_NUMBER;
		}
		else if (c[0] == '[' || c[0] == '=' || c[0] == '}' || c[0] == ']')
			break;
		last_c = c[0];
	}

	line[0] = c[0];
	if (!check_end_of_raw_text_file_tag_value(c[0]))
	{
		c_count = 1;
		sgets(c, 2, file_ptr->file);

		while (!check_end_of_raw_text_file_tag_value(c[0]))
		{
			line[c_count++] = c[0];
			if (c_count > 260)
#line 190 "\modules5\misc\file_asc.c"
				ERROR1("FILE_ASC: tag too long %s", line);
			if (!sgets(c, 2, file_ptr->file))
				break;
		}
	}
	if (c[0] != '\0')
	{
		current_tag = check_for_valid_tag(line, file_tag_database);
		if (current_tag == FILE_TAG_UNKNOWN)
			current_tag = return_current_tag;
		if (current_tag == FILE_TAG_UNKNOWN_ALPHA)
			safe_memory_file_seek(file_ptr->file, file_pos, 0);
	}
	else
		current_tag = FILE_TAG_END;
	return current_tag;
}

// FUNCTION: 0x42d130
int skip_to_next_text_file_tag(TAG_MEMORY_FILE *file_ptr, int file_tag_database)
{
	char c[4];
	char line[260];

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	memset(line, 0, sizeof(line));

	while (sgets(c, 2, file_ptr->file) && c[0] != ':');

	safe_memory_file_seek(file_ptr->file, -1, 1);
	return get_next_text_file_tag(file_ptr, file_tag_database);
}

// FUNCTION: 0x42d1a0
int check_for_valid_tag(char *line, int file_tag_database)
{
	int tag = search_file_tag_database(file_tag_database, line);

	if (tag != FILE_TAG_UNKNOWN)
		return tag;
	if (file_tag_database != FILE_TAG_SYSTEM_DATABASE)
	{
		tag = search_file_tag_database(FILE_TAG_SYSTEM_DATABASE, line);
		if (tag != FILE_TAG_UNKNOWN)
			return tag;
	}
	return FILE_TAG_UNKNOWN;
}

// FUNCTION: 0x42d1e0
int check_next_file_tag(TAG_MEMORY_FILE *file_ptr, int file_tag_database)
{
	int file_offset = safe_memory_file_tell(file_ptr->file);
	int tag = get_next_file_tag(file_ptr, file_tag_database);

	safe_memory_file_seek(file_ptr->file, file_offset, 0);
	return tag;
}

// FUNCTION: 0x42d210
int get_next_text_file_int(TAG_MEMORY_FILE *file_ptr)
{
	unsigned int c_count = 0;
	char c[4];
	char text[256];

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	memset(text, 0, sizeof(text));
	sgets(c, 2, file_ptr->file);

	while (!check_end_of_raw_text_file_tag_value(c[0]))
	{
		text[c_count++] = c[0];
		if (c_count > 256)
#line 381 "\modules5\misc\file_asc.c"
			ERROR("FILE_ASC: Get Next Int Too Long");
		sgets(c, 2, file_ptr->file);
	}

	safe_memory_file_seek(file_ptr->file, -1, 1);
	return atoi(text);
}

// FUNCTION: 0x42d2c0
float get_next_text_file_float(TAG_MEMORY_FILE *file_ptr)
{
	double result;
	int sign = 1;
	char c[4];

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	sgets(c, 2, file_ptr->file);

	while (!isdigit(c[0]) && c[0] != '-')
		sgets(c, 2, file_ptr->file);

	if (c[0] == '-')
	{
		sign = -1;
		sgets(c, 2, file_ptr->file);
	}
	result = 0;

	while (!check_end_of_raw_text_file_tag_value(c[0]))
	{
		result *= 10.0;
		result += c[0] - '0';
		sgets(c, 2, file_ptr->file);
	}

	if (c[0] == '.')
	{
		int level = 1;

		if (!sgets(c, 2, file_ptr->file))
#line 462 "\modules5\misc\file_asc.c"
			ERROR("FILE_ASC: Unfinished String, Missing End Quote");

		while (!check_end_of_raw_text_file_tag_value(c[0]))
		{
			double digit;

			level *= 10;
			digit = c[0] - '0';
			if (digit < 0.0 || digit > 9.0)
				return result * sign;
			digit /= level;
			result += digit;
			sgets(c, 2, file_ptr->file);
		}
	}
	safe_memory_file_seek(file_ptr->file, -1, 1);
	return result * sign;
}

// FUNCTION: 0x42d450
int get_next_text_file_paragraph(TAG_MEMORY_FILE *file_ptr, char *buffer, int size)
{
	int count;
	int last_c;
	char c[4];

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	memset(buffer, 0, size);
	count = 0;
	last_c = 0;
	size--;

	while (sgets(c, 2, file_ptr->file) && count < size)
	{
		if (c[0] == ':' && last_c != '\\')
		{
			safe_memory_file_seek(file_ptr->file, -1, 1);
			break;
		}
		last_c = c[0];
		if (c[0] != '\\')
			buffer[count++] = c[0];
	}

	buffer[count] = '\0';
	return 1;
}

// FUNCTION: 0x42d4e0
int get_next_text_file_string(TAG_MEMORY_FILE *file_ptr, char *buffer, int size)
{
	char *ptr;
	char c[4];

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	memset(buffer, 0, size);
	sgets(c, 2, file_ptr->file);
	if (c[0] == '"')
	{
		ptr = buffer;
		if (!sgets(c, 2, file_ptr->file))
#line 577 "\modules5\misc\file_asc.c"
			ERROR("unfinished String, missing end quote");

		while (c[0] != '"')
		{
			if (c[0] == '\n' || c[0] == '\0')
			{
				*ptr = '\0';
#line 586 "\modules5\misc\file_asc.c"
				ERROR1("unfinished String, missing end quote after (%s)", buffer);
			}
			*ptr++ = c[0];
			if (!sgets(c, 2, file_ptr->file))
			{
				*ptr = '\0';
#line 597 "\modules5\misc\file_asc.c"
				ERROR1("FILE_ASC: Unfinished String, Missing End Quote After (%s)", buffer);
			}
		}

		*ptr = '\0';
		return 1;
	}
	safe_memory_file_seek(file_ptr->file, -1, 1);
	if (sgets(buffer, size - 1, file_ptr->file))
	{
		for (ptr = buffer; *ptr; ptr++)
		{
			if (*ptr == '\n' || *ptr == '\r')
			{
				*ptr = '\0';
				break;
			}
		}

		return 1;
	}
	return 0;
}

// FUNCTION: 0x42d640
int get_next_text_file_word(TAG_MEMORY_FILE *file_ptr, char *buffer, int size)
{
	int count = 0;
	char c[4];

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	memset(buffer, 0, size);
	sgets(c, 2, file_ptr->file);
	if (c[0] == '"')
	{
		if (sgets(c, 2, file_ptr->file))
		{
			while (count < size)
			{
				buffer[count++] = c[0];
				if (sgets(c, 2, file_ptr->file))
				{
					if (c[0] == '\n' || c[0] == '\0')
					{
						buffer[count] = '\0';
#line 704 "\modules5\misc\file_asc.c"
						ERROR1("unfinished String, missing end quote after (%s)", buffer);
					}
					else if (c[0] == '"')
					{
						safe_memory_file_seek(file_ptr->file, -1, 1);
						break;
					}
				}
				else
				{
					buffer[count] = '\0';
#line 717 "\modules5\misc\file_asc.c"
					ERROR1("unfinished String, missing end quote after (%s)", buffer);
				}
			}
		}
		else
		{
			buffer[count] = '\0';
#line 725 "\modules5\misc\file_asc.c"
			ERROR1("unfinished String, missing end quote after (%s)", buffer);
		}
	}
	else
	{
		while (count < size)
		{
			buffer[count++] = c[0];
			sgets(c, 2, file_ptr->file);
			if (check_end_of_raw_text_file_tag_value(c[0]))
			{
				safe_memory_file_seek(file_ptr->file, -1, 1);
				break;
			}
		}
	}
	return 1;
}

// FUNCTION: 0x42d7e0
int get_next_text_file_enum(TAG_MEMORY_FILE *file_ptr, char **enum_strings, int last_enum)
{
	int tag = 0;
	unsigned int c_count = 0;
	char c[4];
	char buffer[256];

	read_in_white_spaces_between_text_file_tag_value(file_ptr);
	memset(buffer, 0, sizeof(buffer));
	sgets(c, 2, file_ptr->file);

	while (!check_end_of_raw_text_file_tag_value(c[0]))
	{
		buffer[c_count++] = c[0];
		if (c_count > 256)
#line 796 "\modules5\misc\file_asc.c"
			ERROR("get next enum too long");
		sgets(c, 2, file_ptr->file);
	}

	if ((int)c_count > 0)
	{
		while (tag < last_enum && strcmpi(buffer, enum_strings[tag]))
			tag++;
	}
	else
		tag = last_enum;
	if (tag >= last_enum)
#line 821 "\modules5\misc\file_asc.c"
		ERROR1("FILE_ASC: Unrecognised Tag %s", buffer);
	return tag;
}
