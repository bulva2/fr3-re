/* \fr3\source\database\db_crsnd.c - car (engine) sound database, read from engsnd and saved back to
   data\ascii\engsnd.dat. Original range 0x5200b0-0x520925. Not in FR2; names ours. */

#include "database.h"

#define CAR_SOUND_MEMORY_POOL 10
#define CAR_SOUND_NAME_LENGTH 64
#define NUMBER_OF_VOLUME_BALANCE_MODES 5
#define NUMBER_OF_EDIT_POINTS 5
#define NUMBER_OF_ENGINE_SAMPLE_TYPES 10
#define FIRST_NON_LOOPED_SAMPLE_TYPE 6
#define HALF_PI 1.5707964f

typedef struct CAR_SOUND_SAMPLE_STRUCT
{
	int type;
	float rpm_to_hz;
	float start_rpm;
	float max_volume;
	float edit_points[NUMBER_OF_EDIT_POINTS];
	struct CAR_SOUND_SAMPLE_STRUCT *next;
	struct CAR_SOUND_SAMPLE_STRUCT *prev;
} CAR_SOUND_SAMPLE;

typedef struct DATABASE_CAR_SOUND_STRUCT
{
	char bank[CAR_SOUND_NAME_LENGTH];
	char name[CAR_SOUND_NAME_LENGTH];
	float engine_pitch_modifier;
	float crossfade[NUMBER_OF_VOLUME_BALANCE_MODES][NUMBER_OF_VOLUME_BALANCE_MODES];
	CAR_SOUND_SAMPLE *samples;
} DATABASE_CAR_SOUND_STRUCT;

typedef DATABASE_CAR_SOUND_STRUCT DATABASE_CAR_SOUND;

extern double sin(double x);
extern double cos(double x);
#pragma intrinsic(sin, cos)

extern char *volume_balance_mode_names[];
extern char *engine_sample_type_names[];
extern void *get_game_memory_pool(int pool);
extern void *safe_malloc_aligned_memory(void *pool, int size, int align);
extern void safe_free(void *pool, void *memory);
extern TAG_MEMORY_FILE *load_tag_memory_file(void *pool, const char *filename, int file_type, char **application_enums,
	int number_of_application_enums);
extern void close_tag_memory_file(void *pool, TAG_MEMORY_FILE *file_ptr);
extern void *safe_fopen(const char *filename, const char *mode);
extern int safe_fclose(void *fp);
extern void write_file_separator(void *fp);
extern void write_file_tabs(void *fp, int count);
extern void write_file_tag(void *fp, char **tags, int tag);
extern void write_file_float(void *fp, float value);
extern void write_file_string(void *fp, char *string);
extern void write_file_enum(void *fp, char **names, int value);
extern void write_file_comment(void *fp, char *string);

void destroy_car_sound_database_element(void *car_sound_data_ptr);
float calculate_crossfade_volume(float x, float *points, int squared);

LINKED_LIST *new_car_sound_database = NULL;

