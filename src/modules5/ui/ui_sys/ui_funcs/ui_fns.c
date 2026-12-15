/* Object 184: the default functions for an object's own functions (the same object as ui_txt.c).
   \modules5\ui\ui_sys\ui_funcs\ui_fns.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_function[NUM_UI_TYPES];
GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_function[NUM_UI_TYPES];
CALL_UI_OBJECT_FUNCTION fn_call_ui_object_function[NUM_UI_TYPES];
SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_draw_function[NUM_UI_TYPES];
GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_draw_function[NUM_UI_TYPES];
CALL_UI_OBJECT_FUNCTION fn_call_ui_object_draw_function[NUM_UI_TYPES];
SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_highlighted_function[NUM_UI_TYPES];
GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_highlighted_function[NUM_UI_TYPES];
CALL_UI_OBJECT_FUNCTION fn_call_ui_object_highlighted_function[NUM_UI_TYPES];
SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_blur_function[NUM_UI_TYPES];
GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_blur_function[NUM_UI_TYPES];
CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_blur_function[NUM_UI_TYPES];
SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_colour_function[NUM_UI_TYPES];
GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_colour_function[NUM_UI_TYPES];
CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_colour_function[NUM_UI_TYPES];
SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_position_function[NUM_UI_TYPES];
GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_position_function[NUM_UI_TYPES];
CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_position_function[NUM_UI_TYPES];
SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_time_size_function[NUM_UI_TYPES];
GET_UI_OBJECT_FUNCTION_FUNCTION fn_get_ui_object_time_size_function[NUM_UI_TYPES];
CALL_UI_OBJECT_FUNCTION fn_call_ui_object_time_size_function[NUM_UI_TYPES];

// FUNCTION: 0x481b40
void default_set_ui_object_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
}

// FUNCTION: 0x481b50
UI_OBJECT_NOTIFY_FUNCTION default_get_ui_object_function(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481b60
int default_call_ui_object_function(UI_OBJECT *obj, int state)
{
	return 1;
}

// FUNCTION: 0x481b70
void set_ui_object_function_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_function[i] = default_set_ui_object_function;
		fn_get_ui_object_function[i] = default_get_ui_object_function;
		fn_call_ui_object_function[i] = default_call_ui_object_function;
		fn_set_ui_object_draw_function[i] = default_set_ui_object_function;
		fn_get_ui_object_draw_function[i] = default_get_ui_object_function;
		fn_call_ui_object_draw_function[i] = default_call_ui_object_function;
		fn_set_ui_object_highlighted_function[i] = default_set_ui_object_function;
		fn_get_ui_object_highlighted_function[i] = default_get_ui_object_function;
		fn_call_ui_object_highlighted_function[i] = default_call_ui_object_function;
		fn_set_ui_object_time_blur_function[i] = default_set_ui_object_function;
		fn_get_ui_object_time_blur_function[i] = default_get_ui_object_function;
		fn_call_ui_object_time_blur_function[i] = default_call_ui_object_function;
		fn_set_ui_object_time_colour_function[i] = default_set_ui_object_function;
		fn_get_ui_object_time_colour_function[i] = default_get_ui_object_function;
		fn_call_ui_object_time_colour_function[i] = default_call_ui_object_function;
		fn_set_ui_object_time_position_function[i] = default_set_ui_object_function;
		fn_get_ui_object_time_position_function[i] = default_get_ui_object_function;
		fn_call_ui_object_time_position_function[i] = default_call_ui_object_function;
		fn_set_ui_object_time_size_function[i] = default_set_ui_object_function;
		fn_get_ui_object_time_size_function[i] = default_get_ui_object_function;
		fn_call_ui_object_time_size_function[i] = default_call_ui_object_function;
	}
}

// FUNCTION: 0x481c20
void set_ui_object_time_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	fn_set_ui_object_time_position_function[obj->type](obj, function);
}

// FUNCTION: 0x481c30
UI_OBJECT_NOTIFY_FUNCTION get_ui_object_time_function(UI_OBJECT *obj)
{
	return fn_get_ui_object_time_position_function[obj->type](obj);
}

// FUNCTION: 0x481c40
int call_ui_object_time_function(UI_OBJECT *obj, int state)
{
	fn_call_ui_object_time_blur_function[obj->type](obj, state);
	fn_call_ui_object_time_colour_function[obj->type](obj, state);
	fn_call_ui_object_time_position_function[obj->type](obj, state);
	fn_call_ui_object_time_size_function[obj->type](obj, state);
	return 1;
}
