/* Object 202: basic objects' functions.
   \modules5\ui\ui_obj\basic\ba_fns.c: file name from Total Immersion Racing by link order; names are FR2's (blur: ours). */

#include <debug.h>
#include <ui_object.h>

// FUNCTION: 0x486b50
void set_basic_ui_object_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.basic->function = function;
}

// FUNCTION: 0x486b60
UI_OBJECT_NOTIFY_FUNCTION get_basic_ui_object_function(UI_OBJECT *obj)
{
	return obj->data.basic->function;
}

// FUNCTION: 0x486b70
void set_basic_ui_object_draw_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.basic->draw_function = function;
}

// FUNCTION: 0x486b80
UI_OBJECT_NOTIFY_FUNCTION get_basic_ui_object_draw_function(UI_OBJECT *obj)
{
	return obj->data.basic->draw_function;
}

// FUNCTION: 0x486b90
void set_basic_ui_object_highlighted_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.basic->highlighted_function = function;
}

// FUNCTION: 0x486ba0
UI_OBJECT_NOTIFY_FUNCTION get_basic_ui_object_highlighted_function(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_function;
}

// FUNCTION: 0x486bb0
void set_basic_ui_object_time_blur_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.basic->time_function[UI_TIME_BLUR] = function;
}

// FUNCTION: 0x486bc0
UI_OBJECT_NOTIFY_FUNCTION get_basic_ui_object_time_blur_function(UI_OBJECT *obj)
{
	return obj->data.basic->time_function[UI_TIME_BLUR];
}

// FUNCTION: 0x486bd0
void set_basic_ui_object_time_colour_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.basic->time_function[UI_TIME_COLOUR] = function;
}

// FUNCTION: 0x486be0
UI_OBJECT_NOTIFY_FUNCTION get_basic_ui_object_time_colour_function(UI_OBJECT *obj)
{
	return obj->data.basic->time_function[UI_TIME_COLOUR];
}

// FUNCTION: 0x486bf0
void set_basic_ui_object_time_position_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.basic->time_function[UI_TIME_POSITION] = function;
}

// FUNCTION: 0x486c00
UI_OBJECT_NOTIFY_FUNCTION get_basic_ui_object_time_position_function(UI_OBJECT *obj)
{
	return obj->data.basic->time_function[UI_TIME_POSITION];
}

// FUNCTION: 0x486c10
void set_basic_ui_object_time_size_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.basic->time_function[UI_TIME_SIZE] = function;
}

// FUNCTION: 0x486c20
UI_OBJECT_NOTIFY_FUNCTION get_basic_ui_object_time_size_function(UI_OBJECT *obj)
{
	return obj->data.basic->time_function[UI_TIME_SIZE];
}

// FUNCTION: 0x486c30
int call_basic_ui_object_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function = obj->data.basic->function;
	UI_OBJECT *temp_obj;

	if (function)
	{
		temp_obj = obj;

		while (temp_obj)
		{
			if (fn_get_ui_object_clear[temp_obj->type](temp_obj))
				temp_obj = fn_get_ui_object_parent[temp_obj->type](temp_obj);
			else
				break;
		}

		if (arg == 1)
			fn_set_ui_object_state[obj->type](obj, 1);
		else
			fn_set_ui_object_state[obj->type](obj, 0);
		if (fn_get_ui_object_notify_on[obj->type](obj) == arg || fn_get_ui_object_notify_on[obj->type](obj) == 3)
		{
			function(obj, arg);
			update_ui_object_sound_effect(obj, 8);
			return 1;
		}
		return 0;
	}
#line 283 "\modules5\ui\ui_obj\basic\ba_fns.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("***************** Trying to call a Null function ******************");
	return 0;
}

// FUNCTION: 0x486cf0
int call_basic_ui_object_draw_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function;

	if (!get_ui_draw_functions_disabled())
	{
		function = obj->data.basic->draw_function;
		if (function)
		{
			function(obj, arg);
			return 1;
		}
	}
	return 0;
}

// FUNCTION: 0x486d20
int call_basic_ui_object_highlighted_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function = obj->data.basic->highlighted_function;

	if (function)
		if (fn_get_ui_object_highlighted_notify_on[obj->type](obj) == arg
				|| fn_get_ui_object_highlighted_notify_on[obj->type](obj) == 3
				|| fn_get_ui_object_highlighted_notify_on[obj->type](obj) == 6)
		{
			function(obj, arg);
			return 1;
		}
	return 0;
}

// FUNCTION: 0x486d80
int call_basic_ui_object_time_blur_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function = obj->data.basic->time_function[UI_TIME_BLUR];

	if (function)
	{
		function(obj, arg);
		return 1;
	}
	return 0;
}

// FUNCTION: 0x486da0
int call_basic_ui_object_time_colour_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function = obj->data.basic->time_function[UI_TIME_COLOUR];

	if (function)
	{
		function(obj, arg);
		return 1;
	}
	return 0;
}

// FUNCTION: 0x486dc0
int call_basic_ui_object_time_position_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function = obj->data.basic->time_function[UI_TIME_POSITION];

	if (function)
	{
		function(obj, arg);
		return 1;
	}
	return 0;
}

// FUNCTION: 0x486de0
int call_basic_ui_object_time_size_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function = obj->data.basic->time_function[UI_TIME_SIZE];

	if (function)
	{
		function(obj, arg);
		return 1;
	}
	return 0;
}

// FUNCTION: 0x486e00
void overload_basic_ui_object_function_functions(int type)
{
	fn_set_ui_object_function[type] = set_basic_ui_object_function;
	fn_get_ui_object_function[type] = get_basic_ui_object_function;
	fn_call_ui_object_function[type] = call_basic_ui_object_function;
	fn_set_ui_object_draw_function[type] = set_basic_ui_object_draw_function;
	fn_get_ui_object_draw_function[type] = get_basic_ui_object_draw_function;
	fn_call_ui_object_draw_function[type] = call_basic_ui_object_draw_function;
	fn_set_ui_object_highlighted_function[type] = set_basic_ui_object_highlighted_function;
	fn_get_ui_object_highlighted_function[type] = get_basic_ui_object_highlighted_function;
	fn_call_ui_object_highlighted_function[type] = call_basic_ui_object_highlighted_function;
	fn_set_ui_object_time_blur_function[type] = set_basic_ui_object_time_blur_function;
	fn_get_ui_object_time_blur_function[type] = get_basic_ui_object_time_blur_function;
	fn_call_ui_object_time_blur_function[type] = call_basic_ui_object_time_blur_function;
	fn_set_ui_object_time_colour_function[type] = set_basic_ui_object_time_colour_function;
	fn_get_ui_object_time_colour_function[type] = get_basic_ui_object_time_colour_function;
	fn_call_ui_object_time_colour_function[type] = call_basic_ui_object_time_colour_function;
	fn_set_ui_object_time_position_function[type] = set_basic_ui_object_time_position_function;
	fn_get_ui_object_time_position_function[type] = get_basic_ui_object_time_position_function;
	fn_call_ui_object_time_position_function[type] = call_basic_ui_object_time_position_function;
	fn_set_ui_object_time_size_function[type] = set_basic_ui_object_time_size_function;
	fn_get_ui_object_time_size_function[type] = get_basic_ui_object_time_size_function;
	fn_call_ui_object_time_size_function[type] = call_basic_ui_object_time_size_function;
}
