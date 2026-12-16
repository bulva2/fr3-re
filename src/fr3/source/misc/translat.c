/* \fr3\source\misc\translat.c: the language database, the game's text by text type. Original range 0x4f9660-0x4f9b66.
   Names from FR2's fr2/source/misc/translat.c; the allocation functions are FR3's, named by us. */

#include <string.h>
#include <debug.h>
#include <gamepool.h>
#include <safemem.h>
#include <safestr.h>
#include <wstring.h>
#include <mfile.h>
#include <file_tag.h>
#include <ui_sys.h>

#define TRANSLATION_MEMORY_POOL 69
#define NUMBER_OF_LANGUAGES 9
#define NUMBER_OF_TEXT_TYPES 1649
#define LANGUAGE_DATABASE_SIZE 0xc400
#define MAX_TEXT_LENGTH 0x2000

typedef struct language_filename_info
{
	int language;
	char *filename;
} language_filename_info;

extern int initialise_language(void);
extern MEMORY_FILE *game_memory_file_open(int pool, const char *name);
extern void game_memory_file_close(int pool, MEMORY_FILE *file);

static void initialise_language_file(void);
void set_current_language(int language);
int get_current_language(void);
char *get_current_language_filename(int language_index);

static language_filename_info language_filename_table[] =
{
	{0, "language\\tlate_en.dat"},
	{1, "language\\tlate_us.dat"},
	{2, "language\\tlate_fr.dat"},
	{3, "language\\tlate_gr.dat"},
	{4, "language\\tlate_it.dat"},
	{5, "language\\tlate_sp.dat"},
	{6, "language\\tlate_jp.dat"},
	{7, "language\\tlate_cz.dat"},
	{8, "language\\tlate_ru.dat"},
	{-1, ""},
};
static wchar_t *language_database = 0;
static volatile int language_database_initialised = 0;
extern wchar_t *text_enum_names[NUMBER_OF_TEXT_TYPES];

static wchar_t insert_name_string[MAX_TEXT_LENGTH];
static wchar_t insert_number_string[MAX_TEXT_LENGTH];
static int current_language;
static wchar_t *text_array[NUMBER_OF_TEXT_TYPES];

// FUNCTION: 0x4f9660
void allocate_language_database(void)
{
	language_database = safe_malloc_aligned_memory(get_game_memory_pool(TRANSLATION_MEMORY_POOL),
		LANGUAGE_DATABASE_SIZE * sizeof(wchar_t), 0);
}

// FUNCTION: 0x4f9680
void free_language_database(void)
{
	safe_free(get_game_memory_pool(TRANSLATION_MEMORY_POOL), language_database);
	language_database = 0;
}

// FUNCTION: 0x4f96a0
void initialise_language_database(int language)
{
	set_ui_system_text_array(text_array, text_enum_names, NUMBER_OF_TEXT_TYPES);
	set_current_language(language);
	if (get_current_language() < 0 || get_current_language() >= NUMBER_OF_LANGUAGES)
		set_current_language(initialise_language());
	initialise_language_file();
	language_database_initialised = 1;
}

// FUNCTION: 0x4f9710
static void initialise_language_file(void)
{
	int i;
	char *filename;
	TAG_MEMORY_FILE file_ptr;
	wchar_t *text;

	for (i = 0; i < NUMBER_OF_TEXT_TYPES; i++)
		text_array[i] = 0;
	filename = get_current_language_filename(get_current_language());
	file_ptr.file = game_memory_file_open(TRANSLATION_MEMORY_POOL, filename);
	text = safe_malloc_aligned_memory(get_game_memory_pool(TRANSLATION_MEMORY_POOL), MAX_TEXT_LENGTH * sizeof(wchar_t), 0);
	if (file_ptr.file)
	{
		wchar_t *database;
		int used;

		memset(language_database, 0, LANGUAGE_DATABASE_SIZE * sizeof(wchar_t));
		used = 0;
		database = language_database;
		while (1)
		{
			int length;
			int type;

			if (get_next_unicode_file_string(text, MAX_TEXT_LENGTH, &file_ptr, 1) <= 0)
				break;
			type = get_enum_from_unicode_string(text, text_enum_names, NUMBER_OF_TEXT_TYPES);
			length = get_next_unicode_file_string(text, MAX_TEXT_LENGTH, &file_ptr, 0);
			if (length <= 0)
				break;
			if (!(length + used < LANGUAGE_DATABASE_SIZE))
			{
#line 306 "\fr3\source\misc\translat.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Language Database Exceeded Size %d", LANGUAGE_DATABASE_SIZE);
			}
			safe_wcscpy(database, length, text);
			text_array[type] = database;
			database += length;
			used += length;
		}
		game_memory_file_close(TRANSLATION_MEMORY_POOL, file_ptr.file);
	}
	else
	{
#line 322 "\fr3\source\misc\translat.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Cannot Open Language File %s", filename);
	}
	safe_free(get_game_memory_pool(TRANSLATION_MEMORY_POOL), text);
}

