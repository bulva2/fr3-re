/* \fr3\source\ui\ui_outpt.c: the data output of a UI module. Names are FR2's; FR3 routes the three adders through one function
   (its name from the error message). */

#include <string.h>
#include <debug.h>
#include <safestr.h>
#include <ui_outpt.h>

// FUNCTION: 0x4a6110
void initialise_ui_data_output(UI_DATA_OUTPUT_STRUCT *output_ptr, int module_type)
{
	memset(output_ptr, 0, sizeof(UI_DATA_OUTPUT_STRUCT));
	output_ptr->ui_module_id = module_type;
}

// FUNCTION: 0x4a6130
void add_ui_data_item_to_data_output(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, float float_value,
	int int_value, char *string_value, UI_RETURN_TYPES return_type)
{
	UI_DATA_STRUCT *data_item;
	int add_index = data_output_ptr->num_data_items;
	int replace = 0;
	int item_index;

	for (item_index = 0; item_index < data_output_ptr->num_data_items; item_index++)
	{
		data_item = &data_output_ptr->ui_data_array[item_index];
		if (data_item->option_enum == option_enum)
		{
			add_index = item_index;
			replace = 1;
		}
	}

	data_item = &data_output_ptr->ui_data_array[add_index];
	data_item->option_enum = option_enum;
	switch (return_type)
	{
		case UI_RETURN_TYPE_FLOAT:
			data_item->return_type = return_type;
			data_item->float_value = float_value;
			break;
		case UI_RETURN_TYPE_INT:
			data_item->return_type = UI_RETURN_TYPE_INT;
			data_item->int_value = int_value;
			break;
		case UI_RETURN_TYPE_STRING:
			data_item->return_type = return_type;
			if (string_value)
				safe_strcpy(data_item->string_value, sizeof(data_item->string_value), string_value);
			else
				safe_strcpy(data_item->string_value, sizeof(data_item->string_value), "");
			break;
		default:
#line 215 "\fr3\source\ui\ui_outpt.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("add_ui_data_item_to_data_output - Illegal ui_return_type %d", return_type);
			break;
	}

	if (!replace)
		data_output_ptr->num_data_items++;
}

// FUNCTION: 0x4a6220
void add_ui_data_item_int(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, int int_value)
{
	add_ui_data_item_to_data_output(data_output_ptr, option_enum, 0.0f, int_value, NULL, UI_RETURN_TYPE_INT);
}

// FUNCTION: 0x4a6230
void add_ui_data_item_float(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, float float_value)
{
	add_ui_data_item_to_data_output(data_output_ptr, option_enum, float_value, 0, NULL, UI_RETURN_TYPE_FLOAT);
}

// FUNCTION: 0x4a6250
void add_ui_data_item_string(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, char *string_value)
{
	add_ui_data_item_to_data_output(data_output_ptr, option_enum, 0.0f, 0, string_value, UI_RETURN_TYPE_STRING);
}

// FUNCTION: 0x4a6260
float get_ui_data_item_float(UI_DATA_STRUCT *data_item)
{
	return data_item->float_value;
}

// FUNCTION: 0x4a6270
int get_ui_data_item_int(UI_DATA_STRUCT *data_item)
{
	return data_item->int_value;
}

// FUNCTION: 0x4a6280
char *get_ui_data_item_string(UI_DATA_STRUCT *data_item)
{
	return data_item->string_value;
}
