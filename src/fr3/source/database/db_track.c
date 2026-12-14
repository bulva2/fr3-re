/* \fr3\source\database\db_track.c - track database (tracks) and track surface types (surface). Original range
   0x523150-0x523978. Names from FR2 (db_track.c); FR3 adds fields to both structs (names ours where FR2 has none). */

#include <safemem.h>
#include <gamepool.h>
#include "database.h"

#define TRACK_MEMORY_POOL 20
#define ICON_FILENAME_LENGTH 32
#define TEXT_ENUM_NAME_LENGTH 32
#define NUMBER_OF_DIFFICULTY_LEVELS 4
#define NUMBER_OF_TRACK_SURFACE_TYPES 45
#define TRACK_SURFACE_UNKNOWN 44
#define NUMBER_OF_SURFACE_MATERIALS 23
#define NUMBER_OF_TRACK_GROUP_TYPES 7
#define NUMBER_OF_TRACK_TERRAIN_TYPES 4
#define NUMBER_OF_RUMBLE_TYPES 11

typedef struct DATABASE_TRACK_STRUCT
{
	char track_id;
	char name[DATABASE_NAME_LENGTH];
	char icon_filename[ICON_FILENAME_LENGTH];
	int reverse;
	int unlocked;
	int car_headlights_required;
	int default_track_surface;
	int text_enum;
	int track_group_type;
	int in_use;
	int terrain_type;
	int speech_type;
	float difficulty_data[3][NUMBER_OF_DIFFICULTY_LEVELS];
	float unknown[24];
} DATABASE_TRACK_STRUCT;

typedef DATABASE_TRACK_STRUCT DATABASE_TRACK;

typedef struct SURFACE_STRUCT
{
	int rumble_type;
	int type;
	char material;
	char surface_scale_bumps;
	char valid_racing_surface;
	float friction;
	float drag;
	float bump_amplitude;
	float bump_frequency;
	float wetness;
	float surface_ai_grip_modifier;
} SURFACE_STRUCT;

typedef struct TEXTURE_SURFACE_STRUCT
{
	int id;
	int type;
} TEXTURE_SURFACE_STRUCT;

typedef struct TRACK_SURFACE_STRUCT
{
	short number_of_entries;
	SURFACE_STRUCT surface_info[NUMBER_OF_TRACK_SURFACE_TYPES];
	TEXTURE_SURFACE_STRUCT *texture_surface;
} TRACK_SURFACE_STRUCT;

/* the object database of the loaded track (3d engine); only what is used here */
typedef struct
{
	char unknown[0xf0];
	int number_of_textures;
	char unknown_f4[0x14];
	char **texture_names;
} TRACK_OBJECT_DATABASE;

extern char *track_group_type_names[];
extern char *track_terrain_type_names[];
extern char *rumble_type_names[];
extern int get_next_file_int(TAG_MEMORY_FILE *file_ptr);
extern int check_next_file_tag(TAG_MEMORY_FILE *file_ptr, int type);
extern int func_45e5f0(void);
extern TRACK_OBJECT_DATABASE *func_438680(int id);
extern char *func_49c790(void);
extern int strnicmp(const char *s1, const char *s2, size_t len);

void destroy_track_database_element(void *track_data_ptr);
int get_track_surface_texture_type(char *texture_name);
SURFACE_STRUCT *get_database_track_surface_info_data(int index);