// FUNCTION: 0x5200b0
void initialise_car_sound_database(void)
{
	CAR_SOUND_SAMPLE *sample;
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_CAR_SOUND *current_sound;
	int index;

	new_car_sound_database = create_linked_list("Car Sound Database", sizeof(DATABASE_CAR_SOUND),
		destroy_car_sound_database_element, 0, 0, 0, 0);
	index = 0;
	current_sound = NULL;
	file_ptr = load_tag_memory_file(get_game_memory_pool(CAR_SOUND_MEMORY_POOL), "engsnd", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_BANK:
					get_next_file_string(file_ptr, current_sound->bank, CAR_SOUND_NAME_LENGTH);
					break;
				case FILE_TAG_CROSSFADE_INFO:
				{
					int mode;
					int i;

					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					mode = get_next_file_enum(file_ptr, volume_balance_mode_names, NUMBER_OF_VOLUME_BALANCE_MODES);
					for (i = 1; i < NUMBER_OF_VOLUME_BALANCE_MODES; i++)
						current_sound->crossfade[mode][i] = get_next_file_float(file_ptr);
					break;
				}
				case FILE_TAG_ENGINE_PITCH_MODIFIER:
					current_sound->engine_pitch_modifier = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_NAME:
				{
					LINKED_LIST_ELEMENT *new_element = create_linked_list_element(new_car_sound_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_car_sound_database, NULL);
					current_sound = (DATABASE_CAR_SOUND *)(new_element + 1);
					get_next_file_string(file_ptr, current_sound->name, CAR_SOUND_NAME_LENGTH);
					index++;
					break;
				}
				case FILE_TAG_END:
					close_tag_memory_file(get_game_memory_pool(CAR_SOUND_MEMORY_POOL), file_ptr);
					set_linked_list_allowed_to_edit_flag(new_car_sound_database, 0);
					return;
				case FILE_TAG_SOUND_INFO:
				{
					int i;

					sample = safe_malloc_aligned_memory(get_game_memory_pool(CAR_SOUND_MEMORY_POOL), sizeof(CAR_SOUND_SAMPLE), 0);
					memset(sample, 0, sizeof(CAR_SOUND_SAMPLE));
					if (current_sound->samples)
					{
						sample->next = current_sound->samples;
						current_sound->samples->prev = sample;
					}
					current_sound->samples = sample;
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					sample->type = get_next_file_enum(file_ptr, engine_sample_type_names, NUMBER_OF_ENGINE_SAMPLE_TYPES);
					if (get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE) == FILE_TAG_SOUND_SAMPLE_EDIT_POINTS)
					{
						for (i = 1; i < NUMBER_OF_EDIT_POINTS; i++)
							sample->edit_points[i] = get_next_file_float(file_ptr);
						get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					}
					else
					{
						sample->edit_points[1] = 0.0f;
						sample->edit_points[2] = 0.0f;
						sample->edit_points[3] = 1.0f;
						sample->edit_points[4] = 1.0f;
					}
					sample->start_rpm = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					sample->rpm_to_hz = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					sample->max_volume = get_next_file_float(file_ptr);
					break;
				}
				default:
#line 249 "\fr3\source\database\db_crsnd.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x520350
void deinitialise_car_sound_database(void)
{
	destroy_linked_list(new_car_sound_database);
}

// FUNCTION: 0x520360
void destroy_car_sound_database_element(void *car_sound_data_ptr)
{
	DATABASE_CAR_SOUND *car_sound_data = car_sound_data_ptr;
	CAR_SOUND_SAMPLE *sample = car_sound_data->samples;

	while (sample)
	{
		CAR_SOUND_SAMPLE *current = sample;

		sample = sample->next;
		safe_free(get_game_memory_pool(CAR_SOUND_MEMORY_POOL), current);
	}
}

// FUNCTION: 0x520390
DATABASE_CAR_SOUND *get_database_car_sound_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_car_sound_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_CAR_SOUND *car_sound_data = (DATABASE_CAR_SOUND *)(list_element + 1);
		if (!stricmp(car_sound_data->name, name))
			return car_sound_data;
	}
	return NULL;
}

// FUNCTION: 0x5203d0
float get_car_sound_sample_volume(CAR_SOUND_SAMPLE *sample, float rpm)
{
	float volume = calculate_crossfade_volume(rpm, sample->edit_points, 0);

	volume *= sample->max_volume;
	return volume;
}

// FUNCTION: 0x520400
float calculate_crossfade_volume(float x, float *points, int squared)
{
	float scale;
	float range;
	float volume;
	float t;
	float c;	/* clamped t */

	if (x < points[2])
	{
		range = points[2] - points[1];
		if (range > 0.0f)
		{
			scale = 1.0f / range;
			t = scale * (x - points[1]);
		}
		else
			t = 0.0f;
		c = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
		volume = sin(c * HALF_PI);
	}
	else if (x < points[3])
		volume = 1.0f;
	else if (x <= points[4])
	{
		range = points[4] - points[3];
		if (range > 0.0f)
		{
			scale = 1.0f / range;
			t = scale * (x - points[3]);
		}
		else
			t = 0.0f;
		c = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
		volume = cos(c * HALF_PI);
	}
	else
		volume = 0.0f;
	if (squared)
		volume *= volume;
	return volume;
}

// FUNCTION: 0x520570
void set_car_sound_sample_edit_point(DATABASE_CAR_SOUND *car_sound_data, int type, int index, float value)
{
	CAR_SOUND_SAMPLE *sample;

	for (sample = car_sound_data->samples; sample; sample = sample->next)
	{
		if (sample->type == type)
		{
			sample->edit_points[index] = value;
			return;
		}
	}
}

// FUNCTION: 0x5205a0
CAR_SOUND_SAMPLE *get_car_sound_sample(DATABASE_CAR_SOUND *car_sound_data, int type)
{
	CAR_SOUND_SAMPLE *sample;

	for (sample = car_sound_data->samples; sample; sample = sample->next)
	{
		if (sample->type == type)
			return sample;
	}
	return NULL;
}

