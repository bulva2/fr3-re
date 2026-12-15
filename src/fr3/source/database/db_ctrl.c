/* \fr3\source\database\db_ctrl.c - control (steering response) database, read from cars\ctrldata.
   Original range 0x520930-0x520e16. Names from FR2 (db_ctrl.c); FR3 adds the two scales and the dpad/joypad arrays
   (names ours) and drops the console joypad arrays, which it reads and discards. */

#include "database.h"

#define CONTROL_MEMORY_POOL 12
#define CONTROL_ARRAY_SIZE 10

typedef struct DATABASE_CONTROL_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	struct DATABASE_CONTROL_STRUCT *inherit_data;
	float scale_a;
	float scale_b;
	float dpad_input_array[CONTROL_ARRAY_SIZE];
	float joypad_input_array[CONTROL_ARRAY_SIZE];
	float wheel_input_array[CONTROL_ARRAY_SIZE];
	float wheel_angle_array[CONTROL_ARRAY_SIZE];
	float steering_angle_array[CONTROL_ARRAY_SIZE];
	float steering_angle_max_speed;
	float steering_speed_array[CONTROL_ARRAY_SIZE];
	float steering_speed_max_speed;
	float steering_return_speed;
} DATABASE_CONTROL_STRUCT;

typedef DATABASE_CONTROL_STRUCT DATABASE_CONTROL;

void destroy_control_database_element(void *control_data_ptr);
DATABASE_CONTROL *get_database_control_data(char *name);
void copy_control_data(DATABASE_CONTROL *current_control, DATABASE_CONTROL *inherit_control);

LINKED_LIST *new_control_database = NULL;