char *track_surface_texture_prefixes[] =
{
	"INVALID",
	"DIRT_ALASKA",
	"GRAVEL_ALASKA",
	"SNOW_ALASKA",
	"SNOW_DRIVEABLE_ALASKA",
	"STREAM_ALASKA",
	"TARMAC_ALASKA",
	"WOOD_ALASKA",
	"CONCRETE_ENGLAND",
	"DIRT_ENGLAND",
	"GRASS_ENGLAND",
	"GRASS_GRIPPY_ENGLAND",
	"GRAVEL_ENGLAND",
	"LEAVES_ENGLAND",
	"TARMAC_ENGLAND",
	"TARMAC_MOTORWAY_ENGLAND",
	"DIRT_JAPAN",
	"GRASS_JAPAN",
	"TARMAC_JAPAN",
	"CONCRETE_OVAL",
	"GRASS_OVAL",
	"KERB_OVAL",
	"SAND_OVAL",
	"TARMAC_OVAL",
	"DIRT_PACIFIC",
	"GRASS_LONG_PACIFIC",
	"GRASS_SHORT_PACIFIC",
	"SAND_PACIFIC",
	"SAND_WET_PACIFIC",
	"SEA_BED_PACIFIC",
	"SEA_SHORE_PACIFIC",
	"STREAM_FAST_PACIFIC",
	"STREAM_PACIFIC",
	"TARMAC_PACIFIC",
	"WOOD_PACIFIC",
	"CONCRETE",
	"GRASS",
	"GRAVEL",
	"PAVING",
	"STONE",
	"STREAM",
	"TARMAC",
	"WATERFALL",
	"WOOD",
	"UNKNOWN",
	"NUM_TRACK_SURFACE_TYPES"
};

char *surface_material_names[] =
{
	"INVALID",
	"CONCRETE",
	"DRYGRASS",
	"FOLIAGE",
	"GRASS",
	"GRAVEL",
	"KERB",
	"LAVAHOT",
	"LAVACOLD",
	"MUDSOFT",
	"MUDHARD",
	"MUDHARD_WET",
	"PAVING",
	"RAILWAY",
	"SANDPACKED",
	"SANDLOOSE",
	"SNOW",
	"STONE",
	"STREAM",
	"TARMAC",
	"WATERFALL",
	"WOOD",
	"UNKNOWN"
};

LINKED_LIST *new_track_database = NULL;
float track_wetness_scale = 1.0f;

static TRACK_SURFACE_STRUCT track_surface_database;

