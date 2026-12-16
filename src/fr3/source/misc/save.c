/* \fr3\source\misc\save.c: game saves on the memory card (a folder on the PC): headers, the packed save list, file
   names and sizes. Original range 0x4f8060-0x4f8b86. Names from FR2's save.c; FR3-only functions have ours. */

#include <string.h>
#include <debug.h>
#include <safestr.h>
#include <wstring.h>
#include <files.h>
#include <gamepool.h>
#include <safemem.h>
#include <memcard.h>
#include <pack.h>

#define SAVE_MEMORY_POOL 65
#define NUMBER_OF_SAVE_TYPES 2
#define SAVE_TYPE_GAME 1
#define SAVE_BUFFER_SIZE sizeof(SAVE_STRUCT)

typedef struct SAVE_TYPE_INFO
{
	int numbered;
	int has_header;
	int has_icon;
	wchar_t *title;
	wchar_t *subtitle;
	char *name;
	char *icon_file;
	int unknown_1c;
} SAVE_TYPE_INFO;

typedef struct SAVE_STRUCT
{
	int file_size;
	PACK_DATA pack_data;
} SAVE_STRUCT;

typedef struct MEMORY_CARD_ID
{
	unsigned int slot : 16;
	unsigned int port : 16;
} MEMORY_CARD_ID;

extern int pack_save_list(PACK_DATA *pack_data, int pack);
extern int unpack_save_list(PACK_DATA *pack_data);
extern int get_save_list_checksum(void);
extern wchar_t *get_text_with_number(int type, int number);
extern void debug_printf(const char *format, ...);

int save_get_free_blocks(int port);
int calculate_game_save_size(int save_type);
int calculate_header_save_size(void);
void set_save_game_error(int error);

static const SAVE_TYPE_INFO save_type_info[NUMBER_OF_SAVE_TYPES] =
{
	{0, 0, 0, L"", L"", "", "", 1},
	{0, 0, 1, L"Ford Racing 3", L"Game Data", "autosave", "PSICON.ICO", 0},
};

int memory_card_system_names[10] = {0};
int save_game_result = 1;
int save_game_error = 0;
int save_icon_file_sizes[NUMBER_OF_SAVE_TYPES];
int save_version_number;

// FUNCTION: 0x4f8060
void initialise_save_game(void)
{
	int loop;
	char filename[128];

	for (loop = 0; loop < NUMBER_OF_SAVE_TYPES; loop++)
	{
		if (save_type_info[loop].has_icon)
		{
			safe_sprintf(filename, 128, "%s\\%s", "icons", save_type_info[loop].icon_file);
			save_icon_file_sizes[loop] = file_size(filename);
		}
		else
			save_icon_file_sizes[loop] = 0;
	}
}

// FUNCTION: 0x4f80d0
void deinitialise_save_game(void)
{
}

// FUNCTION: 0x4f80e0
int pack_save_game(PACK_DATA *pack_data, int pack_flag)
{
	return pack_save_list(pack_data, pack_flag);
}

// FUNCTION: 0x4f80f0
int unpack_save_game(PACK_DATA *pack_data)
{
	return unpack_save_list(pack_data);
}

// FUNCTION: 0x4f8100
int pack_save_header(PACK_DATA *pack_data, int pack_flag)
{
	if (!pack_flag)
		return 4;
	save_version_number = 0;
	pack_data_to_pack_buffer(pack_data, &save_version_number, 4);
	return 4;
}

// FUNCTION: 0x4f8130
int unpack_save_header(PACK_DATA *pack_data)
{
	unpack_data_from_pack_buffer(pack_data, &save_version_number, 4);
	return 4;
}

// FUNCTION: 0x4f8150
int pack_version_number(PACK_DATA *pack_data, int pack_flag)
{
	int version_number;
	int size = 0;

	version_number = get_save_list_checksum();
	if (pack_flag)
		pack_data_to_pack_buffer(pack_data, &version_number, 4);
	size += 4;
	return size;
}

