/* \modules5\misc\file_bin.c: tagged data files in binary form (data\binary\*.bin): text with the marks
   FILE_TAG_BIN_VAL_MARK and FILE_TAG_BIN_VAR_MARK between the values. Original range 0x42d8e0-0x42df4b.
   Names from FR2's modules4 file_bin.c stabs. */

#include <stdlib.h>
#include <string.h>
#include <debug.h>
#include <file_tag.h>

#define ERROR(msg) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg); }

int get_bin_file_tag_associated_data(TAG_MEMORY_FILE *bin_file_ptr, char *tag_val_buffer);
int check_end_of_raw_bin_file_tag_value(int char_val);
void read_in_white_spaces_between_bin_file_tag_value(TAG_MEMORY_FILE *file_ptr);

// FUNCTION: 0x42d8e0
int get_next_bin_file_tag(TAG_MEMORY_FILE *bin_file_ptr)
{
	char current_char;
	char initial_char = 1;
	char read_tag_enum;
	char check_tag_buffer[3];
	char tag_name_buffer[32];
	int tag_name_size;

	memset(check_tag_buffer, 0, sizeof(check_tag_buffer));
	memset(tag_name_buffer, 0, sizeof(tag_name_buffer));
	read_tag_enum = 1;
	tag_name_size = 0;

	while (sgets(&current_char, 2, bin_file_ptr->file))
	{
		int check_tag;
		int i;

		for (i = 0; i < 2; i++)
			check_tag_buffer[i] = check_tag_buffer[i + 1];

		check_tag_buffer[2] = current_char;
		check_tag = atoi(check_tag_buffer);
		if (check_tag == FILE_TAG_BIN_VAR_MARK)
		{
			if (strlen(tag_name_buffer) > 0)
				return atoi(tag_name_buffer);
		}
		else if (check_tag == FILE_TAG_BIN_VAL_MARK)
			read_tag_enum = 1;
		else if (check_tag == FILE_TAG_COMPRESSION_CHECK_SUM)
		{
			memset(tag_name_buffer, 0, sizeof(tag_name_buffer));
			tag_name_size = 0;
			read_tag_enum = 1;
			initial_char = 1;
		}
		else if (current_char == '-' && !initial_char)
			read_tag_enum = 0;
		else if (read_tag_enum)
		{
			initial_char = 0;
			tag_name_buffer[tag_name_size++] = current_char;
		}
	}

	return FILE_TAG_END;
}

// FUNCTION: 0x42d9f0
int skip_to_next_bin_file_tag(TAG_MEMORY_FILE *bin_file_ptr, int search_tag_enum)
{
	int current_tag = get_next_bin_file_tag(bin_file_ptr);

	while (current_tag != FILE_TAG_END && current_tag != search_tag_enum)
		current_tag = get_next_bin_file_tag(bin_file_ptr);

	return current_tag;
}

// FUNCTION: 0x42da20
int get_next_bin_file_int(TAG_MEMORY_FILE *bin_file_ptr)
{
	char data_str[256];

	if (!get_bin_file_tag_associated_data(bin_file_ptr, data_str))
		return -1;
	return atoi(data_str);
}

// FUNCTION: 0x42da60
float get_next_bin_file_float(TAG_MEMORY_FILE *bin_file_ptr)
{
	char data_str[256];
	float level;
	float data_float_value;
	float data_frac_value;
	int negate;
	int decimal_point_found;
	unsigned int str_length;
	unsigned int str_count;

	if (!get_bin_file_tag_associated_data(bin_file_ptr, data_str))
		return 0;
	str_length = strlen(data_str);
	level = 1.0f;
	data_float_value = 0.0f;
	data_frac_value = 0.0f;
	negate = 0;
	decimal_point_found = 0;

	for (str_count = 0; str_count < str_length; str_count++)
	{
		char check_char = data_str[str_count];

		if (check_char == '-')
			negate = 1;
		else if (check_char == '.')
			decimal_point_found = 1;
		else if (!decimal_point_found)
		{
			data_float_value *= 10.0f;
			data_float_value += check_char - '0';
		}
		else
		{
			float temp;

			level *= 10.0f;
			temp = check_char - '0';
			temp /= level;
			data_frac_value += temp;
		}
	}

	if (negate)
		return -(data_float_value + data_frac_value);
	return data_float_value + data_frac_value;
}

// FUNCTION: 0x42db70
int get_next_bin_file_string(TAG_MEMORY_FILE *bin_file_ptr, char *buffer, int size)
{
	char data_str[256];

	if (get_bin_file_tag_associated_data(bin_file_ptr, data_str))
	{
		unsigned int string_length = strlen(data_str);
		unsigned int string_count;

		for (string_count = 0; string_count < size - 1; string_count++)
		{
			if (string_count < string_length)
				buffer[string_count] = data_str[string_count];
			else
				buffer[string_count] = '\0';
		}
	}
	return 0;
}