// FUNCTION: 0x523150
void initialise_track_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_TRACK *current_track;
	LINKED_LIST_ELEMENT *prev_list_element;
	int index;
	char unused[16];

	track_wetness_scale = 1.0f;
	new_track_database = create_linked_list("Track Database", sizeof(DATABASE_TRACK), destroy_track_database_element,
		0, 0, 0, 0);
	index = 0;
	prev_list_element = NULL;
	current_track = NULL;
	file_ptr = load_game_tag_memory_file(TRACK_MEMORY_POOL, "tracks", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	memset(unused, 0, sizeof(unused));
	if (file_ptr->size)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_CAR_HEADLIGHTS_REQUIRED_FLAG:
					current_track->car_headlights_required = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_DEFAULT_TRACK_SURFACE:
					current_track->default_track_surface = get_next_file_enum(file_ptr, track_surface_texture_prefixes,
						NUMBER_OF_TRACK_SURFACE_TYPES);
					break;
				case FILE_TAG_DIFFICULTY_DATA:
				{
					int i;

					for (i = 1; i < NUMBER_OF_DIFFICULTY_LEVELS; i++)
					{
						int difficulty;

						get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
						difficulty = get_next_file_enum(file_ptr, difficulty_level_names, NUMBER_OF_DIFFICULTY_LEVELS);
						current_track->difficulty_data[2][difficulty] = get_next_file_float(file_ptr);
						current_track->difficulty_data[0][difficulty] = get_next_file_float(file_ptr);
						current_track->difficulty_data[1][difficulty] = get_next_file_float(file_ptr);
						current_track->difficulty_data[2][difficulty] = 0.0f;
						current_track->difficulty_data[0][difficulty] = 0.0f;
						current_track->difficulty_data[1][difficulty] = 0.0f;
					}
					break;
				}
				case FILE_TAG_ICON_FILENAME:
					get_next_file_string(file_ptr, current_track->icon_filename, ICON_FILENAME_LENGTH);
					break;
				case FILE_TAG_INGAME_TEXT_ENUM:
				{
					char name[TEXT_ENUM_NAME_LENGTH];
					wchar_t wname[TEXT_ENUM_NAME_LENGTH];

					get_next_file_string(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					char_to_wchar(wname, (unsigned char *)name);
					current_track->text_enum = get_enum_from_unicode_string(wname, text_enum_names, NUMBER_OF_TEXT_ENUMS);
					if (!current_track->text_enum)
					{
#line 244 "\fr3\source\database\db_track.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find text enum");
					}
					break;
				}
				case FILE_TAG_REVERSE:
					current_track->reverse = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_SPEECH_TYPE:
					current_track->speech_type = get_next_file_enum(file_ptr, speech_sample_names, NUMBER_OF_SPEECH_SAMPLES);
					break;
				case FILE_TAG_TRACK:
				{
					LINKED_LIST_ELEMENT *new_element = create_linked_list_element(new_track_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_track_database, prev_list_element);
					current_track = (DATABASE_TRACK *)(new_element + 1);
					prev_list_element = new_element;
					get_next_file_string(file_ptr, current_track->name, DATABASE_NAME_LENGTH);
					current_track->in_use = 0;
					current_track->track_id = index;
					index++;
					break;
				}
				case FILE_TAG_TRACK_GROUP_TYPE:
					current_track->track_group_type = get_next_file_enum(file_ptr, track_group_type_names,
						NUMBER_OF_TRACK_GROUP_TYPES);
					break;
				case FILE_TAG_TRACK_TERRAIN_TYPE:
					current_track->terrain_type = get_next_file_enum(file_ptr, track_terrain_type_names,
						NUMBER_OF_TRACK_TERRAIN_TYPES);
					break;
				case FILE_TAG_UNLOCKED:
					current_track->unlocked = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_END:
					close_game_tag_memory_file(TRACK_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(new_track_database, 0);
					return;
				default:
#line 384 "\fr3\source\database\db_track.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_track: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x523470
void deinitialise_track_database(void)
{
	destroy_linked_list(new_track_database);
}

// FUNCTION: 0x523480
void destroy_track_database_element(void *track_data_ptr)
{
	DATABASE_TRACK *track_data = track_data_ptr;

	track_data->in_use = 0;
}

// FUNCTION: 0x523490
int check_valid_track_name(char *track_name)
{
	LINKED_LIST_ELEMENT *element;
	int return_value = 0;

	for (element = new_track_database->first_element; element; element = element->next)
	{
		DATABASE_TRACK *current_track = (DATABASE_TRACK *)(element + 1);
		if (!stricmp(current_track->name, track_name))
			return_value = 1;
	}
	return return_value;
}

// FUNCTION: 0x5234d0
DATABASE_TRACK *get_database_track_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_track_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_TRACK *track_data = (DATABASE_TRACK *)(list_element + 1);
		if (!stricmp(track_data->name, name))
			return track_data;
	}
	return NULL;
}

// FUNCTION: 0x523510
void initialise_track_surface_database(void)
{
	int count;
	int total;
	TRACK_OBJECT_DATABASE *db = func_438680(func_45e5f0());

	if (!db)
	{
		if (track_surface_database.texture_surface)
		{
			safe_free(get_game_memory_pool(TRACK_MEMORY_POOL), track_surface_database.texture_surface);
			track_surface_database.texture_surface = NULL;
		}
		log_printf("logfile\\game.log", "WARNING: unable to load the track surface textures");
		return;
	}
	total = 0;
	for (count = 0; count < db->number_of_textures; count++)
	{
		if (get_track_surface_texture_type(db->texture_names[count]) != TRACK_SURFACE_UNKNOWN)
			total++;
	}
	track_surface_database.number_of_entries = total;
	track_surface_database.texture_surface = safe_malloc_aligned_memory(get_game_memory_pool(TRACK_MEMORY_POOL),
		track_surface_database.number_of_entries * sizeof(TEXTURE_SURFACE_STRUCT), 0);
	memset(track_surface_database.texture_surface, 0, track_surface_database.number_of_entries * sizeof(TEXTURE_SURFACE_STRUCT));
	total = 0;
	for (count = 0; count < db->number_of_textures; count++)
	{
		int type = get_track_surface_texture_type(db->texture_names[count]);

		if (type != TRACK_SURFACE_UNKNOWN)
		{
			track_surface_database.texture_surface[total].id = count;
			track_surface_database.texture_surface[total].type = type;
			total++;
		}
	}
}

// FUNCTION: 0x523630
int get_track_surface_texture_type(char *texture_name)
{
	int count_match = TRACK_SURFACE_UNKNOWN;
	unsigned int longest_match = 0;
	int count;

	for (count = 0; count < NUMBER_OF_TRACK_SURFACE_TYPES; count++)
	{
		if (!strnicmp(track_surface_texture_prefixes[count], texture_name, strlen(track_surface_texture_prefixes[count])))
		{
			if (strlen(track_surface_texture_prefixes[count]) > longest_match)
			{
				longest_match = strlen(track_surface_texture_prefixes[count]);
				count_match = count;
			}
		}
	}
	return count_match;
}

// FUNCTION: 0x5236c0
void initialise_track_surface_types(void)
{
	TAG_MEMORY_FILE *file_ptr;

	file_ptr = load_game_tag_memory_file(TRACK_MEMORY_POOL, "surface", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->size)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_TYPE:
				{
					int surface_type = get_next_file_enum(file_ptr, track_surface_texture_prefixes, NUMBER_OF_TRACK_SURFACE_TYPES);
					SURFACE_STRUCT *surface = &track_surface_database.surface_info[surface_type];

					surface->type = surface_type;
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->material = get_next_file_enum(file_ptr, surface_material_names, NUMBER_OF_SURFACE_MATERIALS);
					if (check_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE) == FILE_TAG_RUMBLE)
					{
						get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
						track_surface_database.surface_info[surface_type].rumble_type = get_next_file_enum(file_ptr,
							rumble_type_names, NUMBER_OF_RUMBLE_TYPES);
					}
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->drag = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->friction = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->bump_amplitude = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->bump_frequency = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->wetness = get_next_file_float(file_ptr);
					surface->wetness = (surface->wetness < 0.0f) ? 0.0f : ((surface->wetness > 1.0f) ? 1.0f : surface->wetness);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->surface_ai_grip_modifier = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->surface_scale_bumps = get_next_file_int(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					surface->valid_racing_surface = get_next_file_int(file_ptr);
					break;
				}
				case FILE_TAG_START:
					break;
				case FILE_TAG_END:
					close_game_tag_memory_file(TRACK_MEMORY_POOL, file_ptr);
					return;
			}
		}
	}
}