// FUNCTION: 0x4f8190
int unpack_version_number(PACK_DATA *pack_data, int *version_number)
{
	unpack_data_from_pack_buffer(pack_data, version_number, 4);
	return 4;
}

// FUNCTION: 0x4f81b0
void construct_save_game_pathname(int save_type, int save_index, char *pathname, int buffer_size)
{
	if (save_type_info[save_type].numbered)
		safe_sprintf(pathname, buffer_size, "savedata\\%s%s%s%d", "", "", save_type_info[save_type].name, save_index + 1);
	else
		safe_sprintf(pathname, buffer_size, "savedata\\%s%s%s", "", "", save_type_info[save_type].name);
}

// FUNCTION: 0x4f8210
void construct_save_game_primary_filename(int save_type, int save_index, char *filename, int buffer_size)
{
	if (save_type_info[save_type].numbered)
		safe_sprintf(filename, buffer_size, "%s%s%s%d", "", "", save_type_info[save_type].name, save_index + 1);
	else
		safe_sprintf(filename, buffer_size, "%s%s%s", "", "", save_type_info[save_type].name);
}

// FUNCTION: 0x4f8270
void construct_save_game_title_name(char *title, int file_type, int file_index, int *line_break, int player_id)
{
	wchar_t temp_title[36];

	*line_break = 32;
	if (file_type == SAVE_TYPE_GAME)
	{
		safe_swprintf(temp_title, 36, save_type_info[file_type].title);
		*line_break = wcslen(temp_title);
		safe_wcscat(temp_title, 36, save_type_info[file_type].subtitle);
	}
	else
	{
#line 454 "\fr3\source\misc\save.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("SAVE: illegal file type %d", file_type);
	}
	wchar_to_char(title, temp_title);
}

// FUNCTION: 0x4f8310
int save_game_exists(int port, int file_type, int number)
{
	char path[128];
	char file[128];

	construct_save_game_pathname(file_type, number, path, 128);
	construct_save_game_primary_filename(file_type, number, file, 128);
	return memory_card_file_exist(port, path, file);
}

// FUNCTION: 0x4f8370
int get_save_game_modification_date(int port, int file_type, int number, int *hours, int *minutes, int *seconds,
	int *day, int *month, int *year)
{
	char path[128];
	char file[128];

	construct_save_game_pathname(file_type, number, path, 128);
	construct_save_game_primary_filename(file_type, number, file, 128);
	return memory_card_get_file_modification_date(port, path, file, hours, minutes, seconds, day, month, year);
}

static int internal_load_game_header(int port, char *path, char *file, int save_type);
static int internal_load_game_data(int port, char *path, char *file, int save_type);
static int internal_save_game_header(int port, char *path, char *file, int save_type);
static int internal_save_game_data(int port, char *path, char *file, int save_type, int save_index);

// FUNCTION: 0x4f83f0
int load_game_header(int port, int save_type, int save_index)
{
	int result;
	char path[128];
	char file[128];

	result = 0;
	if (memory_card_format(port) && memory_card_check_formatted(port))
	{
		construct_save_game_pathname(save_type, 0, path, 128);
		construct_save_game_primary_filename(save_type, save_index, file, 128);
		if (memory_card_file_exist(port, path, file))
			result = internal_load_game_header(port, path, "header", save_type);
	}
	return result;
}

// FUNCTION: 0x4f8490
void load_game_data(int port, int save_type, int save_index, int check_only)
{
	char path[128];
	char file[128];

	construct_save_game_pathname(save_type, 0, path, 128);
	construct_save_game_primary_filename(save_type, 0, file, 128);
	if (check_only)
		save_game_result = memory_card_file_exist(port, path, file);
	else
		save_game_result = internal_load_game_data(port, path, file, save_type);
}

