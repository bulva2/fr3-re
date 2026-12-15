/* \fr3\source\database\db_car.c - car database, read from cars\cardata: ties the body, engine, gearbox, setup, tyre,
   brake, control and sound databases together. Original range 0x51f090-0x51fd48. Function names from FR2 (db_car.c);
   the two text enum lookups are FR3-only and named by us, like the struct fields (after their file tags). */

#include <gamepool.h>
#include "database.h"
#include "car_parts.h"
#include "surface.h"

#define CAR_MEMORY_POOL 9
#define CAR_NAME_LENGTH 32
#define CAR_FILENAME_LENGTH 16
#define LIVERY_NAME_LENGTH 16
#define TEXT_ENUM_NAME_LENGTH 64
#define MAX_CAR_LIVERIES 13
#define NUMBER_OF_LIVERY_TYPES 13
#define NUMBER_OF_CAR_GROUP_TYPES 6
#define NUMBER_OF_CHALLENGE_THEME_TYPES 8
#define NUMBER_OF_CAR_PERFORMANCE_TYPES 7
#define DRIVE_TYPE_FRONT_WHEELS 1
#define DRIVE_TYPE_REAR_WHEELS 2
#define DRIVE_TYPE_ALL_WHEELS 3
#define TRACK_SURFACE_TARMAC 41
#define METRES_PER_MILE 1609.0f
#define HOURS_PER_SECOND (1.0f / 3600.0f)
#define TWO_PI 6.2831855f

#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

typedef struct CAR_LIVERY_STRUCT
{
	char name[LIVERY_NAME_LENGTH];
	int type;
} CAR_LIVERY;

typedef struct DATABASE_CAR_STRUCT
{
	char car_id;
	char approved;
	char number_of_liveries;
	char name[CAR_NAME_LENGTH];
	char token_filename[CAR_FILENAME_LENGTH];
	char challenge_filename[CAR_FILENAME_LENGTH];
	int text_enum;
	int token_text_enum;
	int short_text_enum;
	CAR_LIVERY liveries[MAX_CAR_LIVERIES];
	int car_group_type;
	int time_car_group_type;
	int challenge_theme_type;
	int speech_type;
	float approximate_top_speed;
	float ai_lateral_grip_modifier;
	float camera_collision_sphere_radius;
	float performance[8];
	short model_year;
	DATABASE_BODY *body;
	struct DATABASE_BRAKE_STRUCT *brake;
	DATABASE_SETUP *setup;
	struct DATABASE_CAR_SOUND_STRUCT *sound;
	struct DATABASE_CONTROL_STRUCT *control;
	DATABASE_ENGINE *engine;
	DATABASE_GEARBOX *gearbox;
	int unknown;
	DATABASE_TYRE *front_tyre;
	DATABASE_TYRE *back_tyre;
} DATABASE_CAR_STRUCT;

typedef DATABASE_CAR_STRUCT DATABASE_CAR;

extern char *car_group_type_names[];
extern char *challenge_theme_type_names[];
extern char *livery_type_names[];
extern int data_594888;
extern float data_5948c0;
extern struct DATABASE_BRAKE_STRUCT *get_database_brake_data(char *name);
extern struct DATABASE_CAR_SOUND_STRUCT *get_database_car_sound_data(char *name);
extern struct DATABASE_CONTROL_STRUCT *get_database_control_data(char *name);
extern float func_42b780(VECTOR *a, VECTOR *b);

void destroy_car_database_element(void *car_data_ptr);
float get_car_data_final_drive_ratio_for_given_top_speed(DATABASE_CAR *car_data, float top_speed);

LINKED_LIST *new_car_database = NULL;

char *car_performance_type_names[] =
{
	"CAR_PERFORMANCE_INVALID",
	"ACCELERATION",
	"BHP",
	"AGILITY",
	"SPEED",
	"WEIGHT",
	"WEIGHT_IN_KILOS"
};

