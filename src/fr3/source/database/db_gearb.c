/* \fr3\source\database\db_gearb.c - gearbox database, read from cars\geardata.
   Original range 0x521850-0x521b37. Names from FR2 (db_gearb.c); FR3 adds torque_shift to the struct. */

#include "database.h"

#define GEARBOX_MEMORY_POOL 15

typedef struct DATABASE_GEARBOX_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	float clutch_speed;
	float clutch_max_power;
	float torque_shift;
	float drive_split;
	int transmission_type;
	int diff_type;
	int drive_type;
	char anti_wheelspin;
	char anti_wheelskid;
} DATABASE_GEARBOX_STRUCT;

typedef DATABASE_GEARBOX_STRUCT DATABASE_GEARBOX;

void destroy_gearbox_database_element(void *gearbox_data_ptr);
DATABASE_GEARBOX *get_database_gearbox_data(char *name);
void copy_gearbox_data(DATABASE_GEARBOX *current_gearbox, DATABASE_GEARBOX *inherit_gearbox);

char *gearbox_type_names[] =
{
	"GEARBOX_TYPE_INVALID",
	"GEARBOX_TYPE_COUPE_49",
	"GEARBOX_TYPE_FOCUS_SVT",
	"GEARBOX_TYPE_OFFROAD",
	"GEARBOX_TYPE_ROAD",
	"GEARBOX_TYPE_TRACK",
	"NUM_GEARBOX_TYPES"
};

char *transmission_type_names[] =
{
	"NONE",
	"AUTOMATIC",
	"MANUAL",
	"NUM_TRANSMISSION_TYPES"
};

char *drive_type_names[] =
{
	"NONE",
	"FRONT_WHEELS",
	"REAR_WHEELS",
	"ALL_WHEELS",
	"NUM_DRIVE_TYPES"
};

char *diff_type_names[] =
{
	"NONE",
	"LOCKED",
	"TORSON",
	"QUAIFE",
	"NUM_DIFF_TYPES"
};

LINKED_LIST *new_gearbox_database = NULL;

// FUNCTION: 0x521850
void initialise_gearbox_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_GEARBOX *current_gearbox;
	int index;
	char inherit_name[DATABASE_NAME_LENGTH];

	new_gearbox_database = create_linked_list("Gearbox Database", sizeof(DATABASE_GEARBOX), destroy_gearbox_database_element,
		0, 0, 0, 0);
	index = 0;
	current_gearbox = NULL;
	file_ptr = load_game_tag_memory_file(GEARBOX_MEMORY_POOL, "cars\\geardata", 0, application_file_tags,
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
					new_element = create_linked_list_element(new_gearbox_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_gearbox_database, NULL);
					current_gearbox = (DATABASE_GEARBOX *)(new_element + 1);
					get_next_file_string(file_ptr, current_gearbox->name, DATABASE_NAME_LENGTH);
					index++;
					break;
				case FILE_TAG_END:
					close_game_tag_memory_file(GEARBOX_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(new_gearbox_database, 0);
					return;
				case FILE_TAG_INHERIT_TYPE:
					get_next_file_string(file_ptr, inherit_name, DATABASE_NAME_LENGTH);
					copy_gearbox_data(current_gearbox, get_database_gearbox_data(inherit_name));
					break;
				case FILE_TAG_CLUTCH_SPEED:
					current_gearbox->clutch_speed = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_CLUTCH_MAX_POWER:
					current_gearbox->clutch_max_power = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_TORQUE_SHIFT:
					current_gearbox->torque_shift = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_DRIVE_SPLIT:
					current_gearbox->drive_split = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_TRANSMISSION_TYPE:
					current_gearbox->transmission_type = get_next_file_enum(file_ptr, transmission_type_names, 4);
					break;
				case FILE_TAG_DIFF_TYPE:
					current_gearbox->diff_type = get_next_file_enum(file_ptr, diff_type_names, 4);
					break;
				case FILE_TAG_DRIVE_TYPE:
					current_gearbox->drive_type = get_next_file_enum(file_ptr, drive_type_names, 4);
					break;
				case FILE_TAG_ANTI_WHEELSPIN:
					current_gearbox->anti_wheelspin = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_ANTI_WHEELSKID:
					current_gearbox->anti_wheelskid = get_next_file_float(file_ptr);
					break;
				default:
#line 229 "\fr3\source\database\db_gearb.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_GEARBOX: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x521a80
void deinitialise_gearbox_database(void)
{
	destroy_linked_list(new_gearbox_database);
}

// FUNCTION: 0x521a90
void destroy_gearbox_database_element(void *gearbox_data_ptr)
{
}

// FUNCTION: 0x521aa0
void copy_gearbox_data(DATABASE_GEARBOX *current_gearbox, DATABASE_GEARBOX *inherit_gearbox)
{
	current_gearbox->torque_shift = inherit_gearbox->torque_shift;
	current_gearbox->clutch_speed = inherit_gearbox->clutch_speed;
	current_gearbox->clutch_max_power = inherit_gearbox->clutch_max_power;
	current_gearbox->drive_split = inherit_gearbox->drive_split;
	current_gearbox->transmission_type = inherit_gearbox->transmission_type;
	current_gearbox->diff_type = inherit_gearbox->diff_type;
	current_gearbox->drive_type = inherit_gearbox->drive_type;
	current_gearbox->anti_wheelspin = inherit_gearbox->anti_wheelspin;
	current_gearbox->anti_wheelskid = inherit_gearbox->anti_wheelskid;
}

// FUNCTION: 0x521ae0
DATABASE_GEARBOX *get_database_gearbox_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_gearbox_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_GEARBOX *gearbox_data = (DATABASE_GEARBOX *)(list_element + 1);
		if (!stricmp(gearbox_data->name, name))
			return gearbox_data;
	}
	return NULL;
}
