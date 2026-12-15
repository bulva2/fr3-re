/* \modules5\misc\file_tag.c: the tag databases, and the readers that pick the text or binary form of a tag file.
   Original range 0x42df50-0x42e79d. Names from FR2's modules4 file_tag.c stabs (FR2's script variables are gone);
   the write_file_* functions aren't in FR2 and have our names. */

#include <stdlib.h>
#include <string.h>
#include <debug.h>
#include <file_tag.h>

#define ERROR1(msg, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg, a); }

typedef struct
{
	int database_enum;
	int first_valid_index;
	int last_valid_index;
	char **tag_strings;
} FILE_TAG_DATABASE_STRUCT;

extern int func_42f2d0(void *key, void *array, int first, int last, int element_size, int (*compare)(void *a, void *b));

static int file_tag_system_initialised = 0;
MEMORY_POOL file_tag_memory_pool = NO_MEMORY_POOL;
/* Indexed by the negated system tag. */
char *system_tag_strings[] =
{
	"UNUSED",
	"INVALID",
	"BIN_VAL_MARK",
	"BIN_VAR_MARK",
	"COMPRESSION_CHECK_SUM",
	"CREATE_DBG_INSTRUCTION",
	"DBG_INSTRUCTION_ENUM_LENGTH",
	"DBG_INSTRUCTION_ENUM_LIST",
	"DBG_INSTRUCTION_NUMBER",
	"DBG_INSTRUCTION_TAG",
	"DBG_INSTRUCTION_TYPE",
	"END",
	"MOD_REG_ITEM",
	"START",
	"TYPE",
	"UNKNOWN_ALPHA",
	"UNKNOWN_NUMBER",
	"VALUE",
	"UNKNOWN",
};

static FILE_TAG_DATABASE_STRUCT file_tag_database_array[NUM_FILE_TAG_DATABASE_TYPES];

static void deinitialise_file_tag_database(int database_enum);
static void validate_file_tag_string_array(char **tag_strings, int first_index, int last_index);

// FUNCTION: 0x42e150
void initialise_file_tag_system(void)
{
	int loop;

	file_tag_memory_pool = create_memory_pool("File tag system");
	for (loop = 0; loop < NUM_FILE_TAG_DATABASE_TYPES; loop++)
	{
		file_tag_database_array[loop].database_enum = loop;
		file_tag_database_array[loop].first_valid_index = 0;
		file_tag_database_array[loop].last_valid_index = 0;
		file_tag_database_array[loop].tag_strings = NULL;
	}
	file_tag_system_initialised = 1;
	initialise_file_tag_database(FILE_TAG_SYSTEM_DATABASE, FILE_TAG_INVALID, FILE_TAG_UNKNOWN, system_tag_strings);
}

// FUNCTION: 0x42e1b0
void deinitialise_file_tag_system(void)
{
	int database_loop;

	for (database_loop = 0; database_loop < NUM_FILE_TAG_DATABASE_TYPES; database_loop++)
		deinitialise_file_tag_database(database_loop);
	file_tag_system_initialised = 0;
}

// FUNCTION: 0x42e1d0
void initialise_file_tag_database(int database_enum, int first_valid_index, int last_valid_index, char **tag_strings)
{
	validate_file_tag_string_array(tag_strings, first_valid_index, last_valid_index);
	file_tag_database_array[database_enum].database_enum = database_enum;
	file_tag_database_array[database_enum].first_valid_index = first_valid_index;
	file_tag_database_array[database_enum].last_valid_index = last_valid_index;
	file_tag_database_array[database_enum].tag_strings = tag_strings;
}

// FUNCTION: 0x42e210
void deinitialise_file_tag_database(int database_enum)
{
}

// FUNCTION: 0x42e220
void validate_file_tag_string_array(char **tag_strings, int first_index, int last_index)
{
}

// FUNCTION: 0x42e230
void write_file_tag(FILE *fp, char **tags, int tag)
{
	if (!(tag < 0))
		fprintf(fp, ":%s ", tags[tag]);
	else
		fprintf(fp, ":%s ", system_tag_strings[-tag]);
}

// FUNCTION: 0x42e270
void write_file_int(FILE *fp, int value)
{
	fprintf(fp, "%d ", value);
}

// FUNCTION: 0x42e280
void write_file_float(FILE *fp, float value)
{
	fprintf(fp, "%.02f ", value);
}

// FUNCTION: 0x42e2a0
void write_file_string(FILE *fp, char *string)
{
	fprintf(fp, "%s ", string);
}

// FUNCTION: 0x42e2b0
void write_file_enum(FILE *fp, char **names, int value)
{
	fprintf(fp, "%s ", names[value]);
}

// FUNCTION: 0x42e2d0
void write_file_newlines(FILE *fp, int count)
{
	for (; count; count--)
		fprintf(fp, "\n");
}

// FUNCTION: 0x42e2f0
void write_file_comment(FILE *fp, char *string)
{
	fprintf(fp, "\n//%s", string);
}

// FUNCTION: 0x42e300
void write_file_separator(FILE *fp)
{
	char separator[256] = "////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////";

	fprintf(fp, "%s\n", separator);
	fprintf(fp, "%s\n", separator);
	fprintf(fp, "%s\n", separator);
}

