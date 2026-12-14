/* \fr3\source\database\db_tyre.c - tyre database, read from cars\tyredata.
   Original range 0x521e50-0x522757. Not in FR2; names ours (fields named after their file tags). */

#include <math.h>
#include "database.h"

#define TYRE_MEMORY_POOL 22
#define NUMBER_OF_TYRE_SAMPLE_TYPES 15
#define NUMBER_OF_SOUND_CURVE_POINTS 10
#define NUMBER_OF_LOAD_POINTS 10
#define NUMBER_OF_LATERAL_ROWS 10
#define NUMBER_OF_LATERAL_COLUMNS 21
#define NUMBER_OF_LONGITUDINAL_ROWS 9
#define NUMBER_OF_LONGITUDINAL_COLUMNS 11

#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

typedef float LONGITUDINAL_ROW[NUMBER_OF_LONGITUDINAL_COLUMNS];
typedef float LATERAL_ROW[NUMBER_OF_LATERAL_COLUMNS];

typedef struct TYRE_SOUND_INFO_STRUCT
{
	float unknown[NUMBER_OF_TYRE_SAMPLE_TYPES];
	float volume[NUMBER_OF_TYRE_SAMPLE_TYPES];
	float curve[NUMBER_OF_TYRE_SAMPLE_TYPES][NUMBER_OF_SOUND_CURVE_POINTS];
} TYRE_SOUND_INFO;

typedef struct DATABASE_TYRE_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	struct DATABASE_TYRE_STRUCT *parent;
	float road_magic_grip_number;
	float offroad_magic_grip_number;
	float wet_magic_grip_percentage;
	float tyre_grip_depth;
	float radius;
	float tyre_patch_length;
	float width;
	float mass;
	float one_over_mass;
	float one_over_radius;
	float rolling_resistance;
	LONGITUDINAL_ROW *longitudinal_combined_values;
	LATERAL_ROW *lateral_combined_values;
	float *vertical_load;
	float *camber_thrust;
	TYRE_SOUND_INFO *sound_info;
} DATABASE_TYRE_STRUCT;

typedef DATABASE_TYRE_STRUCT DATABASE_TYRE;

extern char *tyre_sample_type_names[];
extern void *get_game_memory_pool(int pool);
extern void *safe_malloc_aligned_memory(void *pool, int size, int align);
extern void safe_free(void *pool, void *memory);
extern TAG_MEMORY_FILE *load_tag_memory_file(void *pool, const char *filename, int file_type, char **application_enums,
	int number_of_application_enums);
extern void close_tag_memory_file(void *pool, TAG_MEMORY_FILE *file_ptr);

void destroy_tyre_database_element(void *tyre_data_ptr);
DATABASE_TYRE *get_database_tyre_data(char *name);
void copy_tyre_data(DATABASE_TYRE *current_tyre, DATABASE_TYRE *inherit_tyre);

LINKED_LIST *new_tyre_database = NULL;
float tyre_database_constant = 0.015f;
float magic_grip_scale = 1.0f;
float longitudinal_value = 1.0f;

