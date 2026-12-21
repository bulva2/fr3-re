/* \fr3\source\parser\parser.c: the difficulty multipliers of the game modes, the target lap times of the tracks and the
   gameplay and track of every car's challenge. Original range 0x4d16a0-0x4d1d21. The challenge functions and
   parser_get_time_limit have FR2's names, the rest are ours. */

#include <math.h>
#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <debug.h>
#include <maths.h>
#include <linklist.h>
#include <file_tag.h>
#include <gametype.h>
#include <parser.h>

#define GAME_POOL_DIFFICULTY 0x24
#define GAME_POOL_PARSER 0x35
#define NAME_LENGTH 32
#define TRACK_NAME_LENGTH 16

/* Known members only, see db_car.c. */
typedef struct
{
	char data_0[0x33];
	char challenge_filename[16];
	char data_43[0x119];
	int challenge_theme_type;
} DATABASE_CAR;

extern LINKED_LIST *get_car_database(void);

void round_time(float *time);
float scale_time(float time, int difficulty);
void parser_build_challenge_ptrs_from_car_database(LINKED_LIST_ELEMENT *list_element);

float seconds_out_multipliers[3][2];
float driving_skills_multipliers[3][3];
float timeattack_multipliers[3];
CHALLENGE_INFO *challenge_info;

// FUNCTION: 0x4d16a0
void load_difficulty_multipliers(void)
{
	TAG_MEMORY_FILE *tag_file_ptr;
	int difficulty;
	int index;

	tag_file_ptr = load_game_tag_memory_file(GAME_POOL_DIFFICULTY, "diffmult\\seconds", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	for (difficulty = 1; difficulty < 4; difficulty++)
		for (index = 0; index < 2; index++)
			seconds_out_multipliers[difficulty - 1][index] = get_next_file_float(tag_file_ptr);
	close_game_tag_memory_file(GAME_POOL_DIFFICULTY, tag_file_ptr);
	tag_file_ptr = load_game_tag_memory_file(GAME_POOL_DIFFICULTY, "diffmult\\skills", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	for (difficulty = 1; difficulty < 4; difficulty++)
		for (index = 0; index < 3; index++)
			driving_skills_multipliers[difficulty - 1][index] = get_next_file_float(tag_file_ptr);
	close_game_tag_memory_file(GAME_POOL_DIFFICULTY, tag_file_ptr);
	tag_file_ptr = load_game_tag_memory_file(GAME_POOL_DIFFICULTY, "diffmult\\timeatta", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	for (difficulty = 1; difficulty < 4; difficulty++)
		timeattack_multipliers[difficulty - 1] = get_next_file_float(tag_file_ptr);
	close_game_tag_memory_file(GAME_POOL_DIFFICULTY, tag_file_ptr);
}

// FUNCTION: 0x4d17a0
float get_difficulty_multiplier(int game_type, int difficulty, int index)
{
	switch (game_type)
	{
		case GAME_TYPE_DRIVING_SKILLS:
			return driving_skills_multipliers[difficulty - 1][index - 1];
		case GAME_TYPE_SECONDS_OUT:
			return seconds_out_multipliers[difficulty - 1][index - 1];
		case GAME_TYPE_TIMEATTACK:
			return timeattack_multipliers[difficulty - 1];
	}
#line 132 "\fr3\source\parser\parser.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("There are no difficulty multipliers for this gameplay_type %s", game_type_names[game_type]);
	return 0;
}

// FUNCTION: 0x4d1830
void load_target_lap_times(void)
{
	DATABASE_TRACK *track_data = NULL;
	TAG_MEMORY_FILE *tag_file_ptr;
	char name[TRACK_NAME_LENGTH];

	tag_file_ptr = load_game_tag_memory_file(GAME_POOL_PARSER, "time\\time", 0, application_file_tags, NUMBER_OF_APPLICATION_FILE_TAGS);
	while (1)
	{
		int tag = get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_CAR_GROUP_TYPE:
			{
				int car_group = get_next_file_enum(tag_file_ptr, car_group_type_names, NUM_CAR_GROUP_TYPES);
				float base_time = get_next_file_float(tag_file_ptr);
				float time;

				track_data->target_lap_time[car_group][3] = scale_time(base_time, 3);
				round_time(&track_data->target_lap_time[car_group][3]);
				time = get_next_file_float(tag_file_ptr);
				if (time == 0.0f)
					time = scale_time(base_time, 2);
				track_data->target_lap_time[car_group][2] = time;
				round_time(&track_data->target_lap_time[car_group][2]);
				time = get_next_file_float(tag_file_ptr);
				if (time == 0.0f)
					time = scale_time(base_time, 1);
				track_data->target_lap_time[car_group][1] = time;
				round_time(&track_data->target_lap_time[car_group][1]);
				break;
			}
			case FILE_TAG_TRACK:
				get_next_file_word(tag_file_ptr, name, TRACK_NAME_LENGTH);
				track_data = get_database_track_data(name);
				break;
			case FILE_TAG_END:
				close_game_tag_memory_file(GAME_POOL_PARSER, tag_file_ptr);
				return;
			default:
#line 272 "\fr3\source\parser\parser.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown file tag %d", tag);
				break;
		}
	}
}

// FUNCTION: 0x4d19b0
float get_target_lap_time(DATABASE_TRACK *track_data, int car_group, int difficulty)
{
	return track_data->target_lap_time[car_group][difficulty];
}

/* To the nearest second. */
// FUNCTION: 0x4d19c0
void round_time(float *time)
{
	if (frac(*time) >= 0.5f)
		*time = (float)ceil(*time);
	else
		*time = (float)floor(*time);
}

// FUNCTION: 0x4d1a00
float scale_time(float time, int difficulty)
{
	return get_difficulty_multiplier(GAME_TYPE_TIMEATTACK, difficulty, 1) * time;
}

// FUNCTION: 0x4d1a30
float parser_get_time_limit(char *file_name, char *track_name, int difficulty)
{
	char name[NAME_LENGTH];
	char file_path[NAME_LENGTH];
	float time_limits[4];
	TAG_MEMORY_FILE *tag_file_ptr;
	int found;
	int eof;

	memset(time_limits, 0, sizeof(time_limits));
	safe_sprintf(file_path, NAME_LENGTH, "tuning\\%s", file_name);
	found = 0;
	eof = 0;
	tag_file_ptr = load_game_tag_memory_file(GAME_POOL_PARSER, file_path, 0, application_file_tags, NUMBER_OF_APPLICATION_FILE_TAGS);
	while (!eof)
	{
		int tag = get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			int loop;

			case FILE_TAG_TRACK:
				get_next_file_word(tag_file_ptr, name, NAME_LENGTH);
				if (strcmp(track_name, name) == 0)
				{
					if (found)
					{
#line 395 "\fr3\source\parser\parser.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Found two track entries %s with the same name in %s", track_name, file_name);
					}
					for (loop = 1; loop < 4; loop++)
					{
						found = 1;
						time_limits[loop] = get_next_file_float(tag_file_ptr);
					}
				}
				else
				{
					for (loop = 1; loop < 4; loop++)
						get_next_file_float(tag_file_ptr);
				}
				break;
			case FILE_TAG_END:
				eof = 1;
				break;
			default:
#line 434 "\fr3\source\parser\parser.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown file tag %d", tag);
				break;
		}
	}
	close_game_tag_memory_file(GAME_POOL_PARSER, tag_file_ptr);
	if (!found)
	{
#line 443 "\fr3\source\parser\parser.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Track %s not found in %s", track_name, file_name);
	}
	return time_limits[difficulty];
}

// FUNCTION: 0x4d1ba0
void initialise_challenge_ptr_array(void)
{
	LINKED_LIST *car_list = get_car_database();
	LINKED_LIST_ELEMENT *list_element;
	int size = get_linked_list_number_of_elements(car_list) * sizeof(CHALLENGE_INFO);

	challenge_info = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_PARSER), size, 0);
	memset(challenge_info, 0, size);
	list_element = car_list->first_element;
	while (list_element)
	{
		parser_build_challenge_ptrs_from_car_database(list_element);
		list_element = list_element->next;
	}
}