// FUNCTION: 0x5238a0
void deinitialise_track_surface_database(void)
{
	if (track_surface_database.texture_surface)
	{
		safe_free(get_game_memory_pool(TRACK_MEMORY_POOL), track_surface_database.texture_surface);
		track_surface_database.texture_surface = NULL;
	}
}

// FUNCTION: 0x5238d0
LINKED_LIST *get_track_database(void)
{
	return new_track_database;
}

// FUNCTION: 0x5238e0
TEXTURE_SURFACE_STRUCT *get_database_track_texture_surface_data(int index)
{
	return &track_surface_database.texture_surface[index];
}

// FUNCTION: 0x5238f0
SURFACE_STRUCT *get_database_track_surface_info_data(int index)
{
	return &track_surface_database.surface_info[index];
}

// FUNCTION: 0x523910
int get_number_of_track_surfaces(void)
{
	return track_surface_database.number_of_entries;
}

// FUNCTION: 0x523920
int get_valid_track_racing_surface(int surface_type)
{
	return (unsigned char)track_surface_database.surface_info[surface_type].valid_racing_surface;
}

// FUNCTION: 0x523940
int get_number_of_items_in_track_database(void)
{
	return get_linked_list_number_of_elements(new_track_database);
}

// FUNCTION: 0x523950
float get_surface_type_wetness(int index)
{
	return get_database_track_surface_info_data(index)->wetness;
}

// FUNCTION: 0x523960
SURFACE_STRUCT *get_current_track_surface_info_data(void)
{
	return get_database_track_surface_info_data(*(int *)(func_49c790() + 0x64));
}

// FUNCTION: 0x523970
int get_current_track_surface_type(void)
{
	return get_current_track_surface_info_data()->type;
}