// FUNCTION: 0x42dbe0
int get_next_bin_file_word(TAG_MEMORY_FILE *bin_file_ptr, char *buffer, int size)
{
	get_next_bin_file_string(bin_file_ptr, buffer, size);
	return 0;
}

// FUNCTION: 0x42dbf0
int get_next_bin_file_enum(TAG_MEMORY_FILE *bin_file_ptr, char **enum_strings, int last_enum)
{
	char data_str[256];
	int current_enum;

	if (get_bin_file_tag_associated_data(bin_file_ptr, data_str))
	{
		unsigned int string_length;

		string_length = strlen(data_str); /* never used */

		for (current_enum = 0; current_enum < last_enum; current_enum++)
			if (!strcmpi(data_str, enum_strings[current_enum]))
				break;
	}
	else
		current_enum = last_enum;
	return current_enum;
}

// FUNCTION: 0x42dc60
int get_next_bin_file_paragraph(TAG_MEMORY_FILE *bin_file_ptr, char *buffer, int size)
{
	get_next_bin_file_string(bin_file_ptr, buffer, size);
	return 0;
}

// FUNCTION: 0x42dc70
int get_bin_file_tag_associated_data(TAG_MEMORY_FILE *bin_file_ptr, char *tag_val_buffer)
{
	char current_char;
	char check_tag_buffer[3];
	int tag_val_size;
	int tag_char_count;

	memset(check_tag_buffer, 0, sizeof(check_tag_buffer));
	memset(tag_val_buffer, 0, 128);
	tag_val_size = 0;
	tag_char_count = 0;

	while (sgets(&current_char, 2, bin_file_ptr->file))
	{
		int i;

		for (i = 0; i < 2; i++)
			check_tag_buffer[i] = check_tag_buffer[i + 1];

		check_tag_buffer[2] = current_char;
		if (atoi(check_tag_buffer) == FILE_TAG_BIN_VAL_MARK)
		{
			int clear_buffer_count;

			for (clear_buffer_count = 0; clear_buffer_count < 3; clear_buffer_count++)
				tag_val_buffer[tag_char_count - clear_buffer_count] = '\0';

			if (strlen(tag_val_buffer) > 0)
				return 1;
		}
		else
		{
			tag_val_buffer[tag_val_size] = current_char;
			tag_val_size++;
			tag_char_count++;
		}
	}

	return 0;
}

// FUNCTION: 0x42dd40
int read_raw_bin_file_tag_value(TAG_MEMORY_FILE *text_file_ptr, char *text)
{
	int in_comment;
	unsigned int c_count;
	int in_string;
	char end_of_file = 1;
	char last_c;
	char current_char[2];

	memset(text, 0, 256);
	read_in_white_spaces_between_bin_file_tag_value(text_file_ptr);
	in_string = 0;
	c_count = 0;
	sgets(current_char, 2, text_file_ptr->file);
	last_c = '\0';
	in_comment = 0;

	while (!check_end_of_raw_bin_file_tag_value(current_char[0]) || in_string)
	{
		end_of_file = 0;
		if (current_char[0] == '/' && last_c == '/')
		{
			in_comment = 1;
			break;
		}
		if (current_char[0] == ':' || current_char[0] == '\n')
			return 0;
		if (current_char[0] == '"')
			in_string = !in_string;
		else
		{
			text[c_count] = current_char[0];
			c_count++;
			if (c_count > 256)
#line 481 "\modules5\misc\file_bin.c"
				ERROR("FILE_TAG: get next value too long");
		}
		last_c = current_char[0];
		sgets(current_char, 2, text_file_ptr->file);
	}

	if (in_comment == 1)
		while (current_char[0] != '\n')
			sgets(current_char, 2, text_file_ptr->file);
	safe_memory_file_seek(text_file_ptr->file, -1, 1);
	if (in_comment == 1 || end_of_file == 1)
		return 0;
	return 1;
}

// FUNCTION: 0x42de80
int check_end_of_raw_bin_file_tag_value(int char_val)
{
	switch (char_val)
	{
		case ' ':
		case '\t':
		case '\n':
		case '\r':
		case ')':
		case ',':
		case ';':
		case '[':
		case ']':
		case -1:
			return 1;
	}

	return 0;
}

// FUNCTION: 0x42ded0
void read_in_white_spaces_between_bin_file_tag_value(TAG_MEMORY_FILE *file_ptr)
{
	char current_char[2];

	sgets(current_char, 2, file_ptr->file);

	while (1)
	{
		switch (current_char[0])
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
				sgets(current_char, 2, file_ptr->file);
				break;
			default:
				safe_memory_file_seek(file_ptr->file, -1, 1);
				return;
		}
	}
}