// FUNCTION: 0x4d1c00
void deinitialise_challenge_ptr_array(void)
{
	if (!challenge_info)
		return;
	safe_free(get_game_memory_pool(GAME_POOL_PARSER), challenge_info);
	challenge_info = NULL;
}

// FUNCTION: 0x4d1c30
CHALLENGE_INFO *get_challenge_info_array_ptr(int element_id)
{
	get_linked_list_number_of_elements(get_car_database());
	return &challenge_info[element_id];
}

// FUNCTION: 0x4d1c50
void parser_build_challenge_ptrs_from_car_database(LINKED_LIST_ELEMENT *list_element)
{
	CHALLENGE_INFO *info = get_challenge_info_array_ptr(list_element->element_id);
	DATABASE_CAR *car_data = (DATABASE_CAR *)(list_element + 1);
	TAG_MEMORY_FILE *tag_file_ptr;
	char buffer[NAME_LENGTH];

	if (car_data->challenge_theme_type <= 0)
		return;
	safe_sprintf(buffer, NAME_LENGTH, "gameplay\\%s", car_data->challenge_filename);
	tag_file_ptr = load_game_tag_memory_file(GAME_POOL_PARSER, buffer, 0, application_file_tags, NUMBER_OF_APPLICATION_FILE_TAGS);
	skip_to_next_file_tag(tag_file_ptr, FILE_TAG_GAMEPLAY, FILE_TAG_APPLICATION_DATABASE);
	get_next_file_word(tag_file_ptr, buffer, NAME_LENGTH);
	info->gameplay_data = get_database_gameplay_data(buffer);
	safe_memory_file_seek(tag_file_ptr->file, 0, 0);
	skip_to_next_file_tag(tag_file_ptr, FILE_TAG_TRACK, FILE_TAG_APPLICATION_DATABASE);
	get_next_file_word(tag_file_ptr, buffer, NAME_LENGTH);
	info->track_data = get_database_track_data(buffer);
	close_game_tag_memory_file(GAME_POOL_PARSER, tag_file_ptr);
}