// FUNCTION: 0x4f9870
void deinitialise_language_database(void)
{
	int i;

	language_database_initialised = 0;
	for (i = 0; i < NUMBER_OF_TEXT_TYPES; i++)
		text_array[i] = 0;
}

// FUNCTION: 0x4f98a0
wchar_t *get_text(int type)
{
	char text_type_name[64];

	if (!text_array[type] && type)
	{
		wchar_to_char(text_type_name, text_enum_names[type]);
#line 371 "\fr3\source\misc\translat.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("No text present for text_type %d:%s", type, text_type_name);
	}
	return text_array[type];
}

// FUNCTION: 0x4f9910
char *get_current_language_filename(int language_index)
{
	int i = 0;

	while (language_filename_table[i].language != language_index)
	{
		if (language_filename_table[i].language == -1)
		{
#line 397 "\fr3\source\misc\translat.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find language filename for index %d", language_index);
		}
		else
			i++;
	}
	return language_filename_table[i].filename;
}

// FUNCTION: 0x4f9970
wchar_t *get_text_with_number(int type, int number)
{
	wchar_t line[MAX_TEXT_LENGTH];
	wchar_t number_text[64];
	wchar_t *start;
	int number_identifier_length;

	safe_swprintf(number_text, 64, L"%d", number);
	safe_wcscpy(insert_number_string, MAX_TEXT_LENGTH, get_text(type));
	start = wcsstr(insert_number_string, L"(NUMBER)");
	number_identifier_length = wcslen(L"(NUMBER)");
	while (start)
	{
		int offset = start - insert_number_string;

		wcsncpy(line, insert_number_string, offset);
		line[offset] = 0;
		safe_wcscat(line, MAX_TEXT_LENGTH, number_text);
		safe_wcscat(line, MAX_TEXT_LENGTH, start + number_identifier_length);
		safe_wcscpy(insert_number_string, MAX_TEXT_LENGTH, line);
		start = wcsstr(insert_number_string, L"(NUMBER)");
	}
	return insert_number_string;
}

// FUNCTION: 0x4f9a60
wchar_t *get_text_with_name(int type, wchar_t *name)
{
	wchar_t line[MAX_TEXT_LENGTH];
	wchar_t *start;
	int number_identifier_length;

	safe_wcscpy(insert_name_string, MAX_TEXT_LENGTH, get_text(type));
	start = wcsstr(insert_name_string, L"(NAME)");
	number_identifier_length = wcslen(L"(NAME)");
	while (start)
	{
		int offset = start - insert_name_string;

		wcsncpy(line, insert_name_string, offset);
		line[offset] = 0;
		safe_wcscat(line, MAX_TEXT_LENGTH, name);
		safe_wcscat(line, MAX_TEXT_LENGTH, start + number_identifier_length);
		safe_wcscpy(insert_name_string, MAX_TEXT_LENGTH, line);
		start = wcsstr(insert_name_string, L"(NAME)");
	}
	return insert_name_string;
}

// FUNCTION: 0x4f9b40
void set_current_language(int language)
{
	current_language = language;
}

// FUNCTION: 0x4f9b50
int get_current_language(void)
{
	return current_language;
}

// FUNCTION: 0x4f9b60
int get_language_database_initialised(void)
{
	return language_database_initialised;
}