// FUNCTION: 0x4f8510
int save_game_data(int port, int save_type, int save_index, int check_only)
{
	char path[128];
	char file[128];
	int result;
	int exists;

	construct_save_game_pathname(save_type, 0, path, 128);
	construct_save_game_primary_filename(save_type, save_index, file, 128);
	result = memory_card_check_formatted(port);
	if (result >= 1)
	{
		exists = memory_card_file_exist(port, path, file);
		if (!(save_get_free_blocks(port) >= calculate_save_game_memory_card_blocks_required(save_type))
			&& exists != 1 && exists != -103)
		{
			result = -106;
			set_save_game_error(1);
		}
		else
		{
			if (!check_only)
			{
				result = internal_save_game_data(port, path, file, save_type, save_index);
				if (result >= 1 && save_type_info[save_type].has_header)
					result = internal_save_game_header(port, path, "header", save_type);
			}
			set_save_game_error(0);
		}
	}
	return result;
}

// FUNCTION: 0x4f8610
static int internal_load_game_header(int port, char *path, char *file, int save_type)
{
	void *buffer;
	int size;
	PACK_DATA *pack_data;
	int *save_data;
	int version_number;
	int actual_size;

	buffer = safe_malloc_aligned_memory(get_game_memory_pool(SAVE_MEMORY_POOL), SAVE_BUFFER_SIZE, 0);
	save_data = buffer;
	memset((char *)save_data + 0x18, 0, PACK_BUFFER_SIZE);
	actual_size = memory_card_load_data(port, path, file, buffer, SAVE_BUFFER_SIZE);
	size = *save_data;
	if (!actual_size || size > actual_size)
	{
		if (buffer)
			safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), buffer);
		return 0;
	}
	pack_data = (PACK_DATA *)(save_data + 1);
	open_pack_buffer(pack_data);
	unpack_version_number(pack_data, &version_number);
	if (get_save_list_checksum() != version_number)
	{
		safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), save_data);
		return 0;
	}
	unpack_save_header(pack_data);
	safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), save_data);
	return 1;
}

// FUNCTION: 0x4f86f0
static int internal_load_game_data(int port, char *path, char *file, int save_type)
{
	int result;
	int version_number;
	void *buffer;
	int *save_data;
	PACK_DATA *pack_data;

	buffer = safe_malloc_aligned_memory(get_game_memory_pool(SAVE_MEMORY_POOL), SAVE_BUFFER_SIZE, 0);
	save_data = buffer;
	memset((char *)save_data + 0x18, 0, PACK_BUFFER_SIZE);
	result = memory_card_load_data(port, path, file, save_data, SAVE_BUFFER_SIZE);
	if (result >= 1)
	{
		pack_data = (PACK_DATA *)(save_data + 1);
		open_pack_buffer(pack_data);
		unpack_version_number(pack_data, &version_number);
		if (get_save_list_checksum() != version_number)
		{
			safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), save_data);
			return 0;
		}
		if (save_type == SAVE_TYPE_GAME)
		{
			if (unpack_save_game(pack_data) <= 0)
				result = 0;
		}
		else
		{
#line 830 "\fr3\source\misc\save.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("SAVE: Internal Load - Invalid Save Type %d", save_type);
		}
	}
	safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), buffer);
	return result;
}

// FUNCTION: 0x4f87d0
static int internal_save_game_header(int port, char *path, char *file, int save_type)
{
	int *save_data;
	PACK_DATA *pack_data;
	int size;

	save_data = safe_malloc_aligned_memory(get_game_memory_pool(SAVE_MEMORY_POOL), SAVE_BUFFER_SIZE, 0);
	memset((char *)save_data + 0x18, 0, PACK_BUFFER_SIZE);
	pack_data = (PACK_DATA *)(save_data + 1);
	open_pack_buffer(pack_data);
	size = pack_version_number(pack_data, 1);
	size += pack_save_header(pack_data, 1);
	size += 0x18;
	*save_data = size;
	if (!memory_card_save_data(port, path, file, save_data, size))
	{
		safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), save_data);
		return 0;
	}
	safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), save_data);
	return 1;
}