// FUNCTION: 0x42e370
void write_file_separators(FILE *fp, int count)
{
	char separator[256] = "////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////";
	int i;

	for (i = 0; i < count; i++)
		fprintf(fp, "%s\n", separator);
}

// FUNCTION: 0x42e3c0
int get_next_file_tag(TAG_MEMORY_FILE *file_ptr, int file_tag_database)
{
	int tag = FILE_TAG_INVALID;

	switch (file_ptr->type)
	{
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			tag = get_next_text_file_tag(file_ptr, file_tag_database);
			break;
		case TAG_FILE_BIN:
			tag = get_next_bin_file_tag(file_ptr);
			break;
		default:
#line 427 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return tag;
}

// FUNCTION: 0x42e430
int skip_to_next_file_tag(TAG_MEMORY_FILE *file_ptr, int search_tag_enum, int file_tag_database)
{
	int tag = FILE_TAG_INVALID;

	switch (file_ptr->type)
	{
		case TAG_FILE_BIN:
			tag = skip_to_next_bin_file_tag(file_ptr, search_tag_enum);
			break;
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			while (tag != search_tag_enum && tag != FILE_TAG_END)
				tag = skip_to_next_text_file_tag(file_ptr, file_tag_database);
			break;
		default:
#line 487 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return tag;
}

// FUNCTION: 0x42e4a0
int get_next_file_int(TAG_MEMORY_FILE *file_ptr)
{
	int value = 0;

	switch (file_ptr->type)
	{
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			value = get_next_text_file_int(file_ptr);
			break;
		case TAG_FILE_BIN:
			value = get_next_bin_file_int(file_ptr);
			break;
		default:
#line 532 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return value;
}

// FUNCTION: 0x42e510
float get_next_file_float(TAG_MEMORY_FILE *file_ptr)
{
	float value = 0;

	switch (file_ptr->type)
	{
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			value = get_next_text_file_float(file_ptr);
			break;
		case TAG_FILE_BIN:
			value = get_next_bin_file_float(file_ptr);
			break;
		default:
#line 577 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return value;
}

// FUNCTION: 0x42e590
int get_next_file_paragraph(TAG_MEMORY_FILE *file_ptr, char *buffer, int size)
{
	int value = 0;

	switch (file_ptr->type)
	{
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			value = get_next_text_file_paragraph(file_ptr, buffer, size);
			break;
		case TAG_FILE_BIN:
			value = get_next_bin_file_paragraph(file_ptr, buffer, size);
			break;
		default:
#line 622 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return value;
}

// FUNCTION: 0x42e5f0
int get_next_file_string(TAG_MEMORY_FILE *file_ptr, char *buffer, int size)
{
	int value = 0;

	switch (file_ptr->type)
	{
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			value = get_next_text_file_string(file_ptr, buffer, size);
			break;
		case TAG_FILE_BIN:
			value = get_next_bin_file_string(file_ptr, buffer, size);
			break;
		default:
#line 667 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return value;
}

// FUNCTION: 0x42e650
int get_next_file_word(TAG_MEMORY_FILE *file_ptr, char *buffer, int size)
{
	int value = 0;

	switch (file_ptr->type)
	{
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			value = get_next_text_file_word(file_ptr, buffer, size);
			break;
		case TAG_FILE_BIN:
			value = get_next_bin_file_word(file_ptr, buffer, size);
			break;
		default:
#line 712 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return value;
}

// FUNCTION: 0x42e6b0
int get_next_file_enum(TAG_MEMORY_FILE *file_ptr, char **enum_strings, int last_enum)
{
	int value = 0;

	switch (file_ptr->type)
	{
		case TAG_FILE_ASCII:
		case TAG_FILE_SCRIPT:
			value = get_next_text_file_enum(file_ptr, enum_strings, last_enum);
			break;
		case TAG_FILE_BIN:
			value = get_next_bin_file_enum(file_ptr, enum_strings, last_enum);
			break;
		default:
#line 757 "\modules5\misc\file_tag.c"
			ERROR1("FILE_TAG: Invalid Tag File Type - %d", file_ptr->type);
			break;
	}
	return value;
}

// FUNCTION: 0x42e710
int compare_file_tag_strings(void *a, void *b)
{
	char *string1 = *(char **)a;
	char *string2 = *(char **)b;

	return stricmp(string1, string2);
}

// FUNCTION: 0x42e720
int search_file_tag_database(int database, char *string)
{
	int first = file_tag_database_array[database].first_valid_index;
	int last = file_tag_database_array[database].last_valid_index;
	int invert;
	int current_tag;

	if (!(first < 0))
		invert = 0;
	else
		invert = 1;
	first = abs(first) + 1;
	last = abs(last) - 1;
	current_tag = func_42f2d0(&string, file_tag_database_array[database].tag_strings, first, last, sizeof(char *),
		compare_file_tag_strings);
	if (current_tag < 0)
		return FILE_TAG_UNKNOWN;
	if (invert)
		current_tag = -current_tag;
	return current_tag;
}