// FUNCTION: 0x520930
void initialise_control_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_CONTROL *current_control;
	int index;

	new_control_database = create_linked_list("Control Database", sizeof(DATABASE_CONTROL), destroy_control_database_element,
		0, 0, 0, 0);
	index = 0;
	current_control = NULL;
	file_ptr = load_game_tag_memory_file(CONTROL_MEMORY_POOL, "cars\\ctrldata", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->file)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_DPAD_INPUT_ARRAY:
					for (index = 0; index < CONTROL_ARRAY_SIZE; index++)
					{
						float value = get_next_file_float(file_ptr);
						current_control->dpad_input_array[index] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_INHERIT_TYPE:
				{
					char inherit_name[DATABASE_NAME_LENGTH];
					DATABASE_CONTROL *inherit_control;

					get_next_file_word(file_ptr, inherit_name, DATABASE_NAME_LENGTH);
					inherit_control = get_database_control_data(inherit_name);
					copy_control_data(current_control, inherit_control);
					current_control->inherit_data = inherit_control;
					break;
				}
				case FILE_TAG_JOYPAD_PC_INPUT_ARRAY:
					for (index = 0; index < CONTROL_ARRAY_SIZE; index++)
					{
						float value = get_next_file_float(file_ptr);
						current_control->joypad_input_array[index] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_JOYPAD_PS2_INPUT_ARRAY:
				case FILE_TAG_JOYPAD_XBOX_INPUT_ARRAY:
					for (index = 0; index < CONTROL_ARRAY_SIZE; index++)
					{
						float value = get_next_file_float(file_ptr);
						value = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_STEERING_ANGLE_ARRAY:
					for (index = 0; index < CONTROL_ARRAY_SIZE; index++)
					{
						float value = get_next_file_float(file_ptr);
						current_control->steering_angle_array[index] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_STEERING_ANGLE_MAX_SPEED:
					current_control->steering_angle_max_speed = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_STEERING_RETURN_SPEED:
					current_control->steering_return_speed = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_STEERING_SPEED_ARRAY:
					for (index = 0; index < CONTROL_ARRAY_SIZE; index++)
					{
						float value = get_next_file_float(file_ptr);
						current_control->steering_speed_array[index] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_STEERING_SPEED_MAX_SPEED:
					current_control->steering_speed_max_speed = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_WHEEL_ANGLE_ARRAY:
					for (index = 0; index < CONTROL_ARRAY_SIZE; index++)
					{
						float value = get_next_file_float(file_ptr);
						current_control->wheel_angle_array[index] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_WHEEL_INPUT_ARRAY:
					for (index = 0; index < CONTROL_ARRAY_SIZE; index++)
					{
						float value = get_next_file_float(file_ptr);
						current_control->wheel_input_array[index] = get_next_file_float(file_ptr);
					}
					break;
				case FILE_TAG_TYPE:
				{
					LINKED_LIST_ELEMENT *new_element = create_linked_list_element(new_control_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_control_database, NULL);
					current_control = (DATABASE_CONTROL *)(new_element + 1);
					get_next_file_word(file_ptr, current_control->name, DATABASE_NAME_LENGTH);
					current_control->scale_a = 1.0f;
					current_control->scale_b = 1.0f;
					index++;
					break;
				}
				case FILE_TAG_END:
					close_game_tag_memory_file(CONTROL_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(new_control_database, 0);
					return;
				default:
#line 375 "\fr3\source\database\db_ctrl.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x520c30
void deinitialise_control_database(void)
{
	destroy_linked_list(new_control_database);
}

// FUNCTION: 0x520c40
void destroy_control_database_element(void *control_data_ptr)
{
}

// FUNCTION: 0x520c50
float *get_database_control_dpad_input_array(DATABASE_CONTROL *control_data)
{
	if (!control_data->dpad_input_array)
		control_data = control_data->inherit_data;
	return control_data->dpad_input_array;
}

// FUNCTION: 0x520c60
float *get_database_control_joypad_input_array(DATABASE_CONTROL *control_data)
{
	if (!control_data->joypad_input_array)
		control_data = control_data->inherit_data;
	return control_data->joypad_input_array;
}

// FUNCTION: 0x520c70
float *get_database_control_wheel_input_array(DATABASE_CONTROL *control_data)
{
	if (!control_data->wheel_input_array)
		control_data = control_data->inherit_data;
	return control_data->wheel_input_array;
}

// FUNCTION: 0x520c80
float *get_database_control_wheel_angle_array(DATABASE_CONTROL *control_data, float *max_speed)
{
	float *array;

	if (!control_data->wheel_angle_array)
		control_data = control_data->inherit_data;
	array = control_data->wheel_angle_array;
	if (max_speed)
		*max_speed = control_data->steering_angle_max_speed;
	return array;
}

// FUNCTION: 0x520cb0
float *get_database_control_steering_angle_array(DATABASE_CONTROL *control_data, float *max_speed)
{
	float *array;

	if (!control_data->steering_angle_array)
		control_data = control_data->inherit_data;
	array = control_data->steering_angle_array;
	if (max_speed)
		*max_speed = control_data->steering_angle_max_speed;
	return array;
}

// FUNCTION: 0x520ce0
float *get_database_control_steering_speed_array(DATABASE_CONTROL *control_data, float *max_speed)
{
	float *array;

	if (!control_data->steering_speed_array)
		control_data = control_data->inherit_data;
	array = control_data->steering_speed_array;
	if (max_speed)
		*max_speed = control_data->steering_speed_max_speed;
	return array;
}

// FUNCTION: 0x520d10
void copy_control_data(DATABASE_CONTROL *current_control, DATABASE_CONTROL *inherit_control)
{
	memcpy(current_control->joypad_input_array, inherit_control->joypad_input_array, sizeof(current_control->joypad_input_array));
	memcpy(current_control->wheel_input_array, inherit_control->wheel_input_array, sizeof(current_control->wheel_input_array));
	memcpy(current_control->wheel_angle_array, inherit_control->wheel_angle_array, sizeof(current_control->wheel_angle_array));
	memcpy(current_control->steering_angle_array, inherit_control->steering_angle_array, sizeof(current_control->steering_angle_array));
	memcpy(current_control->steering_speed_array, inherit_control->steering_speed_array, sizeof(current_control->steering_speed_array));
	current_control->steering_angle_max_speed = inherit_control->steering_angle_max_speed;
	current_control->steering_speed_max_speed = inherit_control->steering_speed_max_speed;
	current_control->steering_return_speed = inherit_control->steering_return_speed;
}

// FUNCTION: 0x520de0
DATABASE_CONTROL *get_database_control_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_control_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_CONTROL *control_data = (DATABASE_CONTROL *)(list_element + 1);
		if (!stricmp(control_data->name, name))
			return control_data;
	}
	return NULL;
}