// FUNCTION: 0x51f090
void initialise_car_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_CAR *current_car;
	int index;
	wchar_t wname[TEXT_ENUM_NAME_LENGTH];
	char name[TEXT_ENUM_NAME_LENGTH];
	LINKED_LIST_ELEMENT *prev_list_element;

	new_car_database = create_linked_list("Car Database", sizeof(DATABASE_CAR), destroy_car_database_element, 0, 0, 0, 0);
	current_car = NULL;
	prev_list_element = NULL;
	index = 0;
	file_ptr = load_tag_memory_file(get_game_memory_pool(CAR_MEMORY_POOL), "cars\\cardata", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->file)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_END:
					close_tag_memory_file(get_game_memory_pool(CAR_MEMORY_POOL), file_ptr);
					set_linked_list_allowed_to_edit_flag(new_car_database, 0);
					return;
				case FILE_TAG_CAR_APPROVED:
					current_car->approved = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_CAR_APPROXIMATE_TOP_SPEED:
				{
					float final_drive_ratio;

					current_car->approximate_top_speed = get_next_file_float(file_ptr);
					if (!current_car->back_tyre || !current_car->engine || !current_car->setup || !current_car->gearbox)
					{
#line 157 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Please put FILE_TAG_CAR_APPROXIMATE_TOP_SPEED after component types (Gearbox, engine, tyre, setup)");
					}
					final_drive_ratio = get_car_data_final_drive_ratio_for_given_top_speed(current_car,
						current_car->approximate_top_speed * METRES_PER_MILE * HOURS_PER_SECOND);
					break;
				}
				case FILE_TAG_CAR_CAMERA_COLLISION_SPHERE_RADIUS:
					current_car->camera_collision_sphere_radius = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_CAR_GROUP_TYPE:
					current_car->car_group_type = get_next_file_enum(file_ptr, car_group_type_names,
						NUMBER_OF_CAR_GROUP_TYPES);
					break;
				case FILE_TAG_CAR_MODEL_YEAR:
					current_car->model_year = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_CAR_PERFORMANCE:
				{
					int type = get_next_file_enum(file_ptr, car_performance_type_names, NUMBER_OF_CAR_PERFORMANCE_TYPES);
					float value = get_next_file_float(file_ptr);

					current_car->performance[type] = value;
					break;
				}
				case FILE_TAG_CAR_TYPE:
				{
					LINKED_LIST_ELEMENT *new_element = create_linked_list_element(new_car_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_car_database, prev_list_element);
					prev_list_element = new_element;
					current_car = (DATABASE_CAR *)(new_element + 1);
					current_car->car_id = index;
					get_next_file_word(file_ptr, current_car->name, CAR_NAME_LENGTH);
					current_car->challenge_theme_type = 0;
					index++;
					break;
				}
				case FILE_TAG_CHALLENGE_FILENAME:
					get_next_file_word(file_ptr, current_car->challenge_filename, CAR_FILENAME_LENGTH);
					break;
				case FILE_TAG_CHALLENGE_THEME_TYPE:
					current_car->challenge_theme_type = get_next_file_enum(file_ptr, challenge_theme_type_names,
						NUMBER_OF_CHALLENGE_THEME_TYPES);
					break;
				case FILE_TAG_INGAME_TEXT_ENUM:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					char_to_wchar(wname, (unsigned char *)name);
					current_car->text_enum = get_enum_from_unicode_string(wname, text_enum_names, NUMBER_OF_TEXT_ENUMS);
					if (!current_car->text_enum)
					{
#line 248 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find text enum");
					}
					break;
				case FILE_TAG_INGAME_SHORT_TEXT_ENUM:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					char_to_wchar(wname, (unsigned char *)name);
					current_car->short_text_enum = get_enum_from_unicode_string(wname, text_enum_names, NUMBER_OF_TEXT_ENUMS);
					if (!current_car->short_text_enum)
					{
#line 265 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find text enum");
					}
					break;
				case FILE_TAG_CAR_SETUP_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->setup = get_database_setup_data(name);
					if (!current_car->setup)
					{
#line 280 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s car_setup data", name);
					}
					break;
				case FILE_TAG_CAR_BRAKE_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->brake = get_database_brake_data(name);
					if (!current_car->brake)
					{
#line 295 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s brake data", name);
					}
					break;
				case FILE_TAG_CAR_BODY_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->body = get_database_body_data(name);
					if (!current_car->body)
					{
#line 310 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s body data", name);
					}
					break;
				case FILE_TAG_CAR_CONTROL_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->control = get_database_control_data(name);
					if (!current_car->control)
					{
#line 325 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s control data", name);
					}
					break;
				case FILE_TAG_CAR_ENGINE_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->engine = get_database_engine_data(name);
					if (!current_car->engine)
					{
#line 340 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s engine data", name);
					}
					break;
				case FILE_TAG_CAR_GEARBOX_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->gearbox = get_database_gearbox_data(name);
					if (!current_car->gearbox)
					{
#line 355 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s gearbox data", name);
					}
					break;
				case FILE_TAG_CAR_BACK_TYRE_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->back_tyre = get_database_tyre_data(name);
					if (!current_car->back_tyre)
					{
#line 370 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s back tyre data", name);
					}
					break;
				case FILE_TAG_CAR_FRONT_TYRE_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->front_tyre = get_database_tyre_data(name);
					if (!current_car->front_tyre)
					{
#line 385 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s front tyre data", name);
					}
					break;
				case FILE_TAG_CAR_SOUND_TYPE:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					current_car->sound = get_database_car_sound_data(name);
					if (!current_car->sound)
					{
#line 400 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find %s car sound data", name);
					}
					break;
				case FILE_TAG_TOKEN_TEXT_ENUM:
					get_next_file_word(file_ptr, name, TEXT_ENUM_NAME_LENGTH);
					char_to_wchar(wname, (unsigned char *)name);
					current_car->token_text_enum = get_enum_from_unicode_string(wname, text_enum_names, NUMBER_OF_TEXT_ENUMS);
					if (!current_car->token_text_enum)
					{
#line 433 "\fr3\source\database\db_car.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't find token text enum");
					}
					break;
				case FILE_TAG_SPEECH_TYPE:
					current_car->speech_type = get_next_file_enum(file_ptr, speech_sample_names, NUMBER_OF_SPEECH_SAMPLES);
					break;
				case FILE_TAG_TIME_CAR_GROUP_TYPE:
					current_car->time_car_group_type = get_next_file_enum(file_ptr, car_group_type_names,
						NUMBER_OF_CAR_GROUP_TYPES);
					break;
				case FILE_TAG_AI_LATERAL_GRIP_MODIFIER:
					current_car->ai_lateral_grip_modifier = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_TOKEN_FILENAME:
					get_next_file_word(file_ptr, current_car->token_filename, CAR_FILENAME_LENGTH);
					break;
				case FILE_TAG_VALID_LIVERY:
					current_car->liveries[current_car->number_of_liveries].type = get_next_file_enum(file_ptr,
						livery_type_names, NUMBER_OF_LIVERY_TYPES);
					get_next_file_string(file_ptr, current_car->liveries[current_car->number_of_liveries].name,
						LIVERY_NAME_LENGTH);
					current_car->number_of_liveries++;
					break;
				default:
#line 547 "\fr3\source\database\db_car.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_CAR: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x51f830
void deinitialise_car_database(void)
{
	destroy_linked_list(new_car_database);
}

// FUNCTION: 0x51f840
void destroy_car_database_element(void *car_data_ptr)
{
	DATABASE_CAR *car_data = car_data_ptr;

	car_data->body = NULL;
	car_data->control = NULL;
	car_data->setup = NULL;
	car_data->brake = NULL;
	car_data->engine = NULL;
	car_data->gearbox = NULL;
	car_data->front_tyre = NULL;
	car_data->back_tyre = NULL;
}

// FUNCTION: 0x51f8a0
DATABASE_CAR *get_database_car_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_car_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_CAR *car_data = (DATABASE_CAR *)(list_element + 1);
		if (!stricmp(car_data->name, name))
			return car_data;
	}
	return NULL;
}

// FUNCTION: 0x51f8e0
DATABASE_CAR *get_database_car_data_from_text_enum(int text_enum)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_car_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_CAR *car_data = (DATABASE_CAR *)(list_element + 1);
		if (car_data->text_enum == text_enum)
			return car_data;
	}
	return NULL;
}

// FUNCTION: 0x51f910
LINKED_LIST *get_car_database(void)
{
	return new_car_database;
}