// FUNCTION: 0x5205c0
float *get_car_sound_sample_edit_points(DATABASE_CAR_SOUND *car_sound_data, int type)
{
	CAR_SOUND_SAMPLE *sample;

	for (sample = car_sound_data->samples; sample; sample = sample->next)
	{
		if (sample->type == type)
			return sample->edit_points;
	}
	return NULL;
}

// FUNCTION: 0x5205e0
float get_car_sound_sample_max_volume(DATABASE_CAR_SOUND *car_sound_data, int type)
{
	CAR_SOUND_SAMPLE *sample;

	for (sample = car_sound_data->samples; sample; sample = sample->next)
	{
		if (sample->type == type)
			return sample->max_volume;
	}
	return 0.0f;
}

// FUNCTION: 0x520620
void set_car_sound_sample_max_volume(DATABASE_CAR_SOUND *car_sound_data, int type, float max_volume)
{
	CAR_SOUND_SAMPLE *sample;

	for (sample = car_sound_data->samples; sample; sample = sample->next)
	{
		if (sample->type == type)
		{
			sample->max_volume = max_volume;
			return;
		}
	}
}

// FUNCTION: 0x520650
void save_car_sound_database(void)
{
	void *fp;
	LINKED_LIST_ELEMENT *list_element;

	fp = safe_fopen("data\\ascii\\engsnd.dat", "w+");
	for (list_element = new_car_sound_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_CAR_SOUND *car_sound_data = (DATABASE_CAR_SOUND *)(list_element + 1);
		CAR_SOUND_SAMPLE *sample;
		int mode;

		write_file_separator(fp);
		write_file_tabs(fp, 1);
		write_file_tag(fp, application_file_tags, FILE_TAG_NAME);
		write_file_string(fp, car_sound_data->name);
		write_file_comment(fp, "menu_title");
		write_file_tabs(fp, 1);
		write_file_tag(fp, application_file_tags, FILE_TAG_BANK);
		write_file_string(fp, car_sound_data->bank);
		write_file_tabs(fp, 2);
		write_file_tag(fp, application_file_tags, FILE_TAG_ENGINE_PITCH_MODIFIER);
		write_file_float(fp, car_sound_data->engine_pitch_modifier);
		for (sample = car_sound_data->samples; sample; sample = sample->next)
		{
			write_file_tabs(fp, 2);
			write_file_tag(fp, application_file_tags, FILE_TAG_SOUND_INFO);
			write_file_tabs(fp, 1);
			write_file_tag(fp, application_file_tags, FILE_TAG_TYPE);
			write_file_enum(fp, engine_sample_type_names, sample->type);
			if (sample->type < FIRST_NON_LOOPED_SAMPLE_TYPE)
			{
				int i;

				write_file_tabs(fp, 1);
				write_file_tag(fp, application_file_tags, FILE_TAG_SOUND_SAMPLE_EDIT_POINTS);
				for (i = 1; i < NUMBER_OF_EDIT_POINTS; i++)
				{
					write_file_tabs(fp, 1);
					write_file_float(fp, sample->edit_points[i]);
				}
			}
			write_file_tabs(fp, 1);
			write_file_tag(fp, application_file_tags, FILE_TAG_START_RPM);
			write_file_float(fp, sample->start_rpm);
			write_file_tabs(fp, 1);
			write_file_tag(fp, application_file_tags, FILE_TAG_RPM_TO_HZ);
			write_file_float(fp, sample->rpm_to_hz);
			write_file_tabs(fp, 1);
			write_file_tag(fp, application_file_tags, FILE_TAG_SOUND_SAMPLE_MAX_VOLUME);
			write_file_float(fp, sample->max_volume);
		}
		for (mode = 1; mode < NUMBER_OF_VOLUME_BALANCE_MODES; mode++)
		{
			int i;

			write_file_tabs(fp, 2);
			write_file_tag(fp, application_file_tags, FILE_TAG_CROSSFADE_INFO);
			write_file_tabs(fp, 1);
			write_file_tag(fp, application_file_tags, FILE_TAG_TYPE);
			write_file_enum(fp, volume_balance_mode_names, mode);
			for (i = 1; i < NUMBER_OF_VOLUME_BALANCE_MODES; i++)
			{
				write_file_tabs(fp, 1);
				write_file_float(fp, car_sound_data->crossfade[mode][i]);
			}
		}
		write_file_tabs(fp, 2);
	}
	write_file_separator(fp);
	write_file_tag(fp, application_file_tags, FILE_TAG_END);
	write_file_tabs(fp, 1);
	write_file_separator(fp);
	safe_fclose(fp);
}