// FUNCTION: 0x521e50
void initialise_tyre_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_TYRE *current_tyre;
	int index;
	LINKED_LIST_ELEMENT *new_element;
	char inherit_name[DATABASE_NAME_LENGTH];

	new_tyre_database = create_linked_list("Tyre Database", sizeof(DATABASE_TYRE), destroy_tyre_database_element,
		0, 0, 0, 0);
	index = 0;
	current_tyre = NULL;
	file_ptr = load_tag_memory_file(get_game_memory_pool(TYRE_MEMORY_POOL), "cars\\tyredata", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->size)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_TYPE:
					new_element = create_linked_list_element(new_tyre_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_tyre_database, NULL);
					index++;
					current_tyre = (DATABASE_TYRE *)(new_element + 1);
					get_next_file_string(file_ptr, current_tyre->name, DATABASE_NAME_LENGTH);
					break;
				case FILE_TAG_END:
					close_tag_memory_file(get_game_memory_pool(TYRE_MEMORY_POOL), file_ptr);
					set_linked_list_allowed_to_edit_flag(new_tyre_database, 0);
					return;
				case FILE_TAG_CAMBER_THRUST:
					current_tyre->camber_thrust = safe_malloc_aligned_memory(get_game_memory_pool(TYRE_MEMORY_POOL),
						NUMBER_OF_LOAD_POINTS * sizeof(float), 0);
					memset(current_tyre->camber_thrust, 0, NUMBER_OF_LOAD_POINTS * sizeof(float));
					for (index = 0; index < NUMBER_OF_LOAD_POINTS; index++)
					{
						int point = get_next_file_int(file_ptr);
						current_tyre->camber_thrust[point] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_INHERIT_TYPE:
				{
					DATABASE_TYRE *inherit_tyre;

					get_next_file_string(file_ptr, inherit_name, DATABASE_NAME_LENGTH);
					inherit_tyre = get_database_tyre_data(inherit_name);
					copy_tyre_data(current_tyre, inherit_tyre);
					current_tyre->parent = inherit_tyre;
					break;
				}
				case FILE_TAG_LATERAL_COMBINED_VALUES:
					current_tyre->lateral_combined_values = safe_malloc_aligned_memory(
						get_game_memory_pool(TYRE_MEMORY_POOL),
						NUMBER_OF_LATERAL_ROWS * NUMBER_OF_LATERAL_COLUMNS * sizeof(float), 0);
					memset(current_tyre->lateral_combined_values, 0,
						NUMBER_OF_LATERAL_ROWS * NUMBER_OF_LATERAL_COLUMNS * sizeof(float));
					for (index = 0; index < NUMBER_OF_LATERAL_ROWS; index++)
					{
						int column;

						for (column = 0; column < NUMBER_OF_LATERAL_COLUMNS; column++)
							current_tyre->lateral_combined_values[index][column] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_LONGITUDINAL_COMBINED_VALUES:
					current_tyre->longitudinal_combined_values = safe_malloc_aligned_memory(
						get_game_memory_pool(TYRE_MEMORY_POOL),
						NUMBER_OF_LONGITUDINAL_ROWS * NUMBER_OF_LONGITUDINAL_COLUMNS * sizeof(float), 0);
					memset(current_tyre->longitudinal_combined_values, 0,
						NUMBER_OF_LONGITUDINAL_ROWS * NUMBER_OF_LONGITUDINAL_COLUMNS * sizeof(float));
					for (index = 0; index < NUMBER_OF_LONGITUDINAL_ROWS; index++)
					{
						int column;

						current_tyre->longitudinal_combined_values[index][0] = get_next_file_float(file_ptr);
						for (column = 1; column < NUMBER_OF_LONGITUDINAL_COLUMNS; column++)
							current_tyre->longitudinal_combined_values[index][column] = longitudinal_value =
								get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_MASS:
					current_tyre->mass = get_next_file_float(file_ptr);
					current_tyre->one_over_mass = 1.0f / current_tyre->mass;
					break;
				case FILE_TAG_OFFROAD_MAGIC_GRIP_NUMBER:
					current_tyre->offroad_magic_grip_number = get_next_file_float(file_ptr);
					current_tyre->offroad_magic_grip_number *= magic_grip_scale;
					break;
				case FILE_TAG_RADIUS:
					current_tyre->radius = get_next_file_float(file_ptr);
					current_tyre->one_over_radius = 1.0f / current_tyre->radius;
					break;
				case FILE_TAG_ROAD_MAGIC_GRIP_NUMBER:
					current_tyre->road_magic_grip_number = get_next_file_float(file_ptr);
					current_tyre->road_magic_grip_number *= magic_grip_scale;
					break;
				case FILE_TAG_ROLLING_RESISTANCE:
					current_tyre->rolling_resistance = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SOUND_INFO:
				{
					int type;

					if (!current_tyre->sound_info)
					{
						TYRE_SOUND_INFO *sound_info = safe_malloc_aligned_memory(get_game_memory_pool(TYRE_MEMORY_POOL),
							sizeof(TYRE_SOUND_INFO), 0);
						memset(sound_info, 0, sizeof(TYRE_SOUND_INFO));
						current_tyre->sound_info = sound_info;
					}
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					type = get_next_file_enum(file_ptr, tyre_sample_type_names, NUMBER_OF_TYRE_SAMPLE_TYPES);
					if (get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE) != FILE_TAG_VALUE)
					{
						int copy_type = get_next_file_enum(file_ptr, tyre_sample_type_names, NUMBER_OF_TYRE_SAMPLE_TYPES);
						memcpy(current_tyre->sound_info->curve[type], current_tyre->sound_info->curve[copy_type],
							sizeof(current_tyre->sound_info->curve[type]));
						current_tyre->sound_info->volume[type] = current_tyre->sound_info->volume[copy_type];
					}
					else
					{
						int number_of_points = get_next_file_int(file_ptr);
						int i;

						for (i = 0; i < number_of_points; i++)
						{
							int point = get_next_file_int(file_ptr);
							current_tyre->sound_info->curve[type][point] = get_next_file_float(file_ptr);
						}
						get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
						current_tyre->sound_info->volume[type] = get_next_file_float(file_ptr);
					}
					break;
				}
				case FILE_TAG_TYRE_GRIP_DEPTH:
					current_tyre->tyre_grip_depth = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_TYRE_PATCH_LENGTH:
					current_tyre->tyre_patch_length = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_VERTICAL_LOAD:
					current_tyre->vertical_load = safe_malloc_aligned_memory(get_game_memory_pool(TYRE_MEMORY_POOL),
						NUMBER_OF_LOAD_POINTS * sizeof(float), 0);
					memset(current_tyre->vertical_load, 0, NUMBER_OF_LOAD_POINTS * sizeof(float));
					for (index = 0; index < NUMBER_OF_LOAD_POINTS; index++)
					{
						int point = get_next_file_int(file_ptr);
						current_tyre->vertical_load[point] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_WET_MAGIC_GRIP_PERCENTAGE:
					current_tyre->wet_magic_grip_percentage = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_WIDTH:
					current_tyre->width = get_next_file_float(file_ptr);
					break;
				default:
#line 394 "\fr3\source\database\db_tyre.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_TYRE: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x5223e0
void deinitialise_tyre_database(void)
{
	destroy_linked_list(new_tyre_database);
}

// FUNCTION: 0x5223f0
void destroy_tyre_database_element(void *tyre_data_ptr)
{
	DATABASE_TYRE *tyre = tyre_data_ptr;

	if (tyre->longitudinal_combined_values)
		safe_free(get_game_memory_pool(TYRE_MEMORY_POOL), tyre->longitudinal_combined_values);
	if (tyre->lateral_combined_values)
		safe_free(get_game_memory_pool(TYRE_MEMORY_POOL), tyre->lateral_combined_values);
	if (tyre->vertical_load)
		safe_free(get_game_memory_pool(TYRE_MEMORY_POOL), tyre->vertical_load);
	if (tyre->camber_thrust)
		safe_free(get_game_memory_pool(TYRE_MEMORY_POOL), tyre->camber_thrust);
	if (tyre->sound_info)
		safe_free(get_game_memory_pool(TYRE_MEMORY_POOL), tyre->sound_info);
}

// FUNCTION: 0x522480
float *get_tyre_vertical_load(DATABASE_TYRE *tyre)
{
	if (tyre->vertical_load)
		return tyre->vertical_load;
	while (1)
	{
		if (tyre->vertical_load)
			return tyre->vertical_load;
		tyre = tyre->parent;
	}
}

// FUNCTION: 0x5224a0
float *get_tyre_camber_thrust(DATABASE_TYRE *tyre)
{
	if (tyre->camber_thrust)
		return tyre->camber_thrust;
	while (1)
	{
		if (tyre->camber_thrust)
			return tyre->camber_thrust;
		tyre = tyre->parent;
	}
}

// FUNCTION: 0x5224c0
LONGITUDINAL_ROW *get_tyre_longitudinal_combined_values(DATABASE_TYRE *tyre)
{
	if (tyre->longitudinal_combined_values)
		return tyre->longitudinal_combined_values;
	while (1)
	{
		if (tyre->longitudinal_combined_values)
			return tyre->longitudinal_combined_values;
		tyre = tyre->parent;
	}
}

// FUNCTION: 0x5224e0
LATERAL_ROW *get_tyre_lateral_combined_values(DATABASE_TYRE *tyre)
{
	if (tyre->lateral_combined_values)
		return tyre->lateral_combined_values;
	while (1)
	{
		if (tyre->lateral_combined_values)
			return tyre->lateral_combined_values;
		tyre = tyre->parent;
	}
}

// FUNCTION: 0x522500
float *get_tyre_sound_curve(DATABASE_TYRE *tyre, int type)
{
	if (tyre->sound_info)
		return tyre->sound_info->curve[type];
	while (!tyre->sound_info)
		tyre = tyre->parent;
	return get_tyre_sound_curve(tyre, type);
}

// FUNCTION: 0x522540
TYRE_SOUND_INFO *get_tyre_sound_info(DATABASE_TYRE *tyre)
{
	if (tyre->sound_info)
		return tyre->sound_info;
	while (!tyre->sound_info)
		tyre = tyre->parent;
	return get_tyre_sound_info(tyre);
}

// FUNCTION: 0x522560
float calculate_tyre_patch_grip(DATABASE_TYRE *tyre, float x)
{
	float grip = tyre->tyre_patch_length * tyre->width;

	if (x != 0.0f)
	{
		float p = x * x;

		p = p * p * p;
		p = p * p * p;
		p = p * p * p;
		p *= p;
		grip = (float)fabs(p) * grip;
	}
	if (grip > 0.0f)
		return grip;
	return 0.0f;
}

// FUNCTION: 0x5225d0
float get_tyre_sound_value(DATABASE_TYRE *tyre, int type, float x)
{
	float *curve = get_tyre_sound_curve(tyre, type);
	float position;
	int point;
	float fraction;

	x *= (float)(NUMBER_OF_SOUND_CURVE_POINTS - 1);
	position = fabs(x);
	position = CLAMP(position, 0.0f, (float)(NUMBER_OF_SOUND_CURVE_POINTS - 1));
	point = position;
	point = CLAMP(point, 0, NUMBER_OF_SOUND_CURVE_POINTS - 2);
	fraction = position - point;
	fraction = CLAMP(fraction, 0.0f, 1.0f);
	return curve[point] + (curve[point + 1] - curve[point]) * fraction;
}

// FUNCTION: 0x5226c0
void copy_tyre_data(DATABASE_TYRE *current_tyre, DATABASE_TYRE *inherit_tyre)
{
	current_tyre->tyre_grip_depth = inherit_tyre->tyre_grip_depth;
	current_tyre->tyre_patch_length = inherit_tyre->tyre_patch_length;
	current_tyre->radius = inherit_tyre->radius;
	current_tyre->width = inherit_tyre->width;
	current_tyre->mass = inherit_tyre->mass;
	current_tyre->road_magic_grip_number = inherit_tyre->road_magic_grip_number;
	current_tyre->wet_magic_grip_percentage = inherit_tyre->wet_magic_grip_percentage;
	current_tyre->offroad_magic_grip_number = inherit_tyre->offroad_magic_grip_number;
	current_tyre->rolling_resistance = inherit_tyre->rolling_resistance;
	current_tyre->one_over_radius = inherit_tyre->one_over_radius;
	current_tyre->one_over_mass = inherit_tyre->one_over_mass;
}

// FUNCTION: 0x522710
DATABASE_TYRE *get_database_tyre_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_tyre_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_TYRE *tyre_data = (DATABASE_TYRE *)(list_element + 1);
		if (!stricmp(tyre_data->name, name))
			return tyre_data;
	}
	return NULL;
}

// FUNCTION: 0x522750
float get_tyre_database_constant(void)
{
	return tyre_database_constant;
}