// FUNCTION: 0x51f920
int get_number_of_items_in_car_database(void)
{
	return get_linked_list_number_of_elements(new_car_database);
}

// FUNCTION: 0x51f930
int get_number_of_challenges_in_car_database(void)
{
	LINKED_LIST_ELEMENT *list_element;
	int count = 0;

	for (list_element = new_car_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_CAR *car_data = (DATABASE_CAR *)(list_element + 1);
		if (car_data->challenge_theme_type)
			count++;
	}
	return count;
}

// FUNCTION: 0x51f960
int check_car_group_type_from_name(char *name, int car_group_type)
{
	int type = get_database_car_data(name)->car_group_type;

	return type == car_group_type;
}

// FUNCTION: 0x51f980
float get_car_database_car_performance(DATABASE_CAR *car_data, int type)
{
	return car_data->performance[type];
}

// FUNCTION: 0x51f990
float get_car_data_final_drive_ratio_for_given_top_speed(DATABASE_CAR *car_data, float top_speed)
{
	DATABASE_TYRE *tyre_data = car_data->back_tyre;
	DATABASE_ENGINE *engine_data = car_data->engine;
	DATABASE_SETUP *car_setup_data = car_data->setup;
	float wheel_circ;

	top_speed *= 1.017f;
	wheel_circ = tyre_data->radius * TWO_PI;
	return engine_data->max_rpm / 60.0f * wheel_circ /
		(top_speed * car_setup_data->gearing[car_setup_data->number_of_gears - 1]);
}

