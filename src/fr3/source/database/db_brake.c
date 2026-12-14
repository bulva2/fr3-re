/* \fr3\source\database\db_brake.c - brake database, read from cars\brakdata.
   Original range 0x51ee50-0x51f087. Not in FR2: names ours, in the style of db_gearb.c. The two arrays are read
   from element 1 on (element 0 unused, likely an INVALID entry of a three-value enum). */

#include "database.h"

#define BRAKE_MEMORY_POOL 7

typedef struct DATABASE_BRAKE_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	float brake_speed;
	float brake_radius[3];
	float brake_max_force[3];
	float additional_braking;
} DATABASE_BRAKE_STRUCT;

typedef DATABASE_BRAKE_STRUCT DATABASE_BRAKE;

void destroy_brake_database_element(void *brake_data_ptr);
DATABASE_BRAKE *get_database_brake_data(char *name);
void copy_brake_data(DATABASE_BRAKE *current_brake, DATABASE_BRAKE *inherit_brake);

LINKED_LIST *new_brake_database = NULL;

// FUNCTION: 0x51ee50
void initialise_brake_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_BRAKE *current_brake;
	int index;
	char inherit_name[DATABASE_NAME_LENGTH];

	new_brake_database = create_linked_list("Brake Database", sizeof(DATABASE_BRAKE), destroy_brake_database_element,
		0, 0, 0, 0);
	index = 0;
	current_brake = NULL;
	file_ptr = load_game_tag_memory_file(BRAKE_MEMORY_POOL, "cars\\brakdata", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->size)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				LINKED_LIST_ELEMENT *new_element;

				case FILE_TAG_TYPE:
					new_element = create_linked_list_element(new_brake_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_brake_database, NULL);
					current_brake = (DATABASE_BRAKE *)(new_element + 1);
					get_next_file_string(file_ptr, current_brake->name, DATABASE_NAME_LENGTH);
					index++;
					break;
				case FILE_TAG_END:
					close_game_tag_memory_file(BRAKE_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(new_brake_database, 0);
					return;
				case FILE_TAG_INHERIT_TYPE:
					get_next_file_string(file_ptr, inherit_name, DATABASE_NAME_LENGTH);
					copy_brake_data(current_brake, get_database_brake_data(inherit_name));
					break;
				case FILE_TAG_BRAKE_SPEED:
					current_brake->brake_speed = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_BRAKE_RADIUS:
					current_brake->brake_radius[1] = get_next_file_float(file_ptr);
					current_brake->brake_radius[2] = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_BRAKE_MAX_FORCE:
					current_brake->brake_max_force[1] = get_next_file_float(file_ptr);
					current_brake->brake_max_force[2] = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_ADDITIONAL_BRAKING:
					current_brake->additional_braking = get_next_file_float(file_ptr);
					break;
				default:
#line 181 "\fr3\source\database\db_brake.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_BRAKE: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x51efe0
void deinitialise_brake_database(void)
{
	destroy_linked_list(new_brake_database);
}

// FUNCTION: 0x51eff0
void destroy_brake_database_element(void *brake_data_ptr)
{
}

// FUNCTION: 0x51f000
void copy_brake_data(DATABASE_BRAKE *current_brake, DATABASE_BRAKE *inherit_brake)
{
	current_brake->brake_speed = inherit_brake->brake_speed;
	memcpy(current_brake->brake_radius, inherit_brake->brake_radius, sizeof(current_brake->brake_radius));
	memcpy(current_brake->brake_max_force, inherit_brake->brake_max_force, sizeof(current_brake->brake_max_force));
	current_brake->additional_braking = inherit_brake->additional_braking;
}

// FUNCTION: 0x51f050
DATABASE_BRAKE *get_database_brake_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_brake_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_BRAKE *brake_data = (DATABASE_BRAKE *)(list_element + 1);
		if (!stricmp(brake_data->name, name))
			return brake_data;
	}
	return NULL;
}
