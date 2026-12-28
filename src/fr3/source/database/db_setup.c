/* \fr3\source\database\db_setup.c - car setup database, read from cars\carsetup.
   Original range 0x522760-0x523147. Not in FR2; names ours (fields named after their file tags). */

#include <math.h>
#include "database.h"
#include "car_parts.h"

#define SETUP_MEMORY_POOL 18
#define AEROFOIL_TYPE_FRONT_SPOILER 1
#define AEROFOIL_TYPE_REAR_SPOILER 8
#define RAD_TO_DEG 57.29578f
#define DEG_TO_RAD 0.017453292f

extern int get_body_mounting_angle(DATABASE_BODY *body, int type, float *angle);
extern int set_body_mounting_angle(DATABASE_BODY *body, int type, float angle);
extern void problem_log_printf(const char *format, ...);

void destroy_setup_database_element(void *setup_data_ptr);
void copy_setup_data(DATABASE_SETUP *current_setup, DATABASE_SETUP *inherit_setup);

/* How far each setup value can be changed; nothing uses it. */
struct
{
	int type;
	float minimum;
	float maximum;
	float step;
	float scale;
} setup_adjustments[] =
{
	{ 0, -6.0f, -2.0f, 0.05f, 1.0f },
	{ 1, 0.01f, 10.0f, 0.05f, 1.0f },
	{ 2, 0.1f, 10.0f, 0.05f, -1.0f },
	{ 3, 0.1f, 5.0f, 0.05f, -1.0f },
	{ 4, 0.1f, 5.0f, 0.05f, -1.0f },
	{ 5, 0.1f, 5.0f, 0.05f, -1.0f },
	{ 6, 0.1f, 5.0f, 0.05f, -1.0f },
	{ 7, 0.1f, 5.0f, 0.05f, -1.0f },
	{ 8, 0.1f, 5.0f, 0.05f, -1.0f },
	{ 9, 0.5f, 1.0f, 0.05f, 1.0f },
	{ 10, 0.5f, 1.0f, 0.05f, 1.0f },
	{ 11, 0.1f, 0.9f, 0.01f, 1.0f },
	{ 12, -45.0f, 0.0f, 1.0f, -1.0f },
	{ 13, -45.0f, 0.0f, 1.0f, -1.0f },
	{ 14, 0.0f, 1.0f, 0.01f, 1.0f },
	{ 15, 0.0f, 1.0f, 0.01f, 1.0f },
	{ 16, 0.0f, 1000.0f, 10.0f, 1.0f },
	{ 17, 0.0f, 1000.0f, 10.0f, 1.0f },
	{ 18, 0.0f, 10000.0f, 10.0f, 1.0f },
	{ 19, 0.0f, 10000.0f, 10.0f, 1.0f },
	{ 20, 20000.0f, 50000.0f, 2500.0f, 1.0f },
	{ 21, 20000.0f, 50000.0f, 2500.0f, 1.0f },
	{ 22, -1.0f, 1.0f, 0.1f, 1.0f },
	{ 23, -1.0f, 1.0f, 0.1f, 1.0f },
	{ 24, 0.0f, 500000.0f, 2500.0f, 1.0f },
	{ 25, 0.0f, 500000.0f, 2500.0f, 1.0f },
	{ 26, 0.0f, 500000.0f, 500.0f, 1.0f },
	{ 27, 0.0f, 500000.0f, 500.0f, 1.0f },
	{ 28, 0.0f, 2.0f, 0.01f, 1.0f },
	{ 29, 0.0f, 2.0f, 0.01f, 1.0f },
	{ 30, -20.0f, 20.0f, 0.1f, 1.0f },
	{ 31, -20.0f, 20.0f, 0.1f, 1.0f },
	{ 32, -20.0f, 20.0f, 0.1f, 1.0f },
	{ 33, -20.0f, 20.0f, 0.1f, 1.0f },
	{ 34, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 35, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 36, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 37, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 38, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 39, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 40, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 41, 0.1f, 0.5f, 0.04f, 1.0f },
	{ 42, -1.0f, 1.0f, 0.2f, 1.0f },
	{ 43, -1.0f, 1.0f, 0.2f, 1.0f },
	{ 44, 0.0f, 1000.0f, 20.0f, 1.0f },
	{ 45, -1.0f, 1.0f, 0.2f, 1.0f },
	{ 46, 0.0f, 1.0f, 0.1f, 1.0f },
	{ 47, -3.0f, 3.0f, 0.1f, 1.0f }
};

