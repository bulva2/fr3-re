/* \fr3\source\database\db_comp.c - competition database, read from comp.
   Original range 0x51fd50-0x5200a8. Not in FR2: names ours, in the style of db_gearb.c. Competition ids come from a
   counter that starts at 1, and each new competition goes after the previous one. */

#include "database.h"

#define COMPETITION_MEMORY_POOL 11
#define COMPETITION_NAME_LENGTH 32
#define COMPETITION_FILENAME_LENGTH 16
#define MAX_COMPETITION_CARS 5
#define MAX_COMPETITION_TRACKS 6

typedef struct DATABASE_COMPETITION_STRUCT
{
	int id;
	char name[COMPETITION_NAME_LENGTH];
	char icon_filename[COMPETITION_FILENAME_LENGTH];
	char cup_filename[COMPETITION_FILENAME_LENGTH];
	int text;
	struct DATABASE_CAR_STRUCT *car_type;
	struct DATABASE_CAR_STRUCT *cars[MAX_COMPETITION_CARS];
	int tracks[MAX_COMPETITION_TRACKS];
	int number_of_cars;
	int number_of_tracks;
	int track_laps[MAX_COMPETITION_TRACKS];
	int difficulty_level;
	int track_game_types[MAX_COMPETITION_TRACKS];
	int speech_type;
} DATABASE_COMPETITION_STRUCT;

typedef DATABASE_COMPETITION_STRUCT DATABASE_COMPETITION;

int next_competition_id = 1;
LINKED_LIST *new_competition_database = NULL;

// FUNCTION: 0x51fd50
void initialise_competition_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_COMPETITION *current_competition;
	LINKED_LIST_ELEMENT *last_element;
	int number_of_cars;
	int number_of_tracks;
	char buffer[256];
	wchar_t wbuffer[256];

	number_of_cars = 0;
	number_of_tracks = 0;
	new_competition_database = create_linked_list("Competition Database", sizeof(DATABASE_COMPETITION), NULL,
		0, 0, 0, 0);
	current_competition = NULL;
	last_element = NULL;
	file_ptr = load_game_tag_memory_file(COMPETITION_MEMORY_POOL, "comp", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	while (1)
	{
		int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
		switch (tag)
		{
			LINKED_LIST_ELEMENT *new_element;

			case FILE_TAG_NAME:
				new_element = create_linked_list_element(new_competition_database, next_competition_id, 0, 0);
				insert_linked_list_element_into_linked_list(new_element, new_competition_database, last_element);
				current_competition = (DATABASE_COMPETITION *)(new_element + 1);
				last_element = new_element;
				current_competition->id = next_competition_id;
				next_competition_id++;
				get_next_file_word(file_ptr, current_competition->name, COMPETITION_NAME_LENGTH);
				number_of_cars = 0;
				number_of_tracks = 0;
				break;
			case FILE_TAG_END:
				close_game_tag_memory_file(COMPETITION_MEMORY_POOL, file_ptr);
				set_linked_list_allowed_to_edit_flag(new_competition_database, 0);
				return;
			case FILE_TAG_TYPE:
				get_next_file_word(file_ptr, buffer, 256);
				char_to_wchar(wbuffer, (unsigned char *)buffer);
				current_competition->text = get_enum_from_unicode_string(wbuffer, text_enum_names, NUMBER_OF_TEXT_ENUMS);
				if (!current_competition->text)
				{
#line 144 "\fr3\source\database\db_comp.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find text enum");
				}
				break;
			case FILE_TAG_ICON_FILENAME:
				get_next_file_word(file_ptr, current_competition->icon_filename, COMPETITION_FILENAME_LENGTH);
				break;
			case FILE_TAG_CUP_FILENAME:
				get_next_file_word(file_ptr, current_competition->cup_filename, COMPETITION_FILENAME_LENGTH);
				break;
			case FILE_TAG_CAR_TYPE:
				get_next_file_word(file_ptr, buffer, 256);
				current_competition->car_type = get_database_car_data(buffer);
				break;
			case FILE_TAG_CAR:
				get_next_file_word(file_ptr, buffer, 256);
				current_competition->cars[number_of_cars] = get_database_car_data(buffer);
				number_of_cars++;
				current_competition->number_of_cars = number_of_cars;
				break;
			case FILE_TAG_TRACK:
				get_next_file_word(file_ptr, buffer, 256);
				current_competition->tracks[number_of_tracks] = (int)get_database_track_data(buffer);
				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				current_competition->track_laps[number_of_tracks] = get_next_file_int(file_ptr);
				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				current_competition->track_game_types[number_of_tracks] = get_next_file_enum(file_ptr, game_type_names, NUM_GAME_TYPES);
				number_of_tracks++;
				current_competition->number_of_tracks = number_of_tracks;
				break;
			case FILE_TAG_DIFFICULTY_LEVEL:
				current_competition->difficulty_level = get_next_file_enum(file_ptr, difficulty_level_type_names, 4);
				break;
			case FILE_TAG_SPEECH_TYPE:
				current_competition->speech_type = get_next_file_enum(file_ptr, speech_event_type_names, NUM_SPEECH_EVENT_TYPES);
				break;
			default:
#line 259 "\fr3\source\database\db_comp.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("DB_competition: unknown data file tag %d", tag);
				break;
		}
	}
}

// FUNCTION: 0x520040
void deinitialise_competition_database(void)
{
	destroy_linked_list(new_competition_database);
}

// FUNCTION: 0x520050
LINKED_LIST *get_competition_database(void)
{
	return new_competition_database;
}

// FUNCTION: 0x520060
int get_number_of_competitions(void)
{
	return get_linked_list_number_of_elements(new_competition_database);
}

// FUNCTION: 0x520070
DATABASE_COMPETITION *get_database_competition_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_competition_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_COMPETITION *competition_data = (DATABASE_COMPETITION *)(list_element + 1);
		if (!stricmp(competition_data->name, name))
			return competition_data;
	}
	return NULL;
}
