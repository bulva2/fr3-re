/* \fr3\source\database\db_tun.c - AI and gameplay tuning tables, read from tuning\*. Original range
   0x523d30-0x52427e. Not in FR2; all names ours. Each table holds, per named entry, three values for each car group. */

#include "database.h"

#define TUNING_MEMORY_POOL 21
#define TUNING_NAME_LENGTH 16
#define NUMBER_OF_TUNING_CAR_GROUPS 5
#define NUMBER_OF_TUNING_VALUES 3

typedef struct DATABASE_TUNING_STRUCT
{
	char name[TUNING_NAME_LENGTH];
	float values[NUMBER_OF_TUNING_CAR_GROUPS][NUMBER_OF_TUNING_VALUES];
} DATABASE_TUNING_STRUCT;

typedef DATABASE_TUNING_STRUCT DATABASE_TUNING;

extern char *car_group_type_names[];

void load_tuning_database(char *filename, LINKED_LIST *database);
float get_tuning_value(LINKED_LIST *database, char *name, int car_group, int index);
DATABASE_TUNING *get_database_tuning_data(char *name, LINKED_LIST *database);

LINKED_LIST *seconds_out_database = NULL;
LINKED_LIST *driving_skills_database = NULL;
LINKED_LIST *standard_ai_mod_database = NULL;
LINKED_LIST *racing_line_ai_mod_database = NULL;
LINKED_LIST *drafting_ai_mod_database = NULL;
LINKED_LIST *drafting_time_limits_database = NULL;
LINKED_LIST *overtake_ai_mod_database = NULL;
LINKED_LIST *overtake_time_limits_database = NULL;
LINKED_LIST *overtake_start_spacing_database = NULL;
LINKED_LIST *overtake_inrace_spacing_database = NULL;
LINKED_LIST *overtake_opponents_limits_database = NULL;

// FUNCTION: 0x523d30
void initialise_tuning_databases(void)
{
	seconds_out_database = create_linked_list("Seconds Out Tuning", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\seconds", seconds_out_database);
	driving_skills_database = create_linked_list("Driving Skills Tuning", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\skills", driving_skills_database);
	standard_ai_mod_database = create_linked_list("Standard AI Mod", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\aimod", standard_ai_mod_database);
	racing_line_ai_mod_database = create_linked_list("Racing Line AI Mod", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\rlmod", racing_line_ai_mod_database);
	drafting_ai_mod_database = create_linked_list("Drafting AI Mod", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\drmod", drafting_ai_mod_database);
	drafting_time_limits_database = create_linked_list("Drafting Time Limits", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\drtime", drafting_time_limits_database);
	overtake_ai_mod_database = create_linked_list("Overtake AI Mod", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\otmod", overtake_ai_mod_database);
	overtake_time_limits_database = create_linked_list("Overtake Time Limits", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\ot_time", overtake_time_limits_database);
	overtake_start_spacing_database = create_linked_list("Overtake Start Spacing", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\otspc1", overtake_start_spacing_database);
	overtake_inrace_spacing_database = create_linked_list("Overtake Inrace Spacing", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\otspc2", overtake_inrace_spacing_database);
	overtake_opponents_limits_database = create_linked_list("Overtake Num Opponents Limits", sizeof(DATABASE_TUNING), NULL, 0, 0, 0, 0);
	load_tuning_database("tuning\\otlimit", overtake_opponents_limits_database);
}

// FUNCTION: 0x523f10
void load_tuning_database(char *filename, LINKED_LIST *database)
{
	TAG_MEMORY_FILE *file_ptr;
	int index = 0;
	LINKED_LIST_ELEMENT *last_element = NULL;
	DATABASE_TUNING *current_tuning = NULL;

	file_ptr = load_game_tag_memory_file(TUNING_MEMORY_POOL, filename, 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->size)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_CAR_GROUP_TYPE:
				{
					int car_group = get_next_file_enum(file_ptr, car_group_type_names, 6);
					int i;

					for (i = 1; i < 4; i++)
						current_tuning->values[car_group - 1][i - 1] = get_next_file_float(file_ptr);
					break;
				}
				case FILE_TAG_TRACK:
				{
					LINKED_LIST_ELEMENT *new_element = create_linked_list_element(database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, database, last_element);
					last_element = new_element;
					current_tuning = (DATABASE_TUNING *)(new_element + 1);
					get_next_file_string(file_ptr, current_tuning->name, TUNING_NAME_LENGTH);
					index++;
					break;
				}
				case FILE_TAG_END:
					close_game_tag_memory_file(TUNING_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(database, 0);
					return;
				default:
#line 249 "\fr3\source\database\db_tun.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_gameplay: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x524030
void deinitialise_tuning_databases(void)
{
	destroy_linked_list(seconds_out_database);
	destroy_linked_list(driving_skills_database);
	destroy_linked_list(standard_ai_mod_database);
	destroy_linked_list(racing_line_ai_mod_database);
	destroy_linked_list(drafting_ai_mod_database);
	destroy_linked_list(drafting_time_limits_database);
	destroy_linked_list(overtake_ai_mod_database);
	destroy_linked_list(overtake_time_limits_database);
	destroy_linked_list(overtake_start_spacing_database);
	destroy_linked_list(overtake_inrace_spacing_database);
	destroy_linked_list(overtake_opponents_limits_database);
}

// FUNCTION: 0x5240a0
float get_seconds_out_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(seconds_out_database, name, car_group, index);
}

// FUNCTION: 0x5240c0
float get_driving_skills_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(driving_skills_database, name, car_group, index);
}

// FUNCTION: 0x5240e0
float get_standard_ai_mod_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(standard_ai_mod_database, name, car_group, index);
}

// FUNCTION: 0x524100
float get_racing_line_ai_mod_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(racing_line_ai_mod_database, name, car_group, index);
}

// FUNCTION: 0x524120
float get_drafting_ai_mod_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(drafting_ai_mod_database, name, car_group, index);
}

// FUNCTION: 0x524140
float get_drafting_time_limits_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(drafting_time_limits_database, name, car_group, index);
}

// FUNCTION: 0x524160
float get_overtake_ai_mod_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(overtake_ai_mod_database, name, car_group, index);
}

// FUNCTION: 0x524180
float get_overtake_time_limits_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(overtake_time_limits_database, name, car_group, index);
}

// FUNCTION: 0x5241a0
float get_overtake_start_spacing_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(overtake_start_spacing_database, name, car_group, index);
}

// FUNCTION: 0x5241c0
float get_overtake_inrace_spacing_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(overtake_inrace_spacing_database, name, car_group, index);
}

// FUNCTION: 0x5241e0
float get_overtake_opponents_limits_tuning_value(char *name, int car_group, int index)
{
	return get_tuning_value(overtake_opponents_limits_database, name, car_group, index);
}

// FUNCTION: 0x524200
float get_tuning_value(LINKED_LIST *database, char *name, int car_group, int index)
{
	char tuning_name[TUNING_NAME_LENGTH];

	safe_strcpy(tuning_name, TUNING_NAME_LENGTH, name);
	return get_database_tuning_data(tuning_name, database)->values[car_group - 1][index - 1];
}

// FUNCTION: 0x524250
DATABASE_TUNING *get_database_tuning_data(char *name, LINKED_LIST *database)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_TUNING *tuning_data = (DATABASE_TUNING *)(list_element + 1);
		if (!stricmp(tuning_data->name, name))
			return tuning_data;
	}
	return NULL;
}