// FUNCTION: 0x51f9f0
float calculate_power_for_given_top_speed(DATABASE_CAR *car_data, float top_speed)
{
	int drive_type = car_data->gearbox->drive_type;
	int slip_index;
	float vertical_force;
	int mass_index;
	PHYSICS_AEROFOIL *aerofoil;
	VECTOR model_relative_wind_direction;
	float *vertical_load_vs_lateral_force;
	float wheel_power;
	float fmax;
	float fade_value;
	DATABASE_TYRE *tyre_data;
	float area;
	float drag;
	float wind_force;
	float car_mass;
	float downforce;
	float max_width;
	float tyre_rpm;
	float delta_tyre_rpm;
	float angular_accel;
	float delta;
	float load;
	float area_factor;
	float delta_time;
	float *longitudinal_combined_values;
	float overall_area_effect;
	float max_length;
	float slip_value;
	float mass_fraction;
	float max_area;
	float magic_grip_number;
	float vertical_load;

	if (drive_type == DRIVE_TYPE_FRONT_WHEELS)
		tyre_data = car_data->front_tyre;
	else
		tyre_data = car_data->back_tyre;
	wind_force = 0.5f * data_5948c0 * (top_speed * top_speed);
	car_mass = car_data->body->overall_mass;
	car_mass += car_data->setup->mass.mass;
	model_relative_wind_direction.x = 0.0f;
	model_relative_wind_direction.y = 0.0f;
	model_relative_wind_direction.z = 1.0f;
	model_relative_wind_direction.w = 0.0f;
	drag = 0.0f;
	downforce = 0.0f;
	for (aerofoil = car_data->body->aerofoil_list; aerofoil; aerofoil = aerofoil->next)
	{
		float gap = func_42b780(&aerofoil->normal, &model_relative_wind_direction);

		if (gap > 0.0f)
		{
			drag += car_data->body->model_cd_factor * wind_force * gap * aerofoil->area * aerofoil->normal.z;
			downforce += car_data->body->model_downforce_factor * wind_force * gap * aerofoil->area * aerofoil->normal.y;
		}
	}
	vertical_load = (downforce * (1.0f / 9.81f) + car_mass) * 0.25f;
	vertical_load += tyre_data->mass;
	vertical_load_vs_lateral_force = get_tyre_vertical_load(tyre_data);
	mass_index = CLAMP((int)(vertical_load * 0.01f), 0, 8);
	mass_fraction = (vertical_load - mass_index * 100.0f) * 0.01f;
	vertical_force = vertical_load_vs_lateral_force[mass_index] + mass_fraction *
		(vertical_load_vs_lateral_force[mass_index + 1] - vertical_load_vs_lateral_force[mass_index]);
	vertical_force *= 100.0f;
	magic_grip_number = tyre_data->road_magic_grip_number;
	fmax = magic_grip_number * vertical_force;
	fmax *= get_database_track_surface_info_data(TRACK_SURFACE_TARMAC)->drag;
	area = calculate_tyre_patch_grip(tyre_data, 0.0f);
	max_width = 0.5f;
	max_length = 0.2f;
	max_area = max_width * max_length;
	load = area / max_area;
	area_factor = 0.15f;
	fade_value = CLAMP(load, 0.0f, 1.0f);
	overall_area_effect = (1.0f - area_factor) + (1.0f - fade_value) * area_factor;
	delta = area * 5.4f + 0.8f;
	fmax *= delta;
	fmax *= overall_area_effect;
	switch (car_data->gearbox->drive_type)
	{
		case DRIVE_TYPE_FRONT_WHEELS:
			fmax *= 2.0f;
			break;
		case DRIVE_TYPE_REAR_WHEELS:
			break;
		case DRIVE_TYPE_ALL_WHEELS:
		default:
			fmax *= 4.0f;
			break;
	}
	longitudinal_combined_values = (float *)get_tyre_longitudinal_combined_values(tyre_data);
	slip_index = 1;
	slip_value = 0.0f;
	while (slip_value < drag)
	{
		slip_index++;
		slip_value = longitudinal_combined_values[slip_index] * fmax;
	}
	slip_value = drag - fmax * longitudinal_combined_values[slip_index - 1];
	slip_value /= (fmax * (longitudinal_combined_values[slip_index] - longitudinal_combined_values[slip_index - 1]));
	slip_value += slip_index - 2;
	tyre_rpm = top_speed * 60.0f / (tyre_data->radius * TWO_PI);
	delta_time = 1.0f / data_594888;
	delta_tyre_rpm = slip_value * 0.1f * tyre_rpm;
	angular_accel = delta_tyre_rpm * (1.0f / 60.0f) / delta_time;
	wheel_power = angular_accel * tyre_data->mass;
	switch (car_data->gearbox->drive_type)
	{
		case DRIVE_TYPE_FRONT_WHEELS:
		case DRIVE_TYPE_REAR_WHEELS:
			wheel_power *= 2.0f;
			break;
		default:
			wheel_power *= 4.0f;
			break;
	}
	return wheel_power * tyre_data->radius /
		(car_data->setup->gearing[car_data->setup->number_of_gears - 1] * car_data->setup->gearing[1]);
}

// FUNCTION: 0x51fd40
int get_car_short_text_enum(int text_enum)
{
	return get_database_car_data_from_text_enum(text_enum)->short_text_enum;
}
