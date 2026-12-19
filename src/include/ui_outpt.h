/* \fr3\source\ui\ui_outpt.c: values a UI module hands back to the game flow (FR2's UI_DATA_OUTPUT_STRUCT). */

#ifndef UI_OUTPT_H
#define UI_OUTPT_H

typedef enum
{
	UI_RETURN_TYPE_INVALID,
	UI_RETURN_TYPE_FLOAT,
	UI_RETURN_TYPE_INT,
	UI_RETURN_TYPE_STRING,
	NUM_UI_RETURN_TYPES
} UI_RETURN_TYPES;

#define MAX_UI_DATA_ITEMS 10

typedef struct
{
	int option_enum;
	UI_RETURN_TYPES return_type;
	char string_value[64];
	float float_value;
	int int_value;
} UI_DATA_STRUCT;

typedef struct
{
	int ui_module_id;
	int num_data_items;
	UI_DATA_STRUCT ui_data_array[MAX_UI_DATA_ITEMS];
} UI_DATA_OUTPUT_STRUCT;

void initialise_ui_data_output(UI_DATA_OUTPUT_STRUCT *output_ptr, int module_type);
void add_ui_data_item_to_data_output(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, float float_value,
	int int_value, char *string_value, UI_RETURN_TYPES return_type);
void add_ui_data_item_int(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, int int_value);
void add_ui_data_item_float(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, float float_value);
void add_ui_data_item_string(UI_DATA_OUTPUT_STRUCT *data_output_ptr, int option_enum, char *string_value);
float get_ui_data_item_float(UI_DATA_STRUCT *data_item);
int get_ui_data_item_int(UI_DATA_STRUCT *data_item);
char *get_ui_data_item_string(UI_DATA_STRUCT *data_item);

#endif