// FUNCTION: 0x4f8880
static int internal_save_game_data(int port, char *path, char *file, int save_type, int save_index)
{
	SAVE_STRUCT *buffer;
	char title[36];
	SAVE_STRUCT *save_data;
	int result;
	int size;
	int line_break;

	result = memory_card_format(port);
	if (result >= 1)
	{
		save_data = 0;
		buffer = safe_malloc_aligned_memory(get_game_memory_pool(SAVE_MEMORY_POOL), SAVE_BUFFER_SIZE, 0);
		size = 0;
		memset(buffer->pack_data.buffer, 0, PACK_BUFFER_SIZE);
		open_pack_buffer(&buffer->pack_data);
		if (save_type == SAVE_TYPE_GAME)
		{
			size = pack_version_number(&buffer->pack_data, 1);
			size += pack_save_game(&buffer->pack_data, 1);
			save_data = buffer;
			size += 0x18;
		}
		else
		{
#line 968 "\fr3\source\misc\save.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("SAVE: Unknown Game Data Type %d", save_type);
		}
		save_data->file_size = size;
		construct_save_game_title_name(title, save_type, save_index, &line_break, 0);
		if (save_type_info[save_type].has_icon)
		{
			set_memory_card_icon_file_title(title);
			set_memory_card_icon_file_linebreak((unsigned short)line_break);
			set_memory_card_icon_file_list_name(save_type_info[save_type].icon_file);
			set_memory_card_icon_file_copying_name(save_type_info[save_type].icon_file);
			set_memory_card_icon_file_deleting_name(save_type_info[save_type].icon_file);
			result = memory_card_save_data(port, path, file, save_data, size);
#line 1009 "\fr3\source\misc\save.c"
			set_error_location(__FILE__, __LINE__, 0); debug_printf("Save Data Result = %d", result);
		}
		else
			result = memory_card_save_data(port, path, file, save_data, size);
		safe_free(get_game_memory_pool(SAVE_MEMORY_POOL), buffer);
		if (result == -102)
			result = -105;
	}
	return result;
}

// FUNCTION: 0x4f8a20
int calculate_header_save_size(void)
{
	return pack_version_number(0, 0) + pack_save_header(0, 0) + 0x18;
}

// FUNCTION: 0x4f8a40
int calculate_game_save_size(int save_type)
{
	int size;

	size = pack_version_number(0, 0);
	if (save_type == SAVE_TYPE_GAME)
		size += pack_save_game(0, 0);
	else
	{
#line 1089 "\fr3\source\misc\save.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("unhandled case in calculate_game_save_size %d", save_type);
	}
	size += 0x18;
	return size;
}

// FUNCTION: 0x4f8aa0
int calculate_save_game_memory_card_blocks_required(int save_type)
{
	int number_of_files;
	int file_size_array[16];

	number_of_files = 0;
	if (memory_card_get_system_file_size() > 0)
	{
		file_size_array[0] = memory_card_get_system_file_size();
		number_of_files = 1;
	}
	file_size_array[number_of_files] = 0;
	file_size_array[number_of_files] = calculate_game_save_size(save_type);
	number_of_files++;
	if (save_type_info[save_type].has_header)
		file_size_array[number_of_files++] = calculate_header_save_size();
	file_size_array[number_of_files++] = save_icon_file_sizes[save_type];
	return memory_card_calculate_blocks_required(number_of_files, file_size_array);
}

// FUNCTION: 0x4f8b10
int func_4f8b10(void)
{
	return 1;
}

// FUNCTION: 0x4f8b20
int save_get_free_blocks(int port)
{
	int blocks;

	blocks = memory_card_get_free_blocks(port);
	if (blocks > 0)
		return blocks;
	return 0;
}

// FUNCTION: 0x4f8b30
wchar_t *get_memory_card_system_name(MEMORY_CARD_ID id)
{
	int index;

	index = id.slot + id.port;
	return get_text_with_number(memory_card_system_names[index], id.slot + 1);
}

// FUNCTION: 0x4f8b50
int get_save_game_result(void)
{
	return save_game_result;
}

// FUNCTION: 0x4f8b60
void set_save_game_result_ok(void)
{
	save_game_result = 1;
}

// FUNCTION: 0x4f8b70
void set_save_game_error(int error)
{
	save_game_error = error;
}

// FUNCTION: 0x4f8b80
int get_save_game_error(void)
{
	return save_game_error;
}