LINKED_LIST *new_setup_database = NULL;

// FUNCTION: 0x522760
void initialise_setup_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_SETUP *current_setup;
	DATABASE_BODY *current_body;
	int index;
	LINKED_LIST_ELEMENT *new_element;
	char inherit_name[DATABASE_NAME_LENGTH];
	float z, x, y, angle;

	new_setup_database = create_linked_list("Setup Database", sizeof(DATABASE_SETUP), destroy_setup_database_element,
		0, 0, 0, 0);
	index = 0;
	current_body = NULL;
	current_setup = NULL;
	file_ptr = load_game_tag_memory_file(SETUP_MEMORY_POOL, "cars\\carsetup", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->file)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_CAR_TYPE:
					new_element = create_linked_list_element(new_setup_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_setup_database, NULL);
					current_setup = (DATABASE_SETUP *)(new_element + 1);
					get_next_file_word(file_ptr, current_setup->name, DATABASE_NAME_LENGTH);
					index++;
					current_body = get_database_body_data(current_setup->name);
					if (!current_body)
					{
#line 284 "\fr3\source\database\db_setup.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Can't match Car setup to Car body data. Name %s", current_setup->name);
					}
					break;
				case FILE_TAG_END:
					close_game_tag_memory_file(SETUP_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(new_setup_database, 0);
					return;
				case FILE_TAG_INHERIT_TYPE:
					get_next_file_word(file_ptr, inherit_name, DATABASE_NAME_LENGTH);
					copy_setup_data(current_setup, get_database_setup_data(inherit_name));
					break;
				case FILE_TAG_AEROFOIL_ANGLES:
				{
					current_setup->aerofoil_angles.front = get_next_file_float(file_ptr);
					current_setup->aerofoil_angles.rear = get_next_file_float(file_ptr);
					get_body_mounting_angle(current_body, AEROFOIL_TYPE_FRONT_SPOILER, &angle);
					angle *= RAD_TO_DEG;
					if (fabs(angle - current_setup->aerofoil_angles.front) > 1.0)
						problem_log_printf("%s. Altering the Front spoiler by more than 1 deg. Perhaps a problem?", current_body->name);
					if (!set_body_mounting_angle(current_body, AEROFOIL_TYPE_FRONT_SPOILER,
						current_setup->aerofoil_angles.front * DEG_TO_RAD))
						problem_log_printf("DB_SETUP: doesnt have %s aerofoil", aerofoil_type_names[AEROFOIL_TYPE_FRONT_SPOILER]);
					get_body_mounting_angle(current_body, AEROFOIL_TYPE_REAR_SPOILER, &angle);
					angle *= RAD_TO_DEG;
					if (fabs(angle - current_setup->aerofoil_angles.rear) > 1.0)
						problem_log_printf("%s. Altering the Back spoiler by more than 1 deg. Perhaps a problem?", current_body->name);
					if (!set_body_mounting_angle(current_body, AEROFOIL_TYPE_REAR_SPOILER,
						current_setup->aerofoil_angles.rear * DEG_TO_RAD))
						problem_log_printf("DB_SETUP: doesnt have %s aerofoil", aerofoil_type_names[AEROFOIL_TYPE_REAR_SPOILER]);
					break;
				}
				case FILE_TAG_ANTI_DIVE_STIFFNESS:
					current_setup->anti_dive_stiffness.front = get_next_file_float(file_ptr);
					current_setup->anti_dive_stiffness.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_ANTI_ROLLBAR_STIFFNESS:
					current_setup->anti_rollbar_stiffness.front = get_next_file_float(file_ptr);
					current_setup->anti_rollbar_stiffness.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_BRAKE_DISTRIBUTION:
					current_setup->brake_distribution = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_BRAKE_PAD_FRICTION:
					current_setup->brake_pad_friction.front = get_next_file_float(file_ptr);
					current_setup->brake_pad_friction.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_CAR_GROUND_CLEARANCE:
					current_setup->car_ground_clearance.front = get_next_file_float(file_ptr);
					current_setup->car_ground_clearance.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_GEARING_ARRAY:
				{
					int number_of_gears;

					current_setup->number_of_gears = number_of_gears = get_next_file_int(file_ptr);
					while (number_of_gears)
					{
						int gear = get_next_file_int(file_ptr) + 1;
						current_setup->gearing[gear] = get_next_file_float(file_ptr);
						number_of_gears--;
					}
					break;
				}
				case FILE_TAG_MASS:
				{
					current_setup->mass.type = get_next_file_enum(file_ptr, mass_type_names, NUM_MASS_TYPES);
					current_setup->mass.mass = get_next_file_float(file_ptr);
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					current_setup->mass.position[3] = 0.0f;
					current_setup->mass.position[0] = x;
					current_setup->mass.position[1] = y;
					current_setup->mass.position[2] = z;
					break;
				}
				case FILE_TAG_RELAXATION_LENGTH:
					current_setup->relaxation_length = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_DAMPING:
					current_setup->suspension_damping.front = get_next_file_float(file_ptr);
					current_setup->suspension_damping.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_MIN_EXTENSION:
					current_setup->suspension_min_extension.front = get_next_file_float(file_ptr);
					current_setup->suspension_min_extension.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_INNER_TIE_SPACING:
					current_setup->suspension_inner_tie_spacing.front = get_next_file_float(file_ptr);
					current_setup->suspension_inner_tie_spacing.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_LOWER_TIE_LENGTH:
					current_setup->suspension_lower_tie_length.front = get_next_file_float(file_ptr);
					current_setup->suspension_lower_tie_length.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_MAX_EXTENSION:
					current_setup->suspension_max_extension.front = get_next_file_float(file_ptr);
					current_setup->suspension_max_extension.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_MOE:
					current_setup->suspension_moe.front = get_next_file_float(file_ptr);
					current_setup->suspension_moe.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_NATURAL_LENGTH:
					current_setup->suspension_natural_length.front = get_next_file_float(file_ptr);
					current_setup->suspension_natural_length.rear = get_next_file_float(file_ptr);
					current_setup->suspension_natural_length_reciprocal.front = 1.0f / current_setup->suspension_natural_length.front;
					current_setup->suspension_natural_length_reciprocal.rear = 1.0f / current_setup->suspension_natural_length.rear;
					break;
				case FILE_TAG_SUSPENSION_OUTER_TIE_SPACING:
					current_setup->suspension_outer_tie_spacing.front = get_next_file_float(file_ptr);
					current_setup->suspension_outer_tie_spacing.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_SUSPENSION_UPPER_TIE_LENGTH:
					current_setup->suspension_upper_tie_length.front = get_next_file_float(file_ptr);
					current_setup->suspension_upper_tie_length.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_WHEEL_SPACING:
					current_setup->wheel_spacing.front = get_next_file_float(file_ptr);
					current_setup->wheel_spacing.rear = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_WHEEL_TOE_IN:
					current_setup->wheel_toe_in.front = get_next_file_float(file_ptr);
					current_setup->wheel_toe_in.rear = get_next_file_float(file_ptr);
					break;
				default:
#line 649 "\fr3\source\database\db_setup.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_SETUP: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x522d10
void deinitialise_setup_database(void)
{
	destroy_linked_list(new_setup_database);
}

// FUNCTION: 0x522d20
void destroy_setup_database_element(void *setup_data_ptr)
{
}

// FUNCTION: 0x522d30
void copy_setup_data(DATABASE_SETUP *current_setup, DATABASE_SETUP *inherit_setup)
{
	DATABASE_BODY *body;

	current_setup->relaxation_length = inherit_setup->relaxation_length;
	current_setup->number_of_gears = inherit_setup->number_of_gears;
	memcpy(current_setup->gearing, inherit_setup->gearing, sizeof(current_setup->gearing));
	memcpy(&current_setup->brake_pad_friction, &inherit_setup->brake_pad_friction, sizeof(SETUP_PAIR));
	current_setup->brake_distribution = inherit_setup->brake_distribution;
	memcpy(&current_setup->aerofoil_angles, &inherit_setup->aerofoil_angles, sizeof(SETUP_PAIR));
	memcpy(&current_setup->car_ground_clearance, &inherit_setup->car_ground_clearance, sizeof(SETUP_PAIR));
	memcpy(&current_setup->anti_rollbar_stiffness, &inherit_setup->anti_rollbar_stiffness, sizeof(SETUP_PAIR));
	memcpy(&current_setup->anti_dive_stiffness, &inherit_setup->anti_dive_stiffness, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_moe, &inherit_setup->suspension_moe, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_damping, &inherit_setup->suspension_damping, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_natural_length, &inherit_setup->suspension_natural_length, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_natural_length_reciprocal, &inherit_setup->suspension_natural_length_reciprocal,
		sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_min_extension, &inherit_setup->suspension_min_extension, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_max_extension, &inherit_setup->suspension_max_extension, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_upper_tie_length, &inherit_setup->suspension_upper_tie_length, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_lower_tie_length, &inherit_setup->suspension_lower_tie_length, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_inner_tie_spacing, &inherit_setup->suspension_inner_tie_spacing, sizeof(SETUP_PAIR));
	memcpy(&current_setup->suspension_outer_tie_spacing, &inherit_setup->suspension_outer_tie_spacing, sizeof(SETUP_PAIR));
	memcpy(&current_setup->wheel_toe_in, &inherit_setup->wheel_toe_in, sizeof(SETUP_PAIR));
	memcpy(&current_setup->wheel_spacing, &inherit_setup->wheel_spacing, sizeof(SETUP_PAIR));
	memcpy(&current_setup->mass, &inherit_setup->mass, sizeof(SETUP_MASS));
	body = get_database_body_data(current_setup->name);
	if (body)
	{
		float angle;

		get_body_mounting_angle(body, AEROFOIL_TYPE_FRONT_SPOILER, &angle);
		angle *= RAD_TO_DEG;
		if (fabs(angle - current_setup->aerofoil_angles.front) > 1.0)
			problem_log_printf("%s. Altering the Front spoiler by more than 1 deg. Perhaps a problem?", body->name);
		if (!set_body_mounting_angle(body, AEROFOIL_TYPE_FRONT_SPOILER, current_setup->aerofoil_angles.front * DEG_TO_RAD))
			problem_log_printf("DB_SETUP: doesnt have %s aerofoil", aerofoil_type_names[AEROFOIL_TYPE_FRONT_SPOILER]);
		get_body_mounting_angle(body, AEROFOIL_TYPE_REAR_SPOILER, &angle);
		angle *= RAD_TO_DEG;
		if (fabs(angle - current_setup->aerofoil_angles.rear) > 1.0)
			problem_log_printf("%s. Altering the Back spoiler by more than 1 deg. Perhaps a problem?", body->name);
		if (!set_body_mounting_angle(body, AEROFOIL_TYPE_REAR_SPOILER, current_setup->aerofoil_angles.rear * DEG_TO_RAD))
			problem_log_printf("DB_SETUP: doesnt have %s aerofoil", aerofoil_type_names[AEROFOIL_TYPE_REAR_SPOILER]);
	}
	else
	{
#line 765 "\fr3\source\database\db_setup.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Can't match Car setup to Car data. Name %s", current_setup);
	}
}

// FUNCTION: 0x523110
DATABASE_SETUP *get_database_setup_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_setup_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_SETUP *setup_data = (DATABASE_SETUP *)(list_element + 1);
		if (!stricmp(setup_data->name, name))
			return setup_data;
	}
	return NULL;
}
