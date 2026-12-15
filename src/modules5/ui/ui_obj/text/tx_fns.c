/* Object 230: texts' function.
   \modules5\ui\ui_obj\text\tx_fns.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48c2c0
void set_text_ui_object_function(UI_OBJECT *obj, UI_OBJECT_NOTIFY_FUNCTION function)
{
	obj->data.text->basic.function = function;
}

// FUNCTION: 0x48c2d0
UI_OBJECT_NOTIFY_FUNCTION get_text_ui_object_function(UI_OBJECT *obj)
{
	return obj->data.text->basic.function;
}

// FUNCTION: 0x48c2e0
int call_text_ui_object_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT_NOTIFY_FUNCTION function = obj->data.text->basic.function;
	UI_OBJECT *notify_obj;
	UI_OBJECT *list_parent;

	if (function)
	{
		if (arg == 1)
			fn_set_ui_object_state[obj->type](obj, 1);
		else
			fn_set_ui_object_state[obj->type](obj, 0);
		list_parent = fn_get_ui_object_parent[obj->type](obj);
		notify_obj = obj;
		if (list_parent->type == UI_TYPE_LIST_BOX)
			notify_obj = list_parent;
		if (fn_get_ui_object_notify_on[notify_obj->type](notify_obj) == arg
				|| fn_get_ui_object_notify_on[notify_obj->type](notify_obj) == 3)
		{
			function(obj, arg);
			update_ui_object_sound_effect(obj, 8);
			return 1;
		}
	}
	return 0;
}

// FUNCTION: 0x48c370
void overload_text_ui_object_function_functions(int type)
{
	fn_set_ui_object_function[type] = set_text_ui_object_function;
	fn_get_ui_object_function[type] = get_text_ui_object_function;
	fn_call_ui_object_function[type] = call_text_ui_object_function;
}
